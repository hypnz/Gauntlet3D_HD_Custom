# GauntletHD Engine

**Native renderer prototype · 7.3.1**  
C++20 · Direct3D 12 · HLSL · Windows x64

A small rendering engine for testing how fire, rain and water interact with light in a medieval courtyard. The renderer runs independently of Unity. This snapshot includes the engine, shaders and offline tools. It has no game launcher.

![A flame inside a glass lantern in heavy rain](Docs/images/rain.jpg)

## Look inside the renderer

| Lantern in dry weather | Canal surface |
| --- | --- |
| ![Dry lantern](Docs/images/dry.jpg) | ![Water highlights](Docs/images/water.jpg) |
| [Volume shader](Shaders/Fire/Volume.hlsli) | [Water shader](Shaders/Materials/Water.hlsli) |

Open [Docs/Preview.html](Docs/Preview.html) locally to compare two supplied captures with a draggable divider. The preview works offline. GitHub displays the HTML source.

| Area | Start here |
| --- | --- |
| Frame submission, GPU resources and shadows | [Direct3D 12](Engine/Renderer/D3D12) |
| Temporal filtering and reflections | [Post-processing](Shaders/PostProcessing) |
| Weather, wind and fire | [Environment](Engine/Environment) |
| Model loading and animation | [Importer](Tools/AssetImporter) · [Animation](Engine/Animation) |
| Movement and camera collision | [Physics](Engine/Physics) · [Camera](Engine/Camera) |
| Quality and weather profiles | [Configuration](data) |

## Compile the static library

Use Windows x64, Visual Studio 2022 with Desktop development with C++, a Windows SDK with C++/WinRT and Direct3D 12, CMake 3.24+ and Ninja. From PowerShell in the repository root run

```powershell
.\build73.cmd
```

The expected output is `.phase73/Native71.lib`. The target retains its original name. [main.cpp](main.cpp) exposes a runtime adapter. An external host supplies frame inputs and a render target.

## What you can reproduce

The library sources can be compiled without game content. Rendering the example scenes requires separately supplied geometry, textures, collision and animation data. Scene JSON files document the bindings. The original GLBs, Blender projects, exported mesh buffers, private test outputs and binaries are omitted.

The [asset format](Docs/AssetFormat.md) and [architecture notes](Docs/Architecture.md) describe the original engine foundation. Later changes are reflected in the source. The validation and art scripts assume a local development workspace. Review paths before running them.

## Project status

Experimental, unofficial engineering prototype. The three screenshots are supplied 7.3.1 offscreen captures. No game content license or software license is granted by this snapshot.

Run `python CheckSource.py` on a fresh checkout to check the snapshot hashes, JSON files and local includes. Intentional edits will change the hashes.
