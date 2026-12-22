$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Check-File($path, $hash) {
    if ((Get-FileHash -LiteralPath $path).Hash -ne $hash) { throw "Unexpected SHA256 for $path" }
}
New-Item -ItemType Directory -Force build/obs-face-blur/bin/64bit, build/obs-face-blur/data/locale | Out-Null
python -m pip install --target build/tools --upgrade --no-deps ziglang==0.14.1 mediapipe==0.10.32
if ($LASTEXITCODE) { throw "Dependency installation failed" }
$runtime = @(Get-ChildItem build/tools/mediapipe -Recurse -Filter libmediapipe.dll)
if ($runtime.Count -ne 1) { throw "Expected one MediaPipe DLL" }
Check-File $runtime[0].FullName '6DBB21A391CF79BEAD3D82EFB00D02B3638435340C950545042B83194A5B87E7'
Copy-Item -LiteralPath $runtime[0].FullName -Destination build/obs-face-blur/data/
Invoke-WebRequest -UseBasicParsing -Uri 'https://storage.googleapis.com/mediapipe-models/face_landmarker/face_landmarker/float16/1/face_landmarker.task' -OutFile build/face.task
Check-File build/face.task '64184E229B263107BC2B804C6625DB1341FF2BB731874B0BCC2FE6544E0BC9FF'
Copy-Item build/face.task build/obs-face-blur/data/
& ./build/tools/ziglang/zig.exe cc -shared -O2 -g0 -s obs-face-blur.c -o build/obs-face-blur/bin/64bit/obs-face-blur.dll
if ($LASTEXITCODE) { throw "Compilation failed" }
Write-Output 'Ready: build/obs-face-blur'

