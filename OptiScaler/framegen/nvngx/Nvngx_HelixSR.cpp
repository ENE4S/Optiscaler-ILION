#include "pch.h"
#include "Nvngx_HelixSR.h"
#include "NvexecRelay.h"

#include <proxies/Ntdll_Proxy.h>

#include <atomic>
#include <fstream>
#include <mutex>
#include <vector>

namespace fs = std::filesystem;

static std::atomic<uint32_t> loadedVersion { 0 };

// Where HelixSR 2.0.0 puts its DLL (next to the game's .exe or this DLL). dev.52: no HelixSR\helixsr.dll any more: in
// HelixSR 3.x that file is HLX DLSS, an upscaler, and HelixSR's frame generation only exists in 2.0.0's FidelityFX DLL
static std::vector<fs::path> Candidates()
{
    const auto exeDir = Util::ExePath().parent_path();
    const auto dllDir = Util::DllPath().parent_path();
    std::vector<fs::path> list = { exeDir / L"HelixSR-fsrfg" / L"amd_fidelityfx_dx12.dll",
                                   dllDir / L"HelixSR-fsrfg" / L"amd_fidelityfx_dx12.dll" };

    if (const auto main = Config::Instance()->MainDllPath.value_or(L""); !main.empty())
        list.push_back(fs::path(main) / L"HelixSR-fsrfg" / L"amd_fidelityfx_dx12.dll");

    return list;
}

// helixsr.ini [DlssFrameGeneration] Preset, "" when not written
static std::string ReadPreset(const fs::path& ini)
{
    std::ifstream file(ini);
    std::string line, section;
    while (std::getline(file, line))
    {
        const auto trim = [](std::string s)
        {
            const auto a = s.find_first_not_of(" \t\r");
            const auto b = s.find_last_not_of(" \t\r");
            return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
        };
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[' && line.back() == ']')
        {
            section = trim(line.substr(1, line.size() - 2));
            continue;
        }
        const auto eq = line.find('=');
        if (eq != std::string::npos && _stricmp(section.c_str(), "DlssFrameGeneration") == 0 &&
            _stricmp(trim(line.substr(0, eq)).c_str(), "Preset") == 0)
            return trim(line.substr(eq + 1));
    }
    return {};
}

Nvngx_HelixSR::Install Nvngx_HelixSR::FindInstall()
{
    Install install;
    std::error_code ec;
    for (const auto& path : Candidates())
    {
        if (!fs::is_regular_file(path, ec))
            continue;
        install.dll = path;
        install.fgKernels = fs::is_directory(path.parent_path() / L"helixsr-fg", ec);
        install.preset = ReadPreset(path.parent_path() / L"helixsr.ini");
        const auto lite = path.parent_path() / L"helixsr-fg" / L"310.9.16";
        install.liteFiles = fs::is_regular_file(lite / L"nvngx_dlssg.dll", ec) && fs::is_regular_file(lite / L"hxfg_data.bin", ec);
        break;
    }
    return install;
}

bool Nvngx_HelixSR::UseLite(const Install& install)
{
    if (install.dll.empty())
        return false;
    const auto ini = install.dll.parent_path() / L"helixsr.ini";
    return WritePrivateProfileStringW(L"DlssFrameGeneration", L"Preset", L"c", ini.c_str()) != FALSE;
}

uint32_t Nvngx_HelixSR::LoadedVersion() { return loadedVersion.load(); }

static std::mutex folderLock;
static fs::path loadedFolder;

fs::path Nvngx_HelixSR::LoadedFolder()
{
    std::scoped_lock lock(folderLock);
    return loadedFolder;
}

void Nvngx_HelixSR::LoadLibraries()
{
    // The loader's own LoadLibrary: OptiScaler's hooks would hand a FidelityFX name to its own FFX handling
    std::error_code ec;
    for (const auto& path : Candidates())
    {
        if (!fs::is_regular_file(path, ec))
            continue;

        // Set before the load: HelixSR's DLL can load its helixsr-fg files while it starts
        {
            std::scoped_lock lock(folderLock);
            loadedFolder = path.parent_path().lexically_normal();
        }

        HMODULE module = NtdllProxy::LoadLibraryExW_Ldr(path.c_str(), NULL, 0);
        if (module == nullptr)
        {
            LOG_WARN("NVIDIA FG Lite: {} can't be loaded", wstring_to_string(path.wstring()));
            continue;
        }

        // A DLL serves DLSS frame generation only when it says so (HelixSR_NgxFgVersion); anything else, an upscaler
        // included, is refused before any of its NGX entry points is taken
        using VersionFn = uint32_t (*)();
        const auto version = (VersionFn) GetProcAddress(module, "HelixSR_NgxFgVersion");
        if (version == nullptr || version() < 1)
        {
            LOG_WARN("NVIDIA FG Lite: {} doesn't serve DLSS frame generation (no HelixSR_NgxFgVersion)",
                     wstring_to_string(path.wstring()));
            FreeLibrary(module);
            continue;
        }

        ngx.dll = module;
        loadedVersion = version();
        LOG_INFO("NVIDIA FG Lite: HelixSR frame generation from {} (NGX FG version {})",
                 wstring_to_string(path.wstring()), loadedVersion.load());
        break;
    }

    if (ngx.dll == nullptr)
    {
        LOG_WARN("NVIDIA FG Lite selected but no HelixSR 2.0.0 frame generation DLL was found");
        return;
    }

    LoadDx12Exports(); // ILION 1.5: shared with the other replacements (Nvngx_DllProxy)

    // HelixSR hands Init_Ext's arguments to NVIDIA's core (helixsr-fg\_nvngx.dll) as they come. Given a parameters
    // object, the core read a log callback out of it and jumped to an address that isn't code (Cyberpunk, 2026-12-23)
    runtimeInitExt = true;

    // The executor HelixSR loads by this path when frame generation starts; loaded now, it's the same one later
    if (const auto executor = LoadedFolder() / L"helixsr-fg" / L"nvexec64.dll"; fs::is_regular_file(executor, ec))
        NvexecRelay::Install(NtdllProxy::LoadLibraryExW_Ldr(executor.c_str(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH));

    if (ngx.D3D12_Init == nullptr || ngx.D3D12_CreateFeature == nullptr || ngx.D3D12_EvaluateFeature == nullptr)
        LOG_WARN("NVIDIA FG Lite: the DLL lacks NVSDK_NGX_D3D12 entry points");
}
