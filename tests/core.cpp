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
    printf("PASS %d checks\n",checks);
}
