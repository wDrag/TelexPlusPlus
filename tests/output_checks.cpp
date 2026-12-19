// Check the Win32 INPUT arrays without calling SendInput.
#include "Output.h"
#include <cstdlib>
#include <cstdio>

void outputTests(){
    int count=0;
    for(bool browser:{true,false})for(bool shifted:{true,false})for(bool metro:{true,false})
    for(unsigned key:{VK_RETURN,VK_SPACE,VK_OEM_PERIOD,VK_OEM_4,VK_OEM_6}) {
        input::Edit edit{2,L"ươ",true,true};
        auto plan=output::plan(edit,key,false,browser,metro,shifted);
        auto n=plan.size();
        if(n<10 || plan[n-2].ki.wVk!=key || !(plan.back().ki.dwFlags&KEYEVENTF_KEYUP))abort();
        int letters=0,back=0,left=0,pressed=0;
        for(auto &e:plan){
            if(e.type!=INPUT_KEYBOARD)abort();
            bool up=(e.ki.dwFlags&KEYEVENTF_KEYUP)!=0;
            pressed+=up?-1:1;
            if(up)continue;
            if(e.ki.dwFlags&KEYEVENTF_UNICODE){
                if(e.ki.wScan!=L"ươ"[letters++])abort();
            }
            if(e.ki.wVk==VK_BACK)++back;
            if(e.ki.wVk==VK_LEFT)++left;
        }
        if(pressed || letters!=2 || (browser && !shifted ? left!=2 : back!=2))abort();
        ++count;
    }
    printf("PASS %d Windows output plans including browser, Metro, Shift and final delimiter\n",count);
}
