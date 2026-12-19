// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Desktop.h"

class Panel {
    using Handler=function<void()>;
    struct Control {
        int page;
        HWND window;
        wstring vi,en;
        Handler click,sync;
    };
    Preferences &prefs;
    Handler changed, inputChanged;
    map<int,Control> fields;
    HWND tooltip=nullptr,macroName=nullptr,macroContent=nullptr,macroList=nullptr,excludedList=nullptr;
    HFONT normal=nullptr,title=nullptr;
    int page=0,group=-1,next=100,dpi=96;
    bool updating=false;
    vector<string> names,contents;
    static LRESULT CALLBACK route(HWND,UINT,WPARAM,LPARAM);
    void setup();
    void warning();
    void macroRows();
    void exclusionRows();
    void resetOptions();
    int px(int logical)const{return MulDiv(logical,dpi,96);}
    HWND add(LPCWSTR kind,LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height,DWORD style=0,Handler f={},int id=0);
    HWND label(LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height=24);
    void button(LPCWSTR vi,LPCWSTR en,int x,int y,int width,Handler f,int id=0);
    HWND combo(int x,int y,int width,vector<wstring> choices,Handler f,int id=0);
    void toggle(LPCWSTR vi,LPCWSTR en,int x,int y,int &setting,LPCWSTR key,bool inverted=false);
    void hotkey(int y,int &packed,LPCWSTR name);
    void encodings(int x,int y,Uint8 &value,LPCWSTR name,int id);
public:
    explicit Panel(Preferences &p,Handler update,Handler inputUpdate=[]{}):prefs(p),changed(update),inputChanged(inputUpdate){}
    HWND hwnd=nullptr;
    enum { Language=10, Mode, Method, Encoding, Spelling, Name, Content, Info, Exclusion, Version, InputHotkey, ConvertHotkey };
    bool create();
    void refresh();
    void show(int target);
    void conversion();
    void release();
};
