#pragma once

#include "SysUtils.h"
#include <Config.h>

#include <imgui/imgui.h>
#include "ilion_theme.h"

class ScopedIndent
{
  public:
    explicit ScopedIndent(float indent = 16.0f) : m_indent(indent) { ImGui::Indent(m_indent); }

    ~ScopedIndent() { ImGui::Unindent(m_indent); }

  private:
    float m_indent;
};

class ScopedID
{
  public:
    explicit ScopedID(const char* id) { ImGui::PushID(id); }

    ~ScopedID() { ImGui::PopID(); }
};

struct ImGuiWindow;

// Draws a rectangle around everything drawn while it is alive. Nothing is drawn when it stays empty
class ScopedCard
{
  public:
    explicit ScopedCard(const char* title = nullptr);
    ~ScopedCard();

    ScopedCard(const ScopedCard&) = delete;
    ScopedCard& operator=(const ScopedCard&) = delete;

    // Turns a separator text into the title of the card when it's the first thing in it
    static bool TryTitle(const char* label);

    // Inside a frame of the page: the cards give their content only, without their own edge and first title
    inline static bool bare = false;
    inline static bool bareTitled = false;

    // With a filter set, only the box with the same id is drawn
    static bool Shows(const char* id);
    static void SetFilter(const char* id);
    static void SetStrictFilter(bool strict);

  private:
    inline static ScopedCard* _current = nullptr;

  public:
    // ILION dev.59: cards of one function laid out in the two columns of a table, in reading order: the left column
    // takes the first cards up to about half of their height (measured on the last frame), the right one the rest
    inline static bool flow = false;
    inline static int flowIndex = 0;
    inline static int flowBreak = 1;
    inline static std::vector<float> flowHeights;
    inline static void* flowTable = nullptr; // the table of the flow: a card inside another table never breaks it
    inline static bool flowBroken = false;

    // ILION 1.5: a card closed while stretchTo is above its bottom grows down to it (the two columns end even);
    // stretchAdded keeps what was added, so the natural height of a column can still be measured
    inline static float stretchTo = 0.0f;
    inline static float stretchAdded = 0.0f;

  private:
    int _flowSlot = -1;
    inline static const char* _filter = nullptr;

    // With it set, the filter also applies to cards drawn inside of another card
    inline static bool _strictFilter = false;

    ImGuiWindow* _window = nullptr;
    ImDrawListSplitter _splitter;
    ImVec2 _min {};
    ImVec2 _pad {};
    float _width = 0.0f;
    float _contentStartY = 0.0f;
    float _oldWorkRectMaxX = 0.0f;
    float _oldContentRectMaxX = 0.0f;
    bool _active = false;
    bool _hasTitle = false;
};

// Content belongs inside of the scope, the header has a window of its own that ends with it
class ScopedCollapsingHeader
{
  public:
    explicit ScopedCollapsingHeader(const char* label, ImGuiTreeNodeFlags flags = 0)
    {
        if (IlionTheme::Tiles::On())
        {
            _headerOpen = IlionTheme::Tiles::page.open;
            return;
        }

        ImGui::PushID(label);

        const bool inView = ImGui::BeginChild("##CollapsingHeaderChild", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY,
                                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        // ImGui skips windows that are scrolled out of view and CollapsingHeader always returns false in them. An open
        // header has to stay open there, otherwise the height of the page could change with the scroll position
        if (inView || IlionTheme::Tiles::On())
            _headerOpen = IlionTheme::CollapsingHeader(label, flags);
        else
            _headerOpen =
                ImGui::GetStateStorage()->GetBool(ImGui::GetID(label), (flags & ImGuiTreeNodeFlags_DefaultOpen) != 0);

        _active = true;
    }

    bool IsHeaderOpen() const { return _headerOpen; }

    ~ScopedCollapsingHeader()
    {
        if (_active)
        {
            ImGui::EndChild();
            ImGui::PopID();
        }
    }

  private:
    bool _active = false;
    bool _headerOpen = false;
};

template <typename T> struct MenuOption
{
    T value;
    std::string label;
    std::string tooltip;
    bool disabled = false;
    bool hidden = false;
    std::string note;   // ILION: it can be picked, but this is known about it now: drawn dim beside its name
    std::string accent; // ILION dev.51-exp4: a part of the label drawn in radioactive orange (empty = none)
    const ImVec4* accentColour = nullptr; // Another colour for that part

    MenuOption& set_disabled(bool condition, const std::string& reason = "")
    {
        if (condition)
        {
            disabled = true;
            if (!reason.empty())
                tooltip = reason;
        }
        return *this;
    }

    MenuOption& set_hidden(bool condition)
    {
        if (condition)
        {
            hidden = true;
        }
        return *this;
    }
};

class MenuCommon
{
  private:
    // internal values
    inline static HWND _handle = nullptr;
    inline static bool _isVisible = false;
    inline static bool _isInited = false;
    inline static bool _isUWP = false;

