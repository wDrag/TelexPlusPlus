// Synthetic key sequences passed through the same command and word path as Windows.
#include "Input.h"
#include <cstdio>
#include <cstdlib>

namespace {
int cases;
void verify(bool ok,int line) {
    ++cases;
    if(!ok){fprintf(stderr,"FAIL input line %d case %d\n",line,cases); exit(2);}
}
#define EXPECT(x) verify((x),__LINE__)
using namespace input;
const wstring low=L"0123456789" L"\x60-=[]\\;',./";
const wstring high=L")!@#$%^&*(~_+{}|:\"<>?";
const unsigned codes[]={'0','1','2','3','4','5','6','7','8','9',192,189,187,219,221,220,186,222,188,190,191};
wstring run(wstring input,bool caps=false,bool excludedApp=false) {
    Context c;
    c.reset();
    wstring text;
    for (wchar_t ch:input) {
        bool alpha=iswalpha(ch);
        bool shift=alpha ? ((ch>=L'A' && ch<=L'Z')!=caps) : high.find(ch)!=wstring::npos;
        size_t pos=(shift?high:low).find(ch);
        unsigned vk=pos!=wstring::npos?codes[pos]:ch==L'\n'?VK_RETURN:towupper(ch);
        if(shift)c.handle({VK_LSHIFT,true,caps},excludedApp);
        auto a=c.handle({vk,true,caps},excludedApp);
        if(a.remove>text.size() || a.command!=None)abort();
        text.resize(text.size()-a.remove);
        text+=a.insert;
        if (!a.consume || a.delimiter) {
            if(ch==L'\b'){ if(!text.empty())text.pop_back(); }
            else text+=ch;
        }
        c.handle({vk,false,caps},excludedApp);
        if(shift)c.handle({VK_LSHIFT,false,caps},excludedApp);
    }
    return text;
}
}
void inputTests(){
    using namespace input;
    vLanguage=1; vCodeTable=0; vInputType=0;
    wstring ends=L" \n!\"#$%&'()*+,-./:;<=>?@[\\]^_\x60{|}~";
    for(bool caps:{true,false}) for(auto end:ends) {
        wstring sep(1,end);
        EXPECT(run(L"as"+sep+L"ef",caps)==L"á"+sep+L"è");
        for(auto pair:vector<std::pair<wstring,wstring>>{
            {L"w",L"ư"},{L"W",L"Ư"},{L"ww",L"w"},{L"uw",L"ư"},{L"ow",L"ơ"},
            {L"aw",L"ă"},{L"uow",L"ươ"},{L"dd",L"đ"},{L"ddk",L"đk"},{L"ddc",L"đc"},
            {L"DDD",L"DD"},{L"dddc",L"ddc"},{L"ddvt",L"đvt"},{L"DdVt",L"ĐVt"},
            {L"dddvt",L"ddvt"},{L"DDT",L"ĐT"},{L"ddks",L"đks"},{L"addd",L"add"},
            {L"ddk\bt",L"đt"},{L"ddvt\b\bawng",L"đăng"},{L"address",L"address"},
            {L"ddasq",L"ddasq"},{L"ddvta",L"ddvta"},{L"ddkk",L"ddkk"},
            {L"aaa",L"aa"},{L"eee",L"ee"},{L"ooo",L"oo"},{L"boook",L"book"},
            {L"freee",L"free"},{L"dduowcj",L"được"},{L"tieengs",L"tiếng"}
        }) EXPECT(run(pair.first+sep,caps)==pair.second+sep);
        for(auto vowel:wstring(L"aeiouy")) for(auto tone:wstring(L"sfrxj")) {
            wstring token=wstring(1,vowel)+tone;
            EXPECT(run(token+tone+sep,caps)==token+sep);
        }
    }
    for(auto bound:wstring(L" .,!")){
        auto prefix=wstring(L"DdVt")+bound+L"\b";
        EXPECT(run(prefix+L"q ")==L"DdVtq ");
        EXPECT(run(prefix+L"\bK ")==L"ĐVK ");
        EXPECT(run(prefix+L"\b\bawng ")==L"Đăng ");
        EXPECT(run(prefix+L"\b\bdvt ")==L"Ddvt ");
    }
    vLanguage=0;
    EXPECT(run(L"ddc W w, ddd! aaa")==L"ddc W w, ddd! aaa");
    vLanguage=1;
    EXPECT(run(L"ddc w W!",false,true)==L"ddc w W!");
    EXPECT(excluded({L"blender.exe",L"Code.exe"},L"CODE.EXE"));
    EXPECT(!excluded({L"blender.exe"},L"code.exe"));
    EXPECT(chromium(L"CHROME.EXE") && !chromium(L"notchrome.exe"));
    Context c; c.reset();
    vSwitchKeyStatus=0x5a00095a;
    for(bool bypass:{false,true}) {
        c.handle({VK_LCONTROL,true},bypass); c.handle({VK_LSHIFT,true},bypass);
        auto result=c.handle({'Z',true},bypass);
        EXPECT(result.command==(bypass?None:Toggle) && result.consume!=bypass);
        EXPECT(c.handle({'Z',true},bypass).command==None);
        c.handle({'Z',false},bypass); c.reset();
    }
    vSwitchKeyStatus=int(0xfe0009feu);
    for(int repeat=0;repeat<2;++repeat) {
        c.handle({VK_LSHIFT,true}); c.handle({VK_LCONTROL,true});
        EXPECT(c.handle({VK_LSHIFT,false}).command==None);
        EXPECT(c.handle({VK_LCONTROL,false}).command==Toggle);
    }
    c.handle({VK_LSHIFT,true}); c.handle({VK_LCONTROL,true}); c.handle({'A',true});
    c.handle({VK_LCONTROL,false}); EXPECT(c.handle({VK_LSHIFT,false}).command==None);
    vUseMacro=1;addMacro("abc","text"); EXPECT(run(L"abc!")==L"text!");
    vUseMacro=0;
    vUpperCaseFirstChar=1; EXPECT(run(L"a! as ")==L"a! Á "); vUpperCaseFirstChar=0;
    vCodeTable=3;EXPECT(run(L"as ")==L"a\u0301 ");vCodeTable=0;
    printf("PASS %d Windows input checks\n",cases);
}
