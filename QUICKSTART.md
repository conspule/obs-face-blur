# obs-face-blur

Windows x64 build for OBS Studio 33. Download **obs-face-blur-windows-x64.zip** from Assets.

1. Close OBS and extract the ZIP.
2. Copy the **obs-face-blur** folder into `C:\ProgramData\obs-studio\plugins`.
3. Restart OBS, set your camera to **YUY2** and open its **Audio/Video Filters**.
4. Add **obs-face-blur**. Make a test recording before streaming.

Includes blur, pixelation, solid fill, adjustable mask padding and soft edges. MediaPipe and its model are included. Processing runs locally.

**Limits** · Tracks up to two faces. A missed face may be visible. Full-frame blur activates when all tracking is lost after a short hold. This unsigned Windows build was tested with the OBS 33.0.1 core and synthetic frames. Live camera testing is still needed.
