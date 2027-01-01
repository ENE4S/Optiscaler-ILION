#include "pch.h"

#include "CustomProviderManifest.h"
#include "ExternalFfxFix.h"
#include <State.h>
#include <misc/IdentifyGpu.h>

#include <fsr4/FSR4Versions.h>

#include <SimpleIni.h>

#include <fstream>
#include <map>
#include <set>

namespace CustomProviderManifest
{
namespace
{
constexpr ULONGLONG CheckIntervalMs = 2000;

// Folders ILION runs through its own entries (Nvngx_XeMfgXmx, Nvngx_ApexFg, Nvngx_FakeMichau)
constexpr const char* OwnEntries[] = { "XeMFG XMX", "Apex Neural Rendering FG", "DLSSG-XeFG", "dlssg-to-xefg" };

std::string Trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};

    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string Lower(std::string text)
{
    std::ranges::transform(text, text.begin(), [](unsigned char c) { return (char) std::tolower(c); });
    return text;
}

std::vector<std::string> Split(const std::string& text, char separator)
{
    std::vector<std::string> parts;
    size_t start = 0;

    while (start <= text.size())
    {
        const auto end = std::min(text.find(separator, start), text.size());

        if (auto part = Trim(text.substr(start, end - start)); !part.empty())
            parts.push_back(std::move(part));

        start = end + 1;
    }

    return parts;
}

std::optional<Requirement> ParseRequirement(const std::string& text)
{
    const auto fields = Split(text, '|');
    if (fields.size() < 2)
        return std::nullopt;

    Requirement requirement;
    requirement.what = fields[0];
    requirement.files = Split(fields[1], ';');

    for (size_t i = 2; i < fields.size(); i++)
    {
        const auto equals = fields[i].find('=');
        if (equals == std::string::npos)
            continue;

        const auto key = Lower(Trim(fields[i].substr(0, equals)));
        const auto value = Lower(Trim(fields[i].substr(equals + 1)));

        if (key == "sha256")
            requirement.sha256 = value;
        else if (key == "magic")
            requirement.magic = value;
        else if (key == "gpu")
            requirement.gpus = Split(value, ',');
    }

    if (requirement.files.empty())
        return std::nullopt;

    return requirement;
}

Manifest Read(const std::string& name)
{
    Manifest manifest;

    if (name.empty())
        return manifest;

    const auto path = CustomProviders::Folder(name) / L"ilion_provider.ini";
    std::error_code error;

    if (!std::filesystem::is_regular_file(path, error))
        return manifest;

    CSimpleIniA ini;
    ini.SetUnicode();

    if (ini.LoadFile(path.c_str()) != SI_OK)
    {
        LOG_WARN("{} can't be read", wstring_to_string(path.wstring()));
        return manifest;
    }

    manifest.present = true;
    manifest.version = Trim(ini.GetValue("Provider", "Version", ""));
    manifest.dllSha256 = Lower(Trim(ini.GetValue("Provider", "DllSha256", "")));
    manifest.gpus = Split(Lower(ini.GetValue("Provider", "Gpu", "")), ',');
    manifest.ffxNoSwapchain = Trim(ini.GetValue("Compat", "FfxNoSwapchain", ""));
    manifest.writeDisableInterpolation = ini.GetLongValue("Compat", "WriteDisableInterpolation", 0) != 0;
    manifest.writeOutputReal = ini.GetLongValue("Compat", "WriteOutputReal", 0) != 0;
    manifest.hide = Split(ini.GetValue("Menu", "Hide", ""), ';');

    CSimpleIniA::TNamesDepend keys;
    ini.GetAllKeys("Requires", keys);
    keys.sort(CSimpleIniA::Entry::LoadOrder());

    for (const auto& key : keys)
    {
        const std::string text = ini.GetValue("Requires", key.pItem, "");

        if (auto requirement = ParseRequirement(text); requirement.has_value())
            manifest.requirements.push_back(std::move(*requirement));
        else
            LOG_WARN("{}: [Requires] {} isn't understood: {}", wstring_to_string(path.wstring()), key.pItem, text);
    }

    LOG_INFO("Custom {}: manifest read, version {}, {} requirements", name, manifest.version,
             manifest.requirements.size());

    return manifest;
}

std::string DetectGpuName()
{
    // The detection creates devices, a provider loaded from it would wait on itself
    if (IdentifyGpu::isDetecting())
        return {};

    const auto gpu = IdentifyGpu::getPrimaryGpu();

    if (gpu.vendorId == VendorId::Invalid)
        return {};
    if (gpu.vendorId == VendorId::Nvidia)
        return "nvidia";
    if (gpu.vendorId == VendorId::Intel)
        return "intel";
    if (gpu.vendorId != VendorId::AMD)
        return "other";

    switch (gpu.amdHwGeneration)
    {
    case device_info::HwGeneration::kGfx10_3:
        return "rdna2";
    case device_info::HwGeneration::kGfx11:
    case device_info::HwGeneration::kGfx11_5:
        return "rdna3";
    case device_info::HwGeneration::kGfx12:
        return "rdna4";
    case device_info::HwGeneration::kUndefinedGeneration:
        return {};
    default:
        return "amd";
    }
}

// Empty when it isn't known yet: nothing is refused for it then. Asked outside the locks of the checks, the detection
// has its own
std::string GpuName()
{
    static std::mutex mutex;
    static std::string known;

    {
        std::scoped_lock lock(mutex);
        if (!known.empty())
            return known;
    }

    auto name = DetectGpuName();

    std::scoped_lock lock(mutex);
    if (known.empty())
        known = name;

    return name;
}

bool AppliesTo(const std::vector<std::string>& gpus, const std::string& gpu)
{
    return gpus.empty() || gpu.empty() || std::ranges::contains(gpus, gpu);
}

std::filesystem::path Resolve(const std::filesystem::path& folder, const std::string& file)
{
    const auto wide = string_to_wstring(file);
    wchar_t expanded[2048] {};

    if (const DWORD length = ExpandEnvironmentStringsW(wide.c_str(), expanded, (DWORD) std::size(expanded));
        length == 0 || length > std::size(expanded))
        return folder / wide;

    const std::filesystem::path path(expanded);
    return path.is_absolute() ? path : folder / path;
}

// Hash of the file, kept until its size or its date change
std::string Hash(const std::filesystem::path& path)
{
    struct Known
    {
        uintmax_t size = 0;
        std::filesystem::file_time_type time {};
        std::string hash;
    };
    static std::map<std::wstring, Known> cache;

    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    const auto time = std::filesystem::last_write_time(path, error);

    auto& known = cache[path.wstring()];
    if (known.hash.empty() || known.size != size || known.time != time)
        known = { size, time, Lower(FSR4Versions::Sha256(path.wstring())) };

    return known.hash;
}

std::string FirstBytes(const std::filesystem::path& path, size_t count)
{
    std::ifstream file(path, std::ios::binary);
    std::string hex;

    for (size_t i = 0; i < count; i++)
    {
        const int byte = file.get();
        if (byte == std::char_traits<char>::eof())
            break;

        hex += std::format("{:02x}", byte);
    }

    return hex;
}

Status CheckNow(const std::string& name, const std::string& gpu)
{
    Status status;
    const auto& manifest = Get(name);
    status.version = manifest.version;

    // A plugin's provider has no folder of its own
    const auto dll = CustomProviders::DllPath(name, CustomProviders::Kind::Dlssg);
    if (dll.empty())
    {
        if (!CustomProviders::FindPlugin(name, CustomProviders::Kind::Dlssg).has_value())
        {
            status.state = State::MissingDll;
            status.file = "nvngx_dlssg.dll";
        }
        return status;
    }

    status.dll = wstring_to_string(dll.filename().wstring());

    if (!manifest.present)
        return status;

    // Without its own dll the one picked is any other of the folder, like AMD's beside it
    if (!CustomProviders::HasExport(name, CustomProviders::Kind::Dlssg, "NVSDK_NGX_D3D12_CreateFeature") &&
        !CustomProviders::HasExport(name, CustomProviders::Kind::Dlssg, "NVSDK_NGX_VULKAN_CreateFeature"))
    {
        status.state = State::MissingDll;
        status.file = "nvngx_dlssg.dll";
        status.dll.clear();
        return status;
    }

    status.otherDll = !manifest.dllSha256.empty() && Hash(dll) != manifest.dllSha256;

    if (!AppliesTo(manifest.gpus, gpu))
    {
        status.state = State::UnsupportedGpu;
        return status;
    }

    for (const auto& requirement : manifest.requirements)
    {
        if (!AppliesTo(requirement.gpus, gpu))
            continue;

        bool valid = false, found = false;

        for (const auto& file : requirement.files)
        {
            const auto path = Resolve(dll.parent_path(), file);
            std::error_code error;

            if (!std::filesystem::is_regular_file(path, error) || std::filesystem::file_size(path, error) == 0)
                continue;

            found = true;
            valid = (requirement.magic.empty() ||
                     FirstBytes(path, requirement.magic.size() / 2) == requirement.magic) &&
                    (requirement.sha256.empty() || Hash(path) == requirement.sha256);

            if (valid)
                break;
        }

        if (!valid)
        {
            status.state = found ? State::InvalidFile : State::MissingFile;
            status.what = requirement.what;
            status.file = requirement.files.front();
            return status;
        }
    }

    status.state = State::Ready;
    return status;
}
} // namespace