    // mipmap calculations
    inline static bool _showMipmapCalcWindow = false;
    inline static bool _showHudlessWindow = false;
    inline static float _mipBias = 0.0f;
    inline static float _mipBiasCalculated = 0.0f;
    inline static uint32_t _mipmapUpscalerQuality = 0;
    inline static float _mipmapUpscalerRatio = 0;
    inline static uint32_t _displayWidth = 0;
    inline static uint32_t _renderWidth = 0;

    inline static UINT64 _frameCount = 0;

    // reflex
    inline static float _limitFps = std::numeric_limits<float>::infinity();

    // ffx
    inline static int _ffxFGIndex = -1;

    // output scaling
    inline static float _ssRatio = 0.0f;
    inline static bool _ssEnabled = false;
    inline static Scaler _ssDownsampler = Scaler::FSR1;

    // ui scale
    inline static int _selectedScale = 0;

    // overlay states
    inline static bool _dx11Ready = false;
    inline static bool _dx12Ready = false;
    inline static bool _vulkanReady = false;

    // Blurred game image provided by the renderer, drawn behind the main menu window
    inline static ImTextureID _bgBlurTexture = ImTextureID_Invalid;
    inline static ImVec2 _bgBlurUVScale { 1.0f, 1.0f };
    inline static bool _bgBlurUsed = false;
    inline static bool _drawnReused = false;
    inline static bool _drawnValid = false;

    inline static void ShowTooltip(const char* tip);

    inline static void ShowResetButton(CustomOptional<bool, NoDefault>* initFlag, std::string buttonName);
    inline static void ReInitUpscaler();

    inline static void SeparatorWithHelpMarker(const char* label, const char* tip);

    inline static bool SliderUInt(const char* label, uint32_t* v, uint32_t v_min, uint32_t v_max,
                                  const char* format = "%d", ImGuiSliderFlags flags = 0);

    static Upscaler GetBackendCode(const API api);
    static void GetCurrentBackendInfo(const API api, Upscaler& upscaler, std::string* name);
    static void RenderUpscalerCombo(const API api, Upscaler currentUpscaler, const std::vector<Upscaler>& options);
    static void AddDx11Backends(Upscaler upscaler);
    static void AddDx12Backends(Upscaler upscaler);
    static void AddVulkanBackends(Upscaler upscaler);
    template <HasDefaultValue B> static void AddResourceBarrier(std::string name, CustomOptional<int32_t, B>* value);
    template <typename TOption>
    static bool ConfigCheckbox(const char* label, TOption& option, const char* tip = nullptr,
                               bool needsRestart = false);
    template <HasDefaultValue B> static void AddDLSSRenderPreset(std::string name, CustomOptional<uint32_t, B>* value);
    template <HasDefaultValue B> static void AddDLSSDRenderPreset(std::string name, CustomOptional<uint32_t, B>* value);
    template <typename TStorage, typename T>
    static void PopulateCombo(const std::string& name, TStorage& currentValue,
                              const std::vector<MenuOption<T>>& options);

    struct RenderMenuContext;

    // ILION: what the frame generation in use really does (multiplier, FPS, limiter)
    static void RenderFgState(RenderMenuContext& ctx);
    // ILION: detected UI view, UI drawing options and advanced FG settings (right column of the new interface)
    static bool FgUiAdvancedHasContent(RenderMenuContext& ctx);
    static void RenderFgUiAndAdvanced(RenderMenuContext& ctx);

    // RenderMenu orchestration helpers. These keep the public RenderMenu() flow short
    // while preserving the original ImGui layout and draw order.
    static void UpdateRenderTiming(RenderMenuContext& ctx);
    static void UpdateMenuInputMode(RenderMenuContext& ctx);
    static void HandleMenuShortcuts(RenderMenuContext& ctx);
    static void UpdateVersionAndStartupNotifications(RenderMenuContext& ctx);
    static void BeginMenuFrameIfNeeded(RenderMenuContext& ctx);
    static void RenderSplashWindow(RenderMenuContext& ctx);
    static void RenderNotifications(RenderMenuContext& ctx);
    static void UpdateFrameTimeAverages(RenderMenuContext& ctx);
    static void RenderPerformanceOverlay(RenderMenuContext& ctx);
    static void RenderMainMenuWindow(RenderMenuContext& ctx);

