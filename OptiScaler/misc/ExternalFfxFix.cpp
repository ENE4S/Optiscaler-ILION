#include "pch.h"
#include "ExternalFfxFix.h"

#include <include/detours/detours.h>
#include <ffx_framegeneration.h>

#include <atomic>
#include <filesystem>

namespace
{
using PFN_GetProcAddress = FARPROC(WINAPI*)(HMODULE, LPCSTR);
using PFN_Configure = ffxReturnCode_t (*)(ffxContext*, const ffxConfigureDescHeader*);

PFN_GetProcAddress o_getProcAddress = nullptr;
std::atomic<PFN_Configure> o_configure = nullptr;
std::string _name;
std::wstring _ffxDll;

ffxReturnCode_t hkConfigure(ffxContext* context, const ffxConfigureDescHeader* header)
{
    const auto configure = o_configure.load();

    // Only on its own: a chained configuration is passed as it is
    if (header == nullptr || header->type != FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION)
        return configure(context, header);

    const auto desc = reinterpret_cast<const ffxConfigureDescFrameGeneration*>(header);
    if (desc->swapChain != nullptr)
        return configure(context, header);

    auto fixed = *desc;
    fixed.flags |= FFX_FRAMEGENERATION_FLAG_NO_SWAPCHAIN_CONTEXT_NOTIFY;
    const auto result = configure(context, &fixed.header);

    // The first one and each change, it runs every frame
    static std::atomic<int64_t> last = -1;
    if (last.exchange(result) != result)
    {
        if (result == FFX_API_RETURN_OK)
            LOG_INFO("Custom DLSSG {}: AMD's library accepts its configuration without a swapchain", _name);
        else
            LOG_ERROR("Custom DLSSG {}: AMD's library refuses its configuration ({}), it will repeat frames", _name,
                      (uint32_t) result);
    }

    return result;
}

FARPROC WINAPI hkGetProcAddress(HMODULE module, LPCSTR name)
{
    const auto address = o_getProcAddress(module, name);

    // By ordinal the name is a number
    if (address == nullptr || reinterpret_cast<ULONG_PTR>(name) <= 0xFFFF || strcmp(name, "ffxConfigure") != 0)
        return address;

    wchar_t path[MAX_PATH] {};
    if (GetModuleFileNameW(module, path, MAX_PATH) == 0 ||
        _wcsicmp(std::filesystem::path(path).filename().c_str(), _ffxDll.c_str()) != 0)
        return address;

    LOG_INFO("Custom DLSSG {}: ffxConfigure of {} completed by ILION", _name, wstring_to_string(_ffxDll));
    o_configure = reinterpret_cast<PFN_Configure>(address);
    return reinterpret_cast<FARPROC>(&hkConfigure);
}

BOOL CALLBACK PatchImport(PVOID patched, DWORD, LPCSTR name, PVOID* slot)
{
    if (name == nullptr || slot == nullptr || strcmp(name, "GetProcAddress") != 0)
        return TRUE;

    DWORD protection = 0;
    if (*slot == reinterpret_cast<PVOID>(&hkGetProcAddress) ||
        !VirtualProtect(slot, sizeof(PVOID), PAGE_READWRITE, &protection))
        return TRUE;

    o_getProcAddress = reinterpret_cast<PFN_GetProcAddress>(*slot);
    *slot = reinterpret_cast<PVOID>(&hkGetProcAddress);
    VirtualProtect(slot, sizeof(PVOID), protection, &protection);
    *static_cast<bool*>(patched) = true;
    return TRUE;
}
} // namespace

bool ExternalFfxFix::Install(HMODULE provider, const std::string& name, const std::string& ffxDll)
{
    static std::mutex mutex;
    static HMODULE installed = nullptr;
    std::scoped_lock lock(mutex);

    // It stays for as long as the dll does. One provider at a time has it, which is all there is today
    if (provider == nullptr || installed == provider)
        return installed == provider && provider != nullptr;
    if (installed != nullptr)
    {
        LOG_WARN("Custom DLSSG {}: the FFX fix is already in use by {}", name, _name);
        return false;
    }

    _name = name;
    _ffxDll = string_to_wstring(ffxDll);

    bool patched = false;
    DetourEnumerateImportsEx(provider, &patched, nullptr, PatchImport);

    if (patched)
        installed = provider;
    else
        LOG_ERROR("Custom DLSSG {}: the FFX fix couldn't be put in place, it will repeat frames", name);

    return patched;
}
