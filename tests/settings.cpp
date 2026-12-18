// Portable C++17 regression tests for the 40 arguments and the 20 output bytes.
#include "../src/settings.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <climits>
#include <cstdio>

int main() {
    using namespace soundopt;
    static_assert(arguments == 40 && stateSize == 20);
    static_assert(position(INT_MIN) == 0 && position(INT_MAX) == 20);
    for (int n = 0; n <= 100; ++n) assert(position(n) * 5 == n - n % 5);
    int values[arguments] = {
        1,1,87,75,1,1,33,25, 1,1,90,80,1,0,10,45, 1,0,43,50,1,1,22,15,
        1,1,98,85,0,0,0,0, 1,1,65,70,1,1,55,35
    };
    const unsigned char expected[stateSize] = {
        1,85,1,30, 1,90,0,10, 0,40,1,20, 1,95,0,0, 1,65,1,55
    };
    Settings s{};
    assert(s.firstPage() == -1);
    s.read(values);
    assert(s.firstPage() == 3);
    unsigned char bytes[stateSize]{};
    s.write(bytes);
    assert(std::memcmp(bytes, expected, stateSize) == 0);
    auto &bgm = s.items[0];
    bgm.volume = bgm.defaultVolume;
    bgm.duckVolume = bgm.defaultDuckVolume;
    s.write(bytes);
    assert(bytes[1] == 75 && bytes[3] == 25);
    // Save a custom level with ducking off, then reopen with the returned state.
    bgm.duckVolume = position(35);
    bgm.duck = false;
    s.write(bytes);
    assert(bytes[2] == 0 && bytes[3] == 35);
    assert(std::memcmp(bytes+4, expected+4, stateSize-4) == 0);
    values[5] = bytes[2];
    values[6] = bytes[3];
    s.read(values);
    assert(!bgm.duck && bgm.duckVolume == position(35));
    bgm.duck = true;
    s.write(bytes);
    assert(bytes[2] == 1 && bytes[3] == 35);
    for (int mask = 0; mask < (1<<channels); ++mask) {
        int first = -1;
        for (int i = channels-1; i >= 0; --i) {
            s.items[i].available = (mask & (1<<i)) != 0;
            if (s.items[i].available) first = i;
        }
        assert(s.firstPage() == ((mask & 8) ? 3 : first));
    }
    std::puts("PASS. Volume, ducking, channel order and page selection.");
}
