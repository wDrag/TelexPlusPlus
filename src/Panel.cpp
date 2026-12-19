// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Panel.h"
#include <algorithm>
#include <shlwapi.h>

namespace {
constexpr wchar_t windowClass[]=L"TelexPlusPlus.Settings";
const wchar_t *pages[][2]={
    {L"Bộ gõ",L"Typing"},{L"Phím tắt",L"Shortcuts"},{L"Gõ tắt",L"Macros"},
    {L"Hệ thống",L"System"},{L"Loại trừ",L"Exclusions"},{L"Chuyển mã",L"Convert"},
    {L"Thông tin",L"About"}
};
int selection(HWND w){return int(SendMessageW(w,CB_GETCURSEL,0,0));}
void selectItem(HWND w,int n){SendMessageW(w,CB_SETCURSEL,n,0);}
wstring value(HWND w) {
    wstring data(GetWindowTextLengthW(w)+1,L'\0');
    data.resize(GetWindowTextW(w,data.data(),int(data.size())));
    return data;
}
void replaceItem(HWND w,int n,LPCWSTR name) {
    SendMessageW(w,CB_DELETESTRING,n,0);
    SendMessageW(w,CB_INSERTSTRING,n,(LPARAM)name);
}
void openPage(LPCWSTR path){
    ShellExecuteW(nullptr,L"open",path,nullptr,nullptr,SW_SHOWNORMAL);
}
}
LRESULT CALLBACK Panel::route(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCREATE) {
        auto init=reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)init->lpCreateParams);
    }
    auto self=(Panel*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(!self)return DefWindowProcW(w,msg,wp,lp);
    if(msg==WM_CLOSE){ShowWindow(w,SW_HIDE);return 0;}
    if(msg==WM_COMMAND && !self->updating) {
        auto it=self->fields.find(LOWORD(wp));
        if(it!=self->fields.end() && it->second.window==(HWND)lp &&
           (HIWORD(wp)==BN_CLICKED || HIWORD(wp)==CBN_SELCHANGE) && it->second.click) {
            it->second.click();
            return 0;
        }
    }
    if(msg==WM_CTLCOLORSTATIC){
        SetTextColor((HDC)wp,RGB(28,48,74));
        SetBkMode((HDC)wp,TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    return DefWindowProcW(w,msg,wp,lp);
}
bool Panel::create() {
    HINSTANCE h=GetModuleHandleW(nullptr);
    WNDCLASSW cls={};cls.lpszClassName=windowClass;cls.hInstance=h;
    cls.hbrBackground=GetSysColorBrush(COLOR_WINDOW);
    cls.lpfnWndProc=route;cls.hCursor=LoadCursor(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(h,MAKEINTRESOURCEW(1));
    RegisterClassW(&cls);
    dpi=GetDpiForSystem();
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT rect={0,0,px(724),px(500)};
    AdjustWindowRectExForDpi(&rect,style,FALSE,0,dpi);
    hwnd=CreateWindowExW(0,windowClass,L"Telex++",style,CW_USEDEFAULT,CW_USEDEFAULT,
        rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,h,this);
    if(!hwnd)return false;
    auto font=[&](int size,int weight){
        return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    };
    normal=font(15,400);title=font(25,650);
    tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,
        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,hwnd,nullptr,h,nullptr);
    SendMessageW(tooltip,TTM_SETMAXTIPWIDTH,0,px(340));
    setup();refresh();
    return true;
}
void Panel::release() {
    if(hwnd)DestroyWindow(hwnd);
    hwnd=nullptr;
    DeleteObject(normal);DeleteObject(title);
}
HWND Panel::add(LPCWSTR kind,LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height,
                DWORD style,Handler f,int id) {
    if(!id)id=next++;
    HWND w=CreateWindowExW(0,kind,vi,style|WS_CHILD,px(x),px(y),px(width),px(height),
                           hwnd,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    fields[id]={group,w,vi,en,f,{}};
    SendMessageW(w,WM_SETFONT,(WPARAM)normal,FALSE);
    if(*vi && (style&WS_TABSTOP)) {
        TOOLINFOW t={sizeof(t)};
        t.hwnd=hwnd;t.uFlags=TTF_IDISHWND|TTF_SUBCLASS;t.uId=(UINT_PTR)w;
        t.lpszText=fields[id].vi.data();
        SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&t);
    }
    return w;
}
HWND Panel::label(LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height){
    return add(L"STATIC",vi,en,x,y,width,height,SS_NOPREFIX);
}
void Panel::button(LPCWSTR vi,LPCWSTR en,int x,int y,int width,Handler f,int id){
    add(L"BUTTON",vi,en,x,y,width,31,WS_TABSTOP|BS_PUSHBUTTON,f,id);
}
HWND Panel::combo(int x,int y,int width,vector<wstring> choices,Handler f,int id){
    HWND w=add(L"COMBOBOX",L"",L"",x,y,width,290,WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,f,id);
    for(auto &s:choices)SendMessageW(w,CB_ADDSTRING,0,(LPARAM)s.c_str());
    return w;
}
void Panel::warning(){
    if(!prefs.isolated())MessageBoxW(hwnd,tr(L"Không thể lưu thay đổi.",L"Could not save your change."),L"Telex++",MB_ICONWARNING);
}
void Panel::toggle(LPCWSTR vi,LPCWSTR en,int x,int y,int &setting,LPCWSTR key,bool inverted) {
    int id=&setting==&vCheckSpelling?Spelling:next++;
    auto w=add(L"BUTTON",vi,en,x,y,324,26,BS_AUTOCHECKBOX|WS_TABSTOP,[this,&setting,key]{
        bool proposed=!setting;
        bool ok=true;
        if(!prefs.isolated() && &setting==&vRunWithWindows)ok=desktop::registration(proposed);
        if(!prefs.isolated() && &setting==&vCreateDesktopShortcut)ok=desktop::shortcut(proposed);
        if(ok && prefs.number(key,proposed))setting=proposed;
        else warning();
        changed();refresh();
    },id);
    fields[id].sync=[w,&setting,inverted]{SendMessageW(w,BM_SETCHECK,(!!setting!=inverted)?BST_CHECKED:BST_UNCHECKED,0);};
}
void Panel::hotkey(int y,int &packed,LPCWSTR name) {
    const wchar_t *mods[]={L"Ctrl",L"Alt",L"Win",L"Shift"};
    for(int i=0;i<4;i++){
        int id=next++,bit=256<<i;
        HWND w=add(L"BUTTON",mods[i],mods[i],24+90*i,y,86,26,BS_AUTOCHECKBOX|WS_TABSTOP,[this,&packed,name,bit]{
            if(prefs.number(name,packed^bit))packed^=bit;else warning();
            changed();refresh();
        },id);
        fields[id].sync=[w,&packed,bit]{SendMessageW(w,BM_SETCHECK,(packed&bit)?1:0,0);};
    }
    vector<wstring> items={L"",L"Space"};
    vector<unsigned> values={254,VK_SPACE};
    for(wchar_t c:wstring(L"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")){
        items.emplace_back(1,c);values.push_back(c);
    }
    int id=&packed==&vSwitchKeyStatus?InputHotkey:ConvertHotkey;
    HWND w=combo(390,y,190,items,[this,&packed,name,id,values]{
        int index=selection(fields.at(id).window);
        if(index<0 || index>=int(values.size()))return;
        unsigned k=values[index];
        int data=int((packed&0x00ffff00u)|k|(k<<24));
        if(prefs.number(name,data))packed=data;else warning();
        changed();refresh();
    },id);
    fields[id].sync=[w,&packed,values]{
        replaceItem(w,0,tr(L"Chỉ phím bổ trợ",L"Modifiers only"));
        auto it=find(values.begin(),values.end(),unsigned(packed&255));
        selectItem(w,it==values.end()?0:int(it-values.begin()));
    };
}
void Panel::encodings(int x,int y,Uint8 &data,LPCWSTR name,int id) {
    HWND w=combo(x,y,234,{encoding(0),encoding(1),encoding(2),encoding(3),encoding(4)},[this,id,name,&data]{
        int index=selection(fields[id].window);
        if(index>=0 && prefs.number(name,index))data=Uint8(index);
    },id);
    fields[id].sync=[w,&data]{replaceItem(w,3,encoding(3));selectItem(w,data);};
}
void Panel::refresh(){
    updating=true;
    for(auto &[id,item]:fields){
        HWND w=item.window;
        if(!item.vi.empty()){
            auto text=vDisplayLanguage?item.en.data():item.vi.data();
            SetWindowTextW(w,text);
            if(GetWindowLongW(w,GWL_STYLE)&WS_TABSTOP){
                TOOLINFOW t={sizeof(t)};t.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
                t.hwnd=hwnd;t.uId=(UINT_PTR)w;t.lpszText=text;
                SendMessageW(tooltip,TTM_UPDATETIPTEXTW,0,(LPARAM)&t);
            }
        }
        if(item.sync)item.sync();
        ShowWindow(w,item.page<0 || item.page==page?SW_SHOWNA:SW_HIDE);
    }
    for(int i=0;i<7;++i)SendMessageW(fields[30+i].window,BM_SETSTATE,page==i,0);
    updating=false;
    InvalidateRect(hwnd,nullptr,TRUE);
}
void Panel::show(int target) {
    if(target>=0)page=target;
    refresh();
    if(!prefs.isolated()) {
        ShowWindow(hwnd,SW_RESTORE);
        SetForegroundWindow(hwnd);
    }
}
void Panel::conversion(){
    if(prefs.isolated())return;
    bool ok=desktop::convert(hwnd);
    if(!ok || !convertToolDontAlertWhenCompleted)
        MessageBoxW(hwnd,ok?tr(L"Đã chuyển mã trong bảng tạm.",L"Clipboard text converted."):
            tr(L"Không thể chuyển mã văn bản trong bảng tạm.",L"Could not convert clipboard text."),L"Telex++",MB_OK);
}
void Panel::macroRows(){
    vector<vector<Uint32>> keys;
    names.clear();contents.clear();
    getAllMacro(keys,names,contents);
    SendMessageW(macroList,LB_RESETCONTENT,0,0);
    for(size_t n=0;n<names.size();++n){
        auto row=utf8ToWideString(names[n]+"    →    "+contents[n]);
        SendMessageW(macroList,LB_ADDSTRING,0,(LPARAM)row.c_str());
    }
}
void Panel::exclusionRows(){
    SendMessageW(excludedList,LB_RESETCONTENT,0,0);
    for(auto &s:exclusions)SendMessageW(excludedList,LB_ADDSTRING,0,(LPARAM)s.c_str());
}

#define PREF(id) id,L## #id
void Panel::setup(){
    auto heading=label(L"Telex++",L"Telex++",23,12,212,37);
    SendMessageW(heading,WM_SETFONT,(WPARAM)title,FALSE);
    label(L"Ngôn ngữ giao diện",L"Display language",367,22,157);
    auto lang=combo(524,18,176,{L"Tiếng Việt",L"English"},[this]{
        int n=selection(fields[Language].window);
        if(n<0 || n>1)return;
        if(prefs.number(L"vDisplayLanguage",n))vDisplayLanguage=n;else warning();
        refresh();changed();
    },Language);
    fields[Language].sync=[lang]{selectItem(lang,vDisplayLanguage);};
    for(int i=0;i<7;i++)
        button(pages[i][0],pages[i][1],22+i*98,63,94,[this,i]{page=i;refresh();},30+i);
    button(L"Đặt lại tùy chọn",L"Reset options",23,450,157,[this]{resetOptions();});
    button(L"Thoát Telex++",L"Exit Telex++",414,450,145,[this]{PostQuitMessage(0);});
    button(L"Đóng",L"Close",572,450,128,[this]{ShowWindow(hwnd,SW_HIDE);});
    group=0;
    label(L"Chế độ gõ",L"Input language",24,117,185);
    label(L"Kiểu gõ",L"Typing method",244,117,183);
    label(L"Bảng mã",L"Encoding",456,117,205);
    auto mode=combo(24,141,200,{L"",L""},[this]{
        vLanguage=selection(fields[Mode].window)==0;
        prefs.number(L"vLanguage",vLanguage);inputChanged();changed();
    },Mode);
    fields[Mode].sync=[mode]{
        replaceItem(mode,0,tr(L"Tiếng Việt",L"Vietnamese"));
        replaceItem(mode,1,tr(L"Tiếng Anh",L"English"));
        selectItem(mode,!vLanguage);
    };
    auto methodBox=combo(244,141,192,{method(0),method(1),method(2)},[this]{
        vInputType=selection(fields[Method].window);
        prefs.number(L"vInputType",vInputType);changed();
    },Method);
    fields[Method].sync=[methodBox]{selectItem(methodBox,vInputType);};
    auto codes=combo(456,141,242,{encoding(0),encoding(1),encoding(2),encoding(3),encoding(4)},[this]{
        vCodeTable=selection(fields[Encoding].window);
        prefs.number(L"vCodeTable",vCodeTable);onTableCodeChange();inputChanged();changed();
    },Encoding);
    fields[Encoding].sync=[codes]{replaceItem(codes,3,encoding(3));selectItem(codes,vCodeTable);};
    toggle(L"Kiểm tra chính tả",L"Check spelling",24,195,PREF(vCheckSpelling));
    toggle(L"Khôi phục phím khi sai chính tả",L"Restore mistyped words",24,233,PREF(vRestoreIfWrongSpelling));
    toggle(L"Đặt dấu kiểu oà, uý",L"Place tones as in oà, uý",24,271,PREF(vUseModernOrthography));
    toggle(L"Cho phép z, w, j, f ở đầu từ",L"Allow initial z, w, j, f",24,309,PREF(vAllowConsonantZFWJ));
    toggle(L"Viết hoa đầu câu",L"Capitalize sentences",24,347,PREF(vUpperCaseFirstChar));
    toggle(L"Đặt dấu tự do",L"Free tone placement",24,385,PREF(vFreeMark));
    toggle(L"Nhớ chế độ gõ theo ứng dụng",L"Remember input language per app",374,195,PREF(vUseSmartSwitchKey));
    toggle(L"Nhớ bảng mã theo ứng dụng",L"Remember encoding per app",374,233,PREF(vRememberCode));
    toggle(L"Gõ nhanh (cc → ch, gg → gi)",L"Quick Telex (cc → ch, gg → gi)",374,271,PREF(vQuickTelex));
    toggle(L"Gõ nhanh âm đầu (f → ph, j → gi)",L"Short initials (f → ph, j → gi)",374,309,PREF(vQuickStartConsonant));
    toggle(L"Gõ nhanh âm cuối (g → ng, h → nh)",L"Short endings (g → ng, h → nh)",374,347,PREF(vQuickEndConsonant));
    toggle(L"Cho phép bố cục bàn phím khác",L"Allow other keyboard layouts",374,385,PREF(vOtherLanguage));
    group=1;
    label(L"Chuyển chế độ gõ tiếng Việt và tiếng Anh",L"Switch between Vietnamese and English input",24,121,660);
    hotkey(154,vSwitchKeyStatus,L"vSwitchKeyStatus");
    label(L"Chuyển mã nhanh trong bảng tạm",L"Convert clipboard text",24,205,648);
    hotkey(238,convertToolHotKey,L"convertToolHotKey");
    auto beep=add(L"BUTTON",L"Báo âm khi chuyển chế độ gõ",L"Beep on input switch",24,300,330,25,BS_AUTOCHECKBOX|WS_TABSTOP,
        [this]{vSwitchKeyStatus^=0x8000;prefs.number(L"vSwitchKeyStatus",vSwitchKeyStatus);changed();},45);
    fields[45].sync=[beep]{SendMessageW(beep,BM_SETCHECK,!!(vSwitchKeyStatus&0x8000),0);};
    toggle(L"Ctrl tạm tắt kiểm tra chính tả",L"Ctrl skips spelling for one word",24,341,PREF(vTempOffSpelling));
    toggle(L"Alt tạm tắt bộ gõ",L"Alt pauses typing for one word",373,341,PREF(vTempOffOpenKey));
    label(L"Không chọn phím nào để tắt phím tắt.",L"Clear all keys to disable a shortcut.",24,392,630);
    group=2;
    toggle(L"Bật gõ tắt",L"Enable macros",24,110,PREF(vUseMacro));
    toggle(L"Gõ tắt cả khi gõ tiếng Anh",L"Expand macros in English",374,110,PREF(vUseMacroInEnglishMode));
    toggle(L"Viết hoa theo phím tắt",L"Match shortcut case",24,139,PREF(vAutoCapsMacro));
    label(L"Phím tắt",L"Shortcut",24,177,150);label(L"Nội dung",L"Expansion",188,177,240);
    macroName=add(L"EDIT",L"",L"",24,200,150,28,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,{},Name);
    macroContent=add(L"EDIT",L"",L"",188,200,378,28,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,{},Content);
    button(L"Lưu",L"Save",576,198,122,[this]{
        auto name=wideStringToUtf8(value(macroName)),text=wideStringToUtf8(value(macroContent));
        if(name.empty() || text.empty() || name.size()>255 || text.size()>65535){warning();return;}
        if(!addMacro(name,text) || !prefs.saveMacros()){warning();return;}
        SetWindowTextW(macroName,L"");SetWindowTextW(macroContent,L"");macroRows();changed();
    });
    macroList=add(L"LISTBOX",L"",L"",24,239,674,134,WS_BORDER|WS_TABSTOP|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,[this]{
        size_t row=SendMessageW(macroList,LB_GETCURSEL,0,0);
        if(row<names.size()){
            SetWindowTextW(macroName,utf8ToWideString(names[row]).c_str());
            SetWindowTextW(macroContent,utf8ToWideString(contents[row]).c_str());
        }
    });
    button(L"Nhập từ tệp…",L"Import…",24,385,146,[this]{
        desktop::macroFile(hwnd,true);if(!prefs.saveMacros())warning();macroRows();changed();
    });
    button(L"Xuất ra tệp…",L"Export…",182,385,146,[this]{desktop::macroFile(hwnd,false);});
    button(L"Xóa mục đã chọn",L"Delete selected",511,385,187,[this]{
        size_t row=SendMessageW(macroList,LB_GETCURSEL,0,0);
        if(row<names.size() && deleteMacro(names[row])){if(!prefs.saveMacros())warning();macroRows();changed();}
    });
    macroRows();
    group=3;
    toggle(L"Khởi động cùng Windows",L"Start with Windows",24,124,PREF(vRunWithWindows));
    toggle(L"Hiện cài đặt khi khởi động",L"Show settings at startup",24,167,PREF(vShowOnStartUp));
    toggle(L"Tạo lối tắt trên màn hình",L"Desktop shortcut",24,210,PREF(vCreateDesktopShortcut));
    toggle(L"Chạy với quyền quản trị khi mở lại",L"Request admin rights on next start",24,253,PREF(vRunAsAdmin));
    toggle(L"Biểu tượng đơn sắc",L"Monochrome tray icon",24,296,PREF(vUseGrayIcon));
    toggle(L"Sửa lỗi gợi ý trên trình duyệt và Excel",L"Handle browser and Excel suggestions",374,124,PREF(vFixRecommendBrowser));
    toggle(L"Hỗ trợ ứng dụng Metro",L"Support Metro apps",374,167,PREF(vSupportMetroApp));
    toggle(L"Dùng bảng tạm để gửi văn bản",L"Paste output via clipboard",374,210,PREF(vSendKeyStepByStep),true);
    label(L"Chế độ dán sẽ thay thế nội dung bảng tạm.",L"Paste mode replaces the clipboard contents.",374,249,316,58);
    label(L"Đổi ngôn ngữ giao diện không làm thay đổi kiểu gõ hay phím tắt.",
          L"Changing the display language keeps your typing method and shortcuts.",24,375,666,46);
    group=4;
    label(L"Telex++ bỏ qua cả phím gõ và phím tắt trong các ứng dụng này.",
          L"Telex++ passes typing and shortcuts through to these apps.",24,120,670,45);
    excludedList=add(L"LISTBOX",L"",L"",24,165,674,187,WS_BORDER|WS_TABSTOP|WS_VSCROLL|LBS_NOINTEGRALHEIGHT,{},Exclusion);
    button(L"Thêm ứng dụng…",L"Add app…",24,375,164,[this]{
        auto exe=desktop::chooseApp(hwnd);if(exe.empty())return;
        if(input::excluded(exclusions,exe)){
            MessageBoxW(hwnd,tr(L"Ứng dụng này đã có trong danh sách.",L"This app is already listed."),L"Telex++",MB_OK);return;
        }
        auto list=exclusions;list.push_back(exe);if(!prefs.saveList(list))warning();exclusionRows();changed();
    });
    button(L"Bỏ mục đã chọn",L"Remove selected",200,375,177,[this]{
        auto list=exclusions;
        auto at=SendMessageW(excludedList,LB_GETCURSEL,0,0);
        if(at>=0 && size_t(at)<list.size()){list.erase(list.begin()+at);if(!prefs.saveList(list))warning();exclusionRows();changed();}
    });
    exclusionRows();
    group=5;
    label(L"Bảng mã nguồn",L"Source encoding",24,122,230);
    label(L"Bảng mã đích",L"Target encoding",465,122,230);
    encodings(24,152,convertToolFromCode,L"convertToolFromCode",48);
    encodings(464,152,convertToolToCode,L"convertToolToCode",49);
    button(L"Đảo",L"Swap",302,150,116,[this]{
        swap(convertToolFromCode,convertToolToCode);prefs.number(L"convertToolFromCode",convertToolFromCode);
        prefs.number(L"convertToolToCode",convertToolToCode);refresh();
    });
    struct Flag { LPCWSTR vi,en,name;bool *v; };
    static const Flag flags[]={
        {L"Chữ hoa",L"Uppercase",L"convertToolToAllCaps",&convertToolToAllCaps},
        {L"Chữ thường",L"Lowercase",L"convertToolToAllNonCaps",&convertToolToAllNonCaps},
        {L"Viết hoa đầu câu",L"Sentence case",L"convertToolToCapsFirstLetter",&convertToolToCapsFirstLetter},
        {L"Viết hoa từng từ",L"Title case",L"convertToolToCapsEachWord",&convertToolToCapsEachWord},
        {L"Bỏ dấu tiếng Việt",L"Remove diacritics",L"convertToolRemoveMark",&convertToolRemoveMark},
        {L"Không báo khi hoàn tất",L"Skip success message",L"convertToolDontAlertWhenCompleted",&convertToolDontAlertWhenCompleted}
    };
    for(int i=0;i<6;++i){
        auto w=add(L"BUTTON",flags[i].vi,flags[i].en,24+350*(i%2),210+41*(i/2),320,25,BS_AUTOCHECKBOX|WS_TABSTOP,[this,i]{
            bool desired=!*flags[i].v;
            if(i<4)for(int j=0;j<4;j++){*flags[j].v=false;prefs.number(flags[j].name,0);}
            *flags[i].v=desired;prefs.number(flags[i].name,desired);refresh();
        },50+i);
        fields[50+i].sync=[w,i]{SendMessageW(w,BM_SETCHECK,*flags[i].v,0);};
    }
    button(L"Chuyển mã trong bảng tạm",L"Convert clipboard text",24,364,264,[this]{conversion();});
    group=6;
    auto about=label(L"Telex++",L"Telex++",24,119,380,38);
    SendMessageW(about,WM_SETFONT,(WPARAM)title,FALSE);
    add(L"STATIC",L"Phiên bản " TELEX_VERSION L" · Windows x64",L"Version " TELEX_VERSION L" · Windows x64",24,164,580,26,SS_NOPREFIX,{},Version);
    label(L"Giao diện và tích hợp Windows © 2026 Cong Vinh Hoang (wDrag)",
          L"Windows application and integration © 2026 Cong Vinh Hoang (wDrag)",24,201,671,30);
    add(L"STATIC",
        L"Bộ xử lý tiếng Việt OpenKey © 2019 Mai Vũ Tuyên. Thay đổi ngày 19/12/2026.\nĐược phép phân phối lại theo GNU GPL v3. Không kèm bảo hành.",
        L"OpenKey typing engine © 2019 Mai Vũ Tuyên. Modified 19 December 2026.\nRedistributable under GNU GPL v3. No warranty.",24,247,670,75,SS_NOPREFIX,{},Info);
    button(L"github.com/wDrag/TelexPlusPlus",L"github.com/wDrag/TelexPlusPlus",24,334,287,
        []{openPage(L"https://github.com/wDrag/TelexPlusPlus");});
    button(L"Giấy phép GPL v3",L"GPL v3 license",324,334,166,
        []{openPage(L"https://github.com/wDrag/TelexPlusPlus/blob/main/LICENSE");});
    button(L"Ghi công",L"Credits",503,334,180,
        []{openPage(L"https://github.com/wDrag/TelexPlusPlus/blob/main/ORIGIN.md");});
    label(L"Telex++ sử dụng mã nguồn mở của OpenKey.",L"Telex++ uses the open-source OpenKey engine.",24,390,655);
    group=-1;
}
void Panel::resetOptions(){
    if(MessageBoxW(hwnd,tr(L"Đặt lại tùy chọn gõ? Phím tắt và danh sách loại trừ được giữ nguyên.",
        L"Reset typing options? Shortcuts and exclusions will stay unchanged."),L"Telex++",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
    auto option=[&](int &value,LPCWSTR name,int desired){if(prefs.number(name,desired))value=desired;};
    option(PREF(vInputType),0); option(PREF(vCodeTable),0);
    option(PREF(vQuickStartConsonant),0);option(PREF(vQuickEndConsonant),0);
    option(PREF(vUseModernOrthography),0);option(PREF(vQuickTelex),0);
    option(PREF(vUpperCaseFirstChar),0);option(PREF(vFreeMark),0);
    option(PREF(vCheckSpelling),1);option(PREF(vRestoreIfWrongSpelling),1);
    option(PREF(vAllowConsonantZFWJ),1);option(PREF(vUseMacro),0);
    onTableCodeChange();changed();refresh();
}
