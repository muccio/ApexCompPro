# ApexComp Pro — Flagship Dynamics Suite (VST3 / AU / Standalone)

**ApexComp Pro** è un plugin compressore/processore di dinamica C++20 basato su **JUCE 8** progettato per **macOS (Universal arm64 + x86_64: VST3 & AU)** e **Windows (x64: VST3)**, che integra tutti i concetti della teoria della dinamica audio con lo **stato dell'arte commerciale 2026** (FabFilter Pro-C 3, TDR Kotelnikov GE, SSL Native Bus Compressor 2, UAD 1176, LA-2A, Fairchild 670, FabFilter Pro-MB).

📖 **[Leggi il Manuale Utente Completo (`MANUAL.md`)](MANUAL.md)** · 📦 **[Scarica i binari macOS & Windows (Releases)](../../releases)**

## Funzionalità Principali

### 1. 6 Motori di Compressione Selezionabili
- **Modern Clean**: feed-forward trasparente e chirurgico per mastering e mix puliti.
- **VCA Glue** *(SSL Bus / Neve 33609)*: punch preciso, auto-release musicale, coesione su drum bus e mix bus.
- **FET Punch** *(UA 1176)*: attacco ultra-rapido (fino a `0.02 ms`), sensing feedback-like, controllo aggressivo dei transienti.
- **Opto Smooth** *(Teletronix LA-2A)*: soft knee organico e rilascio a doppio stadio dipendente dal programma, ideale per voci e basso.
- **Vari-Mu Tube** *(Fairchild 660/670)*: ratio progressivo legato al livello del segnale e morbidezza valvolare.
- **Upward**: compressione verso l'alto per sollevare i passaggi deboli senza schiacciare i picchi.

### 2. Modalità Operative & Catena Completa
- **Single-Band**, **3-Band Multiband** (crossover phase-coherent **Linkwitz-Riley 4° ordine 24 dB/oct** con all-pass phase alignment, controlli indipendenti per banda + Solo/Bypass) e **Split-Band De-Esser** mirato sulle sibilanti (`2.5–9 kHz`).
- **Pre-Gate / Downward Expander** con **Hysteresis** (doppia soglia apertura/chiusura anti-chattering), `Range`, `Attack`, `Hold`, `Release`.
- **Sidechain Pro**: ingresso interno o **External Sidechain** (bus VST3/AU), **SC EQ** (HPF, LPF, Bell/Bandpass), **SC Audition** e **Delta Listen** (ascolto esclusivo della differenza compressa).
- **Balistica Avanzata**: detector continuo **Peak ↔ RMS**, **Crest-Factor Dual Release** (rilascio separato per transienti e sustain), **Auto-Release**, **Hold**, **Range Cap**, **Lookahead** fluido `0–20 ms` con PDC automatico, **Auto-Gain** intelligente e **Parallel NY Mix** (`0–100%`) allineato in fase.
- **Stereo Linking & M/S**: link continuo `0–100%`, scelta tra **Sum (L+R)** e **Max GR**, modalità **Stereo L/R**, **Mid/Side**, **Mid Only**, **Side Only**.
- **Character Saturation & Oversampling**: saturazione analogica (`Tube`, `Diode/Tape`, `FET`) con `Drive` e routing **Pre/Post**, più **Oversampling 1x / 2x / 4x** polyphase IIR.
- **Output Brickwall / True-Peak Limiter** con `Ceiling` (`-12 dB .. 0 dB`).

## Compilazione su macOS (Apple Silicon & Intel Universal)

Prerequisiti: Xcode Command Line Tools (`xcode-select --install`), CMake (`brew install cmake ninja`).

```bash
./scripts/build_macos.sh
```

I plugin compilati (`VST3` e `AU`) vengono generati in:
- `build-macos/ApexCompPro_artefacts/Release/VST3/ApexComp Pro.vst3`
- `build-macos/ApexCompPro_artefacts/Release/AU/ApexComp Pro.component`

## Compilazione su Windows (x64)

Prerequisiti: Visual Studio 2022 (con workload *Desktop development with C++*) e CMake.

```powershell
.\scripts\build_windows.ps1
```

Il plugin compilato (`VST3`) viene generato in:
- `build-windows\ApexCompPro_artefacts\Release\VST3\ApexComp Pro.vst3`

## Compilazione Automatica Cloud (GitHub Actions)

Il file [`.github/workflows/build.yml`](.github/workflows/build.yml) compila automaticamente i binari **macOS Universal (VST3 + AU)** e **Windows x64 (VST3)** ed esegue l'intera suite di test DSP (`ApexCompDspTests`) ad ogni push su GitHub.
