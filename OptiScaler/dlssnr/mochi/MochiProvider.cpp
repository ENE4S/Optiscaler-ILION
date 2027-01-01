// ILION 1.5.2: Mochizuki Neural Rendering as an NR provider. See MochiProvider.h.
// The status page layout below mirrors nr::control::Shared (windows/src/core/nr_control_shared.hpp, v0.1.0-hotfix
// kVersion 19; v0.1.1-alpha-hotfix and v0.1.2-alpha-hotfix kVersion 20, the same page) of mochizuki0323's DLSSNR-AMD, MIT licence, Copyright (c) 2026 mochizuki0323.
#include "pch.h"
#include "MochiProvider.h"
#include <Config.h>
#include <Util.h>
#include <State.h>
#include <resource.h>
#include <misc/IlionBackground.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <mutex>
#include <winioctl.h>
#include <psapi.h>
#include <include/device_info/device_info.hpp>

namespace DlssNr::Mochi
{
namespace
{
constexpr uint32_t kMagic = 0x4C4F5243u; // "CROL"
// 19: v0.1.0-hotfix. 20: v0.1.1-alpha-hotfix, which only appends fields (Anti-Latency, frame pacing, build) after the
// video memory counters: the prefix read below is the same in both
constexpr uint32_t kVersionMin = 19, kVersionMax = 20;
constexpr bool KnownVersion(uint32_t v) { return v >= kVersionMin && v <= kVersionMax; }

// nr::control::Shared and LayerStatus as laid out in v0.1.0-hotfix (kVersion 19), a prefix of kVersion 20: every field, so the offsets of the
// layer rows and the video memory counters are the plugin's own
constexpr uint32_t kPanelLines = 10, kMaxLayers = 8, kNetworkChoices = 9, kNoNet = kNetworkChoices, kVramKinds = 7;
struct LayerStatus
{
    uint32_t number, processing, placement, state, net;
    uint32_t width, height, nr_width, nr_height, passes;
    float fast_passes;
    uint32_t motion;
    float gpu_ms, network_ms;
    uint32_t updated;
    char note[192];
    uint32_t panel_lines;
    char panel[kPanelLines][192];
    uint32_t panel_at;
    uint32_t reuse;
    float reuse_share;
    char reuse_note[160];
};
struct SharedPage
{
    uint32_t magic, version, status_seq, route, renodx, nr_on;
    float gpu_ms, network_ms;
    uint32_t width, height, nr_width, nr_height, render_width, render_height, placement, passes, net_running, preprocess,
        building;
    char state[96];
    char screenshot[96];
    uint32_t wayland, menu_open, screenshot_request, menu_seq;
    uint32_t input_seq;
    int32_t mouse_x, mouse_y;
    uint32_t client_w, client_h, buttons, cursor_shown;
    int32_t wheel;
    uint32_t keys[8];
    uint32_t chars[64];
    uint32_t chars_written;
    uint32_t output_width, output_height, game_focused;
    uint32_t net_want, net_known;
    char net_why[kNetworkChoices][96];
    uint32_t building_net;
    float build_progress;
    uint32_t panel_lines;
    char panel[kPanelLines][192];
    uint32_t dll_menu;
    char build_phase[40];
    LayerStatus layers[kMaxLayers];
    uint32_t vram_known;
    uint32_t vram_kib[kNoNet + 1][kVramKinds];
    uint32_t vram_process_kib, vram_budget_kib, vram_heap_kib;
};
static_assert(sizeof(SharedPage) % 4 == 0);
using SharedPrefix = SharedPage;

struct ModelEntry
{
    const char* ini;
    const char* label;
    const char* layersSection; // the [section] Layers = 0 (Quality) for the Optimized networks, else null
};
// On RDNA3 the Optimized networks run at Quality only (Mochizuki: "not on RDNA3 / RDNA3.5 yet" for the other levels;
// CC_SILVER_AARDWOLD_OPTIMIZED's int4 levels also need weights ILION does not make)
const ModelEntry kModels[] = {
    { "CC_SMALL_FP8_OPTIMIZED", "Small FP8 Optimized (Quality)", "CC_SMALL_FP8_OPTIMIZED" },
    { "CC_SMALL_FP8", "Small FP8", nullptr },
    { "CC_SILVER_AARDWOLD_OPTIMIZED", "Silver Aardwold Optimized (Quality)", "CC_SILVER_AARDWOLD_OPTIMIZED" },
    { "CC_SILVER_AARDWOLD", "Silver Aardwold", nullptr },
};

std::atomic<void*> g_module { nullptr };
std::mutex g_mutex;
const volatile SharedPrefix* g_page = nullptr;
ULONGLONG g_lastScan = 0;
bool g_pageFault = false;         // a read of the page faulted: status off for the rest of the run
uint32_t g_foreignVersion = 0;    // a page of another layout version was seen (status off, reported)
std::string g_version, g_error;   // the version this run uses; why the provider could not be prepared
bool g_labD3d12 = false, g_labReuse = false; // [DlssNr] MochiLab: isolated tests of the blocked features
std::string g_lastWritten;        // the settings last written, to log what each change was

// ILION's own counters
std::atomic<uint64_t> g_evaluates { 0 }, g_presents { 0 };
struct RateWindow
{
    ULONGLONG at = 0;
    uint64_t evaluates = 0, presents = 0, fgFrames = 0;
    float baseFps = 0, presentedFps = 0;
};
RateWindow g_rates;
std::mutex g_ratesMutex;

std::mutex g_logMutex;
std::filesystem::path g_logPath;
ULONGLONG g_lastLog = 0;
std::string g_lastLogged;

std::filesystem::path GameFolder() { return Util::DllPath().parent_path(); }

std::string Now()
{
    const auto t = std::time(nullptr);
    std::tm tm {};
    localtime_s(&tm, &t);
    char b[32];
    std::strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &tm);
    return b;
}

void LogLine(const std::string& line)
{
    std::lock_guard lock(g_logMutex);
    if (g_logPath.empty())
        return;
    std::ofstream f(g_logPath, std::ios::app);
    if (f)
        f << "[" << Now() << "] " << line << "\n";
}

std::string IniGet(const char* section, const char* key, const char* def)
{
    char buf[256] {};
    GetPrivateProfileStringA(section, key, def, buf, sizeof buf, IniPath().string().c_str());
    std::string v(buf);
    while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
    while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
    return v;
}
float IniFloat(const char* section, const char* key, float def)
{
    const std::string v = IniGet(section, key, "");
    if (v.empty() || v == "auto") return def;
    try { return std::stof(v); } catch (...) { return def; }
}
int IniInt(const char* section, const char* key, int def) { return (int) IniFloat(section, key, (float) def); }
bool IniBool(const char* section, const char* key, bool def)
{
    const std::string v = IniGet(section, key, "");
    if (v.empty() || v == "auto") return def;
    return v == "1" || v == "true" || v == "on";
}
// While an IniBatch is open, IniSet writes into its private copy (the plugin never sees it), and the copy then replaces
// dlssnr-amd.ini in one step. Why: the plugin re-reads the file when its time stamp changes. One WritePrivateProfileString
// per key rewrites the whole file each time, so a read in the middle can find it cut short, and a cut [RenoDX] gives the
// plugin its built-in defaults, NRToggleKey = F6 among them. If that happens while ILION's own F6 is still held, the
// plugin flips its own run-only NR switch too, and it stays off until the game restarts.
std::filesystem::path g_iniTarget; // empty: dlssnr-amd.ini itself
void IniSet(const char* section, const char* key, const std::string& value)
{
    const auto target = g_iniTarget.empty() ? IniPath() : g_iniTarget;
    WritePrivateProfileStringA(section, key, value.c_str(), target.string().c_str());
}
class IniBatch
{
  public:
    IniBatch()
    {
        const auto ini = IniPath();
        tmp_ = ini;
        tmp_ += L".ilion-tmp";
        if (CopyFileW(ini.c_str(), tmp_.c_str(), FALSE))
            g_iniTarget = tmp_;
    }
    ~IniBatch()
    {
        if (g_iniTarget.empty())
            return; // no copy could be made: the keys went straight to the file, as before
        g_iniTarget.clear();
        const auto ini = IniPath();
        // The plugin may hold the file open for its read for a moment (no delete sharing): retry briefly
        for (int i = 0; i < 40; ++i)
        {
            if (MoveFileExW(tmp_.c_str(), ini.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return;
            Sleep(2);
        }
        // Last resort: copy over it (not in one step, but the keys are not lost)
        CopyFileW(tmp_.c_str(), ini.c_str(), FALSE);
        DeleteFileW(tmp_.c_str());
    }
    IniBatch(const IniBatch&) = delete;
    IniBatch& operator=(const IniBatch&) = delete;

  private:
    std::filesystem::path tmp_;
};
std::string F(float v)
{
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

bool Readable(const void* p, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi {};
    if (!VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))
        return false;
    if (!(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)))
        return false;
    return (const char*) p + n <= (const char*) mbi.BaseAddress + mbi.RegionSize;
}
bool IsPage(const void* p)
{
    // The scan asks about many pointers into the same few regions: the last region's answer is kept
    static const unsigned char* cachedBase = nullptr;
    static size_t cachedSize = 0;
    static bool cachedOk = false;
    const auto* c = (const unsigned char*) p;
    if (!(c >= cachedBase && c + sizeof(SharedPrefix) <= cachedBase + cachedSize))
    {
        MEMORY_BASIC_INFORMATION mbi {};
        if (!VirtualQuery(p, &mbi, sizeof mbi))
            return false;
        cachedBase = (const unsigned char*) mbi.BaseAddress;
        cachedSize = mbi.RegionSize;
        cachedOk = mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
                   (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE));
        if (!(c + sizeof(SharedPrefix) <= cachedBase + cachedSize))
            return false;
    }
    if (!cachedOk)
        return false;
    const auto* s = (const SharedPrefix*) p;
    if (s->magic == kMagic && !KnownVersion(s->version) && s->version > 0 && s->version < 1000)
        g_foreignVersion = s->version; // the plugin's page, of a layout ILION does not know: never read
    return s->magic == kMagic && KnownVersion(s->version);
}

// The page: a static object in the plugin's writable sections, or a pointer to one held there
const SharedPrefix* FindPage(HMODULE mod)
{
    auto* base = (unsigned char*) mod;
    auto* dos = (IMAGE_DOS_HEADER*) base;
    auto* nt = (IMAGE_NT_HEADERS*) (base + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec)
    {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE))
            continue;
        unsigned char* p = base + sec->VirtualAddress;
        unsigned char* const end = p + sec->Misc.VirtualSize;
        // A section is several regions once some of its pages were written (copy-on-write pages turn read-write one by
        // one): scanned region by region, never as one block
        while (p < end)
        {
            MEMORY_BASIC_INFORMATION mbi {};
            if (!VirtualQuery(p, &mbi, sizeof mbi))
                break;
            unsigned char* const regionEnd = std::min(end, (unsigned char*) mbi.BaseAddress + mbi.RegionSize);
            const bool readable = mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
                                  (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                                                  PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
            if (readable)
            {
                for (unsigned char* q = (unsigned char*) (((uintptr_t) p + 7) & ~(uintptr_t) 7); q + 8 <= regionEnd; q += 8)
                {
                    const auto* w = (const uint32_t*) q;
                    if (q + sizeof(SharedPrefix) <= regionEnd && w[0] == kMagic && KnownVersion(w[1]))
                        return (const SharedPrefix*) w;
                    if (q + 8 <= regionEnd && w[0] == kMagic && !KnownVersion(w[1]) && w[1] > 0 && w[1] < 1000)
                        g_foreignVersion = w[1];
                    const void* target = *(void* const*) q;
                    if (target && ((uintptr_t) target & 7) == 0 && (uintptr_t) target > 0x10000 && IsPage(target))
                        return (const SharedPrefix*) target;
                }
            }
            p = regionEnd;
        }
    }
    return nullptr;
}

