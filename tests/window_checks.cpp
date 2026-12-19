// Real native controls and menus. All windows remain hidden.
#include "Panel.h"
#include <cstdio>
#include <cstdlib>
namespace {
#define UI(x) do {if(!(x)){fprintf(stderr,"FAIL UI line %d: %s\n",__LINE__,#x);exit(2);}}while(0)
wstring caption(HWND w) {
    wchar_t text[1024]={};
    GetWindowTextW(w,text,1024);return text;
}
struct Layout {int checked=0;int issues=0;};
BOOL CALLBACK checkControl(HWND w,LPARAM data){
    if(!(GetWindowLongW(w,GWL_STYLE)&WS_VISIBLE))return TRUE;
    auto &layout=*(Layout*)data;
    RECT r,p;GetWindowRect(w,&r);GetWindowRect(GetParent(w),&p);
    if(r.left<p.left || r.top<p.top || r.right>p.right || r.bottom>p.bottom)++layout.issues;
    wchar_t kind[32]={};GetClassNameW(w,kind,32);
    bool button=!_wcsicmp(kind,L"Button");
    if(!button && _wcsicmp(kind,L"Static"))return TRUE;
    HDC dc=GetDC(w);
    auto old=SelectObject(dc,(HFONT)SendMessageW(w,WM_GETFONT,0,0));
    RECT fit={0,0,r.right-r.left,r.bottom-r.top};
    if(!GetWindowTextLengthW(w)){SelectObject(dc,old);ReleaseDC(w,dc);return TRUE;}
    if(button)fit.right-=((GetWindowLongW(w,GWL_STYLE)&BS_TYPEMASK)==BS_AUTOCHECKBOX?
        GetSystemMetrics(SM_CXMENUCHECK)+3:10);
    int width=fit.right;
    auto text=caption(w);
    DrawTextW(dc,text.c_str(),-1,&fit,DT_CALCRECT|DT_NOPREFIX|(button?DT_SINGLELINE:DT_WORDBREAK));
    SelectObject(dc,old);ReleaseDC(w,dc);
    if(fit.right>width || fit.bottom>r.bottom-r.top){
        fprintf(stderr,"FAIL fit id %d size %ld/%d %ld/%ld\n",GetDlgCtrlID(w),fit.right,width,fit.bottom,r.bottom-r.top);
        ++layout.issues;
    }
    ++layout.checked;
    return TRUE;
}
}
namespace {
void scaleChecks(){
    Layout layout;
    for(int dpi:{96,120,144,168,192,192}){
        auto old=SetThreadDpiAwarenessContext(dpi==96 ? DPI_AWARENESS_CONTEXT_UNAWARE :
                                              DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
        static int samples=0;
        const bool small=(++samples==6);
        Preferences prefs(true);
        prefs.load();
        Panel ui(prefs,[]{});
        SIZE work=small?SIZE{800,560}:SIZE{1920,1080};
        UI(ui.create(dpi,work));
        RECT rect,client;
        GetWindowRect(ui.hwnd,&rect);GetClientRect(ui.hwnd,&client);
        UI(rect.left>=0 && rect.top>=0 && rect.right<=work.cx && rect.bottom<=work.cy);
        HWND tabs=ui.control(Panel::Tabs);
        UI(TabCtrl_GetItemCount(tabs)==5);
        for(int lang:{0,1}){
            vDisplayLanguage=lang;
            for(int tab=0;tab<5;tab++){
                TabCtrl_SetCurSel(tabs,tab);
                NMHDR event{tabs,Panel::Tabs,TCN_SELCHANGE};
                SendMessageW(ui.hwnd,WM_NOTIFY,Panel::Tabs,(LPARAM)&event);
                UI(TabCtrl_GetCurSel(tabs)==tab);
                UI(!!(GetWindowLongW(ui.control(Panel::Spelling),GWL_STYLE)&WS_VISIBLE)==(tab==0));
                if(tab==1 || tab==2){
                    auto id=tab==1?Panel::EditMacros:Panel::OpenConverter;
                    SendMessageW(ui.control(id),BM_CLICK,0,0);
                    UI(GetWindowLongW(ui.control(tab==1?Panel::Name:Panel::ConvertHotkey),GWL_STYLE)&WS_VISIBLE);
                }
            }
            for(int page:{0,7,2,3,4,5,6}) {
                ui.show(page);
                UI(!IsWindowVisible(ui.hwnd));
                int before=layout.issues;
                EnumChildWindows(ui.hwnd,checkControl,(LPARAM)&layout);
                if(layout.issues!=before)fprintf(stderr,"FAIL scale %d work %ld x %ld page %d lang %d\n",dpi,work.cx,work.cy,page,lang);
            }
        }
        printf("Layout @%d dpi, client %ld x %ld, work %ld x %ld\n",dpi,client.right,client.bottom,work.cx,work.cy);
        ui.release();
        SetThreadDpiAwarenessContext(old);
    }
    UI(!layout.issues);
    printf("PASS %d caption checks in both languages, five scales and small work area\n",layout.checked);
}
}
void windowTests(){
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_WIN95_CLASSES};InitCommonControlsEx(&init);
    Preferences p(true); p.saveList({L"blender.exe",L"Code.exe"}); p.load();
    int updates=0;
    Panel ui(p,[&]{++updates;}); UI(ui.create()); UI(!IsWindowVisible(ui.hwnd));
    auto get=[&](int n){return ui.control(n);};
    auto choose=[&](int id,int n){
        SendMessageW(get(id),CB_SETCURSEL,n,0);
        SendMessageW(ui.hwnd,WM_COMMAND,MAKEWPARAM(id,CBN_SELCHANGE),(LPARAM)get(id));
    };
    UI(SendMessageW(get(Panel::Exclusion),LB_GETCOUNT,0,0)==2);
    UI(caption(get(Panel::Language))==L"Tiếng Việt");
    SetWindowTextW(get(Panel::Content),L"Đóng");
    const int key=vSwitchKeyStatus;
    Layout layout;
    for(int methodId:{0,1,2})for(int lang:{0,1})for(int display:{1,0}){
        SendMessageW(get(lang?Panel::Mode:Panel::English),BM_CLICK,0,0);choose(Panel::Method,methodId);
        choose(Panel::Language,display);
        UI(vLanguage==lang && vInputType==methodId && vDisplayLanguage==display && vSwitchKeyStatus==key);
        UI(caption(get(Panel::Method))==method(methodId));
        UI(caption(get(Panel::Spelling))==(display?L"Check spelling":L"Kiểm tra chính tả"));
        UI(caption(get(Panel::Version)).find(TELEX_VERSION)!=wstring::npos);
        UI(caption(get(Panel::Info)).find(L"Mai Vũ Tuyên")!=wstring::npos);
        UI(caption(get(Panel::Info)).find(display?L"No warranty":L"Không kèm bảo hành")!=wstring::npos);
        UI(caption(get(Panel::Content))==L"Đóng");
        for(int page=0;page<8;++page) {
            ui.show(page);UI(!IsWindowVisible(ui.hwnd));
            if(methodId==0 && !lang)EnumChildWindows(ui.hwnd,checkControl,(LPARAM)&layout);
        }
        auto menu=desktop::menu();
        wchar_t label[160]={};
        for(int i=0;i<3;i++){
            UI(GetMenuStringW(menu,desktop::Method+i,label,160,MF_BYCOMMAND)>0 && !wcscmp(label,method(i)));
            UI(!!(GetMenuState(menu,desktop::Method+i,MF_BYCOMMAND)&MF_CHECKED)==(i==methodId));
        }
        UI(GetMenuStringW(menu,desktop::Information,label,160,MF_BYCOMMAND)>0);
        UI(wstring(label)==(display?L"About Telex++":L"Giới thiệu Telex++"));
        UI(desktop::status().find(method(methodId))!=wstring::npos);
        DestroyMenu(menu);
        vDisplayLanguage=!display; p.load();UI(vDisplayLanguage==display);
    }
    UI(updates==36);UI(!layout.issues && layout.checked>100);
    ui.release();
    scaleChecks();
    printf("PASS 12 UI switches, 5 tabs and editor views, %d caption fit checks, tray and settings reload\n",layout.checked);
}
