// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "AppFile.h"
#include <vector>
#include <cstring>

namespace appfile {
namespace {
using std::wstring;
bool ext(const wstring &path, const wchar_t *suffix) {
    return path.size()>4 && !_wcsicmp(path.c_str()+path.size()-4,suffix);
}

// Reject network drives, devices, stream names and redirects before opening
// anything. Check components in order so a junction cannot lead us to a share.
bool local(const wstring &path) {
    if(path.size()<4 || path.size()>32767 || path[1]!=L':' || path[2]!=L'\\' ||
       !((path[0]>=L'A' && path[0]<=L'Z') || (path[0]>=L'a' && path[0]<=L'z')) ||
       path.find_first_of(L":/?*\"<>|\r\n",2)!=wstring::npos)return false;
    wchar_t device[1024]{};
    if(!QueryDosDeviceW(path.substr(0,2).c_str(),device,1024) ||
       _wcsnicmp(device,L"\\Device\\HarddiskVolume",22))return false;
    for(size_t start=3;;){
        auto end=path.find(L'\\',start);
        auto part=path.substr(start,end-start);
        if(part.empty() || part.back()==L' ' || part.back()==L'.')return false;
        auto attr=GetFileAttributesW(path.substr(0,end).c_str());
        if(attr==INVALID_FILE_ATTRIBUTES ||
           (attr & (FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_REPARSE_POINT|
                    FILE_ATTRIBUTE_RECALL_ON_OPEN|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS)))return false;
        if(end==wstring::npos)return !(attr&FILE_ATTRIBUTE_DIRECTORY);
        if(!(attr&FILE_ATTRIBUTE_DIRECTORY))return false;
        start=end+1;
    }
}

struct File {
    HANDLE handle;
    explicit File(const wstring &path) : handle(CreateFileW(path.c_str(),GENERIC_READ,
        FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)) {}
    ~File(){if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}
    bool read(void *bytes,DWORD size) const {
        DWORD count=0;
        return ReadFile(handle,bytes,size,&count,nullptr) && count==size;
    }
};
bool executable(const wstring &path) {
    if(!ext(path,L".exe") || !local(path))return false;
    File f(path);
    IMAGE_DOS_HEADER dos{};
    if(!f.read(&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
       dos.e_lfanew<LONG(sizeof(dos)) || SetFilePointer(f.handle,dos.e_lfanew,nullptr,FILE_BEGIN)==INVALID_SET_FILE_POINTER)
        return false;
    DWORD signature=0;
    IMAGE_FILE_HEADER header{};
    return f.read(&signature,sizeof(signature)) && signature==IMAGE_NT_SIGNATURE &&
           f.read(&header,sizeof(header)) && (header.Characteristics&IMAGE_FILE_EXECUTABLE_IMAGE) &&
           !(header.Characteristics&IMAGE_FILE_DLL);
}

template<class T> T field(const BYTE* data) {
    T value;
    std::memcpy(&value,data,sizeof(value));
    return value;
}

// MS-SHLLINK §2.3. Read the stored local target, never invoke a shell
// handler, search for a moved file, expand arguments or load a shortcut icon.
wstring shortcut(const wstring &path) {
    if(!local(path))return {};
    File f(path);
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(f.handle,&size) || size.QuadPart<76 || size.QuadPart>1024*1024)return {};
    std::vector<BYTE> bytes(size.LowPart);
    if(!f.read(bytes.data(),size.LowPart))return {};
    const auto p=bytes.data();
    constexpr BYTE cls[]={1,20,2,0,0,0,0,0,192,0,0,0,0,0,0,70};
    if(field<DWORD>(p)!=76 || std::memcmp(p+4,cls,sizeof(cls)))return {};
    DWORD flags=field<DWORD>(p+20);
    if(!(flags&2) || flags&(0x100|0x1000))return {}; // no local link info, ignored, or advertised
    size_t off=76;
    if(flags&1) {
        if(bytes.size()-off<2)return {};
        off+=2+field<WORD>(p+off);
    }
    if(off+28>bytes.size())return {};
    auto info=p+off;
    DWORD len=field<DWORD>(info),header=field<DWORD>(info+4);
    if(len>bytes.size()-off || header>len || (header!=28 && header<36) ||
       field<DWORD>(info+8)!=1 || field<DWORD>(info+20)!=0)return {};
    auto stringAt=[&](DWORD pos,bool unicode,wstring &text){
        if(pos<header || pos>=len)return false;
        if(unicode) {
            for(;pos+1<len;pos+=2) {
                auto c=field<wchar_t>(info+pos);
                if(!c)return true;
                text+=c;
            }
            return false;
        }
        auto str=(const char*)(info+pos);
        auto count=strnlen(str,len-pos);
        if(count==len-pos)return false;
        if(!count)return true;
        int n=MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,str,int(count),nullptr,0);
        if(n<=0)return false;
        text.resize(n);
        return MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,str,int(count),text.data(),n)==n;
    };
    wstring base,suffix;
    bool wide=header>=36 && field<DWORD>(info+28);
    if(!stringAt(field<DWORD>(info+(wide?28:16)),wide,base))return {};
    wide=header>=36 && field<DWORD>(info+32);
    if(!stringAt(field<DWORD>(info+(wide?32:24)),wide,suffix))return {};
    return base+suffix;
}
}

std::wstring name(const std::wstring &path) {
    const auto target=ext(path,L".lnk")?shortcut(path):path;
    if(!executable(target))return {};
    return target.substr(target.find_last_of(L'\\')+1);
}
}