// The page is the plugin's memory: it may go away (the plugin unloading, a heap freed) between the checks above and
// the read. Every access is fault-guarded; a fault turns the status off for the run instead of ending the game.
const SharedPrefix* FindPageGuarded(HMODULE mod)
{
    __try
    {
        return FindPage(mod);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_pageFault = true;
        return nullptr;
    }
}
bool CopyGuarded(void* dst, const volatile void* src, size_t n)
{
    __try
    {
        std::memcpy(dst, (const void*) src, n);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

// ---- the version folders and the junction ----------------------------------------------------------------------------
std::filesystem::path DataLink() { return GameFolder() / L"dlssnr-amd"; }

bool IsReparse(const std::filesystem::path& p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT);
}

// The target a junction points to ("" when it is none or cannot be read)
std::wstring JunctionTarget(const std::filesystem::path& link)
{
    HANDLE h = CreateFileW(link.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    std::vector<BYTE> buf(MAXIMUM_REPARSE_DATA_BUFFER_SIZE);
    DWORD got = 0;
    const BOOL ok = DeviceIoControl(h, FSCTL_GET_REPARSE_POINT, nullptr, 0, buf.data(), (DWORD) buf.size(), &got, nullptr);
    CloseHandle(h);
    if (!ok || got < 16)
        return {};
    const auto tag = *(const DWORD*) buf.data();
    if (tag != IO_REPARSE_TAG_MOUNT_POINT)
        return {};
    // REPARSE_DATA_BUFFER.MountPointReparseBuffer: substitute name offset/length after the 8-byte header
    const USHORT subOff = *(const USHORT*) (buf.data() + 8), subLen = *(const USHORT*) (buf.data() + 10);
    std::wstring target((const wchar_t*) (buf.data() + 16 + subOff), subLen / sizeof(wchar_t));
    if (target.rfind(L"\\??\\", 0) == 0)
        target.erase(0, 4);
    return target;
}

// A directory junction (no administrator rights needed, any local volume)
bool MakeJunction(const std::filesystem::path& link, const std::filesystem::path& target, std::string& why)
{
    if (!CreateDirectoryW(link.c_str(), nullptr))
    {
        why = "no se pudo crear " + link.string() + " (error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    HANDLE h = CreateFileW(link.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (h == INVALID_HANDLE_VALUE)
    {
        why = "no se pudo abrir " + link.string() + " (error " + std::to_string(GetLastError()) + ")";
        RemoveDirectoryW(link.c_str());
        return false;
    }
    const std::wstring sub = L"\\??\\" + target.wstring(), print = target.wstring();
    const USHORT subBytes = (USHORT) (sub.size() * sizeof(wchar_t)), printBytes = (USHORT) (print.size() * sizeof(wchar_t));
    std::vector<BYTE> buf(8 + 8 + subBytes + 2 + printBytes + 2, 0);
    *(DWORD*) buf.data() = IO_REPARSE_TAG_MOUNT_POINT;
    *(USHORT*) (buf.data() + 4) = (USHORT) (buf.size() - 8);
    *(USHORT*) (buf.data() + 8) = 0;                       // substitute name offset
    *(USHORT*) (buf.data() + 10) = subBytes;               // substitute name length
    *(USHORT*) (buf.data() + 12) = (USHORT) (subBytes + 2); // print name offset
    *(USHORT*) (buf.data() + 14) = printBytes;             // print name length
    std::memcpy(buf.data() + 16, sub.data(), subBytes);
    std::memcpy(buf.data() + 16 + subBytes + 2, print.data(), printBytes);
    DWORD got = 0;
    const BOOL ok = DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, buf.data(), (DWORD) buf.size(), nullptr, 0, &got, nullptr);
    const DWORD err = GetLastError();
    CloseHandle(h);
    if (!ok)
    {
        why = "no se pudo crear la junction (error " + std::to_string(err) + ")";
        RemoveDirectoryW(link.c_str());
        return false;
    }
    return true;
}

bool SamePath(const std::filesystem::path& a, const std::filesystem::path& b)
{
    std::error_code ec;
    const auto ca = std::filesystem::weakly_canonical(a, ec), cb = std::filesystem::weakly_canonical(b, ec);
    return _wcsicmp(ca.wstring().c_str(), cb.wstring().c_str()) == 0;
}

// Points <game>\dlssnr-amd at the version's data. A real folder there (a former stand-alone install of the plugin) is
// moved aside, never deleted; a junction of ours to another version is replaced; a broken one too.
bool PlaceJunction(const std::filesystem::path& target, std::string& why)
{
    const auto link = DataLink();
    std::error_code ec;
    if (IsReparse(link))
    {
        const auto current = JunctionTarget(link);
        if (!current.empty() && SamePath(current, target) && std::filesystem::is_directory(target, ec))
            return true; // already right
        if (!RemoveDirectoryW(link.c_str())) // removes the link only, never what it points to
        {
            why = "no se pudo quitar la junction anterior (error " + std::to_string(GetLastError()) + ")";
            return false;
        }
        LogLine("junction anterior retirada (apuntaba a " + std::filesystem::path(current).string() + ")");
    }
    else if (std::filesystem::exists(link, ec))
    {
        const auto aside = GameFolder() / (L"dlssnr-amd.antes-de-ILION-" + std::to_wstring(std::time(nullptr)));
        std::filesystem::rename(link, aside, ec);
        if (ec)
        {
            why = "hay una carpeta dlssnr-amd de otra instalación y no se pudo apartar: " + ec.message();
            return false;
        }
        LogLine("carpeta dlssnr-amd de una instalación independiente apartada a " + aside.filename().string() + " (no borrada)");
    }
    if (!MakeJunction(link, target, why))
        return false;
    LogLine("junction dlssnr-amd -> " + target.string());
    return true;
}

// The networks' weights are the user's (made on this PC), kept once in Modelos\ and linked into each version's data
void LinkModels(const std::filesystem::path& data)
{
    std::error_code ec;
    const auto models = ProviderRoot() / L"Modelos";
    if (!std::filesystem::is_directory(models, ec))
    {
        LogLine("AVISO: no hay ILION\\NR\\Mochizuki\\Modelos: las redes no podrán construirse");
        return;
    }
    for (const auto& e : std::filesystem::directory_iterator(models, ec))
    {
        if (!e.is_regular_file() || e.path().extension() != L".bin")
            continue;
        const auto dst = data / e.path().filename();
        if (std::filesystem::exists(dst, ec) && std::filesystem::file_size(dst, ec) == e.file_size())
            continue;
        std::filesystem::remove(dst, ec);
        if (!CreateHardLinkW(dst.c_str(), e.path().c_str(), nullptr))
            std::filesystem::copy_file(e.path(), dst, ec); // another volume: a copy
        LogLine("modelo " + e.path().filename().string() + (std::filesystem::exists(dst) ? " enlazado" : " NO enlazado"));
    }
}

// How the last session ended, as Mochizuki's own log says (appended to since ILION sets ClearOnStart = 0): its exit
// hook writes "the process is ending (ExitProcess: the game's own exit ...)" on a normal exit, "being ended by
// TerminateProcess" when the process is killed
std::string PreviousEnd()
{
    std::ifstream in(GameFolder() / L"dlssnr-amd.log", std::ios::binary);
    if (!in)
        return "sin dlssnr-amd.log: desconocido";
    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    const std::streamoff from = size > 262144 ? size - 262144 : 0;
    in.seekg(from);
    std::string tail((size_t) (size - from), '\0');
    in.read(tail.data(), (std::streamsize) tail.size());
    const auto start = tail.rfind("[nr] dlssnr-amd.asi "); // each session's first line ("... loaded by ...")
    const std::string session = start == std::string::npos ? tail : tail.substr(start);
    if (session.find("ExitProcess: the game's own exit") != std::string::npos)
        return "cierre normal del juego";
    if (const auto t = session.find("being ended by TerminateProcess"); t != std::string::npos)
    {
        const auto eol = session.find('\n', t);
        return "AVISO: proceso terminado por TerminateProcess" +
               session.substr(t + 31, eol == std::string::npos ? std::string::npos : eol - t - 31);
    }
    return "AVISO: sin registro de cierre (posible crash o cuelgue); revisar dlssnr-amd.log y dlssnr-amd-crash.dmp";
}

std::string RouteName(unsigned r) { return r == 1 ? "D3D12" : r == 2 ? "Vulkan" : "-"; }
std::string PlacementName(unsigned p) { return p == 1 ? "despues" : p == 2 ? "antes" : p == 3 ? "present" : "-"; }
} // namespace

bool Chosen() { return Config::Instance()->DlssNrBackend.value_or_default() != "none" && !Versions().empty(); }
bool RecentlyActive()
{
    if (!Loaded() || !Config::Instance()->DlssNrEnabled.value_or_default())
        return false;
    const auto st = Poll();
    return st.valid && st.layerState == 1 && !st.building;
}
bool Loaded() { return g_module.load() != nullptr; }
std::filesystem::path IniPath() { return GameFolder() / L"dlssnr-amd.ini"; }
std::filesystem::path ProviderRoot() { return GameFolder() / L"ILION" / L"NR" / L"Mochizuki"; }
std::string ActiveVersion() { return g_version; }
std::string LastError() { return g_error; }

GpuCheck SupportedGpu()
{
    // From the display adapters' PCI ids (no DXGI: this runs while the game is still loading ILION) and the AMD
    // device table ILION already carries. A discrete RDNA 3/4 card is enough; an RDNA 3.5 / 3 APU only when no other
    // discrete GPU is in the machine (a laptop with an older Radeon or a GeForce renders on that one)
    static std::optional<GpuCheck> cached;
    if (cached)
        return *cached;
    GpuCheck out;
    bool newDiscrete = false, newApu = false, otherDiscrete = false;
    std::vector<std::string> seen;
    DISPLAY_DEVICEW dd {};
    dd.cb = sizeof dd;
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &dd, 0); ++i, dd = {}, dd.cb = sizeof dd)
    {
        std::wstring id(dd.DeviceID);
        for (auto& c : id) c = (wchar_t) towupper(c);
        const auto field = [&](const wchar_t* key) -> uint32_t
        {
            const auto at = id.find(key);
            return at == std::wstring::npos ? 0u : (uint32_t) wcstoul(id.c_str() + at + wcslen(key), nullptr, 16);
        };
        const uint32_t ven = field(L"VEN_"), dev = field(L"DEV_"), rev = field(L"REV_");
        if (!ven || !dev)
            continue;
        char keyText[32];
        std::snprintf(keyText, sizeof keyText, "%04X:%04X:%02X", ven, dev, rev);
        const std::string key = keyText;
        if (std::find(seen.begin(), seen.end(), key) != seen.end())
            continue;
        seen.push_back(key);
        std::string name = wstring_to_string(dd.DeviceString);
        if (ven == device_info::kAmdVendorId)
        {
            auto card = device_info::GetCardInfo({ ven, dev, rev });
            if (!card)
                card = device_info::GetCardInfo({ ven, dev, device_info::kRevisionIdAny });
            const auto gen = card ? card->generation : device_info::HwGeneration::kUndefinedGeneration;
            const bool isNew = gen == device_info::HwGeneration::kGfx11 || gen == device_info::HwGeneration::kGfx11_5 ||
                               gen == device_info::HwGeneration::kGfx12;
            const bool apu = card && card->is_apu;
            if (isNew)
                (apu ? newApu : newDiscrete) = true;
            else if (!apu)
                otherDiscrete = true;
            name += std::string(" [") + (card ? card->gfx_target : "desconocida") + (apu ? ", APU" : "") + "]";
        }
        else if (ven == 0x10DE)
            otherDiscrete = true; // NVIDIA
        if (!out.detail.empty())
            out.detail += "; ";
        out.detail += name + " " + key;
    }
    out.ok = newDiscrete || (newApu && !otherDiscrete);
    if (out.detail.empty())
        out.detail = "no se pudo leer ninguna GPU";
    cached = out;
    return out;
}
bool FilesPresent()
{
    std::error_code ec;
    return !g_version.empty() && g_error.empty() && std::filesystem::exists(IniPath(), ec) &&
           std::filesystem::is_directory(DataLink(), ec);
}

