// Exercise the same dialog procedure and resources on the native Windows message loop.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include "resource.h"
#include "settings.h"

namespace {
bool accept;
bool handled;
bool valid;

BOOL CALLBACK drive(HWND dialog, LPARAM) {
    if (!GetDlgItem(dialog, ID_VOLUME) || !GetDlgItem(dialog, ID_BGM)) return TRUE;
    handled = true;
    valid = IsDlgButtonChecked(dialog, ID_VOICE) == BST_CHECKED;
    SendDlgItemMessageW(dialog, ID_BGM, BM_CLICK, 0, 0);
    valid &= IsDlgButtonChecked(dialog, ID_BGM) == BST_CHECKED;
    valid &= SendDlgItemMessageW(dialog, ID_VOLUME, TBM_GETPOS, 0, 0) == 17;
    SendDlgItemMessageW(dialog, ID_RESET_VOL, BM_CLICK, 0, 0);
    valid &= SendDlgItemMessageW(dialog, ID_VOLUME, TBM_GETPOS, 0, 0) == 15;
    HWND slider = GetDlgItem(dialog, ID_DUCK_VOLUME);
    SendDlgItemMessageW(dialog, ID_RESET_DUCK, BM_CLICK, 0, 0);
    valid &= SendMessageW(slider, TBM_GETPOS, 0, 0) == 10;
    SendMessageW(slider, TBM_SETPOS, TRUE, 8);
    SendMessageW(dialog, WM_HSCROLL, TB_THUMBPOSITION, reinterpret_cast<LPARAM>(slider));
    SendDlgItemMessageW(dialog, ID_DUCK, BM_CLICK, 0, 0);
    valid &= !IsWindowEnabled(slider);
    if (accept) SendDlgItemMessageW(dialog, IDOK, BM_CLICK, 0, 0);
    else SendMessageW(dialog, WM_CLOSE, 0, 0);
    return FALSE;
}

void CALLBACK tick(HWND, UINT, UINT_PTR, DWORD) {
    if (!handled) EnumThreadWindows(GetCurrentThreadId(), drive, 0);
}

bool run(bool ok) {
    soundopt::Settings s{};
    s.items[0] = {true, true, 17, 15, true, true, 6, 10};
    s.items[3] = {true, true, 19, 17, false, false, 0, 0};
    accept = ok;
    handled = valid = false;
    const UINT_PTR timer = SetTimer(nullptr, 0, 80, tick);
    if (!timer) return false;
    int result = soundopt::showDialog(s);
    KillTimer(nullptr, timer);
    return handled && valid && result == (ok ? 1 : 0) &&
           s.items[0].volume == 15 && !s.items[0].duck && s.items[0].duckVolume == 8;
}
}

int main() {
    if (!run(true) || !run(false)) {
        std::fputs("Win32 dialog interaction failed\n", stderr);
        return 1;
    }
    std::puts("PASS. Page selection, reset, ducking, OK and close.");
}
