// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Desktop.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <commdlg.h>
#include <fstream>
#include <filesystem>

namespace desktop {
wstring executable() {
    wchar_t file[32768]={};
    return GetModuleFileNameW(nullptr,file,32768) ? file : L"";
}
bool registration(bool enabled) {
    constexpr wchar_t run[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    wstring target=executable();
    if(target.empty())return false;
    wstring quoted=L"\""+target+L"\"";
    if(enabled)
        return RegSetKeyValueW(HKEY_CURRENT_USER,run,L"Telex++",REG_SZ,quoted.c_str(),
                               DWORD((quoted.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
    wchar_t existing[32768]={}; DWORD len=sizeof(existing);
    auto found=RegGetValueW(HKEY_CURRENT_USER,run,L"Telex++",RRF_RT_REG_SZ,nullptr,existing,&len);
    if(found==ERROR_FILE_NOT_FOUND)return true;
    if(found!=ERROR_SUCCESS || (_wcsicmp(existing,quoted.c_str()) && _wcsicmp(existing,target.c_str())))return false;
    HKEY handle;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,run,0,KEY_SET_VALUE,&handle)!=ERROR_SUCCESS)return false;
    auto removed=RegDeleteValueW(handle,L"Telex++");
    RegCloseKey(handle);
    return removed==ERROR_SUCCESS;
}
bool shortcut(bool enabled) {
    PWSTR folder=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_Desktop,0,nullptr,&folder)))return false;
    wstring path=wstring(folder)+L"\\Telex++.lnk";
    CoTaskMemFree(folder);
    IShellLinkW *link=nullptr;
    if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))))return false;
    IPersistFile *file=nullptr;
    bool ok=false;
    if(SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file)))) {
        if(PathFileExistsW(path.c_str())) {
            wchar_t target[MAX_PATH]={};
            if(SUCCEEDED(file->Load(path.c_str(),STGM_READ)) &&
               SUCCEEDED(link->GetPath(target,MAX_PATH,nullptr,SLGP_RAWPATH)) &&
               !_wcsicmp(target,executable().c_str())) ok=enabled || DeleteFileW(path.c_str());
        } else if(enabled) {
            link->SetDescription(L"Telex++");
            link->SetIconLocation(executable().c_str(),0);
            ok=SUCCEEDED(link->SetPath(executable().c_str())) && SUCCEEDED(file->Save(path.c_str(),TRUE));
        } else ok=true;
        file->Release();
    }
    link->Release();
    return ok;
}
bool paste(const wstring &value,HWND owner) {
    size_t bytes=(value.size()+1)*sizeof(wchar_t);
    auto data=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(!data)return false;
    void *p=GlobalLock(data);
    if(!p){GlobalFree(data);return false;}
    memcpy(p,value.c_str(),bytes);
    GlobalUnlock(data);
    bool ok=false;
    if(OpenClipboard(owner)){
        ok=EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,data);
        CloseClipboard();
    }
    if(!ok)GlobalFree(data);
    return ok;
}
bool convert(HWND owner) {
    if(!OpenClipboard(owner))return false;
    wstring content;
    auto handle=GetClipboardData(CF_UNICODETEXT);
    if(handle){
        auto p=static_cast<const wchar_t*>(GlobalLock(handle));
        if(p){content.assign(p,wcsnlen(p,GlobalSize(handle)/sizeof(wchar_t)));GlobalUnlock(handle);}
    }
    CloseClipboard();
    if(content.empty())return false;
    try {
        auto result=utf8ToWideString(convertUtil(wideStringToUtf8(content)));
        return !result.empty() && paste(result,owner);
    } catch(...) {return false;}
}
wstring chooseApp(HWND window) {
    wchar_t path[32768]={};
    OPENFILENAMEW dialog={sizeof(dialog)};
    dialog.hwndOwner=window;dialog.lpstrFile=path;dialog.nMaxFile=32768;
    dialog.lpstrTitle=tr(L"Chọn ứng dụng cần loại trừ",L"Choose an app to exclude");
    dialog.lpstrFilter=tr(L"Ứng dụng (*.exe)\0*.exe\0",L"Applications (*.exe)\0*.exe\0");
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&dialog)? PathFindFileNameW(path):L"";
}
void macroFile(HWND window,bool load) {
    wchar_t path[32768]={};
    OPENFILENAMEW dialog={sizeof(dialog)};
    dialog.hwndOwner=window;dialog.lpstrFile=path;dialog.nMaxFile=32768;
    dialog.lpstrTitle=load?tr(L"Nhập bảng gõ tắt",L"Import macros"):tr(L"Xuất bảng gõ tắt",L"Export macros");
    dialog.lpstrFilter=tr(L"Văn bản (*.txt)\0*.txt\0",L"Text files (*.txt)\0*.txt\0");
    dialog.lpstrDefExt=L"txt";
    dialog.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(load?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
    if(!(load?GetOpenFileNameW(&dialog):GetSaveFileNameW(&dialog)))return;
    if(load){
        ifstream file{filesystem::path(path)};
        vector<pair<string,string>> incoming;
        string line;
        while(getline(file,line)){
            if(line.empty() || line[0]==';')continue;
            auto sep=line.find(':');
            if(sep==string::npos || !sep || sep>255 || line.size()-sep>65536)continue;
            try { utf8ToWideString(line); }catch(...){continue;}
            incoming.emplace_back(line.substr(0,sep),line.substr(sep+1));
        }
        if(!incoming.empty()){
            int choice=MessageBoxW(window,tr(L"Giữ các mục hiện có?",L"Keep existing macros?"),L"Telex++",MB_YESNOCANCEL);
            if(choice==IDCANCEL)return;
            if(choice==IDNO)initMacroMap(nullptr,0);
            for(auto &entry:incoming)addMacro(entry.first,entry.second);
        }
    } else {
        vector<vector<Uint32>> keys; vector<string> names,text;
        getAllMacro(keys,names,text);
        ofstream file{filesystem::path(path)};
        file<<";Telex++ macros (UTF-8)\n";
        for(size_t n=0;n<names.size();++n)file<<names[n]<<":"<<text[n]<<"\n";
        if(!file)MessageBoxW(window,tr(L"Không thể lưu tệp.",L"Could not save this file."),L"Telex++",MB_ICONWARNING);
    }
}
wstring binding(int packed) {
    wstring label;
    auto add=[&](wstring s){if(!label.empty())label+=L"+";label+=s;};
    if(packed&256)add(L"Ctrl");
    if(packed&512)add(L"Alt");
    if(packed&1024)add(L"Win");
    if(packed&2048)add(L"Shift");
    int key=packed&255;
    if(key==VK_SPACE)add(L"Space");
    else if(key>32 && key<127)add(wstring(1,wchar_t(key)));
    return label;
}
wstring status() {
    return wstring(L"Telex++  ·  ")+(vLanguage?tr(L"Tiếng Việt",L"Vietnamese"):tr(L"Tiếng Anh",L"English"))+
           L"  ·  "+method(vInputType)+L"  ·  "+encoding(vCodeTable);
}
HMENU menu() {
    HMENU m=CreatePopupMenu();
    auto item=[&](UINT id,wstring text,bool checked=false){
        AppendMenuW(m,MF_STRING|(checked?MF_CHECKED:0),id,text.c_str());
    };
    auto gap=[&](){AppendMenuW(m,MF_SEPARATOR,0,nullptr);};
    item(Settings,tr(L"Cài đặt Telex++…",L"Telex++ settings…"));
    SetMenuDefaultItem(m,Settings,FALSE);
    auto key=binding(vSwitchKeyStatus);
    item(Toggle,wstring(tr(L"Gõ tiếng Việt",L"Vietnamese input"))+L"\t"+key,vLanguage);
    item(Spell,tr(L"Kiểm tra chính tả",L"Check spelling"),vCheckSpelling);
    item(Smart,tr(L"Nhớ chế độ theo ứng dụng",L"Remember input per app"),vUseSmartSwitchKey);
    item(MacrosEnabled,tr(L"Bật gõ tắt",L"Enable macros"),vUseMacro);
    gap();
    for(int n=0;n<3;++n)item(Method+n,method(n),n==vInputType);
    gap();
    for(int n=0;n<5;++n)item(Encoding+n,encoding(n),n==vCodeTable);
    gap();
    item(Macros,tr(L"Bảng gõ tắt…",L"Edit macros…"));
    item(Codes,tr(L"Chuyển mã…",L"Text conversion…"));
    item(QuickConvert,wstring(tr(L"Chuyển mã nhanh",L"Quick conversion"))+L"\t"+binding(convertToolHotKey));
    gap();
    item(Information,tr(L"Giới thiệu Telex++",L"About Telex++"));
    item(Quit,tr(L"Thoát Telex++",L"Exit Telex++"));
    return m;
}
HICON icon(wchar_t letter) {
    HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);
    HBITMAP image=CreateCompatibleBitmap(screen,32,32), mask=CreateBitmap(32,32,1,1,nullptr);
    auto old=SelectObject(dc,mask);
    PatBlt(dc,0,0,32,32,BLACKNESS);
    SelectObject(dc,image);
    RECT bounds={0,0,32,32};
    HBRUSH bg=CreateSolidBrush(vUseGrayIcon?RGB(53,64,78):letter==L'V'?RGB(10,106,108):RGB(36,65,123));
    FillRect(dc,&bounds,bg);DeleteObject(bg);
    HFONT font=CreateFontW(-27,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    auto prior=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
    DrawTextW(dc,&letter,1,&bounds,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,prior);DeleteObject(font);SelectObject(dc,old);
    ICONINFO desc={TRUE,0,0,mask,image};
    auto result=CreateIconIndirect(&desc);
    DeleteObject(image);DeleteObject(mask);DeleteDC(dc);ReleaseDC(nullptr,screen);
    return result;
}
}
