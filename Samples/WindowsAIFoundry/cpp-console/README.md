---
page_type: sample
languages:
- cppwinrt
- cpp
products:
- windows
- windows-app-sdk
name: "VideoScaler D3D11 C++ sample (experimental)"
urlFragment: windows-ai-videoscaler-cpp-experimental
description: "Scales NV12 Direct3D 11 surfaces with the public VideoScaler API."
extendedZipContent:
- path: LICENSE
  target: LICENSE
---

# VideoScaler D3D11 reference for C++/WinRT

This console sample demonstrates the **public Windows App SDK
2.6.6-experimental** `VideoScaler` surface API:

- Create a scaler with explicit scenario, execution-device, and quality options.
- Wrap native D3D11 textures as `IDirect3DSurface`.
- Process NV12 input into a separate BGRA8 output texture at actual 1x or 2x
  dimensions.
- Declare the NV12 color range and matrix, check the per-frame result, and read
  back a successful output as PNG.

This is a native interoperability reference, not a camera/player application or
a performance benchmark. It does not depend on the C# sample or modify the
older CMake/LanguageModel sample.

## Requirements

- A supported Windows 11 device. Follow the
  [Windows AI API setup guidance](https://learn.microsoft.com/windows/ai/apis/get-started)
  for current OS, runtime, and deployment requirements.
- Visual Studio with Desktop development with C++, a Windows SDK, and the
  matching x64 or ARM64 C++ build tools.
- A hardware D3D11 device supporting NV12 textures, even when the requested
  **inference** device is CPU. The texture device and inference selection are
  separate concerns.
- Developer Mode for registering this development sample's sparse package.
- The matching [Visual C++ runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
  when deploying a Release build to a device without the development tools.

The project pins its own Windows App SDK dependency to
`2.6.6-experimental`. It leaves the repository-wide package defaults unchanged.
The experimental creation and color options are not available in every stable
or older SDK. Update the dependency, API calls, deployment requirements, and
validation together when moving this example to another SDK release.

Only x64 and ARM64 configurations are provided. This sample does not claim x86
AI runtime support.

## Build and register

Restore uses the repository's configured public sample feed. If the exact SDK
or a minimum dependency is missing, maintainers should hydrate the feed with
`SamplesFeed-Hydration.yml`; do not suppress restore warnings or silently
substitute another experimental SDK.

From the repository root, build through the repository wrapper:

```powershell
.\build.ps1 -Sample WindowsAIFoundry\cpp-console -Platform x64 -Configuration Release
```

Replace `x64` with `arm64` for an ARM64 build. Debug configurations are also
available. You can open `VideoScalerSample.sln` in Visual Studio.

The build is self-contained with respect to the Windows App Runtime. Windows
AI APIs still require package identity: the sample includes a sparse package
with the `systemAIModels` capability. Register the built sample for the current
user using Windows PowerShell:

```powershell
powershell -NoProfile -File .\Samples\WindowsAIFoundry\cpp-console\Register-Sample.ps1 -Platform x64 -Configuration Release
```

Registration is explicit, not a build side effect. It does not install another
Windows App Runtime framework package or replace the C# sample. Keep the build
directory available while the sparse package is registered.

To test on another device without installing build tools, copy the **entire**
matching `bin\<Platform>\<Configuration>` directory. From that copied
directory, register its manifest and external location:

```powershell
Add-AppxPackage -Path .\AppxManifest.xml -ExternalLocation (Get-Location).Path -Register
```

Then run `.\VideoScalerSample.exe` with the options below. Use a Release build
and install the appropriate Visual C++ runtime on that device.

The publisher identity is the sample's placeholder. Applications adopting this
code must use their own matching package/Win32 manifest identity and comply
with the selected SDK's distribution and license requirements.

## Run

For an initial CPU test, use the built-in neutral-chroma NV12 checkerboard:

```powershell
.\Samples\WindowsAIFoundry\cpp-console\bin\x64\Release\VideoScalerSample.exe --scenario text --device cpu --output scaled.png
```

This processes a 640 x 480 input into a 1280 x 960 PNG. The pattern is for
testing the data path and dimensions, not evaluating image quality. Use a
representative camera frame for quality evaluation.

To supply a real raw NV12 frame:

```powershell
.\Samples\WindowsAIFoundry\cpp-console\bin\x64\Release\VideoScalerSample.exe --input frame.nv12 --width 1280 --height 720 --range limited --matrix bt709 --scenario face --device auto --scale 2 --output scaled.png
```

The file must contain exactly one tightly packed frame: `width * height` Y
bytes followed by `width * height / 2` interleaved UV bytes, with row pitch
equal to width. Both dimensions must be even. Use the range/matrix matching the
actual input encoding; these options describe the bytes rather than convert
them. The default encoding is full-range BT.601.

Run `VideoScalerSample.exe --help`, or run without arguments, for all options.
An existing output file is overwritten only after frame processing succeeds.
API/argument failures return a nonzero exit code and include status or HRESULT
information; failed-frame output is not saved.

## API and resource lifetime

The key sequence is in `VideoScalerSample.cpp`:

1. Allocate distinct input and output D3D11 textures. The input is NV12; the
   writable output is `DXGI_FORMAT_B8G8R8A8_UNORM`. Mips, texture arrays, and
   multisampling are not used.
2. Use `CreateDirect3D11SurfaceFromDXGISurface` to wrap each texture.
3. Call `VideoScaler::CreateAsync(creationOptions).get()` from the console's MTA.
4. Call `scaler.Scale(inputSurface, outputSurface, frameOptions)`.
5. Check `VideoScalerStatus::Success` before consuming the output, then close
   the scaler after the synchronous operation finishes.

For a real stream, create the scaler outside the frame loop and reuse it while
processing that stream. Keep each frame's textures alive until `Scale`
returns. A different scenario/device/quality request requires a new scaler.
`GetReadyState` and `EnsureReadyAsync` are optional capability checks, not
model/device preparation or guarantees of successful creation.

The raw-file upload and PNG readback are demonstration plumbing in
`FrameHelpers.cpp`. If the application already receives NV12 D3D11 textures,
wrap those directly instead of doing a CPU round trip. `Scale` does not
promise zero-copy processing on every backend. Readback uses a staging texture
and its actual mapped row pitch, which may include padding.

An explicit device request either succeeds on that device or fails; the sample
does not retry on a different device. Automatic selection and quality
preferences follow the API's scenario-specific policy, not a guaranteed model
or frame rate. Gaming is for streamed gameplay and does not support CPU
execution. TextFocused is for camera-captured text, not desktop screen sharing.
Stabilization is deliberately omitted because it requires an ordered camera
stream rather than independent still frames.

See the public [VideoScaler guide](https://learn.microsoft.com/windows/ai/apis/video-super-resolution)
and [device/color guidance](https://learn.microsoft.com/windows/ai/apis/video-super-resolution-device-selection)
for the exact SDK contract and hardware limitations.

## Validation

After building and registering the sample on a compatible device, run:

```powershell
pwsh -File .\Samples\WindowsAIFoundry\cpp-console\Test-Sample.ps1 -Platform x64 -Configuration Release
```

The script runs CPU cases serially and retains per-case logs and PNG files
under a unique `test-output` subdirectory. It checks 1x/2x sizes, a
non-aligned-width texture/readback case, raw NV12 input, explicit color options,
argument validation, and rejection of Gaming/CPU. It does not qualify NPU/GPU
hardware, real-time performance, or ARM64 runtime behavior merely by compiling
an ARM64 build.

## Cleanup

To remove only this sample's package registration when finished:

```powershell
Get-AppxPackage -Name WindowsAIFoundry.VideoScalerCppSample | Remove-AppxPackage
```