const Manifest& Get(const std::string& name)
{
    static std::mutex mutex;
    static std::map<std::string, Manifest> manifests; // Its nodes don't move

    const auto key = Lower(name);
    std::scoped_lock lock(mutex);

    auto it = manifests.find(key);
    if (it == manifests.end())
        it = manifests.emplace(key, Read(name)).first;

    return it->second;
}

Status Check(const std::string& name)
{
    struct Checked
    {
        Status status;
        ULONGLONG at = 0;
    };
    static std::mutex mutex;
    static std::map<std::string, Checked> checks;

    const auto now = GetTickCount64();
    const auto gpu = GpuName();
    std::scoped_lock lock(mutex);
    auto& checked = checks[Lower(name)];

    if (checked.at == 0 || now - checked.at >= CheckIntervalMs)
    {
        const auto before = checked.status.state;
        const bool first = checked.at == 0;

        checked.status = CheckNow(name, gpu);
        checked.at = std::max<ULONGLONG>(now, 1);

        if (first || before != checked.status.state)
            LOG_INFO("Custom DLSSG {}: {}{}", name, Describe(checked.status),
                     checked.status.otherDll ? " (its dll isn't the one its manifest was written for)" : "");
    }

    return checked.status;
}

bool Hides(const std::string& name, const char* text)
{
    if (text == nullptr)
        return false;

    // D4R has no manifest: its models are in ILION's own lists, and its Ray Reconstruction and frame generator
    // aren't used here
    if (IsD4r(name))
    {
        const std::string_view label(text);
        const auto title = label.substr(0, label.find("##"));
        constexpr std::string_view hidden[] = { "DLSS Model", "RR Model", "Ray Reconstruction", "Super Resolution", "Denoiser", "RR Denoiser",
                                                "FSR RR Detail", "RR Model F Scale", "Speed", "FG Model", "FG Speed", "FG Maximum", "Contributors", "Reload d4r.ini",
                                                // Sends times to a site of D4R's: not something of ILION's menu
                                                "Share Performance", "Share my DLSS times", "Privacy", "Open my report", "Copy link",
                                                "Delete my results" };
        // Only RDNA 4 has its fast mode
        if (title == "DLSS Speed" && IdentifyGpu::getPrimaryGpu().amdHwGeneration != device_info::HwGeneration::kGfx12)
            return true;
        return std::ranges::any_of(hidden, [&](std::string_view h) { return title == h; }) || title.starts_with("Frame Generation") ||
               title.starts_with("Thank you") || title.starts_with("Installed models") || title.starts_with("Active ") ||
               title.starts_with("Your report") || title.starts_with("Nothing is measured") || title.starts_with("Press Save Settings");
    }

    return std::ranges::any_of(Get(name).hide, [text](const std::string& start)
                               { return strncmp(text, start.c_str(), start.size()) == 0; });
}

