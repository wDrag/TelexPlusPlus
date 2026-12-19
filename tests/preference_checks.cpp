#include "Preferences.h"
#include <cstdio>
#include <cstdlib>

void preferenceTests(){
    Preferences p(true);
    vDisplayLanguage=1;
    p.load();
    if(vDisplayLanguage || !input::excluded(exclusions,L"BLENDER.exe"))abort();
    p.number(L"vInputType",2);
    p.number(L"vLanguage",0);
    p.number(L"vSwitchKeyStatus",int(0xfe0009feu));
    p.number(L"vDisplayLanguage",1);
    p.saveList({L"blender.exe",L"Code.exe"});
    p.load();
    if(!vDisplayLanguage || vLanguage || vInputType!=2 ||
       !input::excluded(exclusions,L"code.EXE") || vSwitchKeyStatus!=int(0xfe0009feu))abort();
    p.number(L"vDisplayLanguage",0); p.load();
    if(vDisplayLanguage || vInputType!=2 || vLanguage || exclusions.size()!=2)abort();
    vCodeTable=2; p.remember(L"one.exe");
    vCodeTable=1; vLanguage=1; p.remember(L"two.exe");
    if(!p.restore(L"one.exe") || vCodeTable!=2 || vLanguage)abort();
    if(p.restore(L"Code.exe") || vCodeTable!=2 || vLanguage)abort();
    p.saveList({});p.load();if(!exclusions.empty())abort();
    printf("PASS simulated preference reload, exclusions, shortcut, per-app input and encoding\n");
}
