# OptiScaler ILION

> **Versión actual / Current version: ILION 1.5.9** — [descarga / download](https://github.com/ENE4S/Optiscaler-ILION/releases/latest)
> **Instalación recomendada / Recommended install: [ILION SETUP](https://github.com/ENE4S/ILION-Setup)** — instala ILION, su base de OptiScaler, las variantes y los mods compatibles con tu GPU, verificados y restaurables / installs ILION, its OptiScaler base, variants and GPU-compatible mods, verified and restorable.
> Código de la 1.5.9 / 1.5.9 source: rama / branch [`ilion-1.5.9`](https://github.com/ENE4S/Optiscaler-ILION/tree/ilion-1.5.9).

**[Español](#español) · [English](#english)** · [Discord](https://discord.gg/rACPjTntFP) · [canaldeene.com](https://canaldeene.com) · [YouTube](https://www.youtube.com/@canaldeene)

ILION is a modified version of [OptiScaler](https://github.com/optiscaler/OptiScaler). It is not an official OptiScaler
release and is not affiliated with, or endorsed by, the OptiScaler project, AMD, Intel or NVIDIA.

| | |
|---|---|
| ![Menú de ILION, estilo Moderno verde: Frame Generation](docs/img/menu-verde.png) | ![Menú de ILION, estilo Moderno azul: Escalado](docs/img/menu-azul.png) |
| ![Menú de ILION, estilo Blanco y naranja: Frame Generation](docs/img/menu-blanco.png) | ![Vista SPUTNIK de ILION](docs/img/menu-sputnik.png) |

<sub>Capturas hechas en un programa de pruebas durante el desarrollo del menú actual; las cifras no son de un juego. /
Screenshots taken in a test program while the current menu was being developed; the figures are not from a game.</sub>

---

## Español

### Qué es

Una versión de OptiScaler con menú propio que permite usar escaladores y generación de fotogramas modernos en juegos
compatibles con DLSS, FSR o XeSS, y ver en todo momento qué está funcionando de verdad.

### Instalar

1. Descarga **[ILION Setup](https://github.com/ENE4S/ILION-Setup/releases/latest/download/ILION-Setup.exe)** (un solo archivo).
2. Elige tu juego y las opciones que quieras.
3. Dentro del juego, abre el menú con la tecla **Insert**.

**¿Ya lo tienes?** Cierra el juego y abre Setup › **«Actualizar ILION»** › elige el juego › **«Comprobar y actualizar»**.

**Instalación manual:** el ZIP de cada versión trae solo el motor, su configuración y ÓRBITA. La base que necesita está
detallada en el `LEEME.txt` del propio ZIP.

### Qué ofrece

- **Escalado:** FSR 4 y sus variantes, XeSS y otros escaladores, con cambio de versión desde el menú.
- **DLSS 4 y 4.5 en Radeon** RX 7000 y RX 9000, con el mod opcional D4R.
- **Generación de fotogramas:** ÓRBITA, el Multi Frame Generation propio de ILION (×2, ×3 y dinámico), otros generadores a
  elegir y comparador entre ellos.
- **Latencia:** baja latencia, límite de FPS y regulador.
- **Neural Rendering y Ray Reconstruction en Radeon** (opcionales, con sus propios requisitos).
- **Medición:** FPS reales y en pantalla, 1 % bajo, latencia y benchmark. Lo que no se puede medir dice «sin medir».
- **Ajuste de GPU** para AMD, perfiles y perfiles de la comunidad.
- **Cinco estilos de menú**, vista Compacta y SPUTNIK, en español, inglés, portugués y ruso.

No todo funciona en todas las tarjetas, juegos o API: Setup solo ofrece lo compatible con tu GPU. Lo nuevo de cada
versión está en [Releases](https://github.com/ENE4S/Optiscaler-ILION/releases) y resumido en [CHANGELOG.md](CHANGELOG.md).

### Ayuda y avisos de fallos

- Dudas y comunidad: [Discord](https://discord.gg/rACPjTntFP).
- Fallos de ILION: [Issues](https://github.com/ENE4S/Optiscaler-ILION/issues). Fallos del instalador:
  [Issues de ILION Setup](https://github.com/ENE4S/ILION-Setup/issues).
- Los problemas de ILION no deben comunicarse al proyecto OptiScaler.

### Antes de usarlo

- Proyecto personal, sin garantía.
- No lo uses en juegos en línea con sistemas antitrampas: puede tener consecuencias.

---

## English

### What it is

A version of OptiScaler with its own menu that lets you use modern upscalers and frame generation in games that support
DLSS, FSR or XeSS, and always see what is really running.

### Installing

1. Download **[ILION Setup](https://github.com/ENE4S/ILION-Setup/releases/latest/download/ILION-Setup.exe)** (a single file).
2. Pick your game and the options you want.
3. In the game, open the menu with the **Insert** key.

**Already have it?** Close the game and open Setup › **"Actualizar ILION"** (update) › pick the game › **"Comprobar y
actualizar"** (check and update). Setup can be switched to English.

**Manual install:** the ZIP of each version holds only the engine, its configuration and ÓRBITA. The base it needs is listed in
the `LEEME.txt` inside the ZIP.

### What it offers

- **Upscaling:** FSR 4 and its variants, XeSS and other upscalers, switching versions from the menu.
- **DLSS 4 and 4.5 on Radeon** RX 7000 and RX 9000, with the optional D4R mod.
- **Frame generation:** ÓRBITA, ILION's own multi frame generation (×2, ×3 and dynamic), other generators to choose from,
  and a comparison between them.
- **Latency:** low latency, FPS limit and regulator.
- **Neural Rendering and Ray Reconstruction on Radeon** (optional, with their own requirements).
- **Measuring:** real and on-screen FPS, 1 % low, latency and benchmark. What cannot be measured says so.
- **GPU tuning** for AMD, profiles and community profiles.
- **Five menu styles**, a Compact view and SPUTNIK, in Spanish, English, Portuguese and Russian.

Not everything works on every card, game or API: Setup only offers what is compatible with your GPU. What is new in each
version is in [Releases](https://github.com/ENE4S/Optiscaler-ILION/releases) and summed up in [CHANGELOG.md](CHANGELOG.md).

### Help and bug reports

- Questions and community: [Discord](https://discord.gg/rACPjTntFP).
- ILION bugs: [Issues](https://github.com/ENE4S/Optiscaler-ILION/issues). Installer bugs:
  [ILION Setup issues](https://github.com/ENE4S/ILION-Setup/issues).
- Problems with ILION should not be reported to the OptiScaler project.

### Before using it

- A personal project, with no warranty.
- Don't use it in online games with anti-cheat systems: it can have consequences.

---

## Código, licencias y créditos / Source, licences and credits

- **Compilar / Building:** [docs/README-V1.1.md](docs/README-V1.1.md#building), incluidas las cabeceras de NVIDIA que hay
  que descargar aparte / including the NVIDIA headers that have to be downloaded separately (tag `v310.1.0`).
- **Licencia / Licence:** [GPL-3.0](LICENSE), la de OptiScaler / the licence of OptiScaler. La cuestión abierta sobre el
  SDK de DLSS de NVIDIA está en / the open question about the NVIDIA DLSS SDK is in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), 5.
- **Créditos / Credits:** [CREDITS.md](CREDITS.md). OptiScaler es obra de sus autores; ILION es de ENE4S, con la
  asistencia de Claude (Anthropic) / OptiScaler is the work of its authors; ILION is by ENE4S, with the assistance of
  Claude (Anthropic).
- **Documentación original de OptiScaler / Original OptiScaler documentation:** [README_OptiScaler.md](README_OptiScaler.md)
- **Guía completa de la V1.1 / Full V1.1 guide:** [docs/README-V1.1.md](docs/README-V1.1.md)