void DllLoaded(const std::string& name, HMODULE dll)
{
    if (const auto& ffxDll = Get(name).ffxNoSwapchain; !ffxDll.empty())
        ExternalFfxFix::Install(dll, name, ffxDll);
}

const char* StateText(State state)
{
    switch (state)
    {
    case State::NoManifest:
        return "Found; it doesn't say what else it needs";
    case State::Ready:
        return "Ready: all its files are in place";
    case State::MissingDll:
        return "Its DLL is missing";
    case State::MissingFile:
        return "A file is missing";
    case State::InvalidFile:
        return "A file isn't the one it needs";
    case State::UnsupportedGpu:
        return "It doesn't support this GPU";
    default:
        return "?";
    }
}

std::string Describe(const Status& status)
{
    std::string text = StateText(status.state);

    if (!status.what.empty())
        text += std::format(": {} ({})", status.what, status.file);
    else if (!status.file.empty())
        text += std::format(": {}", status.file);

    return text;
}

const char* StableName(const std::string& name)
{
    static std::mutex mutex;
    static std::set<std::string> names; // Its nodes don't move

    std::scoped_lock lock(mutex);
    return names.insert(name).first->c_str();
}

bool IsD4r(const std::string& name) { return _stricmp(name.c_str(), "D4R") == 0; }

