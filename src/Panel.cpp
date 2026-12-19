// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Panel.h"
#include "AppFile.h"
#include <algorithm>
#include <shlwapi.h>

namespace {
constexpr wchar_t windowClass[]=L"TelexPlusPlus.Settings";
const wchar_t *pages[][2]={
    {L"Bộ gõ",L"Typing"},{L"Gõ tắt",L"Macros"},{L"Hệ thống",L"System"},
    {L"Loại trừ",L"Exclusions"},{L"Thông tin",L"About"}
};
// The editor and converter have their own views under the parent tab.
constexpr int roots[]={0,7,3,4,6};
int tabIndex(int page){
    if(page==2)return 1;
    if(page==5)return 2;
    for(int i=0;i<5;i++)if(roots[i]==page)return i;
    return 0;
}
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
    if(w==self->surface && msg==WM_COMMAND)return SendMessageW(self->hwnd,msg,wp,lp);
    if(msg==WM_DROPFILES) {
        self->drop(reinterpret_cast<HDROP>(wp));
        return 0;
    }
    if(msg==WM_CLOSE){ShowWindow(w,SW_HIDE);return 0;}
    if(msg==WM_NOTIFY && lp) {
        auto event=reinterpret_cast<NMHDR*>(lp);
        if(event->hwndFrom==self->tabs && event->code==TCN_SELCHANGE && !self->updating) {
            int tab=TabCtrl_GetCurSel(self->tabs);
            if(tab>=0 && tab<5)self->changePage(roots[tab]);
            return 0;
        }
    }
    if(msg==WM_COMMAND && !lp && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)){
        ShowWindow(w,SW_HIDE);return 0;
    }
    if(msg==WM_COMMAND && !self->updating) {
        auto it=self->fields.find(LOWORD(wp));
        if(it!=self->fields.end() && it->second.window==(HWND)lp &&
           (HIWORD(wp)==BN_CLICKED || HIWORD(wp)==CBN_SELCHANGE) && it->second.click) {
            it->second.click();
            return 0;
        }
    }
    if(msg==WM_CTLCOLORSTATIC || msg==WM_CTLCOLORBTN) {
        auto it=self->fields.find(GetDlgCtrlID((HWND)lp));
        if(it!=self->fields.end() && (it->second.page>=0 || it->first==PageBody)) {
            SetBkMode((HDC)wp,TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }
    }
    return DefWindowProcW(w,msg,wp,lp);
}
bool Panel::create(int testDpi,SIZE testWork) {
    HINSTANCE h=GetModuleHandleW(nullptr);
    WNDCLASSW cls={};cls.lpszClassName=windowClass;cls.hInstance=h;
    cls.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    cls.lpfnWndProc=route;cls.hCursor=LoadCursor(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    RegisterClassW(&cls);
    cls.lpszClassName=L"TelexPlusPlus.SettingsPage";
    cls.hbrBackground=GetSysColorBrush(COLOR_WINDOW);
    RegisterClassW(&cls);
    const int systemDpi=GetDpiForSystem();
    dpi=prefs.isolated() && testDpi ? testDpi : systemDpi;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    if(prefs.isolated() && testWork.cx && testWork.cy)work={0,0,testWork.cx,testWork.cy};
    const DWORD style=WS_POPUP|WS_CAPTION|WS_SYSMENU;
    RECT outer{};
    // Match the native 8pt shell dialog's average character width and height.
    // On a small work area step down only until the entire frame fits.
    for(;;) {
        normal=CreateFontW(-MulDiv(8,dpi,72),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                           0,0,DEFAULT_QUALITY,0,L"MS Shell Dlg 2");
        if(!normal)return false;
        HDC dc=GetDC(nullptr);auto old=SelectObject(dc,normal);
        TEXTMETRICW tm{};SIZE alphabet{};
        GetTextMetricsW(dc,&tm);
        GetTextExtentPoint32W(dc,L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",52,&alphabet);
        SelectObject(dc,old);ReleaseDC(nullptr,dc);
        unitX=(alphabet.cx/26+1)/2;
        unitY=tm.tmHeight;
        outer={0,0,dx(297),dy(261)};
        AdjustWindowRectExForDpi(&outer,style,FALSE,WS_EX_DLGMODALFRAME,systemDpi);
        if((outer.right-outer.left<=work.right-work.left && outer.bottom-outer.top<=work.bottom-work.top)
            || dpi<=96)break;
        DeleteObject(normal);
        dpi=std::max(96,dpi-6);
    }
    const int width=outer.right-outer.left,height=outer.bottom-outer.top;
    hwnd=CreateWindowExW(WS_EX_DLGMODALFRAME,windowClass,L"Telex++ " TELEX_VERSION,style,
        work.left+std::max(0L,(work.right-work.left-width)/2),
        work.top+std::max(0L,(work.bottom-work.top-height)/2),
        width,height,nullptr,nullptr,h,this);
    if(!hwnd){DeleteObject(normal);normal=nullptr;return false;}
    tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,
        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,hwnd,nullptr,h,nullptr);
    SendMessageW(tooltip,TTM_SETMAXTIPWIDTH,0,dx(240));
    setup();
    if(!surface || !tabs || !excludedList){release();return false;}
    refresh();
    return true;
}
void Panel::release() {
    if(hwnd)DestroyWindow(hwnd);
    hwnd=nullptr;
    DeleteObject(normal);normal=nullptr;
}
bool Panel::navigate(const MSG& msg){
    if(msg.message!=WM_KEYDOWN || (msg.hwnd!=hwnd && !IsChild(hwnd,msg.hwnd)))return false;
    bool reverse=(GetKeyState(VK_SHIFT)&0x8000)!=0;
    bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
    if(msg.wParam==VK_ESCAPE){
        wchar_t kind[32]={};GetClassNameW(msg.hwnd,kind,32);
        if(!_wcsicmp(kind,L"ComboBox") && SendMessageW(msg.hwnd,CB_GETDROPPEDSTATE,0,0))return false;
        if(page==2 || page==5)changePage(roots[tabIndex(page)]);
        else ShowWindow(hwnd,SW_HIDE);
        return true;
    }
    if(ctrl && (msg.wParam==VK_TAB || msg.wParam==VK_NEXT || msg.wParam==VK_PRIOR)){
        const bool back=msg.wParam==VK_PRIOR || (msg.wParam==VK_TAB && reverse);
        changePage(roots[(tabIndex(page)+(back?4:1))%5]);SetFocus(tabs);
        return true;
    }
    if(msg.wParam!=VK_TAB)return false;
    // Keep the tab strip before its page in keyboard order even though it
    // paints behind the page controls in the window stacking order.
    int n=int(order.size()),pos=int(find(order.begin(),order.end(),msg.hwnd)-order.begin());
    if(pos==n)pos=reverse?0:n-1;
    for(int step=0;step<n;++step){
        pos=(pos+(reverse?n-1:1))%n;
        HWND item=order[pos];
        if((GetWindowLongW(item,GWL_STYLE)&WS_TABSTOP) && IsWindowVisible(item) && IsWindowEnabled(item)){
            SetFocus(item);return true;
        }
    }
    return false;
}
void Panel::changePage(int target) {
    page=target;refresh();
    if(!prefs.isolated() && IsWindowVisible(hwnd) && !IsWindowVisible(GetFocus()))SetFocus(tabs);
}
HWND Panel::add(LPCWSTR kind,LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height,
                DWORD style,Handler f,int id) {
    if(!id)id=next++;
    int row=dy(height),top=dy(y);
    auto type=style&BS_TYPEMASK;
    if(!_wcsicmp(kind,L"BUTTON") && (type==BS_AUTOCHECKBOX || type==BS_AUTORADIOBUTTON)){
        style|=BS_VCENTER;
        int extra=std::max(0,std::min(dy(16),GetSystemMetrics(SM_CXMENUCHECK))-row);
        top-=extra/2;row+=extra;
    }
    HWND w=CreateWindowExW(0,kind,vi,style|WS_CHILD,dx(x),top,dx(width),row,
                           group<0?hwnd:surface,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    fields[id]={group,w,vi,en,f,{}};
    if(style&WS_TABSTOP)order.push_back(w);
    SendMessageW(w,WM_SETFONT,(WPARAM)normal,FALSE);
    if(*vi && (style&WS_TABSTOP)) {
        TOOLINFOW t={sizeof(t)};
        t.hwnd=GetParent(w);t.uFlags=TTF_IDISHWND|TTF_SUBCLASS;t.uId=(UINT_PTR)w;
        t.lpszText=fields[id].vi.data();
        SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&t);
    }
    return w;
}
HWND Panel::label(LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height){
    return add(L"STATIC",vi,en,x,y,width,height,SS_NOPREFIX);
}
void Panel::button(LPCWSTR vi,LPCWSTR en,int x,int y,int width,Handler f,int id){
    add(L"BUTTON",vi,en,x,y,width,group<0?20:16,WS_TABSTOP|(id==Close?BS_DEFPUSHBUTTON:BS_PUSHBUTTON),f,id);
}
HWND Panel::combo(int x,int y,int width,vector<wstring> choices,Handler f,int id){
    HWND w=add(L"COMBOBOX",L"",L"",x,y,width,112,WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,f,id);
    for(auto &s:choices)SendMessageW(w,CB_ADDSTRING,0,(LPARAM)s.c_str());
    return w;
}
void Panel::warning(){
    if(!prefs.isolated())MessageBoxW(hwnd,tr(L"Không thể lưu thay đổi.",L"Could not save your change."),L"Telex++",MB_ICONWARNING);
}
void Panel::toggle(LPCWSTR vi,LPCWSTR en,int x,int y,int &setting,LPCWSTR key,bool inverted) {
    int id=&setting==&vCheckSpelling?Spelling:next++;
    auto w=add(L"BUTTON",vi,en,x,y,x==7?134:276-x,10,BS_AUTOCHECKBOX|WS_TABSTOP,[this,&setting,key]{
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
    constexpr int pos[]={64,97,125,158};
    constexpr int widths[]={32,28,33,34};
    const wchar_t *mods[]={L"Ctrl",L"Alt",L"Win",L"Shift"};
    for(int i=0;i<4;i++){
        int id=next++,bit=256<<i;
        HWND w=add(L"BUTTON",mods[i],mods[i],pos[i],y,widths[i],10,BS_AUTOCHECKBOX|WS_TABSTOP,[this,&packed,name,bit]{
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
    HWND w=combo(193,y-2,46,items,[this,&packed,name,id,values]{
        int index=selection(fields.at(id).window);
        if(index<0 || index>=int(values.size()))return;
        unsigned k=values[index];
        int data=int((packed&0x00ffff00u)|k|(k<<24));
        if(prefs.number(name,data))packed=data;else warning();
        changed();refresh();
    },id);
    fields[id].sync=[w,&packed,values]{
        replaceItem(w,0,L"");
        auto it=find(values.begin(),values.end(),unsigned(packed&255));
        selectItem(w,it==values.end()?0:int(it-values.begin()));
    };
}
void Panel::encodings(int x,int y,Uint8 &data,LPCWSTR name,int id) {
    HWND w=combo(x,y,105,{encoding(0),encoding(1),encoding(2),encoding(3),encoding(4)},[this,id,name,&data]{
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
                t.hwnd=GetParent(w);t.uId=(UINT_PTR)w;t.lpszText=text;
                SendMessageW(tooltip,TTM_UPDATETIPTEXTW,0,(LPARAM)&t);
            }
        }
        if(item.sync)item.sync();
        ShowWindow(w,item.page<0 || item.page==page?SW_SHOWNA:SW_HIDE);
    }
    for(int i=0;i<5;i++){
        TCITEMW item={};item.mask=TCIF_TEXT;
        item.pszText=const_cast<LPWSTR>(pages[i][vDisplayLanguage?1:0]);
        TabCtrl_SetItem(tabs,i,&item);
    }
    TabCtrl_SetCurSel(tabs,tabIndex(page));
    DragAcceptFiles(surface,page==4);
    DragAcceptFiles(excludedList,page==4);
    if(page==4)updateHint();
    SetWindowTextW(hwnd,tr(L"Telex++ " TELEX_VERSION L" - Bộ gõ tiếng Việt",L"Telex++ " TELEX_VERSION L" - Vietnamese input"));
    updating=false;
    InvalidateRect(hwnd,nullptr,TRUE);
}
void Panel::show(int target) {
    if(target>=0)page=target;
    refresh();
    if(!prefs.isolated()) {
        ShowWindow(hwnd,SW_RESTORE);
        SetForegroundWindow(hwnd);
        SetFocus(target==2 ? macroName : target==0 ? fields[Method].window : tabs);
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
namespace {
LRESULT CALLBACK dropList(HWND list,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_DROPFILES)return SendMessageW(GetParent(list),msg,wp,lp);
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(list,dropList,id);
    return DefSubclassProc(list,msg,wp,lp);
}
}
void Panel::drop(HDROP files) {
    struct EndDrop {HDROP handle; ~EndDrop(){DragFinish(handle);}} cleanup{files};
    if(page!=4)return;
    const UINT count=DragQueryFileW(files,0xffffffff,nullptr,0);
    vector<wstring> paths;
    constexpr UINT limit=256;
    for(UINT i=0;i<std::min(count,limit);++i){
        UINT n=DragQueryFileW(files,i,nullptr,0);
        if(!n || n>32767)continue;
        wstring path(n+1,L'\0');
        if(DragQueryFileW(files,i,path.data(),n+1)==n) {
            path.resize(n); paths.push_back(std::move(path));
        }
    }
    addApps(paths,std::min(count,limit)-UINT(paths.size()),count>limit);
}
void Panel::addApps(const vector<wstring>& paths,unsigned skipped,bool limited) {
    auto updated=exclusions;
    unsigned added=0,duplicates=0;
    for(auto &path:paths) {
        auto exe=appfile::name(path);
        if(exe.empty())++skipped;
        else if(input::excluded(updated,exe))++duplicates;
        else {updated.push_back(std::move(exe));++added;}
    }
    if(added && !prefs.saveList(updated)){
        statusVi=L"Không thể lưu danh sách. Chưa thêm ứng dụng nào.";
        statusEn=L"Could not save exclusions. No apps added.";
    } else {
        if(added) {
            exclusionRows();
            SendMessageW(excludedList,LB_SETCURSEL,updated.size()-1,0);
            changed();
        }
        statusVi=L"Đã thêm: "+to_wstring(added)+L"   ·   Đã có: "+to_wstring(duplicates);
        statusEn=L"Added: "+to_wstring(added)+L"   ·   Already listed: "+to_wstring(duplicates);
        if(limited) {
            statusVi=L"Đã thêm: "+to_wstring(added)+L"   ·   Chỉ kiểm tra 256 mục đầu.";
            statusEn=L"Added: "+to_wstring(added)+L"   ·   Only the first 256 were checked.";
        } else if(skipped || paths.empty()){
            statusVi+=L"   ·   Không hợp lệ: "+to_wstring(skipped);
            statusEn+=L"   ·   Invalid or unsupported: "+to_wstring(skipped);
        }
    }
    updateHint();
}
void Panel::updateHint(){
    SetWindowTextW(control(DropStatus),vDisplayLanguage?statusEn.c_str():statusVi.c_str());
}
void Panel::exclusionRows(){
    SendMessageW(excludedList,LB_RESETCONTENT,0,0);
    HDC dc=GetDC(excludedList);
    auto previous=SelectObject(dc,normal);
    LONG width=0;
    for(const auto &s:exclusions) {
        SendMessageW(excludedList,LB_ADDSTRING,0,(LPARAM)s.c_str());
        SIZE size{};GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&size);
        width=std::max(width,size.cx);
    }
    SelectObject(dc,previous);ReleaseDC(excludedList,dc);
    SendMessageW(excludedList,LB_SETHORIZONTALEXTENT,width+dx(5),0);
}

#define PREF(id) id,L## #id
void Panel::setup(){
    // Coordinates are dialog units. Keep the commonly used controls in the
    // same place on every tab, independently of the selected display language.
    label(L"Kiểu gõ:",L"Method:",14,23,48);
    auto methodBox=combo(64,20,75,{method(0),method(1),method(2)},[this]{
        vInputType=selection(fields[Method].window);
        prefs.number(L"vInputType",vInputType);changed();
    },Method);
    fields[Method].sync=[methodBox]{selectItem(methodBox,vInputType);};
    label(L"Bảng mã:",L"Encoding:",158,23,35);
    auto codes=combo(193,20,90,{encoding(0),encoding(1),encoding(2),encoding(3),encoding(4)},[this]{
        vCodeTable=selection(fields[Encoding].window);
        prefs.number(L"vCodeTable",vCodeTable);onTableCodeChange();inputChanged();changed();
    },Encoding);
    fields[Encoding].sync=[codes]{replaceItem(codes,3,encoding(3));selectItem(codes,vCodeTable);};
    SendMessageW(codes,CB_SETDROPPEDWIDTH,dx(116),0);
    label(L"Phím chuyển:",L"Switch key:",14,41,49);
    hotkey(40,vSwitchKeyStatus,L"vSwitchKeyStatus");
    auto beep=add(L"BUTTON",L"Báo âm",L"Beep",243,40,44,10,BS_AUTOCHECKBOX|WS_TABSTOP,
        [this]{vSwitchKeyStatus^=0x8000;prefs.number(L"vSwitchKeyStatus",vSwitchKeyStatus);changed();},45);
    fields[45].sync=[beep]{SendMessageW(beep,BM_SETCHECK,!!(vSwitchKeyStatus&0x8000),0);};
    label(L"Chế độ gõ:",L"Input:",14,60,48);
    for(int i=0;i<2;++i){
        int id=i?English:Mode;
        HWND radio=add(L"BUTTON",i?L"Tiếng Anh":L"Tiếng Việt",i?L"English":L"Vietnamese",
            i?158:64,59,80,10,WS_TABSTOP|BS_AUTORADIOBUTTON|(i?0:WS_GROUP),[this,i]{
                vLanguage=!i;prefs.number(L"vLanguage",vLanguage);inputChanged();changed();refresh();
            },id);
        fields[id].sync=[radio,i]{
            bool active=vLanguage==!i;
            SendMessageW(radio,BM_SETCHECK,active,0);
            auto style=GetWindowLongW(radio,GWL_STYLE);
            SetWindowLongW(radio,GWL_STYLE,active?style|WS_TABSTOP:style&~WS_TABSTOP);
        };
    }
    add(L"BUTTON",L"Điều khiển",L"Controls",7,7,283,73,WS_GROUP|BS_GROUPBOX);
    tabs=add(WC_TABCONTROLW,L"",L"",7,89,283,140,WS_GROUP|WS_TABSTOP|TCS_FIXEDWIDTH|WS_CLIPSIBLINGS,{},Tabs);
    if(!tabs)return;
    for(int i=0;i<5;++i){
        TCITEMW item={};item.mask=TCIF_TEXT;item.pszText=const_cast<LPWSTR>(pages[i][0]);
        TabCtrl_InsertItem(tabs,i,&item);
    }
    RECT bounds{};TabCtrl_GetItemRect(tabs,0,&bounds);
    int height=int((bounds.bottom-bounds.top)*1.428f);
    if(!height || height>dy(18))height=dy(16);
    TabCtrl_SetItemSize(tabs,(dx(283)-12)/5,height);
    originX=dx(7)+1;originY=dy(89)+height+3;
    surface=CreateWindowExW(WS_EX_CONTROLPARENT,L"TelexPlusPlus.SettingsPage",L"",WS_CHILD|WS_VISIBLE,
        originX,originY,dx(283)-5,dy(140)-height-6,hwnd,(HMENU)(INT_PTR)PageBody,GetModuleHandleW(nullptr),this);
    if(!surface)return;
    SetWindowPos(surface,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    group=0;
    toggle(L"Đặt dấu oà, uý (thay vì òa, úy)",L"Place tones as in oà, uý",7,12,PREF(vUseModernOrthography));
    toggle(L"Sửa lỗi gợi ý (trình duyệt, Excel)",L"Fix browser and Excel suggestions",7,31,PREF(vFixRecommendBrowser));
    toggle(L"Viết hoa chữ cái đầu câu",L"Capitalize sentences",7,50,PREF(vUpperCaseFirstChar));
    toggle(L"Nhớ ngôn ngữ theo ứng dụng",L"Remember input per app",7,69,PREF(vUseSmartSwitchKey));
    toggle(L"Nhớ bảng mã theo ứng dụng",L"Remember encoding per app",7,88,PREF(vRememberCode));
    toggle(L"Kiểm tra chính tả",L"Check spelling",151,12,PREF(vCheckSpelling));
    toggle(L"Tự khôi phục phím với từ sai",L"Restore mistyped words",151,31,PREF(vRestoreIfWrongSpelling));
    toggle(L"Cho phép z, w, j, f ở đầu từ",L"Allow initial z, w, j, f",151,50,PREF(vAllowConsonantZFWJ));
    toggle(L"Tạm tắt chính tả bằng Ctrl",L"Ctrl skips spelling for one word",151,69,PREF(vTempOffSpelling));
    toggle(L"Tạm tắt Telex++ bằng Alt",L"Alt pauses input for one word",151,88,PREF(vTempOffOpenKey));
    group=7;
    toggle(L"Cho phép gõ tắt",L"Enable macros",7,12,PREF(vUseMacro));
    toggle(L"Gõ tắt cả khi gõ tiếng Anh",L"Expand macros in English",7,31,PREF(vUseMacroInEnglishMode));
    toggle(L"Tự viết hoa theo phím tắt",L"Match shortcut case",7,50,PREF(vAutoCapsMacro));
    button(L"Bảng gõ tắt…",L"Edit macros…",7,70,83,[this]{changePage(2);if(!prefs.isolated())SetFocus(macroName);},EditMacros);
    toggle(L"Gõ nhanh (cc → ch, gg → gi)",L"Quick Telex (cc → ch, gg → gi)",141,12,PREF(vQuickTelex));
    toggle(L"Âm đầu (f → ph, j → gi)",L"Short initials (f → ph, j → gi)",141,31,PREF(vQuickStartConsonant));
    toggle(L"Âm cuối (g → ng, h → nh)",L"Short endings (g → ng, h → nh)",141,50,PREF(vQuickEndConsonant));
    group=2;
    label(L"Phím tắt",L"Shortcut",7,3,59);label(L"Nội dung",L"Expansion",73,3,133);
    macroName=add(L"EDIT",L"",L"",7,15,62,15,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,{},Name);
    macroContent=add(L"EDIT",L"",L"",73,15,149,15,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,{},Content);
    button(L"Lưu",L"Save",226,14,46,[this]{
        auto name=wideStringToUtf8(value(macroName)),text=wideStringToUtf8(value(macroContent));
        if(name.empty() || text.empty() || name.size()>255 || text.size()>65535){warning();return;}
        if(!addMacro(name,text) || !prefs.saveMacros()){warning();return;}
        SetWindowTextW(macroName,L"");SetWindowTextW(macroContent,L"");macroRows();changed();
    });
    macroList=add(L"LISTBOX",L"",L"",7,34,265,51,WS_BORDER|WS_TABSTOP|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,[this]{
        size_t row=SendMessageW(macroList,LB_GETCURSEL,0,0);
        if(row<names.size()){
            SetWindowTextW(macroName,utf8ToWideString(names[row]).c_str());
            SetWindowTextW(macroContent,utf8ToWideString(contents[row]).c_str());
        }
    });
    button(L"Nhập từ tệp…",L"Import…",7,90,64,[this]{
        desktop::macroFile(hwnd,true);if(!prefs.saveMacros())warning();macroRows();changed();
    });
    button(L"Xuất ra tệp…",L"Export…",75,90,59,[this]{desktop::macroFile(hwnd,false);});
    button(L"Xóa mục đã chọn",L"Delete selected",138,90,81,[this]{
        size_t row=SendMessageW(macroList,LB_GETCURSEL,0,0);
        if(row<names.size() && deleteMacro(names[row])){if(!prefs.saveMacros())warning();macroRows();changed();}
    });
    button(L"Trở về",L"Back",223,90,49,[this]{changePage(7);});
    macroRows();
    group=3;
    toggle(L"Hỗ trợ ứng dụng Metro",L"Support Metro apps",7,8,PREF(vSupportMetroApp));
    toggle(L"Tạo lối tắt trên màn hình",L"Desktop shortcut",7,25,PREF(vCreateDesktopShortcut));
    toggle(L"Hiện cài đặt khi khởi động",L"Show settings at startup",7,42,PREF(vShowOnStartUp));
    toggle(L"Biểu tượng đơn sắc",L"Monochrome tray icon",7,59,PREF(vUseGrayIcon));
    toggle(L"Khởi động cùng Windows",L"Start with Windows",7,76,PREF(vRunWithWindows));
    toggle(L"Đặt dấu tự do",L"Free tone placement",145,8,PREF(vFreeMark));
    toggle(L"Chạy với quyền quản trị",L"Run as admin on next start",145,25,PREF(vRunAsAdmin));
    toggle(L"Dán qua bảng tạm",L"Paste via clipboard",145,42,PREF(vSendKeyStepByStep),true);
    label(L"Chế độ dán thay nội dung bảng tạm.",L"Paste replaces clipboard contents.",145,55,131,19);
    toggle(L"Cho phép bố cục phím khác",L"Allow other keyboard layouts",145,76,PREF(vOtherLanguage));
    label(L"Giao diện:",L"Display language:",7,96,66);
    auto lang=combo(75,93,76,{L"Tiếng Việt",L"English"},[this]{
        int n=selection(fields[Language].window);
        if(n<0 || n>1)return;
        if(prefs.number(L"vDisplayLanguage",n))vDisplayLanguage=n;else warning();
        refresh();changed();
    },Language);
    fields[Language].sync=[lang]{selectItem(lang,vDisplayLanguage);};
    button(L"Chuyển mã và phím tắt…",L"Converter and shortcut…",158,91,114,[this]{changePage(5);},OpenConverter);
    group=4;
    label(L"Tắt bộ gõ và phím tắt Telex++ trong các ứng dụng sau.",
          L"Telex++ skips typing and shortcuts in these apps.",7,5,265);
    excludedList=add(L"LISTBOX",L"",L"",7,18,264,52,
        WS_BORDER|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOINTEGRALHEIGHT,{},Exclusion);
    if(!SetWindowSubclass(excludedList,dropList,1,0)){excludedList=nullptr;return;}
    label(L"Kéo tệp .exe hoặc lối tắt .lnk trên máy vào đây.",
          L"Drop local .exe files or .lnk shortcuts here.",7,72,265);
    add(L"STATIC",L"",L"",7,84,265,10,SS_NOPREFIX|SS_LEFTNOWORDWRAP,{},DropStatus);
    button(L"Thêm ứng dụng…",L"Add app…",7,96,88,[this]{
        auto path=desktop::chooseApp(hwnd);
        if(!path.empty())addApps({path},0);
    },AddApp);
    button(L"Bỏ mục đã chọn",L"Remove selected",99,96,92,[this]{
        auto list=exclusions;
        auto at=SendMessageW(excludedList,LB_GETCURSEL,0,0);
        if(at>=0 && size_t(at)<list.size()){
            list.erase(list.begin()+at);
            if(!prefs.saveList(list)){warning();return;}
            statusVi.clear();statusEn.clear();updateHint();
            exclusionRows();changed();
        }
    },RemoveApp);
    exclusionRows();
    group=5;
    label(L"Bảng mã nguồn",L"Source encoding",7,3,111);
    label(L"Bảng mã đích",L"Target encoding",168,3,110);
    encodings(7,15,convertToolFromCode,L"convertToolFromCode",48);
    encodings(167,15,convertToolToCode,L"convertToolToCode",49);
    button(L"Đảo",L"Swap",116,14,47,[this]{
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
        auto w=add(L"BUTTON",flags[i].vi,flags[i].en,7+137*(i%2),32+16*(i/2),131,10,BS_AUTOCHECKBOX|WS_TABSTOP,[this,i]{
            bool desired=!*flags[i].v;
            if(i<4)for(int j=0;j<4;j++){*flags[j].v=false;prefs.number(flags[j].name,0);}
            *flags[i].v=desired;prefs.number(flags[i].name,desired);refresh();
        },50+i);
        fields[50+i].sync=[w,i]{SendMessageW(w,BM_SETCHECK,*flags[i].v,0);};
    }
    label(L"Phím tắt:",L"Shortcut:",7,81,54);
    hotkey(80,convertToolHotKey,L"convertToolHotKey");
    button(L"Chuyển mã bảng tạm",L"Convert clipboard",7,98,109,[this]{conversion();});
    button(L"Trở về",L"Back",211,98,61,[this]{changePage(3);});
    group=6;
    label(L"Telex++ · Bộ gõ tiếng Việt",L"Telex++ · Vietnamese input",7,6,161);
    add(L"STATIC",L"Phiên bản " TELEX_VERSION L" · x64",L"Version " TELEX_VERSION L" · x64",167,6,105,11,SS_RIGHT|SS_NOPREFIX,{},Version);
    label(L"Giao diện Windows © 2026 Cong Vinh Hoang (wDrag)",
          L"Windows application © 2026 Cong Vinh Hoang (wDrag)",7,23,265);
    add(L"STATIC",
        L"Bộ xử lý tiếng Việt OpenKey © 2019 Mai Vũ Tuyên.\nThay đổi ngày 19/12/2026. Giao diện cập nhật ngày 20/12/2026.\nPhân phối lại theo GNU GPL v3. Không kèm bảo hành.",
        L"OpenKey typing engine © 2019 Mai Vũ Tuyên.\nEngine modified 19 Dec 2026. Windows UI updated 20 Dec 2026.\nRedistributable under GNU GPL v3. No warranty.",7,40,265,45,SS_NOPREFIX,{},Info);
    button(L"Mã nguồn…",L"Source…",7,90,80,[]{openPage(L"https://github.com/wDrag/TelexPlusPlus");});
    button(L"Giấy phép GPL v3",L"GPL v3 license",94,90,89,[]{openPage(L"https://github.com/wDrag/TelexPlusPlus/blob/main/LICENSE");});
    button(L"Ghi công",L"Credits",190,90,81,[]{openPage(L"https://github.com/wDrag/TelexPlusPlus/blob/main/ORIGIN.md");});
    group=-1;
    button(L"Tắt Telex++",L"Exit Telex++",26,234,71,[this]{PostQuitMessage(0);},Exit);
    button(L"Cài đặt gốc",L"Reset options",113,234,71,[this]{resetOptions();},Reset);
    button(L"Đóng",L"Close",200,234,71,[this]{ShowWindow(hwnd,SW_HIDE);},Close);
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
