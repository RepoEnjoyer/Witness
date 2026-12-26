<div align="center">

# W I T N E S S

**Move the cursor. Then hold still.**

[Download Witness.exe](https://github.com/RepoEnjoyer/Witness/releases/download/v0.1.0-preview.1/Witness.exe) &nbsp; · &nbsp; [Preview release](https://github.com/RepoEnjoyer/Witness/releases/tag/v0.1.0-preview.1) &nbsp; · &nbsp; [Original prompt](PROMPT.txt)

<img src="Witness-preview.png" width="100%" alt="Witness watching from a black desktop window, with a crimson iris, vertical pupil and scattered pixels">

Windows x64 &nbsp; / &nbsp; Direct3D 11 &nbsp; / &nbsp; C++ and HLSL &nbsp; / &nbsp; Offline

</div>

Witness is a desktop eye that follows your cursor, loses interest, and sometimes looks straight back at you. Its iris fibres, eyelids, reflections and 24,576 particles are rendered in real time. Leave it alone for a minute, then move the mouse to wake it.

## First encounter

Download **[Witness.exe](https://github.com/RepoEnjoyer/Witness/releases/download/v0.1.0-preview.1/Witness.exe)** and run it directly. Double-click for fullscreen and press **H** to hide the diagnostics. Press **Space** to see an anomaly immediately.

This preview is unsigned. Windows may show a publisher warning. The animation includes flashes and sudden changes in brightness.

## Anomalies

Four of the nine effects, captured directly from the renderer. Click a frame to inspect it.

| [![Fine rotating polygons over the iris](previews/lattice.png)](previews/lattice.png) | [![Bright ring spreading through the iris](previews/wave.png)](previews/wave.png) |
| :---: | :---: |
| **01 · Iris lattice** | **02 · Energy wave** |
| [![Eye split into displaced horizontal bands](previews/glitch.png)](previews/glitch.png) | [![A thin red scan line crossing the eye](previews/scan.png)](previews/scan.png) |
| **03 · Signal glitch** | **04 · Scan sweep** |

## Requirements

Run Witness.exe directly on Windows 10 (version 1703 or later) or Windows 11, x64. The executable contains the compiled shaders, icon and static C++ runtime. Direct3D 11 feature level 11.0 is required for hardware rendering. Windows software rendering is available as a slower fallback.

## Controls

Drag inside the window to move it. Drag an edge or corner to resize. Right-click for settings.

| Input | Action |
| --- | --- |
| Double-click or F11 | Toggle fullscreen |
| Esc | Leave fullscreen, then close on another press |
| H | Toggle diagnostics |
| T | Toggle always on top |
| A | Toggle background transparency |
| G | Glitch |
| B | Blink |
| Space | Trigger one of nine anomalies |

The transparent window still receives mouse input throughout its rectangle. Settings last until the app closes.

## Behavior and privacy

Move the cursor near the iris, flick it away, then leave it alone. The eye alternates between tracking, exploratory glances and prolonged stares. It grows drowsy during inactivity and enters dormancy after 55 seconds. Rendering slows to 15 FPS in dormancy and pauses when minimized. The active target is up to 144 FPS with vertical sync. Actual performance varies by GPU and display.

The eye uses an eight-state procedural simulation. Neural activity and focus are artistic indicators derived from the animation. The app samples the cursor position and elapsed time since the last Windows input. It has no network, camera or microphone access and saves no activity history.

## Build from source

Use an x64 Visual Studio developer command prompt with the Desktop development with C++ workload and Windows SDK, including fxc and rc. Run build.cmd. It also locates Visual Studio 2022 Community from a normal command prompt. Generated headers and object files go under obj. The renderer generates noise and a glyph atlas locally using Windows font services. No external texture files are needed.

- Witness.cpp implements the Win32 window, behavior, DirectComposition, Direct3D pipeline, HUD and tests.
- eye.hlsl contains the eye surface, lighting, particle, postprocessing and typography shaders.
- Witness.rc and Witness.ico supply the application icon.

<details>
<summary>Renderer and window tests</summary>


Run from a writable scratch folder. These explicit test modes overwrite their named output files in the working directory.

- Witness.exe /test renders test.bmp and test0.bmp through test8.bmp, checks state transitions and controls, and writes GPU render timings to timing.txt. Exit code 0 indicates hardware success and 2 indicates software fallback success.
- Witness.exe /livecheck briefly opens the window, exercises fullscreen, transparency, topmost, resize and keyboard commands, writes the windowed frame rate to live.txt and exits. Leave the window alone during the test.

</details>
