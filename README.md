# SPAZE — Delay + Reverb (ZNKY)

Plugin d'efectes per a Logic Pro (Audio Unit) i qualsevol DAW compatible amb VST3.
Dos mòduls en sèrie: **DELAY → REVERB**.

## Instal·lació a Logic

1. Descarrega `SPAZE-macOS.zip` i descomprimeix-lo.
2. Fes doble clic a **Install-SPAZE.command**.
   - Si macOS diu que no es pot obrir: clic dret → **Obrir** → **Obrir**.
3. Obre Logic Pro. El trobaràs a **Audio FX → Audio Units → ZNKY → SPAZE**.

Instal·lació manual (alternativa): copia `SPAZE.component` a
`~/Library/Audio/Plug-Ins/Components/` i executa al Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/SPAZE.component
```

Si Logic no el mostra: **Logic Pro → Settings → Plug-in Manager**, selecciona SPAZE i prem **Reset & Rescan Selection**.

## Controls

### DELAY (esquerra)
| Control | Funció |
|---|---|
| ON | Activa/desactiva el mòdul (sense clics) |
| TIME L / TIME R | Temps de cada canal. Amb SYNC: subdivisions (1/32 … 2/1, amb tresets T i puntets D). Sense SYNC: 1 ms – 2 s |
| FEEDBACK | Quantitat de repeticions |
| LOW CUT / HIGH CUT | Filtres dins del bucle: cada repetició és més fosca/fina |
| DRIVE | Saturació tipus cinta a les repeticions |
| MOD RATE / MOD DEPTH | Wow & flutter (lleugera oscil·lació de to) |
| DIFFUSION | Difumina les repeticions: cada eco passa per filtres all-pass dins del bucle, de manera que l'atac es suavitza progressivament i el delay es transforma en una cua de reverb |
| DUCK | Quant baixa el delay mentre sona el senyal original |
| SYNC | Sincronitza amb el tempo del projecte |
| LINK L/R (cadena entre TIME L i TIME R) | El canal R segueix el temps del canal L |
| PING-PONG | Les repeticions salten d'esquerra a dreta |

### REVERB (dreta)
| Control | Funció |
|---|---|
| ON | Activa/desactiva el mòdul |
| SIZE / DECAY / PRE-DELAY | Mida de l'espai, durada de la cua (0,2–20 s) i retard inicial |
| DAMPING | Com s'enfosqueix la cua amb el temps |
| LOW CUT / HIGH CUT | EQ de la cua |
| WIDTH | Amplada estèreo (0 % = mono) |
| SHIMMER | Afegeix una cua una octava amunt |
| DUCK | Quant baixa la reverb mentre sona el senyal original |
| ROOM / HALL / PLATE | Tipus d'espai |
| TREMOLO: DEPTH / RATE / forma | Tremolo sobre la cua, sincronitzat amb el BPM i el compàs de Logic. RATE: 1/2, 1/4, 1/8, 1/16, 1/32 o 1/64. Forma: SIN, TRI o SQR. La pantalleta mostra l'ona i un punt que la recorre al ritme del tempo |

### Inferior
- **DUCKING**: THRESHOLD (a partir de quin nivell d'entrada actua) i RELEASE (com de ràpid torna). La pantalla mostra en directe el nivell d'entrada (àrea clara), el llindar (línia discontínua) i quant baixen el delay (taronja) i la reverb (verd).
  La quantitat es tria amb el knob DUCK de cada mòdul.
- **IN / OUT** (a dalt): mesuradors LCD de pic per a L i R. Barres: negre = normal, taronja = alt (per sobre de −6 dB), vermell = clip. El número (negre, o vermell si clipa) mostra el pic dels últims instants o CLIP.
- **MIX de cada mòdul**: fader vertical a l'extrem dret de la pantalla del delay i de la reverb (sec/humit; al 50 % els dos senyals sonen sencers).
- **MASTER**: MIX general sec/humit i OUTPUT (−24 a +12 dB).

Trucs: doble clic en un knob el torna al valor per defecte; en passar-hi per sobre es mostra el valor.
La finestra es pot fer més gran o petita arrossegant la cantonada.

## Presets de fàbrica
Init · Slapback · Dub Echo · Ping-Pong 1/8 · Tape Space · Vocal Plate · Ducked Throw · Smear Echo ·
Big Hall · Ambient Wash · Shimmer Cloud · Tremolo Hall · Choppy Plate

## Compilar
El repositori es compila automàticament a GitHub Actions (macOS, binari universal Apple Silicon + Intel)
cada vegada que es puja un canvi a `main`. El zip apareix a la pestanya **Actions → (última execució) → Artifacts**.
Si crees una etiqueta `v1.0.0`, també es publica a **Releases**.

Compilació local en un Mac (cal Xcode i CMake):
```
cmake -B build -G Xcode
cmake --build build --config Release --target SPAZE_AU
```

Fet amb JUCE 8. Tipografies: Krona One, Michroma, Share Tech Mono i DSEG14 (SIL Open Font License).
