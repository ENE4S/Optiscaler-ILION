#pragma once
#include "SysUtils.h"
#include "detours/detours.h"

#include <proxies/KernelBase_Proxy.h>

#include <mutex>
#include <vector>

#include <SetupAPI.h>
#include <cfgmgr32.h>

// ILION 1.5.6 Beta 13: Steam's overlay hides the controllers Steam Input drives from the game's device lists. It notes
// what to hide under the list's handle (HDEVINFO) and keeps the note when the list is destroyed. Windows gives the
// same handle to the next list: when that one is the display adapters', the controllers' note is applied to it and
// adapters go missing. AMD's Vulkan driver, which finds the GPU in that list, then answers VK_ERROR_UNKNOWN to
// vkCreateInstance (ANR FG in Cyberpunk, 2026-12-23; reproduced with GameOverlayRenderer64.dll itself).
// A list of display adapters is compared with the configuration manager's, which the overlay doesn't filter, and asked
// for again under another handle while it falls short. Nothing of Steam's is changed
class SetupApiHooks
{
    using PFN_ClassDevsA = decltype(&SetupDiGetClassDevsA);
    using PFN_ClassDevsW = decltype(&SetupDiGetClassDevsW);

    inline static PFN_ClassDevsA o_ClassDevsA = nullptr;
    inline static PFN_ClassDevsW o_ClassDevsW = nullptr;
    inline static decltype(&SetupDiEnumDeviceInterfaces) enumInterfaces = nullptr;
    inline static decltype(&SetupDiDestroyDeviceInfoList) destroyList = nullptr;
    inline static decltype(&CM_Get_Device_Interface_List_SizeW) listSize = nullptr;
    inline static decltype(&CM_Get_Device_Interface_ListW) getList = nullptr;

    // GUID_DISPLAY_DEVICE_ARRIVAL, the one AMD's Vulkan driver asks for
    inline static constexpr GUID DisplayAdapters = {
        0x1ca05180, 0xa699, 0x450a, { 0x9a, 0x0c, 0xde, 0x4f, 0xbe, 0x3d, 0xdd, 0x89 }
    };
    // The other display adapter interface class
    inline static constexpr GUID DisplayAdapterInterface = {
        0x5b45201d, 0xf2f2, 0x4f3b, { 0x85, 0xbb, 0x30, 0xff, 0x1f, 0x95, 0x35, 0x99 }
    };

    // -1: unknown
    static int PresentInterfaces(const GUID* guid)
    {
        for (int attempt = 0; attempt < 3; attempt++)
        {
            ULONG size = 0;
            if (listSize(&size, const_cast<GUID*>(guid), nullptr, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS)
                return -1;

            std::vector<wchar_t> names(size + 2, L'\0');
            const auto result =
                getList(const_cast<GUID*>(guid), nullptr, names.data(), size, CM_GET_DEVICE_INTERFACE_LIST_PRESENT);
            if (result == CR_BUFFER_SMALL)
                continue;
            if (result != CR_SUCCESS)
                return -1;

            int count = 0;
            for (const wchar_t* name = names.data(); *name != L'\0'; name += wcslen(name) + 1)
                count++;
            return count;
        }
        return -1;
    }

    static int ListedInterfaces(HDEVINFO list, const GUID* guid)
    {
        int count = 0;
        SP_DEVICE_INTERFACE_DATA data { .cbSize = sizeof(SP_DEVICE_INTERFACE_DATA) };
        while (count < 256 && enumInterfaces(list, nullptr, guid, count, &data))
            count++;
        return count;
    }

    template <typename Get> static HDEVINFO WholeList(const GUID* guid, DWORD flags, bool all, Get get)
    {
        HDEVINFO list = get();

        // AMD's driver adds DIGCF_PROFILE (the current hardware profile): the same devices
        constexpr DWORD wanted = DIGCF_PRESENT | DIGCF_DEVICEINTERFACE;
        if (list == INVALID_HANDLE_VALUE || guid == nullptr || !all || (flags & ~DIGCF_PROFILE) != wanted ||
            (!IsEqualGUID(*guid, DisplayAdapterInterface) && !IsEqualGUID(*guid, DisplayAdapters)))
            return list;

        const auto error = GetLastError();
        const int present = PresentInterfaces(guid);
        int listed = ListedInterfaces(list, guid);
        const int first = listed;

        // The short ones stay open meanwhile, so that each new list gets another handle. A game that looks for
        // controllers all along leaves many handles noted; a try takes well under 0.1 ms
        std::vector<HDEVINFO> shortLists;
        while (present > 0 && listed < present && shortLists.size() < 4096)
        {
            const auto next = get();
            if (next == INVALID_HANDLE_VALUE)
                break;
            shortLists.push_back(list);
            list = next;
            listed = ListedInterfaces(list, guid);
        }

        for (auto old : shortLists)
            destroyList(old);

        if (first < present)
            LOG_INFO("Display adapters: {} of {} listed (another module filters the list), {} after {} more tries",
                     first, present, listed, shortLists.size());

        SetLastError(error);
        return list;
    }

    static HDEVINFO WINAPI hkClassDevsA(const GUID* guid, PCSTR enumerator, HWND parent, DWORD flags)
    {
        return WholeList(guid, flags, enumerator == nullptr,
                         [&] { return o_ClassDevsA(guid, enumerator, parent, flags); });
    }

    static HDEVINFO WINAPI hkClassDevsW(const GUID* guid, PCWSTR enumerator, HWND parent, DWORD flags)
    {
        return WholeList(guid, flags, enumerator == nullptr,
                         [&] { return o_ClassDevsW(guid, enumerator, parent, flags); });
    }

  public:
    static void Hook()
    {
        static std::once_flag once;
        std::call_once(
            once,
            []
            {
                const auto setup = LoadLibraryExW(L"setupapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
                const auto config = LoadLibraryExW(L"cfgmgr32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
                if (setup == nullptr || config == nullptr)
                    return;

                const auto get = [](HMODULE module, const char* name, auto& target)
                {
                    target = reinterpret_cast<std::remove_reference_t<decltype(target)>>(
                        KernelBaseProxy::GetProcAddress_()(module, name));
                    return target != nullptr;
                };

                if (!get(setup, "SetupDiEnumDeviceInterfaces", enumInterfaces) ||
                    !get(setup, "SetupDiDestroyDeviceInfoList", destroyList) ||
                    !get(config, "CM_Get_Device_Interface_List_SizeW", listSize) ||
                    !get(config, "CM_Get_Device_Interface_ListW", getList) ||
                    !get(setup, "SetupDiGetClassDevsA", o_ClassDevsA) ||
                    !get(setup, "SetupDiGetClassDevsW", o_ClassDevsW))
                {
                    LOG_WARN("Display adapters: setupapi functions not found, the list isn't checked");
                    return;
                }

                DetourTransactionBegin();
                DetourUpdateThread(GetCurrentThread());
                DetourAttach(&(PVOID&) o_ClassDevsA, hkClassDevsA);
                DetourAttach(&(PVOID&) o_ClassDevsW, hkClassDevsW);
                const auto result = DetourTransactionCommit();
                LOG_INFO("Display adapters: lists checked for ANR FG: {}", result);
            });
    }
};