bool FilesPresentSeen()
{
    static IlionBackground<bool> files;
    if (g_version.empty() || !g_error.empty())
        return false;
    return *files.Get(2000,
                      [ini = IniPath(), data = DataLink()]
                      {
                          std::error_code ec;
                          return std::filesystem::exists(ini, ec) && std::filesystem::is_directory(data, ec);
                      });
}

std::vector<std::string> VersionsSeen()
{
    static IlionBackground<std::vector<std::string>> versions;
    return *versions.Get(2000, [] { return Versions(); });
}

bool InstalledSeen() { return !VersionsSeen().empty(); }

std::vector<std::string> Versions()
{
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(ProviderRoot(), ec))
        if (e.is_directory(ec) && std::filesystem::exists(e.path() / L"dlssnr-amd.asi", ec) &&
            std::filesystem::is_directory(e.path() / L"dlssnr-amd", ec))
            out.push_back(e.path().filename().string());
    // Newest first: numeric parts compared as numbers ("0.1.10" after "0.1.9")
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        size_t i = 0, j = 0;
        while (i < a.size() && j < b.size())
        {
            if (isdigit((unsigned char) a[i]) && isdigit((unsigned char) b[j]))
            {
                size_t ni = i, nj = j;
                while (ni < a.size() && isdigit((unsigned char) a[ni])) ++ni;
                while (nj < b.size() && isdigit((unsigned char) b[nj])) ++nj;
                const auto va = std::stoull(a.substr(i, ni - i)), vb = std::stoull(b.substr(j, nj - j));
                if (va != vb) return va > vb;
                i = ni; j = nj;
            }
            else
            {
                if (a[i] != b[j]) return a[i] > b[j];
                ++i; ++j;
            }
        }
        return a.size() > b.size();
    });
    return out;
}