    // RenderMainMenuWindow section helpers. These keep the main window flow readable
    // without changing the existing ImGui layout, labels, or setting side effects.
    static void RenderMainMenuHeaderMessages(RenderMenuContext& ctx);
    static void RenderUpscalerStateMessage(RenderMenuContext& ctx);
    static void RenderMainMenuTabs(RenderMenuContext& ctx);
    static void RenderNeuralRendering(RenderMenuContext& ctx);
    static void PlotLinesWithRange(const char* label, float (*values_getter)(void* data, int idx), void* data,
                                   int values_count, int values_offset, const char* overlay_text, ImVec2 graph_size,
                                   float padding);
    static void RenderCard(RenderMenuContext& ctx, void (*render)(RenderMenuContext&));
    static void RenderFoldedCard(RenderMenuContext& ctx, const char* key, const char* title,
                                 void (*render)(RenderMenuContext&));
    static void RenderPersonalPanel(RenderMenuContext& ctx);
    static void RenderStatusSummary(RenderMenuContext& ctx);

    // Custom tab
    struct MenuBox;
    static const MenuBox* GetMenuBoxes(size_t& count);
    static void RenderMenuBox(RenderMenuContext& ctx, const MenuBox& box);
    // ILION dev.57: the tabs, the content of one tab and the new interface drawn around them
    struct MenuTab;
    static const MenuTab* MenuTabs(size_t& count);
    struct ShellLayout;
    static void RenderMenuTabBody(RenderMenuContext& ctx, int tabIndex, bool scrollChild = true, const ShellLayout* layout = nullptr,
                                  int flow = 0);
    static bool RenderShellColumns(RenderMenuContext& ctx, const MenuTab& tab, const ShellLayout* layout, int flow);
    static void RenderUpscalerDllDiagnostics(RenderMenuContext& ctx); // ILION dev.60: path, hash, hot-swap, verification
    static void RenderFgQuickControls(RenderMenuContext& ctx);        // ILION dev.60: on/off, multiplier and states of FG
    static void RenderIlionShell(RenderMenuContext& ctx);
    static void CloseMainMenu(ImGuiIO& io);
    static void RenderCustomTab(RenderMenuContext& ctx);
    static void RenderProfilesTab(RenderMenuContext& ctx); // ILION Perfiles (prototipo)
    static void RenderCommunityPanel(RenderMenuContext& ctx); // ILION COMMUNITY (columna derecha de PERFILES)
    static void RenderRayReconstructionTab(RenderMenuContext& ctx); // ILION 1.5.0: Mejoras > Ray Reconstruction (OpenRR)
    static void RenderAntiGhostingTab(RenderMenuContext& ctx); // ILION: existing ghosting options, grouped
    static void RenderExternalFgTab(RenderMenuContext& ctx); // ILION: MFG SUPER MOTION engine, Advanced mode only
    static bool RenderOptiFgHudFix(RenderMenuContext& ctx);    // ILION: HUDFix of OptiFG, Anti-Ghosting tab only
    static bool RenderDispatchFlags(RenderMenuContext& ctx);   // ILION: DLSS Enabler Dispatch Flags, Anti-Ghosting tab only
    static void RenderEssentialStrip(RenderMenuContext& ctx);  // ILION: status screens of the Essential mode
    static void RenderReShadeCard(RenderMenuContext& ctx);   // ILION: ReShade card of Graphics
    static void RenderReShadePanel(RenderMenuContext& ctx);  // ILION: ReShade side panel joined to the window
    static void RenderCustomTabSettings(RenderMenuContext& ctx);
    static void RenderStatusInfo(RenderMenuContext& ctx);
    static void RenderDetectedInfo(RenderMenuContext& ctx);
    static void RenderDetectedCard(RenderMenuContext& ctx);
    static void RenderMenuScaleSettings(RenderMenuContext& ctx);
    static void RenderActiveUpscalerSettings(RenderMenuContext& ctx);
    static void RenderFrameGenerationSelection(RenderMenuContext& ctx);
    static void RenderFrameGenerationRuntimeSettings(RenderMenuContext& ctx);
    static void RenderFGModeCombo(RenderMenuContext& ctx, const char* label, int maxInterpolationCount,
                                  CustomOptional<int>* countConfig);
    static void RenderFGModeSlider(RenderMenuContext& ctx, const char* label, int maxInterpolationCount,
                                   CustomOptional<int>* countConfig, const char* tooltip = nullptr,
                                   bool liveCountChange = false);
    static void RenderFsrCommonSettings(RenderMenuContext& ctx);
    static void RenderFramerateSettings(RenderMenuContext& ctx);
    static void RenderVsyncSettings(RenderMenuContext& ctx);
    static void RenderDxgiVsyncSettings(RenderMenuContext& ctx);
    static void RenderPresentModeSettings(RenderMenuContext& ctx);
    static void RenderLowLatencySettings(RenderMenuContext& ctx);
    static void RenderActiveImageSettings(RenderMenuContext& ctx);
    static void RenderUpscaleRatioSettings(RenderMenuContext& ctx);
    static void RenderOutputScalingSettings(RenderMenuContext& ctx);
    static void RenderInitFlagsSettings(RenderMenuContext& ctx);
    static void RenderMagnifierSettings(RenderMenuContext& ctx);
    static void RenderGraphicsColorSettings(RenderMenuContext& ctx);
    static void RenderGraphicsAdvancedSettings(RenderMenuContext& ctx);
    static void RenderGraphicsCompareSettings(RenderMenuContext& ctx);
    static void RenderIntelligentLatency(RenderMenuContext& ctx);
    static void RenderLatencyRegulator(RenderMenuContext& ctx);
    static void RenderQuirksSettings(RenderMenuContext& ctx);
    static void RenderAdvancedSettings(RenderMenuContext& ctx);
    static void RenderLoggingSettings(RenderMenuContext& ctx);
    static void RenderThemeSettings(RenderMenuContext& ctx);
    static void RenderFpsOverlaySettings(RenderMenuContext& ctx);
    static void RenderUpscalerInputsSettings(RenderMenuContext& ctx);
    static void RenderApiAndTextureSettings(RenderMenuContext& ctx);
    static void RenderKeybindSettings(RenderMenuContext& ctx);
    static void RenderMainMenuFooter(RenderMenuContext& ctx);
    static void RenderFrameTimeGraph(RenderMenuContext& ctx);
    static void RenderUpscalerTimeGraph(RenderMenuContext& ctx);
    static void RenderShaderTimes(RenderMenuContext& ctx);
    static void RenderMainMenuBottomBar(RenderMenuContext& ctx);
    static void RenderBasicPanel(RenderMenuContext& ctx);
    static void RenderBenchmark(RenderMenuContext& ctx);
    static void CloseMenu(ImGuiIO& io);
    static void RenderMipmapBiasWindow(RenderMenuContext& ctx, ImGuiWindowFlags flags);
    static void RenderHudlessResourcesWindow(RenderMenuContext& ctx, ImGuiWindowFlags flags);

