#pragma once

// OpenRR looks for Present with a swapchain of its own (window class openrr_present_probe_wnd), made from a thread of its
// own while the game starts. With Streamline in the game that swapchain goes through Streamline, which starts all its plugins
// with the first one it sees and has nothing against two at once: when the game was creating its own at that moment the
// plugins were started twice in parallel, and the game closed (seen with XeMFG XMX already chosen: its load, most of a
// second, puts both at the same moment). The thread waits at its window until the game has its swapchain

#include <pch.h>
#include <Logger.h>
#include <State.h>
#include <proxies/KernelBase_Proxy.h>
#include <detours/detours.h>

namespace IlionOpenRrProbe
{
inline decltype(&CreateWindowExW) o_CreateWindowExW = nullptr;
inline HMODULE openRr = nullptr;

// Only OpenRR's own thread: nobody else can be left waiting here
inline bool OnItsThread()
{
    using PFN_NtQueryInformationThread = LONG(NTAPI*)(HANDLE, int, PVOID, ULONG, PULONG);
    static const auto query = (PFN_NtQueryInformationThread) KernelBaseProxy::GetProcAddress_()(
        GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    constexpr int ThreadQuerySetWin32StartAddress = 9;
    void* start = nullptr;
    HMODULE owner = nullptr;
    return query != nullptr &&
           query(GetCurrentThread(), ThreadQuerySetWin32StartAddress, &start, sizeof(start), nullptr) >= 0 &&
           GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              static_cast<LPCWSTR>(start), &owner) &&
           owner == openRr;
}

inline HWND WINAPI hkCreateWindowExW(DWORD exStyle, LPCWSTR className, LPCWSTR name, DWORD style, int x, int y, int w,
                                     int h, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param)
{
    auto& state = State::Instance();
    if (!IS_INTRESOURCE(className) && wcscmp(className, L"openrr_present_probe_wnd") == 0 &&
        state.currentSwapchain == nullptr && GetModuleHandleW(L"sl.interposer.dll") != nullptr && OnItsThread())
    {
        const ULONGLONG begin = GetTickCount64();
        while (state.currentSwapchain == nullptr && GetTickCount64() - begin < 60000)
            Sleep(50);

        // Streamline still has its part to do after the swapchain is made
        Sleep(500);
        LOG_INFO("OpenRR's test swapchain waited {} ms for the game's", GetTickCount64() - begin);
    }

    return o_CreateWindowExW(exStyle, className, name, style, x, y, w, h, parent, menu, instance, param);
}

inline BOOL CALLBACK PatchImport(PVOID patched, DWORD, LPCSTR name, PVOID* slot)
{
    DWORD protection = 0;
    if (name == nullptr || slot == nullptr || strcmp(name, "CreateWindowExW") != 0 ||
        *slot == reinterpret_cast<PVOID>(&hkCreateWindowExW) ||
        !VirtualProtect(slot, sizeof(PVOID), PAGE_READWRITE, &protection))
        return TRUE;

    o_CreateWindowExW = reinterpret_cast<decltype(&CreateWindowExW)>(*slot);
    *slot = reinterpret_cast<PVOID>(&hkCreateWindowExW);
    VirtualProtect(slot, sizeof(PVOID), protection, &protection);
    *static_cast<bool*>(patched) = true;
    return TRUE;
}

// Right after OpenRR's load
inline void Install(HMODULE module)
{
    if (module == nullptr || openRr != nullptr)
        return;

    openRr = module;
    bool patched = false;
    DetourEnumerateImportsEx(module, &patched, nullptr, PatchImport);
    if (!patched)
        LOG_WARN("OpenRR: its test swapchain can't be made to wait for the game's");
}
} // namespace IlionOpenRrProbe