void ReleaseWhenNotChosen()
{
    const auto link = DataLink();
    if (!IsReparse(link))
        return;
    const auto target = JunctionTarget(link);
    // Only ILION's own junction (into ILION\NR\Mochizuki) is taken away
    const auto root = ProviderRoot().wstring();
    if (target.empty() || _wcsnicmp(target.c_str(), root.c_str(), root.size()) != 0)
        return;
    RemoveDirectoryW(link.c_str());
}

std::optional<std::filesystem::path> PrepareBeforeLoad()
{
    {
        std::lock_guard lock(g_logMutex);
        std::error_code ec;
        const auto dir = GameFolder() / L"ILION" / L"Logs";
        std::filesystem::create_directories(dir, ec);
        g_logPath = dir / L"NR-Mochizuki.log";
        // A session whose last line is not its end marker ended unexpectedly (crash, hang killed, TerminateProcess)
        std::ifstream in(g_logPath);
        std::string line, last;
        while (std::getline(in, line))
            if (!line.empty()) last = line;
        in.close();
        if (!last.empty() && last.find("FIN DE SESION") == std::string::npos)
        {
            std::ofstream f(g_logPath, std::ios::app);
            f << "[" << Now() << "] sesion anterior: " << PreviousEnd() << "\n";
        }
    }
    LogLine("==== INICIO DE SESION: ILION " ILION_VERSION_STR " + Mochizuki; juego: " + Util::ExePath().filename().string());

    // The version: [DlssNr] MochiVersion when installed, else the newest
    const auto versions = Versions();
    const auto wanted = Config::Instance()->MochiVersion.value_or_default();
    g_version.clear();
    g_error.clear();
    for (const auto& v : versions)
        if (_stricmp(v.c_str(), wanted.c_str()) == 0) g_version = v;
    if (g_version.empty() && !versions.empty())
    {
        g_version = versions.front();
        if (!wanted.empty())
            LogLine("AVISO: la version " + wanted + " no esta instalada; se usa " + g_version);
    }
    if (g_version.empty())
    {
        g_error = "no hay ninguna version de Mochizuki en ILION\\NR\\Mochizuki\\<version>\\ (dlssnr-amd.asi + dlssnr-amd\\)";
        LogLine("ERROR: " + g_error);
        ReleaseWhenNotChosen(); // no junction left pointing at a removed version
        return std::nullopt;
    }
    // Only AMD RDNA 3, RDNA 3.5 and RDNA 4 (Mochizuki's own targets). Anything else: not loaded, nothing touched
    {
        const auto gpu = SupportedGpu();
        LogLine("GPU: " + gpu.detail);
        if (!gpu.ok && Config::Instance()->MochiLab.value_or_default().find("anygpu") == std::string::npos)
        {
            g_error = "esta GPU no es AMD RDNA 3 ni RDNA 4 (" + gpu.detail + ")";
            LogLine("NO SE CARGA: " + g_error);
            ReleaseWhenNotChosen();
            return std::nullopt;
        }
    }
    const auto folder = ProviderRoot() / g_version;
    LogLine("version " + g_version + " (" + std::to_string(versions.size()) + " instalada(s)): " + folder.string());
    LinkModels(folder / L"dlssnr-amd");
    if (std::string why; !PlaceJunction(folder / L"dlssnr-amd", why))
    {
        g_error = why;
        LogLine("ERROR: " + why + "; Mochizuki no se carga en esta sesion");
        return std::nullopt;
    }
    // The settings file the plugin reads beside ILION's dll: put back from the version's default when missing
    {
        std::error_code ec;
        if (!std::filesystem::exists(IniPath(), ec))
        {
            const auto def = folder / L"dlssnr-amd" / L"dlssnr-amd.default.ini";
            std::filesystem::copy_file(def, IniPath(), ec);
            LogLine(ec ? "ERROR: falta dlssnr-amd.ini y no se pudo crear desde la version" : "dlssnr-amd.ini creado desde la version");
            if (ec)
            {
                g_error = "falta dlssnr-amd.ini";
                return std::nullopt;
            }
        }
    }
    // Forced by ILION: everything of the plugin's own UI off (its menu, its on-screen display, its sounds, every hotkey),
    // the Vulkan bridge (the D3D12 passthrough draws nothing on RDNA3 in our tests), frame reuse off at every start
    // (0.1.0's Bidirectional crashed/hung in our tests; 0.1.1's Unidirectional is offered in the panel), one layer of wilsjo2 processing, the plugin's log kept between sessions
    // [DlssNr] MochiLab may hold, for isolating a crash only: "osd" (keep the plugin's OSD at its default), "keys"
    // (its F5/F6/Ctrl+F10/Ctrl+F11 hotkeys at their defaults), "menukey" (End). Normal use: everything silenced
    {
        const std::string lab = Config::Instance()->MochiLab.value_or_default();
        const bool keepOsd = lab.find("osd") != std::string::npos;
        const bool keepKeys = lab.find("keys") != std::string::npos;
        const bool keepMenu = lab.find("menukey") != std::string::npos;
        if (keepOsd || keepKeys || keepMenu)
            LogLine(std::string("MODO LABORATORIO (silencio parcial):") + (keepOsd ? " OSD por defecto" : "") +
                    (keepKeys ? " atajos por defecto" : "") + (keepMenu ? " MenuKey=End" : ""));
        IniSet("NRControl", "MenuKey", keepMenu ? "End" : "");
        IniSet("NRControl", "Layers", "0");
        IniSet("Network", "Hotkey", keepKeys ? "Ctrl+F11" : "");
        IniSet("Network", "Sound", "0");
        IniSet("Network", "OSD", keepOsd ? "switch" : "off");
        IniSet("Preprocess", "Hotkey", keepKeys ? "Ctrl+F10" : "");
        IniSet("Preprocess", "Sound", "0");
        IniSet("RenoDX", "NRToggleKey", keepKeys ? "F6" : "");
        IniSet("RenoDX", "NRScreenshotKey", keepKeys ? "F5" : "");
    }
    // Laboratory only ([DlssNr] MochiLab, never set by the panel): the D3D12 passthrough or frame reuse, each tested
    // alone. Normal use keeps both off
    const std::string lab = Config::Instance()->MochiLab.value_or_default();
    g_labD3d12 = lab.find("d3d12") != std::string::npos;
    g_labReuse = lab.find("framereuse") != std::string::npos;
    if (g_labD3d12 || g_labReuse)
        LogLine(std::string("MODO LABORATORIO: ") + (g_labD3d12 ? "D3D12 passthrough ACTIVADO " : "") +
                (g_labReuse ? "Frame Reuse ACTIVADO (en Present) " : "") + "- solo para la prueba aislada");
    IniSet("D3D12Passthrough", "Enabled", g_labD3d12 ? "1" : "0");
    IniSet("Layer1", "Processing", "wilsjo2");
    // Frame reuse starts off in every session (a crash or hang with it on must not come back at the next start); the
    // panel turns it on for the session. The laboratory mode keeps its own Bidirectional test at Present
    IniSet("Layer1", "FrameReuse", g_labReuse ? "1" : "0");
    IniSet("Layer1", "FrameReuseMode", g_labReuse ? "0" : "2");
    // 0.1.1: Mochizuki's own Anti-Latency does what ILION's Low Latency (LatencyFleX 2, Anti-Lag 2) already does: off
    IniSet("AntiLatency", "Enabled", "0");
    IniSet("Log", "ClearOnStart", "0");
    // The Optimized networks at Quality (the only level RDNA3 runs)
    IniSet("CC_SMALL_FP8_OPTIMIZED", "Layers", "0");
    IniSet("CC_SILVER_AARDWOLD_OPTIMIZED", "Layers", "0");
    // ILION's starting point, once per game folder (a marker file, not a key the plugin would not know): the faster
    // Optimized network, before the upscaler (the network at the render resolution). Later changes are the user's
    {
        std::error_code ec;
        const auto marker = ProviderRoot() / L"ilion-configurado.txt"; // per game, kept across versions
        if (!std::filesystem::exists(marker, ec))
        {
            IniSet("Network", "Model", "CC_SMALL_FP8_OPTIMIZED");
            IniSet("Layer1", "Placement", "before");
            IniSet("Layer1", "WorkingScale", "0.75"); // x0.75: a good start in performance; the user can raise it to x1
            IniSet("Network", "Residency", "offload");
            std::ofstream(marker) << "ILION: valores iniciales aplicados (Small FP8 Optimized, antes del escalado, resolucion x0.75)\n";
            LogLine("valores iniciales de ILION aplicados: CC_SMALL_FP8_OPTIMIZED, antes del escalado, resolucion x0.75");
        }
    }
    auto s = Read();
    s.enabled = Config::Instance()->DlssNrEnabled.value_or_default(); // ILION's switch decides
    if (g_labReuse)
        s.placement = 2; // frame reuse only runs at Present (Mochizuki's README)
    Write(s);
    LogLine("ajustes: modelo=" + std::string(kModels[s.model].ini) + " posicion=" +
            (s.placement == 1 ? "antes del escalado" : s.placement == 2 ? "Present" : "despues del escalado") +
            " escala=" + F(s.workingScale) + " intensidad=" + F(s.intensity) + " NR=" + (s.enabled ? "on" : "off") +
            " | ruta forzada: puente Vulkan; reutilizacion de cuadros off al iniciar; Anti-Latency de Mochizuki off");
    std::atexit([] { LogLine("==== FIN DE SESION (cierre limpio)"); });
    return folder / L"dlssnr-amd.asi";
}

