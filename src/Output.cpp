// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Output.h"
#include "Desktop.h"

namespace output {
vector<INPUT> plan(const input::Edit &edit,unsigned delimiter,bool usePaste,
                   bool browser,bool metro,bool shifted) {
    vector<INPUT> events;
    auto push=[&](WORD vk,WORD scan,DWORD flags){
        INPUT e={};e.type=INPUT_KEYBOARD;
        e.ki.wVk=vk;e.ki.wScan=scan;e.ki.dwFlags=flags;
        events.push_back(e);
    };
    auto key=[&](WORD vk,DWORD flags=0){
        push(vk,0,flags);push(vk,0,flags|KEYEVENTF_KEYUP);
    };
    auto symbol=[&](wchar_t ch){
        push(0,ch,KEYEVENTF_UNICODE);push(0,ch,KEYEVENTF_UNICODE|KEYEVENTF_KEYUP);
    };
    unsigned erase=edit.remove;
    // Replace the last character as a selection in Chromium, which can
    // have a suggested completion selected in its address bar.
    if(erase && browser && !edit.insert.empty() && !shifted && !usePaste) {
        push(VK_LSHIFT,0,0);
        for(unsigned n=0;n<erase;++n)key(VK_LEFT,KEYEVENTF_EXTENDEDKEY);
        push(VK_LSHIFT,0,KEYEVENTF_KEYUP);
        erase=0;
    }
    while(erase--)key(VK_BACK);
    if(usePaste && !edit.insert.empty()){
        if(!shifted)push(VK_LSHIFT,0,0);
        key(VK_INSERT,KEYEVENTF_EXTENDEDKEY);
        if(!shifted)push(VK_LSHIFT,0,KEYEVENTF_KEYUP);
    } else for(auto ch:edit.insert)symbol(ch);
    if(edit.delimiter)key(WORD(delimiter));
    if(metro)for(auto &e:events)if(e.ki.wVk && e.ki.wVk!=VK_INSERT && e.ki.wVk!=VK_LEFT){
        e.ki.wScan=WORD(MapVirtualKeyW(e.ki.wVk,MAPVK_VK_TO_VSC));
        if(e.ki.wScan)e.ki.dwFlags|=KEYEVENTF_SCANCODE;
    }
    return events;
}
bool send(const input::Edit &edit,HWND target,HWND owner,unsigned vk,bool browser,bool metro,bool shifted) {
    if(!edit.consume || GetForegroundWindow()!=target)return false;
    bool paste=!vSendKeyStepByStep && !edit.insert.empty() && desktop::paste(edit.insert,owner);
    auto events=plan(edit,vk,paste,browser && vFixRecommendBrowser,metro && vSupportMetroApp,shifted);
    if(GetForegroundWindow()!=target)return false;
    return events.empty() || SendInput(UINT(events.size()),events.data(),sizeof(INPUT))>0;
}
}
