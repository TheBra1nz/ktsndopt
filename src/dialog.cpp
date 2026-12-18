#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <strsafe.h>
#include <initializer_list>
#include "resource.h"
#include "settings.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace soundopt {
namespace {
HINSTANCE module() { return reinterpret_cast<HINSTANCE>(&__ImageBase); }
constexpr const wchar_t *titles[] = {
    L"BGM", L"SFX", L"ambience", L"voice", L"background voice"
};
static_assert(sizeof(titles) / sizeof(*titles) == channels);

struct Dialog {
    Settings &settings;
    HWND win{};
    int page{-1};
    HBITMAP banner{};

    HWND control(int id) const { return GetDlgItem(win, id); }
    void visible(int id, bool show) const { ShowWindow(control(id), show ? SW_SHOWNA : SW_HIDE); }
    void enable(int id, bool on) const { EnableWindow(control(id), on); }
    void check(int id, bool on) const {
        CheckDlgButton(win, id, on ? BST_CHECKED : BST_UNCHECKED);
    }
    bool checked(int id) const { return IsDlgButtonChecked(win, id) == BST_CHECKED; }
    void number(int id, int pos) const {
        wchar_t text[12];
        StringCchPrintfW(text, 12, L"%d%%", pos * 5);
        SetDlgItemTextW(win, id, text);
    }
    void track(int id, int valueId, int pos) const {
        SendDlgItemMessageW(win, id, TBM_SETPOS, TRUE, pos);
        number(valueId, pos);
    }

    void updateEnabled() const {
        const Channel &c = settings.items[page];
        for (int id = ID_VOL_LABEL; id <= ID_RESET_VOL; ++id) enable(id, c.enabled);
        enable(ID_DUCK, c.enabled && c.showDuck);
        for (int id = ID_DUCK_LABEL; id <= ID_RESET_DUCK; ++id)
            enable(id, c.enabled && c.showDuck && c.duck);
    }

    void paintBanner(const DRAWITEMSTRUCT &draw) const {
        const RECT &r = draw.rcItem;
        FillRect(draw.hDC, &r, GetSysColorBrush(COLOR_WINDOW));
        if (!banner) return;
        if (HDC src = CreateCompatibleDC(draw.hDC)) {
            HGDIOBJ old = SelectObject(src, banner);
            int prev = SetStretchBltMode(draw.hDC, HALFTONE);
            POINT origin{};
            SetBrushOrgEx(draw.hDC, 0, 0, &origin);
            StretchBlt(draw.hDC, r.left, r.top, r.right-r.left, r.bottom-r.top,
                       src, 0, 0, 480, 49, SRCCOPY);
            SetBrushOrgEx(draw.hDC, origin.x, origin.y, nullptr);
            SetStretchBltMode(draw.hDC, prev);
            SelectObject(src, old);
            DeleteDC(src);
        }
    }

    void select(int index) {
        if (index < 0 || index >= channels || !settings.items[index].available) return;
        page = index;
        const Channel &c = settings.items[page];
        CheckRadioButton(win, ID_BGM, ID_BGV, ID_BGM + page);
        if (banner) DeleteObject(banner);
        banner = LoadBitmapW(module(), MAKEINTRESOURCEW(IDB_BGM + page));
        InvalidateRect(control(ID_BANNER), nullptr, TRUE);
        wchar_t label[96];
        StringCchPrintfW(label, 96, L"En&able %ls", titles[page]);
        SetDlgItemTextW(win, ID_ENABLE, label);
        StringCchPrintfW(label, 96, L"During voice, set %ls to", titles[page]);
        SetDlgItemTextW(win, ID_DUCK_LABEL, label);
        check(ID_ENABLE, c.enabled);
        check(ID_DUCK, c.duck);
        track(ID_VOLUME, ID_VOL_VALUE, c.volume);
        track(ID_DUCK_VOLUME, ID_DUCK_VALUE, c.duckVolume);
        for (int id = ID_DUCK; id <= ID_DIVIDER; ++id) visible(id, c.showDuck);
        updateEnabled();
    }