// The plugin's C++ runtime can fault in its last cleanup (std::cerr's flush, in its static destructors) once the game has
// already called ExitProcess; its author knows it and stops its own watch before. The game takes it for a crash of its own.
// Only that case is handled: an access violation inside the plugin with the process already exiting. The exit is finished
// there, as the game asked for
static std::uintptr_t g_moduleEnd = 0;
static wchar_t g_exitLog[MAX_PATH] {};

static LONG CALLBACK ExitFaultHandler(EXCEPTION_POINTERS* info)
{
    using PFN_InProgress = BOOLEAN(NTAPI*)();
    using PFN_NtTerminate = LONG(NTAPI*)(HANDLE, LONG);
    static const auto ntdll = GetModuleHandleW(L"ntdll.dll");
    static const auto inProgress = (PFN_InProgress) GetProcAddress(ntdll, "RtlDllShutdownInProgress");
    static const auto terminate = (PFN_NtTerminate) GetProcAddress(ntdll, "NtTerminateProcess");

    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || inProgress == nullptr ||
        terminate == nullptr || !inProgress())
        return EXCEPTION_CONTINUE_SEARCH;

    const auto at = (std::uintptr_t) info->ExceptionRecord->ExceptionAddress;
    if (at < (std::uintptr_t) g_module.load() || at >= g_moduleEnd)
        return EXCEPTION_CONTINUE_SEARCH;

    // Written without the log's lock: a thread that the exit ended may have kept it
    const auto file = CreateFileW(g_exitLog, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE)
    {
        SYSTEMTIME t;
        GetLocalTime(&t);
        char line[256];
        const int n = snprintf(line, sizeof line,
                               "[%04d-%02d-%02d %02d:%02d:%02d] ==== FIN DE SESION (cierre limpio; fallo conocido de la "
                               "limpieza final de Mochizuki evitado, +%llX)\r\n",
                               t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
                               (unsigned long long) (at - (std::uintptr_t) g_module.load()));
        DWORD written = 0;
        WriteFile(file, line, (DWORD) n, &written, nullptr);
        CloseHandle(file);
    }
    terminate(GetCurrentProcess(), 0);
    return EXCEPTION_CONTINUE_SEARCH;
}

