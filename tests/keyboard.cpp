#include "keyboard/held.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(x) do {if (!(x)) {std::fprintf(stderr, "Failed %d: %s\n", __LINE__, #x); return 1;}} while(0)
int main() {
    unsigned char device[0x265]{};
    auto current = device + 0x64;
    auto next = device + 0x164;
    unsigned cases=0, fixed=0;
    for (unsigned start : {0u,1u}) for (unsigned n=0;n<=8;++n) {
        for (unsigned bits=0;bits<(1u<<n);++bits) {
            unsigned v=start, down=start;
            for (unsigned i=0;i<n;++i) {
                down=(bits>>i)&1;
                v=down ? v|3 : 4;
            }
            ++cases;
            const unsigned original=(v&4) ? 0 : v&1;
            fixed+=original!=down;
            for (unsigned i=0;i<256;++i) {
                current[i]=static_cast<unsigned char>(v);
                next[i]=static_cast<unsigned char>(original);
            }
            Input::Keyboard::carry(device,0);
            for (unsigned i=0;i<256;++i) CHECK(current[i]==v && next[i]==down);
        }
    }
    CHECK(cases==1022 && fixed==494);
    current[0]=7;
    next[0]=0;
    Input::Keyboard::carry(device,1);
    CHECK(!next[0]);
    device[0x264]=1;
    Input::Keyboard::carry(device,0);
    CHECK(!next[0]);
    device[0x264]=0;
    for (unsigned char v : {1,3,4,7}) {
        next[0]=v;
        Input::Keyboard::carry(device,0);
        CHECK(next[0]==v);
    }
    std::printf("%u sequences x 256 slots, %u corrected, 0 remaining\n",cases,fixed);
}
