# Manuale Utente — ApexComp Pro v1.0.0

**ApexComp Pro** è una suite di dinamica completa (VST3 / AU / Standalone per **macOS Apple Silicon & Intel** e **Windows x64**) sviluppata in C++20 con JUCE 8. Integra tutti i principi fondamentali e avanzati della compressione audio con le tecniche DSP allo stato dell'arte 2026.

---

## Indice
1. [Installazione (macOS & Windows)](#1-installazione-macos--windows)
2. [Architettura del Flusso di Segnale (Signal Flow)](#2-architettura-del-flusso-di-segnale)
3. [Barra Superiore e Gestione Preset / A-B](#3-barra-superiore-e-gestione-preset--a-b)
4. [Display in Tempo Reale e Metering](#4-display-in-tempo-reale-e-metering)
5. [Controlli Principali di Dinamica](#5-controlli-principali-di-dinamica)
6. [I 6 Motori / Stili di Compressione](#6-i-6-motori--stili-di-compressione)
7. [Sezioni Esperte (Pannello Inferiore a 4 Tab)](#7-sezioni-esperte-pannello-inferiore-a-4-tab)
   - [Tab 1: Sidechain & Stereo / M-S](#tab-1-sidechain--stereo--ms)
   - [Tab 2: Character Saturation & Output Limiter](#tab-2-character-saturation--output-limiter)
   - [Tab 3: Pre-Gate & Downward Expander](#tab-3-pre-gate--downward-expander)
   - [Tab 4: 3-Band Multiband & De-Esser](#tab-4-3-band-multiband--de-esser)
8. [Guide Pratiche di Mixaggio e Mastering](#8-guide-pratiche-di-mixaggio-e-mastering)
9. [Riferimento Preset di Fabbrica](#9-riferimento-preset-di-fabbrica)

---

## 1. Installazione (macOS & Windows)

### macOS (Apple Silicon M1/M2/M3/M4 e Intel x86_64 — Universal Binary)
Scarica `ApexCompPro-macOS-Universal.zip` dalla pagina **Releases**, estrailo e copia i file nelle cartelle di sistema:
- **VST3** (Cubase, Ableton Live, Reaper, Studio One, FL Studio):
  ```
  ~/Library/Audio/Plug-Ins/VST3/ApexComp Pro.vst3
  ```
- **Audio Unit / AU** (Logic Pro, GarageBand, MainStage):
  ```
  ~/Library/Audio/Plug-Ins/Components/ApexComp Pro.component
  ```
> **Nota Gatekeeper (macOS)**: se macOS mostra un avviso di sviluppatore non identificato su build open-source non notarizzate, esegui una volta nel Terminale:
> ```bash
> xattr -cr ~/Library/Audio/Plug-Ins/VST3/"ApexComp Pro.vst3"
> xattr -cr ~/Library/Audio/Plug-Ins/Components/"ApexComp Pro.component"
> ```

### Windows (64-bit x64)
Scarica `ApexCompPro-Windows-x64.zip` dalla pagina **Releases**, estrailo e copia la cartella `ApexComp Pro.vst3` in:
```
C:\Program Files\Common Files\VST3\ApexComp Pro.vst3
```
Riavvia la tua DAW ed esegui una scansione dei plugin VST3.

---

## 2. Architettura del Flusso di Segnale

Il motore audio elabora il segnale in virgola mobile ad alta precisione con **Oversampling polyphase IIR selezionabile (1x / 2x / 4x)** e zero allocazioni di memoria sul thread audio:

```
Input L/R ──► Input Gain ──► Pre-Gate / Expander ──► [Pre-Character Sat]
                                                           │
                                    ┌──────────────────────┴──────────────────────┐
                                    ▼                                             ▼
                          [Lookahead Delay]                             Sidechain (Int / Ext)
                                    │                                             │
                                    │                                      Sidechain EQ
                                    │                                   (HPF / LPF / Bell)
                                    │                                             │
                                    │                                   Peak ↔ RMS Detector
                                    │                                  + Crest Dual-Release
                                    │                                  + Stereo Link / M-S
                                    ▼                                             │
                       [Single-Band / 3-Band LR4 / De-Esser] ◄────────────────────┘
                                    │
                          [Post-Character Sat]
                                    │
                    [Parallel NY Mix / Delta / SC Listen]
                                    │
                              Output Gain
                                    │
                    [Brickwall / True-Peak Limiter] ──► Output L/R
```

---

## 3. Barra Superiore e Gestione Preset / A-B

| Controllo | Funzione |
| :--- | :--- |
| **Mode** | Sceglie tra `Single-Band` (banda larga), `3-Band Multiband` (crossover LR4 a 3 bande) e `De-Esser` (split-band mirato sulle sibilanti). |
| **Style** | Seleziona uno dei 6 motori di compressione (`Modern Clean`, `VCA Glue`, `FET Punch`, `Opto Smooth`, `Vari-Mu Tube`, `Upward`). |
| **Preset** | Carica uno dei 10 preset di fabbrica progettati per applicazioni reali di studio. |
| **A / B** e **A>B** | Confronto istantaneo tra due configurazioni indipendenti; `A>B` copia lo stato attivo nello slot inattivo. |
| **OS (1x/2x/4x)** | Attiva l'oversampling interno per eliminare l'aliasing durante saturazione, attacchi ultra-rapidi o limiting True-Peak. |
| **DELTA** | **Delta Listen**: fa ascoltare *esclusivamente* la differenza rimossa dal compressore (ideale per verificare se stai uccidendo i transienti). |
| **SC** | **Sidechain Audition**: permette di ascoltare il segnale filtrato che entra nel detector (o l'ingresso external sidechain). |
| **BYPASS** | Bypass pulito a latenza zero con metering di ingresso/uscita attivo. |

---

## 4. Display in Tempo Reale e Metering

- **Transfer Curve (a sinistra)**: visualizza la curva Input (dB) vs Output (dB) da `-60 dB` a `0 dB`, la linea tratteggiata di riferimento `1:1`, la soglia (`Threshold`), la curvatura del `Knee` e il pallino luminoso del punto operativo in tempo reale.
- **Scrolling Waveform & GR History (al centro)**: traccia scorrevole in stile Pro-C 3 con forma d'onda in ingresso (grigio traslucido), uscita compressa (ciano), linea di soglia (ambra) e curva di **Gain Reduction** in tempo reale (corallo per downward, viola per upward).
- **Meter IN / GR / OUT (a destra)**: indicatori verticali ad alta precisione con barra Peak, barra RMS interna, peak-hold e lettura numerica in dB.

---

## 5. Controlli Principali di Dinamica

> **Suggerimento**: fai **doppio clic** su qualsiasi potenziometro per riportarlo istantaneamente al valore predefinito.

- **INPUT (`-24 .. +24 dB`)**: guadagno in ingresso prima di tutti gli stadi (utile per pilotare la saturazione Pre o spingere il segnale verso la soglia).
- **THRESH (`-60 .. 0 dB`)**: soglia in dB oltre la quale interviene la compressione (o al di sotto della quale interviene in modalità `Upward`).
- **RATIO (`1.0:1 .. INF:1`)**: rapporto di riduzione dell'overshoot:
  - `2:1 – 4:1`: compressione leggera e naturale (batteria, basso, mix bus).
  - `4:1 – 8:1`: compressione moderata, suono denso e compatto.
  - `8:1 – 20:1`: compressione pesante (EDM, controllo aggressivo).
  - `> 20:1 / INF`: comportamento da limiter.
- **KNEE (`0 .. 36 dB`)**: transizione attorno alla soglia (`0 dB` = Hard Knee netto; valori maggiori = Soft Knee quadratico morbido da `T - W/2` a `T + W/2`).
- **ATTACK (`0.02 .. 250 ms`)**: tempo di intervento sui transienti (`1–10 ms` veloce/aggressivo; `10–50 ms` medio/musicale; `>50 ms` lascia passare completamente i transienti).
- **HOLD (`0 .. 250 ms`)**: mantiene la Gain Reduction costante prima di iniziare il rilascio, riducendo la distorsione di intermodulazione sulle basse frequenze.
- **RELEASE (`5 .. 2500 ms`) + `AUTO REL`**: tempo di ritorno al guadagno unitario. `AUTO REL` adatta dinamicamente il rilascio in base alla profondità e durata della compressione.
- **RANGE (`-60 .. 0 dB`)**: limita la riduzione massima applicabile (es. impostando `-6 dB`, il compressore non attenuerà mai oltre `-6 dB` anche con soglia bassa e ratio elevato).
- **MAKEUP (`-12 .. +36 dB`) + `AUTO GAIN`**: compensazione manuale o automatica della perdita di volume medio.
- **MIX (NY) (`0 .. 100%`)**: miscelazione parallela (*New York Compression*) perfettamente allineata in fase con il Lookahead.
- **OUTPUT (`-24 .. +24 dB`)**: livello finale prima del Brickwall Limiter.

---

## 6. I 6 Motori / Stili di Compressione

| Stile | Ispirazione | Caratteristiche DSP | Uso Consigliato |
| :--- | :--- | :--- | :--- |
| **Modern Clean** | FabFilter / Kotelnikov | Feed-forward trasparente, linearità massima | Mastering, voci pulite, acustica |
| **VCA Glue** | SSL G-Bus / Neve 33609 | Punch preciso, attacco reattivo, coesione ritmica | Drum bus, mix bus, elettronica |
| **FET Punch** | Universal Audio 1176 | Attacco fino a `20 µs`, sensing feedback-like | Rullante, voce rock/rap, room drums |
| **Opto Smooth** | Teletronix LA-2A | Soft knee naturale (≥12 dB), rilascio a doppio stadio | Voci pop/R&B, basso elettrico, pad |
| **Vari-Mu Tube** | Fairchild 660 / 670 | Ratio progressivo legato al livello, curva morbida | Master bus, archi, collante vintage |
| **Upward** | OTT / Pro-C 3 Upward | Solleva i segnali sotto soglia senza toccare i picchi | Ghost notes, dettagli ambientali, dialogo |

---

## 7. Sezioni Esperte (Pannello Inferiore a 4 Tab)

### Tab 1: Sidechain & Stereo / M-S
- **EXT SC**: abilita il bus ausiliario External Sidechain della DAW (es. cassa che comprime il basso).
- **SC HPF (`20–500 Hz`)** & **SC LPF (`1–20 kHz`)**: filtrano il segnale di controllo per evitare pumping indesiderato sulle sub-basse o alte frequenze.
- **BELL / DE-S (`Freq`, `Gain`, `Q`)**: filtro parametrico sul sidechain per rendere il compressore più/meno sensibile a una banda specifica; in modalità **De-Esser** agisce come filtro passa-banda sulle sibilanti.
- **PEAK / RMS (`0–100%`)**: bilanciamento continuo tra rilevazione sui picchi (`0%`) ed energia RMS (`100%`, ideale per voci).
- **CREST REL (`0–100%`)**: rilascio duale Peak/RMS (*Crest-Factor*): i picchi transitori rapidi vengono rilasciati velocemente mentre il corpo RMS mantiene un rilascio morbido.
- **LOOKAHEAD (`0–20 ms`)**: anticipa i transienti ritardando il percorso audio (latenza riportata automaticamente alla DAW; a `0 ms` il compressore è a latenza zero).
- **ST LINK (`0–100%`)** + **Link Algo**: preserva l'immagine stereo evitando *image shifting* su elementi pannati lateralmente, scegliendo tra **Sum (L+R)** e **Max GR**.
- **Channel Mode**: `Stereo L/R`, `Mid / Side`, `Mid Only` (comprime solo il centro), `Side Only` (comprime solo l'apertura stereo).

### Tab 2: Character Saturation & Output Limiter
- **Character**: `Off`, `Tube (Warm Even)` (2ª armonica asimmetrica con DC blocker), `Diode / Tape Glue` (saturazione morbida tipo trasformatore), `FET (Bright Odd)` (armoniche dispari brillanti).
- **SAT DRIVE (`0–100%`)** e **POST COMP**: regola l'intensità della saturazione e la posiziona prima (`Pre`) o dopo (`Post`) la compressione.
- **LIMITER ON** + **CEILING (`-12 .. 0 dB`)**: Brickwall Limiter lookahead a fine catena; con oversampling `2x` o `4x` opera come **True-Peak Limiter**.

### Tab 3: Pre-Gate & Downward Expander
- **Gate Mode**: `Off`, `Downward Expander` (espansione fluida `2.5:1` sotto soglia), `Noise Gate (Hysteresis)` (doppia soglia apertura/chiusura).
- **G.THRESH (`-80 .. 0 dB`)**: soglia di apertura del gate.
- **HYSTER (`0 .. 24 dB`)**: distanza in dB tra soglia di apertura e soglia di chiusura (`Closing = Threshold - Hysteresis`), eliminando l'effetto *chattering* sui decadimenti.
- **G.RANGE**, **G.ATTACK**, **G.HOLD**, **G.REL**: profondità massima di attenuazione e inviluppo completo del gate.

### Tab 4: 3-Band Multiband & De-Esser
Attivo quando `Mode = 3-Band Multiband`:
- **LO-MID X (`60–1000 Hz`)** e **MID-HI X (`800–10000 Hz`)**: frequenze di crossover Linkwitz-Riley 4° ordine (default `300 Hz` e `2000 Hz`).
- Controlli indipendenti per banda **LOW**, **MID** e **HIGH**: `Threshold`, `Ratio`, `Makeup`, più tasti **S** (Solo) e **B** (Bypass) per banda.

---

## 8. Guide Pratiche di Mixaggio e Mastering

1. **Rullante / Cassa con Punch**: Style `VCA Glue` o `FET Punch`, Attack `10–20 ms` (per non schiacciare il colpo iniziale), Release `60–100 ms`, Ratio `3:1–4:1`.
2. **Voce Moderna Naturale**: Style `Opto Smooth`, `PEAK/RMS` al `70–80%`, Knee `12–16 dB`, Ratio `3:1–4:1`, `AUTO GAIN` attivo; opzionale `Tube` Drive `15–25%`.
3. **Ducking Cassa → Basso (External Sidechain)**: attiva `EXT SC`, invia la traccia cassa al bus Sidechain del plugin in DAW, Attack `1 ms`, Release `80–110 ms`, Ratio `8:1`, Lookahead `2 ms`.
4. **Compressione Parallela (New York Drums)**: Style `FET Punch`, Threshold bassa (`-30 dB`), Ratio `10:1–12:1`, Attack veloce (`2 ms`), porta `MIX (NY)` al `25–40%` per far emergere corpo e *ghost notes* preservando i transienti.
5. **De-Essing Vocale Pulito**: imposta `Mode = De-Esser`, `BELL/DE-S` tra `5.5 kHz` e `7.5 kHz`, usa il tasto `SC` per centrare le sibilanti, `Range` a `-10 dB`.
6. **Pulizia Chitarra / Voce con Rumore di Fondo**: nel tab `Pre-Gate`, seleziona `Noise Gate (Hysteresis)`, imposta `G.THRESH` appena sopra il rumore di fondo e `HYSTER` a `4–6 dB` per evitare aperture/chiusure rapide (*chattering*).

---

## 9. Riferimento Preset di Fabbrica

1. **Init - Modern Clean** — Base neutra e trasparente.
2. **Drum Bus - VCA Glue (SSL)** — Coesione bus batteria con SC HPF 90 Hz e auto-release.
3. **Vocal Lead - Opto Smooth (LA-2A)** — Livellamento vocale morbido RMS + calore Tube.
4. **Vocal / Snare - FET Punch (1176)** — Attacco rapido, presenza e oversampling 2x.
5. **Mix Bus - Vari-Mu Tube (Fairchild)** — Collante master bus caldo con ratio progressivo.
6. **Drums - NY Parallel Smash** — Compressione parallela New York al 35% Wet.
7. **Bass - Kick Sidechain Duck** — Pronto per sidechain esterno da cassa.
8. **Vocal - Split-Band De-Esser** — Attenuazione trasparente delle sibilanti a 6.5 kHz.
9. **Mastering - 3-Band Multiband Polish** — Controllo a 3 bande LR4 + Limiter `-0.5 dB`.
10. **Guitar - Noise Gate + Punch** — Gate con isteresi 6 dB seguito da compressione VCA.