void NoteLoaded(void* module)
{
    g_module = module;
    if (module != nullptr && g_moduleEnd == 0)
    {
        const auto base = (std::uintptr_t) module;
        const auto nt = (const IMAGE_NT_HEADERS*) (base + ((const IMAGE_DOS_HEADER*) module)->e_lfanew);
        g_moduleEnd = base + nt->OptionalHeader.SizeOfImage;
        wcsncpy_s(g_exitLog, g_logPath.c_str(), _TRUNCATE);
        AddVectoredExceptionHandler(1, ExitFaultHandler);
    }
    LogLine(module ? "dlssnr-amd.asi cargado por ILION" : "ERROR: dlssnr-amd.asi no se pudo cargar");
}

Settings Read()
{
    Settings s;
    const std::string model = IniGet("Network", "Model", "CC_SMALL_FP8_OPTIMIZED");
    s.model = 0;
    for (int i = 0; i < ModelCount(); ++i)
        if (model == kModels[i].ini) s.model = i;
    s.enabled = IniBool("Layer1", "Enabled", true);
    const std::string placement = IniGet("Layer1", "Placement", "before");
    s.placement = placement == "after" ? 0 : placement == "present" ? 2 : 1;
    s.workingScale = IniFloat("Layer1", "WorkingScale", 1.0f);
    s.style = IniInt("Layer1", "Style", 0);
    s.intensity = IniFloat("Layer1", "Intensity", 1.0f);
    s.localTone = IniFloat("Layer1", "LocalTone", 1.0f);
    s.localStructure = IniFloat("Layer1", "LocalStructure", 1.0f);
    s.skinStructure = IniFloat("Layer1", "SkinStructure", -1.0f);
    s.autoMask = IniBool("Layer1", "AutoMask", true);
    s.noiseEveryFrame = IniBool("Layer1", "NoiseEveryFrame", true);
    s.preHistory = IniBool("Layer1", "PreHistory", true);
    s.postHistory = IniFloat("Layer1", "PostHistory", 1.0f);
    s.transferStrength = IniFloat("Layer1", "TransferStrength", 1.0f);
    s.colourStrength = IniFloat("Layer1", "ColourStrength", 1.0f);
    s.maxRatio = IniFloat("Layer1", "MaxRatio", 2.0f);
    s.passes = IniInt("Layer1", "Passes", 1);
    s.skinProtection = IniBool("Layer1", "SkinProtection", false);
    s.spatial = IniBool("Layer1", "SpatialCompression", false);
    s.spatialCenter = IniFloat("Layer1", "SpatialCenterX", 80.0f);
    s.spatialWork = IniFloat("Layer1", "SpatialWorkX", 90.0f);
    const std::string residency = IniGet("Network", "Residency", "offload");
    s.residency = residency == "auto" ? 0 : residency == "resident" ? 1 : residency == "minimal" ? 3 : 2;
    // Frame reuse (0.1.1): ILION offers its Unidirectional modes only (no picture delay); Bidirectional reads as off
    const int mode = IniInt("Layer1", "FrameReuseMode", 2);
    s.reuse = !IniBool("Layer1", "FrameReuse", false) ? 0 : mode == 2 ? 1 : mode == 1 ? 2 : 0;
    s.reuseFrames = std::clamp(IniInt("Layer1", "FrameReuseFrames", 1), 1, 7);
    return s;
}

