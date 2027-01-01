#pragma once

#include "SysUtils.h"
#include "Config.h"

#include <misc/CustomProviders.h>
#include <misc/IdentifyGpu.h>

#include <filesystem>
#include <string>
#include <vector>

// ILION 1.5.5 Experimental (External MFG): an optional text file beside an external DLSSG replacement, written by who
// prepares it, that tells ILION what the replacement needs before it is loaded:
//
//   custom/<name>/ilion_provider.ini
//     [Provider]  Version = 1.2.3            shown in the menu
//                 DllSha256 = <hex>          the dll that version was prepared with; another one is told, not refused
//                 Gpu = rdna2,rdna3,rdna4    architectures it runs on (empty = any)
//     [Requires]  <n> = <what> | <file>;<other place> [| sha256=<hex>] [| magic=<hex>] [| gpu=rdna3]
//                                            files are relative to the dll's folder, or absolute with %VARIABLES%
//     [Compat]    FfxNoSwapchain = <AMD's dll>  completes its calls to that dll, see misc/ExternalFfxFix.h
//                 WriteDisableInterpolation = 1  answers Streamline for it, see DlssgOutputGate_Dx12.h
//                 WriteOutputReal = 1  hands Streamline the rendered frame for it, see DlssgOutputGate_Dx12.h
//     [Menu]      Hide = <text>;<text>       controls of its own tab that ILION already manages, by how their name starts
//
// Nothing about any particular replacement is written in ILION, and one without this file works as it always did. The
// checks only read files: they run when the menu lists it and before its dll is loaded, never while it generates.
namespace CustomProviderManifest
{
enum class State
{
    NoManifest, // Nothing to check: its dll is there, what it needs isn't known
    Ready,
    MissingDll,
    MissingFile,
    InvalidFile, // It's there, but it isn't the one needed (hash or format)
    UnsupportedGpu
};

struct Requirement
{
    std::string what;
    std::vector<std::string> files; // The first one that is valid is used
    std::string sha256;
    std::string magic; // First bytes of the file, in hex
    std::vector<std::string> gpus;
};

struct Manifest
{
    bool present = false;
    std::string version;
    std::string dllSha256;
    std::vector<std::string> gpus;
    std::vector<Requirement> requirements;
    std::vector<std::string> hide;
    std::string ffxNoSwapchain; // misc/ExternalFfxFix.h
    bool writeDisableInterpolation = false; // framegen/nvngx/DlssgOutputGate_Dx12.h
    bool writeOutputReal = false;           // framegen/nvngx/DlssgOutputGate_Dx12.h
};

struct Status
{
    State state = State::NoManifest;
    std::string what;    // The requirement that fails
    std::string file;    // Its file
    std::string version; // From the manifest
    std::string dll;     // File name of the provider's dll
    bool otherDll = false; // The dll isn't the one the manifest was written for

    bool Usable() const { return state == State::NoManifest || state == State::Ready; }
};

// Read once per provider, the pointer stays valid
const Manifest& Get(const std::string& name);

// Checked again two seconds after the last time at most, files are only hashed when they change
Status Check(const std::string& name);

// Its dll is loaded and nothing of it was called yet: what [Compat] asks for is put in place
void DllLoaded(const std::string& name, HMODULE dll);

// Whether its manifest hides a control, a section or a text of its own tab
bool Hides(const std::string& name, const char* text);

// What is wrong, in English, for the log and as the key of the menu's translation
const char* StateText(State state);
std::string Describe(const Status& status);

// The same text for a name for as long as the process lives (names are shown through const char*)
const char* StableName(const std::string& name);

// DLSSG replacements from custom folders or plugins that the menu lists by themselves: without the ones ILION has an
// entry of its own for
std::vector<std::string> ListDlssg();

// d4r's plugin, which has no manifest
bool IsD4r(const std::string& name);
} // namespace CustomProviderManifest