// D4R always registers a frame generator, but it only works once its installer has prepared NVIDIA's (it writes this
// in its ini, with the game closed), and only on AMD
static bool D4rGeneratorReady()
{
    static const bool prepared = []
    {
        std::filesystem::path plugins(Config::Instance()->PluginPath.value_or(L"plugins"));
        if (plugins.is_relative())
            plugins = Util::DllPath().parent_path() / plugins;
        wchar_t backend[32] = {};
        GetPrivateProfileStringW(L"FrameGeneration", L"Backend", L"off", backend, (DWORD) std::size(backend), (plugins / L"d4r" / L"d4r.ini").c_str());
        return _wcsicmp(backend, L"dlssg") == 0;
    }();
    return prepared && IdentifyGpu::getPrimaryGpu().vendorId == VendorId::AMD;
}

std::vector<std::string> ListDlssg()
{
    // A folder with a manifest and no dll (quarantined, not copied) is listed too, so the menu can say what is missing
    static const auto incomplete = []
    {
        std::vector<std::string> found;
        std::error_code error;

        for (auto& entry : std::filesystem::directory_iterator(CustomProviders::Root(), error))
        {
            std::error_code ignored;
            auto name = wstring_to_string(entry.path().filename().wstring());

            if (std::filesystem::is_directory(entry.path() / CustomProviders::Info(CustomProviders::Kind::Dlssg).folder, ignored) &&
                Get(name).present)
                found.push_back(std::move(name));
        }

        return found;
    }();

    auto names = CustomProviders::List(CustomProviders::Kind::Dlssg);

    for (const auto& name : incomplete)
        if (!CustomProviders::Contains(names, name))
            names.push_back(name);

    // One already chosen stays listed, so the menu can say what is used
    if (!IsD4r(::State::Instance().fgNvngxCustom) && !D4rGeneratorReady())
        std::erase_if(names, IsD4r);

    std::erase_if(names,
                  [](const std::string& name)
                  {
                      return std::ranges::any_of(OwnEntries, [&name](const char* own)
                                                 { return _stricmp(own, name.c_str()) == 0; });
                  });

    return names;
}
} // namespace CustomProviderManifest
