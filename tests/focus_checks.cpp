// Telex++ · Synthetic foreground changes with real hidden window handles.
// The test never activates a window, installs a hook or uses registry preferences.
#include "Focus.h"
#include "Desktop.h"
#include <cstdio>
#include <cstdlib>

namespace {
int checks=0;
#define EXPECT(c) do { ++checks; if(!(c)) { \
    fprintf(stderr,"FAIL focus line %d: %s\n",__LINE__,#c); exit(3); } } while(0)

HWND hidden() {
    HWND h=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    EXPECT(h && !IsWindowVisible(h));
    return h;
}

vector<Byte> choices() {
    vector<Byte> data;
    getSmartSwitchKeySaveData(data);
    return data;
}
}

void focusTests() {
    HWND first=hidden(), second=hidden(), overlay=hidden();
    const wstring writer=L"writer.exe", viewer=L"viewer.exe", shell=L"explorer.exe";
    vSwitchKeyStatus=int(0xfe0009feu);
    vUseMacro=0;
    vInputType=0;
    for(int mode:{0,1})for(int smart:{0,1})for(int codes:{0,1}) {
        Preferences prefs(true);
        prefs.saveList({L"blender.exe",L"Code.exe"});
        vUseSmartSwitchKey=vRememberCode=1;
        vLanguage=!mode; vCodeTable=2;
        for(auto &app:{viewer,shell,wstring(L"ShellExperienceHost.exe")})prefs.remember(app);
        vLanguage=mode; vCodeTable=0;
        prefs.remember(writer);
        vUseSmartSwitchKey=smart; vRememberCode=codes;
        Focus f;
        input::Context context;
        auto visit=[&](HWND h,const wstring &exe,const wchar_t *cls=L"Editor"){
            f.interrupt(context);
            return f.enter(h,exe,cls,prefs);
        };
        EXPECT(!visit(first,writer) && !f.bypass);
        auto status=desktop::status();
        auto saved=choices();
        // Window callbacks alone, including a focus gap without a keyboard event.
        EXPECT(!visit(nullptr,L"") && f.bypass);
        for(auto cls:{L"MultitaskingViewFrame",L"TaskSwitcherWnd",L"#32771",L"Shell_TrayWnd"}) {
            EXPECT(!visit(overlay,shell,cls) && f.bypass);
            EXPECT(f.application()==writer && status==desktop::status());
        }
        EXPECT(!visit(overlay,L"ShellExperienceHost.exe",L"Windows.UI.Core.CoreWindow") && f.bypass);
        EXPECT(!visit(first,writer) && !f.bypass && vLanguage==mode && vCodeTable==0);

        // Switching discards composition, including a pending modifier-only hotkey.
        context.handle({'D',true});
        context.handle({VK_LCONTROL,true});
        f.interrupt(context);
        f.beginSwitch();
        EXPECT(word::empty() && !context.flags() && f.bypass);
        EXPECT(f.deferKey(VK_TAB,false,true));
        EXPECT(f.deferKey(VK_LMENU,true,true)); // Alt auto-repeat while holding the switcher
        EXPECT(f.deferKey(VK_ESCAPE,true,true));
        EXPECT(!visit(overlay,L"preview.exe") && f.application()==writer);
        EXPECT(f.deferKey(VK_LMENU,false,false));
        EXPECT(f.deferKey(VK_LMENU,true,false));
        EXPECT(f.deferKey(VK_TAB,true,true));
        EXPECT(f.deferKey(VK_LMENU,false,false));
        EXPECT(f.finishSwitch()==0 && !f.switching());
        EXPECT(!visit(first,writer) && !f.bypass);
        EXPECT(context.handle({VK_LCONTROL,false}).command==input::None);
        EXPECT(choices()==saved && desktop::status()==status && vLanguage==mode && vCodeTable==0);

        // A genuine new key resolves the destination before composition.
        f.beginSwitch();
        EXPECT(!f.deferKey('D',true,false) && f.finishSwitch()==0);
        EXPECT(visit(second,viewer)==bool(smart||codes));
        EXPECT(vLanguage==(smart?!mode:mode) && vCodeTable==(codes?2:0));
        EXPECT(visit(first,writer)==bool(smart||codes));
        EXPECT(vLanguage==mode && vCodeTable==0);
        EXPECT(visit(second,shell,L"CabinetWClass")==bool(smart||codes) && !f.bypass);
        visit(first,writer);
        EXPECT(visit(second,viewer,L"Windows.UI.Core.CoreWindow")==bool(smart||codes) && f.metro && !f.bypass);
        visit(first,writer);
        for(auto exe:{L"BLENDER.exe",L"code.EXE"}) {
            EXPECT(!visit(second,exe) && f.bypass);
            EXPECT(!prefs.stageChoice(f.application()));
            EXPECT(!context.handle({'D',true},f.bypass).consume && word::empty());
            EXPECT(!visit(first,writer) && !f.bypass);
        }
        EXPECT(choices()==saved);

        // An intentional current mode can differ from a previously saved mode.
        // Returning to the very same window keeps it. A distinct window still
        // looks up the executable's choice when remembering is enabled.
        vLanguage=!mode;
        EXPECT(!visit(overlay,shell,L"MultitaskingViewFrame"));
        EXPECT(!visit(first,writer) && vLanguage!=mode);
        EXPECT(visit(second,writer)==bool(smart) && vLanguage==(smart?mode:!mode));
        f.beginSwitch();
        EXPECT(f.deferKey(VK_RMENU,false,true));
        EXPECT(f.deferKey(VK_RMENU,true,true));
        EXPECT(!f.deferKey(VK_RMENU,false,true) && f.finishSwitch()==VK_RMENU);
        EXPECT(choices()==saved);
    }

    // A window switch between the hotkey and its deferred save must not
    // change the owner of the shortcut or overwrite the destination's choice.
    Preferences p(true);
    vUseSmartSwitchKey=vRememberCode=1;
    vLanguage=0;vCodeTable=1;p.remember(writer);
    vCodeTable=2;p.remember(viewer);
    Focus f;
    EXPECT(f.enter(first,writer,L"Editor",p));
    vLanguage=1;
    EXPECT(p.stageChoice(f.application()));
    EXPECT(f.enter(second,viewer,L"Editor",p) && !vLanguage && vCodeTable==2);
    p.saveChoices();
    vector<Byte> stored;
    EXPECT(p.readValue(L"smartSwitchKey",REG_BINARY,stored) && stored==choices());
    EXPECT(f.enter(first,writer,L"Editor",p) && vLanguage && vCodeTable==1);
    EXPECT(f.enter(second,viewer,L"Editor",p) && !vLanguage && vCodeTable==2);
    for(HWND w:{first,second,overlay})EXPECT(!IsWindowVisible(w) && DestroyWindow(w));
    printf("PASS %d focus checks: E/V, switcher, cancellation, app memory, encoding, exclusions and hotkey ownership\n",checks);
}
