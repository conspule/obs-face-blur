# obs-face-blur

**Local face masking for OBS Studio** · Windows x64 · OBS 33 · YUY2

Blur, pixelate or cover up to two faces with a solid color. The mask follows facial landmarks and expands when the head turns. The model runs locally on the CPU.

> **Download** · Open **Releases** on the repository page. Under **Assets**, choose **obs-face-blur-windows-x64.zip**. The GitHub-generated source archives do not include the compiled plugin. No Python, compiler or separate model download is needed for the Windows package.

[Install](#install) · [Set up a camera](#set-up-a-camera) · [Controls](#controls) · [Troubleshooting](#troubleshooting) · [Build](#build-from-source)

## Install

1. Close OBS, including the tray icon. Extract the entire release ZIP.
2. Paste `C:\ProgramData\obs-studio\plugins` into File Explorer's address bar. Create missing folders if needed. Windows may require administrator approval.
3. Copy **only the extracted `obs-face-blur` folder** into that directory. Check the layout below before restarting OBS.

```text
C:\ProgramData\obs-studio\plugins\
└── obs-face-blur\
    ├── bin\64bit\obs-face-blur.dll
    └── data\
        ├── face.task
        └── libmediapipe.dll
```

**Updating from a previous build?** Back up the old folder outside the OBS plugin directories first. Keep only one copy installed. Check both the directory above and `%APPDATA%\obs-studio\plugins\obs-face-blur` for older builds. Move any legacy `face-oval` folder out of both plugin directories before starting OBS.

## Set up a camera

1. In **Sources**, add a **Video Capture Device** or open the properties of an existing camera.
2. Set **Resolution/FPS Type** to **Custom**. Start at **640 × 480, 30 fps** if supported. Choose **YUY2** under **Video Format**. The width must be even and neither dimension can exceed 4096 pixels.
3. Right-click the camera → **Filters** → **Audio/Video Filters** → **+** → **obs-face-blur**. Add it directly to the capture device.
4. Choose **Solid color** and turn your head slowly. Adjust **Mask padding** until the mask covers the edges of your face. Then choose the effect you want.
5. Make a local recording before going live. Check quick turns, low light, leaving the frame and another person entering.

## Controls

| Control | Range | What changes |
| --- | --- | --- |
| Effect | Blur / Pixelate / Solid color | Selects the treatment inside the mask |
| Blur strength | 2–32 | Higher values smooth more detail |
| Pixel size | 6–96 px | Larger blocks hide finer features |
| Fill color | Color picker | Color used for solid coverage |
| Mask padding | 0–80 px | Extra coverage around the face |
| Edge softness | 0–24 px | Blends the mask boundary into the image |

## When tracking fails

When all faces disappear, the filter can repeat the last processed frame for up to 350 ms or 10 frames, whichever comes first. It then blurs the full frame, even in solid color mode.

**Face tracking cannot guarantee anonymity.** If the detector finds one person and misses another, the missed face can remain visible. Hair, clothing, voice, background and other sources may identify you. A missing or disabled plugin can expose the original camera feed.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Filter missing | Use OBS 33 x64, check the exact paths, restart OBS and look under Audio/Video Filters. Check Help → Log Files for `obs-face-blur`. |
| Blank or frozen video | Check the actual capture format. Unsupported frames are dropped. Try a lower resolution with YUY2. Cameras offering only MJPEG or NV12 are unsupported. |
| Entire picture blurred | Face detection has lost tracking. Improve lighting and face the camera. |
| High CPU load | Reduce camera resolution or frame rate. Lowering only the canvas resolution does not reduce capture processing. |

To uninstall, close OBS and move the `obs-face-blur` folder outside the plugins directory. Check scenes before streaming again.

## Build from source

On Windows x64 with 64-bit Python 3.11 and pip, run the following in PowerShell from the project directory.

```powershell
.\build.ps1
```

The script downloads Zig 0.14.1, MediaPipe 0.10.32 and the Face Landmarker model. It checks the runtime and model hashes and writes the plugin to `build\obs-face-blur`. To run the optional synthetic tests after building, use the commands below.

```powershell
.\build\tools\ziglang\zig.exe cc -O2 -s test.c -o build/obs-face-blur/bin/64bit/test.exe
.\build\obs-face-blur\bin\64bit\test.exe
```

The test executable and import libraries are for development only. The plugin depends on specific OBS and MediaPipe structure layouts. Retest before upgrading either dependency.

## Project notes

[Quick start](QUICKSTART.md) · [Third-party components](THIRD-PARTY.md) · [OBS plugin guide](https://obsproject.com/kb/plugins-guide)

Independent project. No affiliation with OBS Project or Google. No license has been selected for the original plugin code. Third-party terms apply to their respective components.
