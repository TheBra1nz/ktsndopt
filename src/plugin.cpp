#include "tp_stub.h"
#include "settings.h"
#include <new>

#ifdef _WIN32
#include <type_traits>
#if !defined(_M_IX86) && !defined(_M_X64) && !defined(__i386__) && !defined(__x86_64__)
#error ktsndopt supports Windows x86 and x64.
#endif
static_assert(sizeof(tjs_char) == 2 && sizeof(tTJSVariant) == 2 * sizeof(void *) + 4,
              "Unexpected Kirikiri Z variant layout");
#if !defined(_WIN64)
// On Win32, TJS virtual calls use cdecl while the DLL entry points use stdcall.
using QueryNames = bool (__cdecl iTVPFunctionExporter::*)(const tjs_char **, void **, tjs_uint);
static_assert(std::is_same_v<decltype(&iTVPFunctionExporter::QueryFunctions), QueryNames>,
              "Use the MSVC x86 TJS calling convention");
static_assert(std::is_same_v<decltype(&iTJSDispatch2::AddRef), tjs_uint (__cdecl iTJSDispatch2::*)()>);
#endif
// The module definition file keeps the export names undecorated on Win32.
#define PLUGIN_ENTRY extern "C" HRESULT STDCALL
#else
#define PLUGIN_ENTRY extern "C" HRESULT
#endif

namespace {
using namespace soundopt;
enum Method { Init, GetState, Final, Count };
const tjs_char *const names[Count] = {
    TJS_W("ktSndOptDlg_Init"), TJS_W("ktSndOptDlg_GetState"), TJS_W("ktSndOptDlg_Final")
};

struct Session {
    tjs_uint8 bytes[stateSize]{};
    bool modal = false;
    void clear() { for (auto &b : bytes) b = 0; }
} session;

struct Function final : tTJSDispatch {
    explicit Function(Method m) : method(m) {}
    tjs_uint refs() { return GetRefCount(); }
    tjs_error TJS_INTF_METHOD FuncCall(tjs_uint32, const tjs_char *member,
        tjs_uint32 *, tTJSVariant *result, tjs_int n, tTJSVariant **params,
        iTJSDispatch2 *) override {
        if (member) return TJS_E_MEMBERNOTFOUND;
        if (method == GetState) {
            if (result) *result = tTJSVariant(session.bytes, stateSize);
            return TJS_S_OK;
        }
        if (method == Final) {
            if (!session.modal) session.clear();
            if (result) result->Clear();
            return TJS_S_OK;
        }
        if (n < arguments) return TJS_E_BADPARAMCOUNT;
        if (!params) return TJS_E_INVALIDPARAM;
        if (session.modal) {
            if (result) *result = static_cast<tjs_int32>(-1);
            return TJS_S_OK;
        }
        int values[arguments];
        for (int i = 0; i < arguments; ++i) {
            if (!params[i]) return TJS_E_INVALIDPARAM;
            const tTJSVariant &v = *params[i];
            values[i] = (i % 4 < 2) ? static_cast<bool>(v) : static_cast<tjs_int>(v);
        }
        Settings current{};
        current.read(values);
        session.clear();
        session.modal = true;
        const int rc = showDialog(current);
        session.modal = false;
        if (rc == 1) current.write(session.bytes);
        if (result) *result = static_cast<tjs_int32>(rc);
        return TJS_S_OK;
    }
    Method method;
};

Function *functions[Count]{};
bool linked = false;

bool ownsSlot(iTJSDispatch2 *global, int i) {
    if (!global || !functions[i]) return false;
    tTJSVariant v;
    return TJS_SUCCEEDED(global->PropGet(TJS_IGNOREPROP | TJS_MEMBERMUSTEXIST,
               names[i], nullptr, &v, global)) &&
           v.Type() == tvtObject && v.AsObjectNoAddRef() == functions[i];
}

// Keep one private reference per method. Only delete properties still pointing
// to our dispatch objects. Refuse unload if the script retained another copy.
bool detach(iTJSDispatch2 *global) {
    bool ours[Count]{};
    for (int i = 0; i < Count; ++i) {
        if (!functions[i]) continue;
        ours[i] = ownsSlot(global, i);
        if (functions[i]->refs() > (ours[i] ? 2u : 1u)) return false;
    }
    for (int i = 0; i < Count; ++i) {
        if (ours[i] && TJS_FAILED(global->DeleteMember(0, names[i], nullptr, global)))
            return false;
    }
    for (auto &f : functions) if (f && f->refs() != 1) return false;
    for (auto &f : functions) {
        if (f) f->Release();
        f = nullptr;
    }
    session.clear();
    linked = false;
    TVPUninitImportStub();
    return true;
}

bool install(iTJSDispatch2 *global) {
    for (auto name : names) {
        tTJSVariant existing;
        const auto status = global->PropGet(TJS_IGNOREPROP | TJS_MEMBERMUSTEXIST,
                                             name, nullptr, &existing, global);
        // A script may have declared the name without assigning a value.
        if (status == TJS_E_MEMBERNOTFOUND) continue;
        if (TJS_FAILED(status) || existing.Type() != tvtVoid) return false;
    }
    for (int i = 0; i < Count; ++i) {
        functions[i] = new (std::nothrow) Function(static_cast<Method>(i));
        if (!functions[i]) return false;
        tTJSVariant method(static_cast<iTJSDispatch2 *>(functions[i]));
        if (TJS_FAILED(global->PropSet(TJS_MEMBERENSURE | TJS_IGNOREPROP,
                names[i], nullptr, &method, global))) return false;
    }
    return true;
}
}

PLUGIN_ENTRY V2Link(iTVPFunctionExporter *exporter) {
    if (!exporter || linked || !TVPInitImportStub(exporter)) return E_FAIL;
    iTJSDispatch2 *global = TVPGetScriptDispatch();
    if (!global) {
        TVPUninitImportStub();
        return E_FAIL;
    }
    linked = true;
    const bool ok = install(global);
    if (!ok) detach(global);
    global->Release();
    return ok ? S_OK : E_FAIL;
}

PLUGIN_ENTRY V2Unlink() {
    if (!linked) return S_OK;
    if (session.modal) return E_FAIL;
    iTJSDispatch2 *global = TVPGetScriptDispatch();
    const bool ok = detach(global);
    if (global) global->Release();
    return ok ? S_OK : E_FAIL;
}