void Write(const Settings& s)
{
    {
        char d[512];
        std::snprintf(d, sizeof d,
                      "NR=%s modelo=%s posicion=%s escala=%.2f pasadas=%d estilo=%d intensidad=%.2f compresion=%s(%.0f/%.0f) "
                      "residencia=%d reutilizacion=%d(%d)",
                      s.enabled ? "on" : "off", kModels[s.model].ini,
                      s.placement == 0 ? "despues" : s.placement == 2 ? "present" : "antes", s.workingScale, s.passes,
                      s.style, s.intensity, s.spatial ? "si" : "no", s.spatialCenter, s.spatialWork, s.residency, s.reuse,
                      s.reuseFrames);
        if (g_lastWritten != d)
        {
            if (!g_lastWritten.empty())
                LogLine(std::string("CAMBIO DE AJUSTES: ") + d);
            g_lastWritten = d;
        }
    }
    IniBatch batch; // every key below reaches the plugin together, in one replacement of the file
    IniSet("Network", "Model", kModels[s.model].ini);
    IniSet("Layer1", "Enabled", s.enabled ? "1" : "0");
    // ILION's switch also drives the plugin's own run-wide one: [RenoDX] NeuralUplift. Any change of it in the file
    // clears whatever the plugin's toggle (its key or its menu) left for this run, so ILION's on/off always wins.
    IniSet("RenoDX", "NeuralUplift", s.enabled ? "1" : "0");
    IniSet("Layer1", "Placement", s.placement == 0 ? "after" : s.placement == 2 ? "present" : "before");
    IniSet("Layer1", "WorkingScale", F(s.workingScale));
    IniSet("Layer1", "Style", std::to_string(s.style));
    IniSet("Layer1", "Intensity", F(s.intensity));
    IniSet("Layer1", "LocalTone", F(s.localTone));
    IniSet("Layer1", "LocalStructure", F(s.localStructure));
    IniSet("Layer1", "SkinStructure", F(s.skinStructure));
    IniSet("Layer1", "AutoMask", s.autoMask ? "1" : "0");
    IniSet("Layer1", "NoiseEveryFrame", s.noiseEveryFrame ? "1" : "0");
    IniSet("Layer1", "PreHistory", s.preHistory ? "1" : "0");
    IniSet("Layer1", "PostHistory", F(s.postHistory));
    IniSet("Layer1", "TransferStrength", F(s.transferStrength));
    IniSet("Layer1", "ColourStrength", F(s.colourStrength));
    IniSet("Layer1", "MaxRatio", F(s.maxRatio));
    IniSet("Layer1", "Passes", std::to_string(s.passes));
    IniSet("Layer1", "SkinProtection", s.skinProtection ? "1" : "0");
    IniSet("Layer1", "SpatialCompression", s.spatial ? "1" : "0");
    IniSet("Layer1", "SpatialCenterX", F(s.spatialCenter));
    IniSet("Layer1", "SpatialCenterY", F(s.spatialCenter));
    IniSet("Layer1", "SpatialWorkX", F(s.spatialWork));
    IniSet("Layer1", "SpatialWorkY", F(s.spatialWork));
    if (g_labReuse)
        IniSet("Layer1", "FrameReuse", "1");
    else
    {
        IniSet("Layer1", "FrameReuse", s.reuse != 0 ? "1" : "0");
        IniSet("Layer1", "FrameReuseMode", s.reuse == 2 ? "1" : "2"); // 1 Unidirectional split, 2 Unidirectional whole
        IniSet("Layer1", "FrameReuseFrames", std::to_string(std::clamp(s.reuseFrames, 1, 7)));
    }
    const char* residency[] = { "auto", "resident", "offload", "minimal" };
    IniSet("Network", "Residency", residency[std::clamp(s.residency, 0, 3)]);
}

int ModelCount() { return (int) (sizeof kModels / sizeof kModels[0]); }
const char* ModelIni(int i) { return kModels[i].ini; }
const char* ModelLabel(int i) { return kModels[i].label; }

const char* NetName(unsigned net)
{
    // nr::NetworkChoice (nr_ini_network.hpp)
    switch (net)
    {
    case 0: return "CC_SMALL_FP8";
    case 1: return "CC_SILVER_AARDWOLD";
    case 2: return "CC_SILVER_AARDWOLD_OPTIMIZED (Balanced)";
    case 3: return "CC_SMALL_FP8_OPTIMIZED";
    case 4: return "CC_SILVER_AARDWOLD_OPTIMIZED";
    case 5: return "CC_SILVER_AARDWOLD_OPTIMIZED (Performance)";
    case 6: return "CC_SILVER_AARDWOLD_OPTIMIZED (Ultra)";
    case 7: return "CC_SMALL_FP8_OPTIMIZED (Performance)";
    case 8: return "CC_SMALL_FP8_OPTIMIZED (Ultra)";
    default: return "-";
    }
}

Status PollRaw();

// What the panel, the lamp and the log show: the plugin's page reports per presented frame, and with frame generation
// most presented frames are generated ones the network does not run on ("not run on this presented frame"): the raw
// state flips every frame. Shown: the last run's figures while the network ran within the last 1.5 s, refreshed at most
// every 250 ms.
Status Poll()
{
    static std::mutex m;
    static Status shown, lastRun;
    static ULONGLONG shownAt = 0, lastRunAt = 0;
    std::lock_guard lock(m);
    const ULONGLONG now = GetTickCount64();
    if (shownAt != 0 && now - shownAt < 250)
        return shown;
    Status out = PollRaw();
    if (out.valid && out.layerState == 1)
    {
        lastRun = out;
        lastRunAt = now;
    }
    else if (out.valid && lastRunAt != 0 && now - lastRunAt < 1500 && !out.building)
    {
        const std::string mode = out.statusMode;
        const unsigned vNr = out.vramNrMiB, vProc = out.vramProcessMiB, vBudget = out.vramBudgetMiB;
        out = lastRun;
        out.statusMode = mode;
        if (vProc) { out.vramNrMiB = vNr; out.vramProcessMiB = vProc; out.vramBudgetMiB = vBudget; }
    }
    if (out.note.find("not run on this presented frame") != std::string::npos)
        out.note.clear(); // a generated frame: normal with frame generation
    shown = out;
    shownAt = now;
    return shown;
}