    void init(HWND window) {
        win = window;
        for (int id : {ID_VOLUME, ID_DUCK_VOLUME}) {
            SendDlgItemMessageW(win, id, TBM_SETRANGE, TRUE, MAKELPARAM(0, 20));
            SendDlgItemMessageW(win, id, TBM_SETTICFREQ, 1, 0);
            SendDlgItemMessageW(win, id, TBM_SETPAGESIZE, 0, 2);
        }
        int total = 0;
        for (const auto &c : settings.items) if (c.available) ++total;
        int shown = 0;
        const int first = settings.firstPage();
        for (int i = 0; i < channels; ++i) {
            const int id = ID_BGM + i;
            if (!settings.items[i].available) {
                visible(id, false);
                enable(id, false);
                continue;
            }
            // Reflow the five radio buttons so an omitted channel leaves no gap.
            RECT r{10 + 262 * shown / total, 34, 8 + 262 * (shown + 1) / total, 51};
            MapDialogRect(win, &r);
            SetWindowPos(control(id), nullptr, r.left, r.top, r.right-r.left,
                         r.bottom-r.top, SWP_NOZORDER | SWP_NOACTIVATE);
            ++shown;
        }
        if (first < 0) {
            for (int id = ID_ENABLE; id <= ID_DIVIDER; ++id) visible(id, false);
            visible(ID_EMPTY, true);
        } else {
            select(first);
        }
    }

    void slider(HWND source) {
        if (page < 0) return;
        Channel &c = settings.items[page];
        if (source == control(ID_VOLUME)) {
            c.volume = static_cast<int>(SendMessageW(source, TBM_GETPOS, 0, 0));
            number(ID_VOL_VALUE, c.volume);
        } else if (source == control(ID_DUCK_VOLUME)) {
            c.duckVolume = static_cast<int>(SendMessageW(source, TBM_GETPOS, 0, 0));
            number(ID_DUCK_VALUE, c.duckVolume);
        }
    }

    bool command(int id) {
        if (id == IDOK || id == IDCANCEL) {
            EndDialog(win, id);
            return true;
        }
        if (id >= ID_BGM && id <= ID_BGV) {
            select(id - ID_BGM);
            return true;
        }
        if (page < 0) return false;
        Channel &c = settings.items[page];
        switch (id) {
        case ID_ENABLE: c.enabled = checked(id); updateEnabled(); break;
        case ID_DUCK: c.duck = checked(id); updateEnabled(); break;
        case ID_RESET_VOL:
            c.volume = c.defaultVolume;
            track(ID_VOLUME, ID_VOL_VALUE, c.volume);
            break;
        case ID_RESET_DUCK:
            c.duckVolume = c.defaultDuckVolume;
            track(ID_DUCK_VOLUME, ID_DUCK_VALUE, c.duckVolume);
            break;
        default: return false;
        }
        return true;
    }

    static INT_PTR CALLBACK proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_INITDIALOG) {
            auto *self = reinterpret_cast<Dialog *>(lp);
            SetWindowLongPtrW(window, DWLP_USER, lp);
            self->init(window);
            SetFocus(self->control(self->page < 0 ? IDOK : ID_BGM + self->page));
            return FALSE;
        }
        auto *self = reinterpret_cast<Dialog *>(GetWindowLongPtrW(window, DWLP_USER));
        if (!self) return FALSE;
        switch (msg) {
        case WM_COMMAND:
            return HIWORD(wp) == BN_CLICKED && self->command(LOWORD(wp));
        case WM_HSCROLL:
            self->slider(reinterpret_cast<HWND>(lp));
            return TRUE;
        case WM_DRAWITEM:
            if (wp != ID_BANNER || !lp) return FALSE;
            self->paintBanner(*reinterpret_cast<const DRAWITEMSTRUCT *>(lp));
            return TRUE;
        case WM_CLOSE:
            EndDialog(window, IDCANCEL);
            return TRUE;
        case WM_NCDESTROY:
            SetWindowLongPtrW(window, DWLP_USER, 0);
            break;
        }
        return FALSE;
    }
};
}

int showDialog(Settings &settings) {
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_BAR_CLASSES};
    if (!InitCommonControlsEx(&icc)) return -1;
    Dialog d{settings};
    HWND owner = GetActiveWindow();
    if (owner) owner = GetAncestor(owner, GA_ROOT);
    const INT_PTR rc = DialogBoxParamW(module(), MAKEINTRESOURCEW(IDD_VOLUME),
                                      owner, Dialog::proc, reinterpret_cast<LPARAM>(&d));
    if (d.banner) DeleteObject(d.banner);
    return rc == IDOK ? 1 : rc == IDCANCEL ? 0 : -1;
}
}
