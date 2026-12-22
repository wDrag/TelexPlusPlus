// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Preferences.h"
#include <sstream>

int vDisplayLanguage=0, vShowOnStartUp=1, vSupportMetroApp=1, vSendKeyStepByStep=1;
int vRunWithWindows=1, vUseGrayIcon=0, vRunAsAdmin=0, vCreateDesktopShortcut=0;
vector<wstring> exclusions;

bool Preferences::readValue(const wstring &name,DWORD type,vector<Byte>& data) {
    data.clear();
    if (memory) {
        auto i=simulated.find(name);
        if (i==simulated.end()) return false;
        data=i->second;
        return true;
    }
    DWORD n=0, flags=type==REG_BINARY ? RRF_RT_REG_BINARY : RRF_RT_REG_DWORD;
    if (RegGetValueW(HKEY_CURRENT_USER,path,name.c_str(),flags,nullptr,nullptr,&n)!=ERROR_SUCCESS ||
        n>16*1024*1024) return false;
    data.resize(n);
    return RegGetValueW(HKEY_CURRENT_USER,path,name.c_str(),flags,nullptr,data.data(),&n)==ERROR_SUCCESS
        && n==data.size();
}
bool Preferences::writeValue(const wstring &name,DWORD type,const vector<Byte>& data) {
    if (memory) { simulated[name]=data; return true; }
    return RegSetKeyValueW(HKEY_CURRENT_USER,path,name.c_str(),type,data.data(),DWORD(data.size()))==ERROR_SUCCESS;
}
int Preferences::numberOr(const wchar_t* name,int fallback) {
    vector<Byte> bytes;
    if (!readValue(name,REG_DWORD,bytes) || bytes.size()!=4) return fallback;
    int n;
    memcpy(&n,bytes.data(),4);
    return n;
}
bool Preferences::number(const wchar_t* name,int n) {
    vector<Byte> data(sizeof(n));
    memcpy(data.data(),&n,sizeof(n));
    return writeValue(name,REG_DWORD,data);
}

namespace {
// Verify the length fields before passing legacy records to the engine.
bool valid(const vector<Byte>& bytes,bool macro) {
    size_t i=2;
    if (bytes.size()<i) return false;
    int count=bytes[0]+256*bytes[1];
    while (count--) {
        if(i>=bytes.size())return false;
        size_t n=bytes[i++];
        if(i+n>bytes.size())return false;
        i+=n;
        if(!macro){++i;continue;}
        if(i+2>bytes.size())return false;
        size_t m=bytes[i]+256*bytes[i+1];
        i+=2+m;
    }
    return i==bytes.size();
}
}

void Preferences::load() {
#define LOAD(n) get(L## #n,n)
    LOAD(vLanguage); LOAD(vInputType); LOAD(vCodeTable); LOAD(vUseModernOrthography);
    LOAD(vFreeMark); LOAD(vCheckSpelling); LOAD(vRestoreIfWrongSpelling);
    LOAD(vQuickTelex); LOAD(vUpperCaseFirstChar); LOAD(vAllowConsonantZFWJ);
    LOAD(vQuickStartConsonant); LOAD(vQuickEndConsonant); LOAD(vUseMacro);
    LOAD(vUseMacroInEnglishMode); LOAD(vAutoCapsMacro); LOAD(vFixRecommendBrowser);
    LOAD(vUseGrayIcon); LOAD(vSupportMetroApp); LOAD(vSendKeyStepByStep);
    LOAD(vRunWithWindows); LOAD(vCreateDesktopShortcut); LOAD(vRunAsAdmin); LOAD(vShowOnStartUp);
    LOAD(vSwitchKeyStatus); LOAD(vRememberCode); LOAD(vUseSmartSwitchKey); LOAD(vOtherLanguage);
    LOAD(vTempOffOpenKey); LOAD(vTempOffSpelling);
    LOAD(convertToolFromCode); LOAD(convertToolToCode); LOAD(convertToolDontAlertWhenCompleted);
    LOAD(convertToolToAllCaps); LOAD(convertToolToAllNonCaps); LOAD(convertToolToCapsFirstLetter);
    LOAD(convertToolToCapsEachWord); LOAD(convertToolRemoveMark);
#undef LOAD
    vDisplayLanguage=numberOr(L"vDisplayLanguage",0)==1;
    convertToolHotKey=numberOr(L"convertToolHotKey",int(0xfe0000feu));
    if (unsigned(vInputType)>2) vInputType=0;
    if (unsigned(vCodeTable)>4) vCodeTable=0;
    if (convertToolFromCode>4) convertToolFromCode=0;
    if (convertToolToCode>4) convertToolToCode=0;
    vector<Byte> data;
    if (readValue(L"smartSwitchKey",REG_BINARY,data) && valid(data,false))
        initSmartSwitchKey(data.data(),int(data.size()));
    if (readValue(L"macroData",REG_BINARY,data) && valid(data,true))
        initMacroMap(data.data(),int(data.size()));
    exclusions.clear();
    if (!readValue(L"vExcludedApps",REG_BINARY,data)) {
        exclusions.push_back(L"blender.exe");
        return;
    }
    istringstream lines(string(data.begin(),data.end()));
    string name;
    while(getline(lines,name)) {
        if(!name.empty() && name.back()=='\r') name.pop_back();
        if(!name.empty()) exclusions.push_back(utf8ToWideString(name));
    }
}

bool Preferences::saveList(const vector<wstring>& list) {
    string joined;
    for(auto &name:list) {
        if(!joined.empty())joined+='\n';
        joined+=wideStringToUtf8(name);
    }
    if(!writeValue(L"vExcludedApps",REG_BINARY,vector<Byte>(joined.begin(),joined.end())))return false;
    exclusions=list;
    return true;
}
bool Preferences::saveMacros() {
    vector<Byte> bytes;
    getMacroSaveData(bytes);
    return writeValue(L"macroData",REG_BINARY,bytes);
}
bool Preferences::stageChoice(const wstring &app) {
    if (app.empty() || (!vUseSmartSwitchKey && !vRememberCode) || input::excluded(exclusions,app)) return false;
    auto id=wideStringToUtf8(app);
    if(id.size()>255)return false;
    setAppInputMethodStatus(id,vLanguage | (vCodeTable<<1));
    return true;
}
void Preferences::saveChoices() {
    vector<Byte> bytes;
    getSmartSwitchKeySaveData(bytes);
    if (valid(bytes,false)) writeValue(L"smartSwitchKey",REG_BINARY,bytes);
}
bool Preferences::restore(const wstring &app) {
    if(app.empty() || (!vUseSmartSwitchKey && !vRememberCode) || input::excluded(exclusions,app))return false;
    auto id=wideStringToUtf8(app);
    if(id.size()>255)return false;
    int data=getAppInputMethodStatus(id,vLanguage | (vCodeTable<<1));
    if(data<0 || data>9)return false;
    if(vUseSmartSwitchKey)vLanguage=data&1;
    if(vRememberCode && vCodeTable!=(data>>1)){
        vCodeTable=data>>1;
        onTableCodeChange();
    }
    return true;
}