Status PollRaw()
{
    Status out;
    auto* mod = (HMODULE) g_module.load();
    if (!mod)
        return out;
    if (!Config::Instance()->MochiStatus.value_or_default())
    {
        out.statusMode = "desactivada ([DlssNr] MochiStatus=false)";
        return out;
    }
    std::lock_guard lock(g_mutex);
    if (g_pageFault)
    {
        out.statusMode = "error de lectura: desactivada en esta sesion";
        return out;
    }
    if (!g_page && GetTickCount64() - g_lastScan > 2000)
    {
        g_lastScan = GetTickCount64();
        g_page = FindPageGuarded(mod);
        if (g_page)
            LogLine("pagina de estado de Mochizuki encontrada (formato " + std::to_string(g_page->version) + ")");
        else if (g_pageFault)
            LogLine("AVISO: fallo al buscar la pagina de estado; lectura desactivada en esta sesion (Mochizuki sigue funcionando)");
    }
    if (!g_page)
    {
        out.statusMode = g_foreignVersion ? "formato " + std::to_string(g_foreignVersion) + " no compatible (ILION conoce el 19 y el 20)"
                                          : "buscando";
        return out;
    }
    static SharedPage s; // ~25 KB: kept off the render thread's stack
    if (!CopyGuarded(&s, g_page, sizeof s))
    {
        g_pageFault = true;
        g_page = nullptr;
        LogLine("AVISO: la pagina de estado dejo de poder leerse; lectura desactivada en esta sesion");
        out.statusMode = "error de lectura: desactivada en esta sesion";
        return out;
    }
    if (s.magic != kMagic || !KnownVersion(s.version))
    {
        g_page = nullptr; // gone or replaced: searched again
        out.statusMode = "buscando";
        return out;
    }
    out.valid = true;
    out.statusMode = "ok";
    // The page keeps its last word after ILION turns Neural Rendering off: then only a layer that still runs counts
    out.nrOn = s.nr_on != 0 && Config::Instance()->DlssNrEnabled.value_or_default();
    out.building = s.building != 0;
    out.route = s.route;
    out.placement = s.placement;
    out.passes = s.passes;
    out.net = s.net_running;
    out.gpuMs = s.gpu_ms;
    out.networkMs = s.network_ms;
    out.width = s.width;
    out.height = s.height;
    out.nrWidth = s.nr_width;
    out.nrHeight = s.nr_height;
    out.renderWidth = s.render_width;
    out.renderHeight = s.render_height;
    s.state[sizeof s.state - 1] = 0;
    out.state = s.state;
    // The NR chain's first layer (the one ILION runs): its own row holds what the wilsjo2 processing measured
    for (const auto& l : s.layers)
    {
        if (l.number != 1)
            continue;
        const bool fresh = (uint32_t) GetTickCount() - l.updated < 3000u;
        out.layerState = fresh ? l.state : 0;
        if (fresh && l.state == 1)
        {
            out.nrOn = true;
            out.gpuMs = l.gpu_ms;
            out.networkMs = l.network_ms;
            out.width = l.width;
            out.height = l.height;
            out.nrWidth = l.nr_width;
            out.nrHeight = l.nr_height;
            out.passes = l.passes;
            out.placement = l.placement == 1 ? 2u : l.placement == 0 ? 1u : 3u; // the page's placement code
            if (l.net < kNoNet) out.net = l.net;
        }
        char note[193] {};
        std::memcpy(note, l.note, sizeof l.note);
        out.note = note;
        if (fresh && l.reuse)
        {
            char reuse[161] {};
            std::memcpy(reuse, l.reuse_note, sizeof l.reuse_note);
            out.reuseNote = reuse;
            if (l.reuse == 1 && l.reuse_share >= 0.0f)
                out.reuseShare = std::min(l.reuse_share, 1.0f);
        }
        break;
    }
    if (s.vram_known)
    {
        uint64_t nr = 0;
        for (const auto& row : s.vram_kib)
            for (const auto kib : row)
                nr += kib;
        out.vramNrMiB = (unsigned) (nr / 1024);
        out.vramProcessMiB = s.vram_process_kib / 1024;
        out.vramBudgetMiB = s.vram_budget_kib / 1024;
    }
    return out;
}

void NoteEvaluate() { g_evaluates.fetch_add(1, std::memory_order_relaxed); }
void NotePresent() { g_presents.fetch_add(1, std::memory_order_relaxed); }

Rates RatesNow()
{
    Rates r;
    {
        std::lock_guard lock(g_ratesMutex);
        const auto now = GetTickCount64();
        const uint64_t ev = g_evaluates.load(), pr = g_presents.load(), fg = State::Instance().dlssgFgEvaluations;
        if (g_rates.at == 0)
        {
            g_rates.at = now;
            g_rates.evaluates = ev;
            g_rates.presents = pr;
            g_rates.fgFrames = fg;
        }
        else if (now - g_rates.at >= 1000)
        {
            const float s = (now - g_rates.at) / 1000.0f;
            g_rates.presentedFps = (pr - g_rates.presents) / s;
            // With Ray Reconstruction OpenRR takes the game's evaluate and ILION's upscaler sees none: the game's frames
            // are then the real frames of its DLSSG or, without frame generation, its presents
            g_rates.baseFps = ev != g_rates.evaluates  ? (ev - g_rates.evaluates) / s
                              : fg > g_rates.fgFrames ? (fg - g_rates.fgFrames) / s
                                                      : g_rates.presentedFps;
            g_rates.at = now;
            g_rates.evaluates = ev;
            g_rates.presents = pr;
            g_rates.fgFrames = fg;
        }
        r.baseFps = g_rates.baseFps;
        r.presentedFps = g_rates.presentedFps;
    }
    PROCESS_MEMORY_COUNTERS_EX pmc {};
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*) &pmc, sizeof pmc))
        r.ramMiB = (unsigned) (pmc.PrivateUsage / (1024 * 1024));
    return r;
}

void Tick()
{
    // At every present: what is loaded was installed, its folder isn't looked at here
    if (!Loaded() || Config::Instance()->DlssNrBackend.value_or_default() == "none")
        return;
    const auto now = GetTickCount64();
    const auto rates = RatesNow();
    if (now - g_lastLog < 1000)
        return;
    const auto st = Poll();
    // Network runs a second: once per game frame on which the layer ran (with frame reuse, the share of them the plugin
    // measured), times its passes - derived from ILION's own frame count
    const float nrPerSec =
        st.valid && st.layerState == 1 ? rates.baseFps * st.reuseShare * (float) std::max(1u, st.passes) : 0.0f;
    char line[768];
    if (!st.valid)
        std::snprintf(line, sizeof line, "estado: pagina de Mochizuki %s | fps_base(medido)=%.0f present_juego(medido)=%.0f ram=%uMiB",
                      st.statusMode.c_str(), rates.baseFps, rates.presentedFps, rates.ramMiB);
    else
        std::snprintf(line, sizeof line,
                      "estado: NR=%s red=%s ruta=%s posicion=%s imagen=%ux%u red_a=%ux%u render=%ux%u pasadas=%u "
                      "fps_base(medido)=%.0f present_juego(medido)=%.0f inferencias_s(ESTIMADO)=%.0f "
                      "gpu_total=%.2fms red=%.2fms puente+composicion=%.2fms construyendo=%s vram_nr=%uMiB vram_proceso=%uMiB "
                      "ram=%uMiB %s %s",
                      st.nrOn ? "on" : "off", NetName(st.net), RouteName(st.route).c_str(),
                      PlacementName(st.placement).c_str(), st.width, st.height, st.nrWidth, st.nrHeight,
                      st.renderWidth, st.renderHeight, st.passes, rates.baseFps, rates.presentedFps, nrPerSec, st.gpuMs,
                      st.networkMs, st.gpuMs > st.networkMs ? st.gpuMs - st.networkMs : 0.0f, st.building ? "si" : "no",
                      st.vramNrMiB, st.vramProcessMiB, rates.ramMiB, st.state.c_str(), st.note.c_str());
    // Every 5 s, or at once when the state (not a measure) changed
    const std::string key = st.statusMode + "|" + (st.nrOn ? "1" : "0") + "|" + std::to_string(st.net) + "|" +
                            std::to_string(st.route) + "|" + std::to_string(st.placement) + "|" +
                            std::to_string(st.nrWidth) + "x" + std::to_string(st.nrHeight) + "|" +
                            (st.building ? "b" : "") + "|" + std::to_string(st.layerState) + "|" + st.note;
    if (key != g_lastLogged || now - g_lastLog >= 5000)
    {
        g_lastLogged = key;
        g_lastLog = now;
        LogLine(line);
    }
}
} // namespace DlssNr::Mochi
