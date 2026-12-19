// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Desktop.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <commdlg.h>
#include <fstream>
#include <algorithm>
#include <cmath>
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
    dialog.lpstrFilter=tr(L"Ứng dụng và lối tắt\0*.exe;*.lnk\0",L"Apps and shortcuts\0*.exe;*.lnk\0");
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_NODEREFERENCELINKS;
    return GetOpenFileNameW(&dialog)? path:L"";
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

namespace {
// Work in pixels at the tray's actual scale. The E has straight, snapped
// stems. The V keeps its two diagonals symmetric about the vertical axis.
struct ModeGlyph {
    const int size;
    const bool english;
    const float center = size * .5f;
    const float halfHeight = std::round(size * .31f);
    const float halfWidth = std::round(size * .19f);
    const float weight = std::round(size * .125f);
    const float bar = std::round(size * .12f);
    const float radius = size * .22f;

    bool inside(float x, float y) const {
        const float dx = std::max(0.f, std::abs(x) - (center - radius));
        const float dy = std::max(0.f, std::abs(y) - (center - radius));
        return dx*dx + dy*dy <= radius*radius;
    }

    bool white(float x, float y) const {
        if (std::abs(y) >= halfHeight) return false;
        if (english) {
            if (std::abs(x) >= halfWidth) return false;
            return x < weight - halfWidth || std::abs(y) >= halfHeight - bar ||
                   (std::abs(y) < bar*.5f && x < halfWidth - weight*.25f);
        }
        // Taper to a short flat foot. Keep the notch open at small sizes.
        const float t = (y / halfHeight + 1.f)*.5f;
        const float edge = (.30f - .22f*t)*size;
        const float notch = (.16f - .22f*t)*size;
        return std::abs(x) < edge && std::abs(x) >= notch;
    }
};
}

HICON icon(wchar_t letter, int size) {
    if (size <= 0 || size > 256) return nullptr;
    const ModeGlyph glyph{size, letter == L'E'};
    const COLORREF color = vUseGrayIcon ? RGB(53,64,78) :
                           glyph.english ? RGB(30,99,213) : RGB(214,60,6);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB};
    const int stride = ((size + 15) / 16) * 2;
    vector<BYTE> maskBits(stride * size);
    void* bits = nullptr;
    HBITMAP image = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!image) return nullptr;
    auto pixels = static_cast<DWORD*>(bits);
    constexpr int samples = 8, total = samples*samples;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            int fill = 0, ink = 0;
            for (int j = 0; j < samples; ++j) {
                const float sy = y - glyph.center + (j + .5f)/samples;
                for (int i = 0; i < samples; ++i) {
                    const float sx = x - glyph.center + (i + .5f)/samples;
                    if (!glyph.inside(sx, sy)) continue;
                    ++fill;
                    ink += glyph.white(sx, sy);
                }
            }
            // CreateIconIndirect takes straight BGRA. Windows applies alpha
            // when drawing the HICON, so keep the edge colour at full strength.
            auto channel = [=](DWORD value) {
                return fill ? (value*(fill-ink) + 255*ink + fill/2) / fill : 0;
            };
            const DWORD alpha = (255*fill + total/2) / total;
            pixels[y*size+x] = alpha<<24 | channel(GetRValue(color))<<16 |
                               channel(GetGValue(color))<<8 | channel(GetBValue(color));
            if (!fill) maskBits[y*stride+x/8] |= BYTE(0x80 >> (x%8));
        }
    }
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());
    ICONINFO desc{TRUE, 0, 0, mask, image};
    HICON result = mask ? CreateIconIndirect(&desc) : nullptr;
    if (mask) DeleteObject(mask);
    DeleteObject(image);
    return result;
}
}
