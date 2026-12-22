// Telex++ · Native Windows integration · Cong Vinh Hoang · GPL-3.0-only
#include "Panel.h"
#include "Output.h"
#include "Focus.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <memory>

namespace {
constexpr wchar_t trayClass[]=L"TelexPlusPlus.Tray";
constexpr UINT TrayEvent=WM_APP+10, Refresh=WM_APP+11, Quick=WM_APP+12, Open=WM_APP+13;
Preferences settings;
unique_ptr<Panel> panel;
input::Context typing;
HWND host=nullptr, lastWindow=nullptr, lastFocus=nullptr;
Focus focus;
constexpr UINT_PTR SwitchTimer=1;
constexpr UINT SettleMs=80;
enum RefreshReason : WPARAM { Restored, Hotkey, HotkeyWithApp };
HHOOK keyboard=nullptr, mouse=nullptr;
HWINEVENTHOOK events=nullptr;
NOTIFYICONDATAW tray={};
bool visibleIcon=false;
UINT taskbarReady;

void paintTray() {
    HICON previous=tray.hIcon;
    tray.cbSize=sizeof(tray);
    tray.hWnd=host;
    tray.uID=1;tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
    tray.uCallbackMessage=TrayEvent;
    tray.hIcon=desktop::icon(vLanguage?L'V':L'E');
    lstrcpynW(tray.szTip,desktop::status().c_str(),ARRAYSIZE(tray.szTip));
    visibleIcon=Shell_NotifyIconW(visibleIcon?NIM_MODIFY:NIM_ADD,&tray)!=FALSE;
    if(previous)DestroyIcon(previous);
}
void refresh(bool updatePanel=true) {
    paintTray();
    if(updatePanel && panel && IsWindowVisible(panel->hwnd))panel->refresh();
}
void remember(){
    settings.remember(focus.application());
}
void toggleInput() {
    vLanguage=!vLanguage;
    settings.number(L"vLanguage",vLanguage);
    remember();
    if(vSwitchKeyStatus&0x8000)MessageBeep(MB_OK);
    refresh();
}
void track(HWND target) {
    if(target==lastWindow)return;
    focus.interrupt(typing);lastFocus=nullptr;lastWindow=target;
    DWORD pid=0;
    if(!target || !GetWindowThreadProcessId(target,&pid) || pid==GetCurrentProcessId())return;
    auto process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return;
    wchar_t file[32768];DWORD length=ARRAYSIZE(file);
    auto ok=QueryFullProcessImageNameW(process,0,file,&length);
    CloseHandle(process);
    if(!ok)return;
    wchar_t cls[128]={};
    GetClassNameW(target,cls,128);
    if(focus.enter(target,PathFindFileNameW(file),cls,settings))PostMessageW(host,Refresh,Restored,0);
}

// A foreground notification can precede Alt-up or name an intermediate preview.
// Give the shell a short quiet interval, but never delay the next typing key.
void waitForSwitch() {
    if(!focus.switching()) {
        focus.interrupt(typing);
        lastWindow=lastFocus=nullptr;
        focus.beginSwitch();
    }
    if(!SetTimer(host,SwitchTimer,SettleMs,nullptr)) {
        KillTimer(host,SwitchTimer);
        focus.finishSwitch();
    }
}
unsigned settleSwitch() {
    KillTimer(host,SwitchTimer);
    unsigned alt=focus.finishSwitch();
    track(GetForegroundWindow());
    return alt;
}
void CALLBACK foreground(HWINEVENTHOOK,DWORD,HWND w,LONG,LONG,DWORD,DWORD) {
    if(w!=GetForegroundWindow())return;
    if(focus.switching())waitForSwitch();
    else track(w);
}
LRESULT CALLBACK mouseEvent(int code,WPARAM event,LPARAM detail) {
    if(code==HC_ACTION && (event==WM_LBUTTONDOWN || event==WM_RBUTTONDOWN || event==WM_MBUTTONDOWN))
        typing.reset();
    return CallNextHookEx(nullptr,code,event,detail);
}
LRESULT CALLBACK keyboardEvent(int code,WPARAM event,LPARAM detail) {
    auto next=[&]{return CallNextHookEx(nullptr,code,event,detail);};
    if(code!=HC_ACTION)return next();
    auto key=reinterpret_cast<KBDLLHOOKSTRUCT*>(detail);
    if(key->flags&LLKHF_INJECTED)return next();
    const bool down=event==WM_KEYDOWN || event==WM_SYSKEYDOWN;
    const bool alt=(key->flags&LLKHF_ALTDOWN)!=0;
    if(focus.deferKey(key->vkCode,down,alt)) {
        if(!down && (key->vkCode==VK_LMENU || key->vkCode==VK_RMENU || key->vkCode==VK_MENU))
            waitForSwitch();
        return next();
    }
    const unsigned pendingAlt=focus.switching()?settleSwitch():0;
    auto pass=[&]{
        // A configured shortcut that consumes Tab never starts a system switch.
        if(down && alt && key->vkCode==VK_TAB)waitForSwitch();
        return next();
    };
    HWND target=GetForegroundWindow();
    track(target);
    if(focus.bypass)return pass();
    auto thread=GetWindowThreadProcessId(target,nullptr);
    GUITHREADINFO info={sizeof(info)};
    if(!GetGUIThreadInfo(thread,&info)) {typing.reset();return pass();}
    if(info.hwndFocus!=lastFocus){typing.reset();lastFocus=info.hwndFocus;}
    if(info.flags&(GUI_INMENUMODE|GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE)){typing.reset();return pass();}
    if(lastFocus && (GetWindowLongW(lastFocus,GWL_STYLE)&ES_PASSWORD)){
        wchar_t cls[48]={};GetClassNameW(lastFocus,cls,48);
        if(!_wcsicmp(cls,L"Edit") || StrStrIW(cls,L"RichEdit")) {typing.reset();return pass();}
    }
    // Only the internal modifier state is restored, never a system key.
    if(pendingAlt)typing.handle({pendingAlt,true});
    if(down && alt && key->vkCode==VK_TAB && !(typing.flags()&input::Alt))return pass();
    auto layout=GetKeyboardLayout(thread);
    bool other=PRIMARYLANGID(LOWORD((UINT_PTR)layout))!=LANG_ENGLISH;
    if(down && key->vkCode>VK_HELP) {
        // A modifier can already be held when the user changes applications.
        if(((GetAsyncKeyState(VK_CONTROL)&0x8000) && !(typing.flags()&input::Ctrl)) ||
           ((GetAsyncKeyState(VK_MENU)&0x8000) && !(typing.flags()&input::Alt)) ||
           (((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000) && !(typing.flags()&input::Win))) {
            typing.reset();return pass();
        }
    }
    auto edit=typing.handle({key->vkCode,down,(GetKeyState(VK_CAPITAL)&1)!=0},false,other);
    if(edit.command==input::Toggle) {
        vLanguage=!vLanguage;
        // Remember the originating app immediately. Disk I/O stays outside
        // the hook, even if another window takes focus before Refresh runs.
        bool staged=settings.stageChoice(focus.application());
        PostMessageW(host,Refresh,staged?HotkeyWithApp:Hotkey,vLanguage);
        return edit.consume?1:pass();
    }
    if(edit.command==input::Convert) {
        PostMessageW(host,Quick,0,0);
        return edit.consume?1:pass();
    }
    if(!edit.consume)return pass();
    if(output::send(edit,target,host,key->vkCode,focus.browser,focus.metro,(typing.flags()&input::Shift)!=0))return 1;
    typing.reset();return pass();
}

void command(UINT id) {
    using namespace desktop;
    typing.reset();
    if(id==Settings)panel->show(0);
    else if(id==Information)panel->show(6);
    else if(id==Macros)panel->show(2);
    else if(id==Codes)panel->show(5);
    else if(id==QuickConvert)panel->conversion();
    else if(id==Quit)PostQuitMessage(0);
    else if(id==Toggle)toggleInput();
    else if(id==Spell){vCheckSpelling=!vCheckSpelling;settings.number(L"vCheckSpelling",vCheckSpelling);}
    else if(id==Smart){vUseSmartSwitchKey=!vUseSmartSwitchKey;settings.number(L"vUseSmartSwitchKey",vUseSmartSwitchKey);}
    else if(id==MacrosEnabled){vUseMacro=!vUseMacro;settings.number(L"vUseMacro",vUseMacro);}
    else if(id>=Method && id<Method+3){vInputType=id-Method;settings.number(L"vInputType",vInputType);}
    else if(id>=Encoding && id<Encoding+5){
        vCodeTable=id-Encoding;settings.number(L"vCodeTable",vCodeTable);onTableCodeChange();remember();
    }
    refresh();
}
LRESULT CALLBACK hostProc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==TrayEvent){
        if(lp==WM_LBUTTONUP)command(desktop::Toggle);
        if(lp==WM_LBUTTONDBLCLK)panel->show(0);
        if(lp==WM_RBUTTONUP){
            POINT pos;GetCursorPos(&pos);
            HMENU popup=desktop::menu();
            SetForegroundWindow(w);
            auto chosen=TrackPopupMenu(popup,TPM_NONOTIFY|TPM_RETURNCMD|TPM_RIGHTBUTTON,pos.x,pos.y,0,w,nullptr);
            DestroyMenu(popup);
            PostMessageW(w,WM_NULL,0,0);
            if(chosen)command(chosen);
        }
        return 0;
    }
    if(msg==WM_TIMER && wp==SwitchTimer) {
        if(focus.switching() && !(GetAsyncKeyState(VK_MENU)&0x8000))settleSwitch();
        return 0;
    }
    if(msg==Refresh){
        if(wp==Hotkey || wp==HotkeyWithApp){
            settings.number(L"vLanguage",int(lp));
            if(wp==HotkeyWithApp)settings.saveChoices();
            if(vSwitchKeyStatus&0x8000)MessageBeep(MB_OK);
        }
        refresh();return 0;
    }
    if(msg==Open){panel->show(0);return 0;}
    if(msg==Quick){panel->conversion();return 0;}
    if(msg==WM_CLOSE){PostQuitMessage(0);return 0;}
    if(taskbarReady && msg==taskbarReady){visibleIcon=false;paintTray();return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}

int run(HINSTANCE instance,bool quiet) {
    HANDLE single=CreateMutexW(nullptr,FALSE,L"Local\\wDrag.TelexPlusPlus");
    if(!single || GetLastError()==ERROR_ALREADY_EXISTS) {
        HWND running=FindWindowW(trayClass,nullptr);
        if(!quiet && running)PostMessageW(running,Open,0,0);
        if(single)CloseHandle(single);
        return 2;
    }
    // Never run two input engines over the same user profile.
    if(FindWindowW(L"LibreKeyVietnameseInputMethod",nullptr)) {
        if(!quiet)MessageBoxW(nullptr,tr(L"Hãy thoát bộ gõ cũ trước khi mở Telex++.",L"Exit the previous input utility before starting Telex++."),L"Telex++",MB_OK);
        CloseHandle(single);return 3;
    }
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_WIN95_CLASSES};InitCommonControlsEx(&init);
    vKeyInit();typing.reset();
    WNDCLASSW cls={};cls.lpfnWndProc=hostProc;cls.lpszClassName=trayClass;cls.hInstance=instance;
    if(!RegisterClassW(&cls))return 4;
    host=CreateWindowExW(WS_EX_TOOLWINDOW,trayClass,L"Telex++",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    if(!host)return 5;
    taskbarReady=RegisterWindowMessageW(L"TaskbarCreated");
    panel=make_unique<Panel>(settings,[]{
        typing.reset();paintTray();
    },remember);
    if(!panel->create())return 6;
    paintTray();
    if(!visibleIcon)return 7;
    events=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,foreground,0,0,WINEVENT_OUTOFCONTEXT);
    keyboard=SetWindowsHookExW(WH_KEYBOARD_LL,keyboardEvent,instance,0);
    mouse=SetWindowsHookExW(WH_MOUSE_LL,mouseEvent,instance,0);
    int status=8;
    if(keyboard && mouse && events) {
        track(GetForegroundWindow());
        SetPropW(host,L"TelexPlusPlus.Ready",(HANDLE)(UINT_PTR)1);
        if(!quiet && vShowOnStartUp)panel->show(0);
        MSG msg={};
        while(GetMessageW(&msg,nullptr,0,0)>0) {
            if(IsWindowVisible(panel->hwnd) && (panel->navigate(msg) || IsDialogMessageW(panel->hwnd,&msg)))continue;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        status=int(msg.wParam);
    }
    if(focus.switching())KillTimer(host,SwitchTimer);
    if(keyboard)UnhookWindowsHookEx(keyboard);
    if(mouse)UnhookWindowsHookEx(mouse);
    if(events)UnhookWinEvent(events);
    Shell_NotifyIconW(NIM_DELETE,&tray);DestroyIcon(tray.hIcon);
    panel->release();panel.reset();
    DestroyWindow(host);CloseHandle(single);
    return status;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    bool quiet=args && !wcscmp(args,L"--quiet-reload");
    try {
        settings.load();
        if(args && !wcscmp(args,L"--check-settings")) {
            // Read-only installation check. No tray, hooks or settings writes.
            INITCOMMONCONTROLSEX init={sizeof(init),ICC_WIN95_CLASSES};InitCommonControlsEx(&init);
            Panel probe(settings,[]{});
            if(!probe.create() || IsWindowVisible(probe.hwnd))return 20;
            auto selection=[&](int id){return SendMessageW(probe.control(id),CB_GETCURSEL,0,0);};
            bool ok=(IsDlgButtonChecked(probe.hwnd,Panel::Mode)==BST_CHECKED)==bool(vLanguage) && selection(Panel::Method)==vInputType &&
                    selection(Panel::Encoding)==vCodeTable && selection(Panel::Language)==vDisplayLanguage &&
                    (size_t)SendMessageW(probe.control(Panel::Exclusion),LB_GETCOUNT,0,0)==exclusions.size();
            probe.release();
            return ok?0:21;
        }
        if(vRunAsAdmin && !IsUserAnAdmin()){
            if(quiet)return 9;
            return (INT_PTR)ShellExecuteW(nullptr,L"runas",desktop::executable().c_str(),nullptr,nullptr,SW_SHOWNORMAL)>32?0:10;
        }
        CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        int result=run(instance,quiet);
        CoUninitialize();return result;
    } catch(...) {return 11;}
}
