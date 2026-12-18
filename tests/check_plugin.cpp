#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include "../src/resource.h"

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    HMODULE dll = LoadLibraryA(argv[1]);
    if (!dll) {
        std::fprintf(stderr, "LoadLibrary failed (%lu)\n", GetLastError());
        return 1;
    }
    using Link = HRESULT (WINAPI *)(void *);
    using Unlink = HRESULT (WINAPI *)();
    auto link = reinterpret_cast<Link>(GetProcAddress(dll, "V2Link"));
    auto unlink = reinterpret_cast<Unlink>(GetProcAddress(dll, "V2Unlink"));
    if (!link || !unlink || link(nullptr) != E_FAIL || unlink() != S_OK) {
        std::fputs("Kirikiri entry point check failed\n", stderr);
        return 1;
    }
    if (!FindResourceA(dll, MAKEINTRESOURCEA(IDD_VOLUME), MAKEINTRESOURCEA(5))) return 1;
    for (int id = IDB_BGM; id <= IDB_BGV; ++id) {
        if (!FindResourceA(dll, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(2))) return 1;
    }
    if (!FreeLibrary(dll)) return 1;
    std::printf("PASS. %zu-bit DLL, entry points, dialog and all five banners.\n", 8 * sizeof(void *));
}