    static void UpdateManualInput(HWND targetHwnd);

  public:
    static void Dx11Inited()
    {
        _dx11Ready = true;
        DropDrawn();
    }
    static void Dx12Inited()
    {
        _dx12Ready = true;
        DropDrawn();
    }
    static void VulkanInited()
    {
        _vulkanReady = true;
        DropDrawn();
    }

    // ILION: the menu and the overlay are built up to 125 times a second and what was built is drawn on every present.
    // True if the last RenderMenu gave the drawing that was already built: ImGui::Render has nothing to do
    static bool DrawnReused() { return _drawnReused; }
    // What was built can't be drawn again (the renderer or its textures were made anew)
    static void DropDrawn() { _drawnValid = false; }
    static bool IsInited() { return _isInited; }
    static bool IsVisible() { return _isVisible; }
    static HWND Handle() { return _handle; }

    // Texture should cover the whole display, uvScale is the part of it matching the display
    static void SetBackgroundBlur(ImTextureID texture, ImVec2 uvScale = ImVec2(1.0f, 1.0f))
    {
        _bgBlurTexture = texture;
        _bgBlurUVScale = uvScale;
        _bgBlurUsed = false;
    }

    // True if the last RenderMenu call drew the blur texture, so the renderer needs to update it
    static bool BackgroundBlurUsed() { return _bgBlurUsed; }

    static bool RenderMenu();
    static void Init(HWND InHwnd, bool isUWP);
    static void Shutdown();
    static void HideMenu();
    static void Present();
    static void ApplyThemeStyle();
    static void ChooseUiStyle(Config* config, int style);

    // ILION 1.5 (upstream): Vulkan FG outputs present the generated frames on their own, the game's presents only show
    // the real ones. FGOutputPresent is called for each frame they present, FGOutputPresents says if the game's frames
    // go through them.
    static void FGOutputPresent();
    static void FGOutputPresents(bool presents);
};
