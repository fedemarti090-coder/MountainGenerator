# MountainGenerator

Generatore procedurale di terreni montuosi in C++. La pipeline costruisce una heightmap, applica erosione idraulica e termica e la esporta come mesh OBJ. La generazione è deterministica rispetto al seed.

> Il modulo di generazione in `src/gen` usa solo la libreria standard C++; l'eseguibile completo include anche il renderer Win32/Vulkan e richiede il Vulkan SDK.

## Anteprima

![Anteprima di un output OBJ intermedio del progetto](doc/img/img-4.png)

L'immagine mostra una versione intermedia del terreno (`mountain_0.3.obj`), non necessariamente l'output dell'ultima configurazione.

## Funzionalità

- Rumore gradient, fBm e ridged fBm con seed.
- Domain warping deterministico e composizione di dettagli su più scale.
- Massiccio alpino con vetta principale, cime secondarie e creste.
- Erosione idraulica a gocce con trasporto e deposito del sedimento.
- Erosione termica configurabile.
- Esportazione della heightmap in OBJ con vertici, normali e facce.

## Requisiti

- Windows
- CMake 3.20 o superiore
- Compilatore C++20
- Ninja, se si usa il comando di build riportato sotto
- Vulkan SDK installato e variabile `VULKAN_SDK` configurata per compilare l'eseguibile completo

## Compilazione

Da PowerShell, nella cartella del progetto:

```powershell
cmake -S . -B build -G Ninja
cmake --build build
```

Se il compilatore MinGW di MSYS2 non è già nel `PATH`, si può indicarlo durante la configurazione:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build
```

## Esecuzione

Avviare l'eseguibile dalla cartella `build`, così il percorso relativo dell'OBJ punta alla cartella `model` del progetto:

```powershell
Set-Location build
.\MountainGenerator.exe
```

È possibile passare un seed decimale opzionale; il valore predefinito è `23`:

```powershell
.\MountainGenerator.exe 42
```

Il programma esporta `model/mountain_0.7.obj`. L'eseguibile attualmente genera il modello e termina; la visualizzazione Vulkan non fa parte del flusso attivo.

## Pipeline e parametri

La pipeline attuale in `src/main.cpp` è:

1. Crea una heightmap `256 x 256`.
2. Genera il massiccio con scala `4.0`.
3. Esegue `20.000` gocce di erosione idraulica.
4. Applica 8 iterazioni di erosione termica.
5. Esporta la mesh OBJ con altezza scalata a `40`.

La funzione `generate_mountain` permette inoltre di regolare scala e falloff radiale; i valori predefiniti del falloff sono `0.58` e `1.25`. Le funzioni e i parametri sono dichiarati in `src/gen/Generate2DTexture.hpp`.

Esempio d'uso del generatore:

```cpp
#include "gen/Generate2DTexture.hpp"

int main()
{
    constexpr uint32_t seed = 42u;
    HeightMap heightmap(256, 256);
    TextureGenerator generator;

    generator.generate_mountain(heightmap, seed, 4.0f);
    generator.erode_droplets(heightmap, 20000, seed);
    generator.erode_thermal(heightmap, 8, 0.012f, 0.2f);
    generator.export_obj(heightmap, "mountain.obj", 1.0f, 40.0f);
}
```

## Stato e sviluppi

Il progetto produce geometria non colorata. Materiali, colorazione per quota o pendenza e una rete di drenaggio più coerente sono ancora sviluppi futuri; vedere la [roadmap](doc/roadmap.txt).
