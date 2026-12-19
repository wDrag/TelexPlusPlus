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
    HFONT normal=nullptr;
    HWND tabs=nullptr,surface=nullptr;
    vector<HWND> order;
    int unitX=0,unitY=0,originX=0,originY=0;
    int page=0,group=-1,next=100,dpi=96;
    bool updating=false;
    vector<string> names,contents;
    static LRESULT CALLBACK route(HWND,UINT,WPARAM,LPARAM);
    void setup();
    void warning();
    void macroRows();
    void exclusionRows();
    wstring statusVi,statusEn;
    void drop(HDROP files);
    void addApps(const vector<wstring>& paths,unsigned skipped,bool limited=false);
    void updateHint();
    void resetOptions();
    int dx(int x) const {return MulDiv(x,unitX,4);}
    int dy(int y) const {return MulDiv(y,unitY,8);}
    void changePage(int target);
    HWND add(LPCWSTR kind,LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height,DWORD style=0,Handler f={},int id=0);
    HWND label(LPCWSTR vi,LPCWSTR en,int x,int y,int width,int height=11);
    void button(LPCWSTR vi,LPCWSTR en,int x,int y,int width,Handler f,int id=0);
    HWND combo(int x,int y,int width,vector<wstring> choices,Handler f,int id=0);
    void toggle(LPCWSTR vi,LPCWSTR en,int x,int y,int &setting,LPCWSTR key,bool inverted=false);
    void hotkey(int y,int &packed,LPCWSTR name);
    void encodings(int x,int y,Uint8 &value,LPCWSTR name,int id);
public:
    explicit Panel(Preferences &p,Handler update,Handler inputUpdate=[]{}):prefs(p),changed(update),inputChanged(inputUpdate){}
    HWND hwnd=nullptr;
    enum { Language=10, Mode, Method, Encoding, Spelling, Name, Content, Info, Exclusion, Version, InputHotkey, ConvertHotkey, Tabs, English, EditMacros, OpenConverter, Exit, Reset, Close, RemoveApp, AddApp, DropStatus, PageBody };
    bool create(int testDpi=0,SIZE testWork={});
    bool navigate(const MSG& msg);
    HWND control(int id) const {return fields.at(id).window;}
    void refresh();
    void show(int target);
    void conversion();
    void release();
};
