// ILION 1.5.2: Mochizuki Neural Rendering as an NR provider of ILION, the FSR 4 way: ILION ships
// and loads the provider's original files, untouched, and drives it; the provider processes.
//
// The engine is mochizuki0323's DLSSNR-AMD (MIT, https://gitlab.com/mochizuki0323/DLSSNR-AMD), its original
// dlssnr-amd.asi and data. Layout, one folder per version (an update = a new folder, no ILION rebuild):
//   <game>\ILION\NR\Mochizuki\<version>\dlssnr-amd.asi          the plugin, loaded by ILION from here
//   <game>\ILION\NR\Mochizuki\<version>\dlssnr-amd\             its data (networks' code, shaders, default ini)
//   <game>\ILION\NR\Mochizuki\<version>\Licencias\              its licences
//   <game>\ILION\NR\Mochizuki\Modelos\*.bin                      the networks' weights, made on this PC from the user's
//                                                                own nvngx_dlssnr.dll (never shipped); linked into the
//                                                                version's dlssnr-amd\ at start
// The plugin always reads its data and ini beside the module that loads it (ILION's dll, the game's folder): ILION
// keeps <game>\dlssnr-amd as a junction to the chosen version's data and <game>\dlssnr-amd.ini as the settings ILION
// writes (the plugin reloads it live). Everything of the plugin's own UI (menu, OSD, sounds, hotkeys) is switched off.
#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace DlssNr::Mochi
{
// Mochizuki is ILION's Neural Rendering provider: in use whenever a version is installed in ILION\NR\Mochizuki
// ([DlssNr] NrBackend=none keeps it unloaded)
bool Chosen();
// The network ran on frames within the last seconds (the NR lamp)
bool RecentlyActive();
// dlssnr-amd.asi was loaded into this process (by ILION's plugin loader)
bool Loaded();
// The chosen version is installed and the junction to it is in place (after PrepareBeforeLoad)
bool FilesPresent();
// The same for what is drawn: its files are looked at on another thread every few seconds, never at a present
bool FilesPresentSeen();
std::vector<std::string> VersionsSeen();
bool InstalledSeen(); // a version is installed, looked at in the same way
std::filesystem::path IniPath();
std::filesystem::path ProviderRoot(); // <game>\ILION\NR\Mochizuki
std::vector<std::string> Versions();  // installed version folders, newest first
std::string ActiveVersion();          // the one this run uses ("" none)
std::string LastError();              // why the provider could not be prepared ("" none)
// AMD RDNA 3, RDNA 3.5 or RDNA 4 in the machine (Mochizuki's targets); detail lists the adapters seen
struct GpuCheck
{
    bool ok = false;
    std::string detail;
};
GpuCheck SupportedGpu();

// Called by the plugin loader when the provider is chosen: picks the version, puts the junction and the models in place,
// forces the settings ILION requires and opens ILION's diagnostics log. Returns the plugin to load, or nothing (the
// reason is in LastError and the log; the game runs without Mochizuki, never a crash).
std::optional<std::filesystem::path> PrepareBeforeLoad();
// Called by the plugin loader when another provider is chosen: removes ILION's junction (only one that points into
// ILION\NR\Mochizuki), so nothing of Mochizuki stays active
void ReleaseWhenNotChosen();
void NoteLoaded(void* module);

// The settings ILION manages, read back from dlssnr-amd.ini
struct Settings
{
    bool enabled = true;
    int model = 0;        // index into Models()
    int placement = 1;    // 0 after the upscaler, 1 before it, 2 at Present
    float workingScale = 1.0f;
    int style = 0;        // 0 Standard, 1 Natural, 2 Cinematic
    float intensity = 1.0f, localTone = 1.0f, localStructure = 1.0f, skinStructure = -1.0f;
    bool autoMask = true, noiseEveryFrame = true, preHistory = true;
    float postHistory = 1.0f;
    float transferStrength = 1.0f, colourStrength = 1.0f, maxRatio = 2.0f;
    int passes = 1;
    bool skinProtection = false;
    bool spatial = false;
    float spatialCenter = 80.0f, spatialWork = 90.0f;
    int residency = 2; // networks not running: 0 auto, 1 resident, 2 offload (RAM), 3 minimal (rebuilt)
    // Frame reuse (Mochizuki 0.1.1, Unidirectional: no picture delay): 0 off, 1 the network whole on its frame, 2 the
    // network split over the frames. Off at every start
    int reuse = 0;
    int reuseFrames = 1; // frames rebuilt after each NR frame, 1-7
};
Settings Read();
void Write(const Settings& s);

// The networks offered (the ini names)
int ModelCount();
const char* ModelIni(int i);
const char* ModelLabel(int i);

// Frame counters ILION measures itself (never the plugin's figures): upscaler evaluates (the game's rendered frames)
// and presents
void NoteEvaluate();
void NotePresent();

// The plugin's status page, as last read. Optional ([DlssNr] MochiStatus), version-checked and fault-guarded: an
// unknown layout or an unreadable page only turns it off (statusMode says why), never a crash.
struct Status
{
    bool valid = false;
    std::string statusMode; // "ok", "desactivada", "buscando", "version N no compatible", "error de lectura"
    bool nrOn = false, building = false;
    unsigned route = 0, placement = 0, passes = 0, net = 99;
    float gpuMs = 0, networkMs = 0;
    unsigned width = 0, height = 0, nrWidth = 0, nrHeight = 0, renderWidth = 0, renderHeight = 0;
    std::string state;
    unsigned layerState = 0; // the layer's last run: 0 none lately, 1 ran, 2 building its network, 3 skipped (note)
    std::string note;        // why the layer was skipped, or what it waits for
    std::string reuseNote;   // 0.1.1 frame reuse: why it does not run, or what it does ("" none)
    float reuseShare = 1.0f; // share of the game's frames the network ran on lately (1 without frame reuse)
    unsigned vramNrMiB = 0, vramProcessMiB = 0, vramBudgetMiB = 0;
};
Status Poll();
const char* NetName(unsigned net);

// ILION's own measures, over the last second
struct Rates
{
    float baseFps = 0;       // upscaler evaluates per second: frames the game rendered
    float presentedFps = 0;  // the game's presents per second through ILION's swap chain (frame generation's own
                             // generated frames may not pass there: see ILION's overlay for the displayed rate)
    float nrPerSec = 0;      // network runs per second: baseFps while the layer ran each frame (x passes), else 0
    unsigned ramMiB = 0;     // the process's private memory
};
Rates RatesNow();

// Once a frame from the menu (cheap): writes a status line to ILION's diagnostics log every few seconds and on changes
void Tick();
} // namespace DlssNr::Mochi
