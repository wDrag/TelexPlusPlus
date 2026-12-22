// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Input.h"
#include <map>
#include <functional>
#include <type_traits>

// Retain the existing per-user value types and IDs. Loading never writes.
class Preferences {
    bool memory;
    map<wstring,vector<Byte>> simulated;
public:
    static constexpr wchar_t path[]=L"Software\\LibreKey";
    explicit Preferences(bool isolated=false): memory(isolated) {}
    bool readValue(const wstring &name, DWORD type, vector<Byte> &data);
    bool writeValue(const wstring &name, DWORD type, const vector<Byte> &data);
    bool number(const wchar_t *key, int value);
    int numberOr(const wchar_t *key, int fallback);
    template<class T> void get(const wchar_t *name,T &target) {
        target=static_cast<T>(numberOr(name,int(target)));
    }
    void load();
    bool saveList(const vector<wstring> &list);
    bool saveMacros();
    bool stageChoice(const wstring &app);
    void saveChoices();
    void remember(const wstring &app) { if(stageChoice(app))saveChoices(); }
    bool restore(const wstring &app);
    bool isolated() const { return memory; }
};
extern int vDisplayLanguage, vRunWithWindows, vCreateDesktopShortcut, vRunAsAdmin;
extern int vShowOnStartUp, vSupportMetroApp, vSendKeyStepByStep, vUseGrayIcon;
extern vector<wstring> exclusions;
inline const wchar_t* tr(const wchar_t *vi,const wchar_t *en) {
    return vDisplayLanguage==1 ? en : vi;
}
inline const wchar_t* method(int id) {
    return id==0 ? L"Telex++" : id==1 ? L"VNI" : L"Simple Telex";
}
inline const wchar_t* encoding(int id) {
    const wchar_t *values[]={L"Unicode",L"TCVN3 (ABC)",L"VNI Windows",
        tr(L"Unicode tổ hợp",L"Combining Unicode"),L"Vietnamese CP 1258"};
    return values[id];
}
