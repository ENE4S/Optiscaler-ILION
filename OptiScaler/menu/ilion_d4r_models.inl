// ILION: DLSS on Radeon through the D4R plugin (d4r 0.2). Only DLSS 4 (NVIDIA's model K) is used:
// Config::KeepD4rOnDlss4. Its Ray Reconstruction isn't used: OpenRR does it (CustomProviders::Register). Included by
// menu_common.cpp before UpscalerLabel.

using CustomProviderManifest::IsD4r;

constexpr const char* kD4rName = "DLSS 4 \xC2\xB7 K (D4R)";
constexpr const char* kD4rShortName = "DLSS 4 \xC2\xB7 K";

// D4R is for Radeon: on any other GPU it isn't offered (NVIDIA runs the real DLSS)
static bool D4rGpu() { return IdentifyGpu::getPrimaryGpu().vendorId == VendorId::AMD; }

static std::string D4rTip()
{
    std::string tip = ShellText("DLSS 4, model K. Best for the game's Quality, Balanced and DLAA modes.",
                                "DLSS 4, modelo K. El mejor para los modos Calidad, Equilibrado y DLAA del juego.",
                                "DLSS 4, modelo K. O melhor para os modos Qualidade, Equilibrado e DLAA do jogo.",
                                "DLSS 4, модель K. Лучше всего для режимов «Качество», «Баланс» и DLAA.");
    tip += "\n";
    tip += ShellText("NVIDIA's own model running on your Radeon through D4R. Switches while the game runs.",
                     "El modelo de NVIDIA funcionando en tu Radeon a través de D4R. Cambia sin reiniciar el juego.",
                     "O modelo da NVIDIA funcionando na sua Radeon através do D4R. Troca com o jogo em execução.",
                     "Модель NVIDIA на вашей Radeon через D4R. Переключается во время игры.");
    return tip;
}

// The upscaler that runs is D4R's
static bool D4rFeature(IFeature* feature) { return feature != nullptr && IsD4r(feature->CustomName()); }

// The game's Ray Reconstruction (OpenRR) is what upscales now: the chosen upscaler waits
static bool RayUpscales()
{
    const auto openRr = IlionOpenRr::Get();
    return openRr.install.loaded && IlionOpenRr::RrRunning(openRr.telemetry) && openRr.telemetry.renderW > 0;
}
// The sign: with Ray Reconstruction on no upscaler can work, and only the game turns it off
static const char* RaySignText()
{
    return ShellText("To change the upscaler, turn off Ray Reconstruction in the game", "Para cambiar de escalador, apaga Ray Reconstruction en el juego",
                     "Para mudar o upscaler, desligue o Ray Reconstruction no jogo", "Чтобы сменить апскейлер, выключите Ray Reconstruction в игре");
}
// Inside an open list of upscalers, before them
static void RaySignInList()
{
    if (!RayUpscales())
        return;
    std::string text = RaySignText(); // in two lines: the list is as narrow as its combo
    if (const auto comma = text.find(", "); comma != std::string::npos)
        text[comma + 1] = '\n';
    ImGui::TextColored(IlionTheme::ShellPal::Yellow, "%s", text.c_str());
    ImGui::Separator();
}
static const char* RayUpscalesText()
{
    return ShellText("Now: Ray Reconstruction", "Ahora: Ray Reconstruction",
                     "Agora: Ray Reconstruction", "Сейчас: Ray Reconstruction");
}
