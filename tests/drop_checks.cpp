// Real HDROP payloads delivered through the message queue to isolated controls.
// No keyboard or mouse events, clipboard operations or real settings writes.
#include "Panel.h"
#include "AppFile.h"
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstdlib>

namespace {
namespace fs=std::filesystem;
#define CHECK(ok) do {if(!(ok)){fprintf(stderr,"FAIL drop line %d: %s\n",__LINE__,#ok);exit(2);}}while(0)

void makeShortcut(const fs::path& link,const fs::path& target) {
    IShellLinkW *shell=nullptr;
    CHECK(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell))));
    CHECK(SUCCEEDED(shell->SetPath(target.c_str())));
    CHECK(SUCCEEDED(shell->SetArguments(L"--example")));
    IPersistFile *file=nullptr;
    CHECK(SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&file))));
    CHECK(SUCCEEDED(file->Save(link.c_str(),TRUE)));
    file->Release();shell->Release();
}

void deliver(HWND target,const vector<fs::path>& files) {
    wstring data;
    for(const auto &file:files){data+=file.native();data+=L'\0';}
    data+=L'\0';
    auto block=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DROPFILES)+data.size()*sizeof(wchar_t));
    CHECK(block);
    auto drop=static_cast<DROPFILES*>(GlobalLock(block));
    CHECK(drop);
    drop->pFiles=sizeof(DROPFILES);
    drop->fWide=TRUE;
    memcpy(drop+1,data.data(),data.size()*sizeof(wchar_t));
    GlobalUnlock(block);
    CHECK(PostMessageW(target,WM_DROPFILES,(WPARAM)block,0));
    MSG msg{};
    CHECK(PeekMessageW(&msg,target,WM_DROPFILES,WM_DROPFILES,PM_REMOVE));
    DispatchMessageW(&msg);
}
}

void dropTests(){
    CHECK(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    auto dir=fs::absolute(fs::path("build")/(L"exclusion-check-"+to_wstring(GetCurrentProcessId())));
    CHECK(fs::create_directory(dir));
    auto app=dir/L"Editor.exe", second=dir/L"Bản Thử.EXE", link=dir/L"Lối tắt.lnk";
    auto folder=dir/L"Folder.exe",other=dir/L"notes.txt",invalid=dir/L"invalid.lnk";
    auto fake=dir/L"fake.exe",bad=dir/L"text.lnk",direct=dir/L"editor.lnk";
    auto gone=dir/L"gone.exe",broken=dir/L"missing.lnk";
    wchar_t current[32768];
    CHECK(GetModuleFileNameW(nullptr,current,32768));
    CHECK(fs::copy_file(current,app));
    CHECK(fs::copy_file(current,second));
    CHECK(fs::copy_file(current,gone));
    CHECK(fs::create_directory(folder));
    ofstream(other)<<"data";ofstream(invalid)<<"broken";ofstream(fake)<<"data";
    makeShortcut(link,second);makeShortcut(direct,app);makeShortcut(bad,other);
    makeShortcut(broken,gone);
    CHECK(fs::remove(gone));
    CHECK(appfile::name(app)==L"Editor.exe");
    CHECK(appfile::name(link)==L"Bản Thử.EXE");
    CHECK(appfile::name(direct)==L"Editor.exe");
    for(auto &path:{folder,invalid,bad,other,fake,gone,broken})CHECK(appfile::name(path).empty());
    CHECK(appfile::name(LR"(\\server.invalid\share\sample.exe)").empty());
    CHECK(appfile::name(LR"(\\?\C:\file.lnk)").empty());
    CHECK(appfile::name(L"relative.exe").empty());

    Preferences prefs(true);
    prefs.saveList({L"blender.exe",L"Code.exe"});prefs.load();
    int changes=0;
    Panel ui(prefs,[&]{++changes;});
    CHECK(ui.create() && !IsWindowVisible(ui.hwnd));
    HWND list=ui.control(Panel::Exclusion),body=GetParent(list);
    auto accepts=[&](HWND target){return bool(GetWindowLongW(target,GWL_EXSTYLE)&WS_EX_ACCEPTFILES);};
    auto message=[&](){
        wchar_t text[512]{};
        GetWindowTextW(ui.control(Panel::DropStatus),text,512);
        return wstring(text);
    };
    CHECK(!accepts(body) && !accepts(list));
    deliver(body,{app});
    CHECK(changes==0 && exclusions.size()==2);
    ui.show(4);
    CHECK(accepts(body) && accepts(list));
    deliver(list,{link});
    CHECK(changes==1 && exclusions.size()==3 && input::excluded(exclusions,L"BẢN THỬ.exe"));
    CHECK(message().find(L"Đã thêm: 1")!=wstring::npos);
    deliver(body,{app,direct,second,invalid,folder,other,fake,bad,broken,gone});
    CHECK(changes==2 && exclusions.size()==4 && input::excluded(exclusions,L"EDITOR.EXE"));
    CHECK(message().find(L"Đã có: 2")!=wstring::npos && message().find(L"Không hợp lệ: 7")!=wstring::npos);
    auto language=ui.control(Panel::Language);
    SendMessageW(language,CB_SETCURSEL,1,0);
    SendMessageW(ui.hwnd,WM_COMMAND,MAKEWPARAM(Panel::Language,CBN_SELCHANGE),(LPARAM)language);
    CHECK(message().find(L"Already listed: 2")!=wstring::npos);
    CHECK(message().find(L"Invalid or unsupported: 7")!=wstring::npos);
    const int count=changes;
    deliver(list,{direct,link});
    CHECK(changes==count && message().find(L"Already listed: 2")!=wstring::npos);
    deliver(body,{invalid,bad});
    CHECK(message().find(L"Invalid or unsupported: 2")!=wstring::npos && changes==count);
    deliver(body,vector<fs::path>(257,other));
    CHECK(message().find(L"256")!=wstring::npos && changes==count);
    prefs.load();
    CHECK(vDisplayLanguage==1 && exclusions.size()==4);
    CHECK(exclusions[0]==L"blender.exe" && exclusions[1]==L"Code.exe");
    CHECK(exclusions[2]==L"Bản Thử.EXE" && exclusions[3]==L"Editor.exe");
    input::Context context;context.reset();
    bool bypass=input::excluded(exclusions,L"Editor.EXE");
    for(unsigned key:{unsigned('D'),unsigned('D'),unsigned(VK_LCONTROL),unsigned(VK_LSHIFT)}){
        auto op=context.handle({key,true},bypass);
        CHECK(!op.consume && op.command==input::None);
    }
    for(unsigned key:{VK_LCONTROL,VK_LSHIFT})CHECK(context.handle({key,false},bypass).command==input::None);
    SendMessageW(list,LB_SETCURSEL,3,0);
    SendMessageW(ui.control(Panel::RemoveApp),BM_CLICK,0,0);
    prefs.load();
    CHECK(exclusions.size()==3 && !input::excluded(exclusions,L"editor.exe"));
    ui.show(0);CHECK(!accepts(body) && !accepts(list));
    CHECK(!IsWindowVisible(ui.hwnd));
    ui.release();
    for(auto &path:{link,direct,broken,bad,invalid,other,folder,fake,app,second})CHECK(fs::remove(path));
    CHECK(fs::remove(dir));
    CoUninitialize();
    printf("PASS Windows WM_DROPFILES on list and page, mixed local files, real Unicode .lnk, duplicate, error, removal, language, reload and bypass checks\n");
}
