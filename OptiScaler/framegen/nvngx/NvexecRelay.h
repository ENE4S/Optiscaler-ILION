#pragma once
#include <d3d12.h>
#include <detours/detours.h>

#include <array>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <vector>

// ILION 1.5.6 Beta 11: NVIDIA FG Lite's executor (HelixSR's nvexec64.dll) patches D3D12's device and command list
// tables and keeps one "original" per function. When another module patched the same slot over it, patching again made
// that module its original while it was already the module's: each called the other until the stack ran out
// (NoExcuse-FG's CopyDescriptorsSimple, Cyberpunk, 2026-12-23, on going back to FG Lite). The executor gets a relay as
// its original instead. The relay calls what was in the slot; reached again on the same thread it calls what was there
// before that, and at the end D3D12's own function, so every module in the chain runs and no loop is possible.
// Nothing of HelixSR is changed on disk
namespace NvexecRelay
{
struct Table
{
    static constexpr int MaxUnder = 6;
    std::atomic<void**> vtable { nullptr };
    std::atomic<void*> pristine { nullptr };
    std::atomic<int> count { 0 };
    std::array<std::atomic<void*>, MaxUnder> under {}; // newest first
};

using Tables = std::array<Table, 8>;

inline Table* Find(Tables& tables, void** vtable)
{
    for (auto& table : tables)
    {
        auto known = table.vtable.load(std::memory_order_acquire);
        if (known == vtable)
            return &table;
        if (known == nullptr)
            break;
    }
    return nullptr;
}

// The function the slot has in its module's file: what it held before anything patched it
inline void* PristineSlot(void** slot)
{
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR) slot, &module) ||
        module == nullptr)
        return nullptr;

    wchar_t path[MAX_PATH] {};
    if (const auto length = GetModuleFileNameW(module, path, MAX_PATH); length == 0 || length == MAX_PATH)
        return nullptr;

    std::ifstream file(std::filesystem::path(path), std::ios::binary);
    IMAGE_DOS_HEADER dos {};
    IMAGE_NT_HEADERS64 nt {};
    if (!file.read((char*) &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE || !file.seekg(dos.e_lfanew) ||
        !file.read((char*) &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE)
        return nullptr;

    const uint64_t rva = (uint64_t) slot - (uint64_t) module;
    file.seekg((std::streamoff) dos.e_lfanew + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) +
               nt.FileHeader.SizeOfOptionalHeader);

    for (int i = 0; i < nt.FileHeader.NumberOfSections; i++)
    {
        IMAGE_SECTION_HEADER section {};
        if (!file.read((char*) &section, sizeof(section)))
            return nullptr;

        if (rva < section.VirtualAddress || rva + 8 > (uint64_t) section.VirtualAddress + section.SizeOfRawData)
            continue;

        uint64_t value = 0;
        if (!file.seekg((std::streamoff) (section.PointerToRawData + (rva - section.VirtualAddress))) ||
            !file.read((char*) &value, sizeof(value)))
            return nullptr;

        const uint64_t target = value - nt.OptionalHeader.ImageBase;
        return target != 0 && target < nt.OptionalHeader.SizeOfImage ? (char*) module + target : nullptr;
    }
    return nullptr;
}

struct SlotOps
{
    int index;
    void* relay;
    Tables* tables;
};

template <int Index, auto Method> struct Relay;

template <int Index, class C, class R, class... A, R (STDMETHODCALLTYPE C::*Method)(A...)> struct Relay<Index, Method>
{
    static inline Tables tables {};

    static R STDMETHODCALLTYPE Call(C* self, A... args)
    {
        static thread_local int depth = 0;

        struct Scope
        {
            Scope() { depth++; }
            ~Scope() { depth--; }
        };

        auto table = Find(tables, *(void***) self);
        if (table == nullptr)
            table = &tables[0];

        void* next = depth < table->count.load(std::memory_order_acquire) ? table->under[depth].load() : nullptr;
        if (next == nullptr)
            next = table->pristine.load();

        Scope scope;
        return ((R(STDMETHODCALLTYPE*)(C*, A...)) next)(self, args...);
    }

    static SlotOps Ops() { return { Index, (void*) &Call, &tables }; }
};

using Dev = ID3D12Device;
using List = ID3D12GraphicsCommandList;

inline const std::vector<SlotOps>& DeviceSlots()
{
    static const std::vector<SlotOps> slots {
        Relay<18, &Dev::CreateShaderResourceView>::Ops(), Relay<19, &Dev::CreateUnorderedAccessView>::Ops(),
        Relay<22, &Dev::CreateSampler>::Ops(),            Relay<24, &Dev::CopyDescriptorsSimple>::Ops(),
        Relay<27, &Dev::CreateCommittedResource>::Ops(),  Relay<29, &Dev::CreatePlacedResource>::Ops(),
    };
    return slots;
}

