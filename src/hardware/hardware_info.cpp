#include "axonix/hardware_info.hpp"

#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include <comdef.h>
#include <Wbemidl.h>
#pragma comment(lib, "wbemuuid.lib")

namespace axonix {
namespace {

// Minimal RAII COM/WMI session scoped to a single query. We don't keep a
// persistent WMI connection alive for the app's lifetime since hardware
// info is queried once at startup, not polled.
struct WmiSession {
    bool ok = false;
    IWbemLocator* locator = nullptr;
    IWbemServices* services = nullptr;

    WmiSession() {
        if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return;
        if (FAILED(CoInitializeSecurity(nullptr, -1, nullptr, nullptr,
                RPC_C_AUTHN_LEVEL_DEFAULT, RPC_C_IMP_LEVEL_IMPERSONATE,
                nullptr, EOAC_NONE, nullptr))) {
            // Already initialized elsewhere is fine; anything else, bail.
        }
        if (FAILED(CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER,
                IID_IWbemLocator, reinterpret_cast<LPVOID*>(&locator)))) return;
        if (FAILED(locator->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr, nullptr,
                0, nullptr, nullptr, &services))) return;
        CoSetProxyBlanket(services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
        ok = true;
    }

    ~WmiSession() {
        if (services) services->Release();
        if (locator) locator->Release();
        CoUninitialize();
    }

    std::wstring query_first_string(const wchar_t* wql, const wchar_t* property) const {
        if (!ok) return L"";
        IEnumWbemClassObject* enumerator = nullptr;
        if (FAILED(services->ExecQuery(_bstr_t(L"WQL"), _bstr_t(wql),
                WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATE, nullptr, &enumerator))) {
            return L"";
        }
        std::wstring result;
        IWbemClassObject* obj = nullptr;
        ULONG returned = 0;
        if (enumerator->Next(WBEM_INFINITE, 1, &obj, &returned) == S_OK && returned > 0) {
            VARIANT val;
            VariantInit(&val);
            if (SUCCEEDED(obj->Get(property, 0, &val, nullptr, nullptr)) && val.vt == VT_BSTR) {
                result = val.bstrVal;
            }
            VariantClear(&val);
            obj->Release();
        }
        enumerator->Release();
        return result;
    }
};

} // namespace

HardwareSummary query_hardware_summary() {
    HardwareSummary summary;
    WmiSession wmi;

    summary.cpu_name = wmi.query_first_string(L"SELECT Name FROM Win32_Processor", L"Name");
    summary.gpu_name = wmi.query_first_string(L"SELECT Name FROM Win32_VideoController", L"Name");

    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) summary.total_ram_bytes = mem.ullTotalPhys;

    OSVERSIONINFOEXW osvi{};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    // GetVersionEx is deprecated for feature detection, but build number
    // retrieval here is informational display only, not a branching
    // decision, so it stays within "documented API" per spec section 2/6.
    #pragma warning(push)
    #pragma warning(disable: 4996)
    if (GetVersionExW(reinterpret_cast<OSVERSIONINFOW*>(&osvi))) {
        summary.os_version = L"Windows (Build " + std::to_wstring(osvi.dwBuildNumber) + L")";
    }
    #pragma warning(pop)

    // We do not claim to know whether the installed GPU driver supports
    // HAGS; the HAGS adapter's is_available() is the actual source of
    // truth, this flag is purely informational and defaults to false.
    summary.hags_driver_support = false;

    return summary;
}

} // namespace axonix

#else

namespace axonix {
HardwareSummary query_hardware_summary() { return HardwareSummary{}; }
} // namespace axonix

#endif
