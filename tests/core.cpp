// Isolated checks. No system hooks, registry writes or global input.
#include "Word.h"
#include <cstdio>
#include <cstdlib>

static int checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(2); } } while (0)
static wstring spell(const wstring &keys, bool commit=true) {
    word::clear();
    for (auto c:keys) {
        if (c==L'\b') { word::erase(); continue; }
        if (!word::append(towupper(c), c>=L'A' && c<=L'Z')) abort();
    }
    if (commit) word::finish(false);
    return word::surface();
}

int main() {
    vKeyInit();
    CHECK(spell(L"aas")==L"ấ");
    CHECK(spell(L"tieengs")==L"tiếng");
    CHECK(spell(L"Vieetj")==L"Việt");
    CHECK(spell(L"ddawng")==L"đăng");
    CHECK(spell(L"dduowcj")==L"được");
    CHECK(spell(L"w")==L"ư");
    CHECK(spell(L"W")==L"Ư");
    CHECK(spell(L"uow")==L"ươ");
    CHECK(spell(L"uw")==L"ư" && spell(L"ow")==L"ơ" && spell(L"aw")==L"ă");
    vInputType=1; CHECK(spell(L"a1")==L"á"); CHECK(spell(L"d9")==L"đ");
    vInputType=2; CHECK(spell(L"w")==L"w"); CHECK(spell(L"oo")==L"ô");
    vInputType=0;
    for (auto sample:vector<pair<wstring,wstring>>{
        {L"dd",L"đ"},{L"DDD",L"DD"},{L"dDd",L"dd"},{L"dddc",L"ddc"},
        {L"addd",L"add"},{L"adddition",L"addition"},{L"dddvt",L"ddvt"},
        {L"aa",L"â"},{L"ee",L"ê"},{L"oo",L"ô"},{L"aaa",L"aa"},
        {L"eee",L"ee"},{L"ooo",L"oo"},{L"boook",L"book"},{L"freee",L"free"},
        {L"ww",L"w"},{L"Ww",L"W"},{L"wword",L"word"},{L"ww\bW",L"Ư"},
        {L"awss",L"ăs"},{L"owff",L"ơf"},{L"aasS",L"âS"},{L"thw",L"thư"},
        {L"dduowngf",L"đường"},{L"ddwngf",L"đừng"},{L"UOW",L"ƯƠ"}
    }) for(bool end:{false,true}){
        if(spell(sample.first,end)!=sample.second) fprintf(stderr,"case %s\n",wideStringToUtf8(sample.first).c_str());
        CHECK(spell(sample.first,end)==sample.second);
    }
    for(wchar_t vowel:wstring(L"aeiouy"))for(wchar_t tone:wstring(L"sfrxj")){
        auto keys=wstring(1,vowel)+tone+tone;
        CHECK(spell(keys)==keys.substr(0,2));
        CHECK(spell(keys+L"\b")==wstring(1,vowel));
    }
    for(wchar_t c=L'a';c<=L'z';++c){
        wstring result=wstring(2,c);
        if(c==L'a')result=L"â";
        if(c==L'e')result=L"ê";
        if(c==L'o')result=L"ô";
        if(c==L'd')result=L"đ";
        if(c==L'w')result=L"w";
        CHECK(spell(wstring(2,c))==result);
    }
    printf("PASS %d checks\n",checks);
}