inline const std::vector<SlotOps>& ListSlots()
{
    static const std::vector<SlotOps> slots {
        Relay<9, &List::Close>::Ops(),
        Relay<12, &List::DrawInstanced>::Ops(),
        Relay<13, &List::DrawIndexedInstanced>::Ops(),
        Relay<14, &List::Dispatch>::Ops(),
        Relay<15, &List::CopyBufferRegion>::Ops(),
        Relay<16, &List::CopyTextureRegion>::Ops(),
        Relay<17, &List::CopyResource>::Ops(),
        Relay<18, &List::CopyTiles>::Ops(),
        Relay<19, &List::ResolveSubresource>::Ops(),
        Relay<26, &List::ResourceBarrier>::Ops(),
        Relay<28, &List::SetDescriptorHeaps>::Ops(),
        Relay<49, &List::ClearUnorderedAccessViewUint>::Ops(),
        Relay<50, &List::ClearUnorderedAccessViewFloat>::Ops(),
        Relay<51, &List::DiscardResource>::Ops(),
        Relay<59, &List::ExecuteIndirect>::Ops(),
    };
    return slots;
}

inline std::mutex lock;
inline HMODULE executor = nullptr;

inline bool FromExecutor(void* function)
{
    HMODULE module = nullptr;
    return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR) function, &module) &&
           module == executor;
}

inline bool WriteSlot(void** slot, void* value)
{
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    InterlockedExchangePointer(slot, value);
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

// Remembers what is in the slot as what the relay calls. False when the slot can't be relayed, it's left as it is
inline bool Remember(const SlotOps& ops, void** vtable, void* current)
{
    auto table = Find(*ops.tables, vtable);

    if (table == nullptr)
    {
        for (auto& candidate : *ops.tables)
        {
            if (candidate.vtable.load() == nullptr)
            {
                table = &candidate;
                break;
            }
        }

        auto pristine = table != nullptr ? PristineSlot(&vtable[ops.index]) : nullptr;
        if (pristine == nullptr)
            return false;

        table->pristine = pristine;
        table->vtable.store(vtable, std::memory_order_release);
    }

    // Nobody else in it anymore
    if (current == table->pristine.load())
    {
        table->count = 0;
        return true;
    }

    std::vector<void*> chain { current };
    for (int i = 0; i < table->count.load(); i++)
    {
        if (auto known = table->under[i].load(); known != current && chain.size() < Table::MaxUnder)
            chain.push_back(known);
    }

    for (size_t i = 0; i < chain.size(); i++)
        table->under[i] = chain[i];

    table->count.store((int) chain.size(), std::memory_order_release);
    return true;
}

template <typename Hook> auto Patch(void* object, const std::vector<SlotOps>& slots, Hook hook)
{
    struct Placed
    {
        void** slot;
        void* relay;
        void* before;
    };

    std::scoped_lock guard(lock);
    std::vector<Placed> placed;
    auto vtable = *(void***) object;

    for (const auto& ops : slots)
    {
        void** slot = &vtable[ops.index];
        void* current = *slot;

        if (current == ops.relay || FromExecutor(current) || !Remember(ops, vtable, current))
            continue;

        if (WriteSlot(slot, ops.relay))
            placed.push_back({ slot, ops.relay, current });
    }

    const auto result = hook();

    // Those the executor didn't patch go back to what they were
    int patched = 0;
    for (const auto& entry : placed)
    {
        if (*(void* volatile*) entry.slot == entry.relay)
            WriteSlot(entry.slot, entry.before);
        else
            patched++;
    }

    if (patched > 0)
        LOG_INFO("NVIDIA FG Lite: {} D3D12 functions of table {:X} relayed", patched, (size_t) vtable);

    return result;
}

using PFN_Hook = uint64_t (*)(void*, void*, void*, void*);
inline PFN_Hook o_hookDevice = nullptr;
inline PFN_Hook o_hookList = nullptr;

inline uint64_t HookDevice(void* device, void* b, void* c, void* d)
{
    if (device == nullptr)
        return o_hookDevice(device, b, c, d);
    return Patch(device, DeviceSlots(), [&] { return o_hookDevice(device, b, c, d); });
}

inline uint64_t HookList(void* list, void* b, void* c, void* d)
{
    if (list == nullptr)
        return o_hookList(list, b, c, d);

    // Asked with every frame: nothing to do while the executor's functions are in place, new ones it adds aside
    return Patch(list, ListSlots(), [&] { return o_hookList(list, b, c, d); });
}

inline void Install(HMODULE module)
{
    if (module == nullptr || executor != nullptr)
        return;

    o_hookDevice = (PFN_Hook) GetProcAddress(module, "nvexec_hook_device");
    o_hookList = (PFN_Hook) GetProcAddress(module, "nvexec_hook_list");

    if (o_hookDevice == nullptr || o_hookList == nullptr)
    {
        LOG_WARN("NVIDIA FG Lite: the executor has no nvexec_hook_device/nvexec_hook_list, its D3D12 hooks stay as they are");
        return;
    }

    executor = module;

    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(&(PVOID&) o_hookDevice, HookDevice);
    DetourAttach(&(PVOID&) o_hookList, HookList);
    const auto error = DetourTransactionCommit();
    LOG_INFO("NVIDIA FG Lite: executor's D3D12 hooks relayed by ILION: {}", error);
}
} // namespace NvexecRelay
