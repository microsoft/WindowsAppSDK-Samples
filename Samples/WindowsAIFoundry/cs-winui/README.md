---
page_type: sample
languages:
    - csharp
    - cpp
products:
    - windows
    - windows-app-sdk
name: "Windows AI Samples"
urlFragment: WindowsAISamples
description: "Shows how to use the Windows AI APIs"
extendedZipContent:
    - path: LICENSE
      target: LICENSE
---

# Windows AI Samples

An app that demonstrates how to use the Windows AI APIs with WinUI.

## Windows App SDK versions

The same solution supports both stable and experimental Windows App SDK
packages:

- Stable packages build the stable scenarios, including Video Scaler.
- Experimental packages also build the Image Foreground Extractor extension.
- `2.6.6-experimental` additionally builds **Video Scaler (experimental)**,
  with explicit scenario, execution-device and quality choices. Its API
  contract is version-specific; other experimental versions do not enable it.

Experimental scenarios are separate projects under `Extensions`. Stable builds
do not reference or build those projects. The main app conditionally links each
extension's navigation registration file (for example,
`ImageForegroundExtractorNavigation.cs`), so navigation is composed at compile
time without runtime discovery.

## Prerequisites

-   See
    [System requirements for Windows app development](https://docs.microsoft.com/windows/apps/windows-app-sdk/system-requirements).
-   Make sure that your development environment is set up correctly&mdash;see
    [Install tools for developing apps for Windows 10 and Windows 11](https://docs.microsoft.com/windows/apps/windows-app-sdk/set-up-your-development-environment).
-   Use a Copilot+ PC
-   Detailed instructions : [Get started building an app with Windows AI APIs](https://learn.microsoft.com/en-us/windows/ai/apis/model-setup)


To get the latest updates to Windows and the development tools, and to help shape their development,
join the [Windows Insider Program](https://insider.windows.com).

## Building and running the sample

-   Open the solution file (`.sln`) in Visual Studio.
-   From Visual Studio, either **Start Without Debugging** (Ctrl+F5) or **Start Debugging** (F5).

The root `Samples/Directory.Packages.props` file selects the Windows App SDK
version and derives the channel automatically. From the repository root, select
a stable package and build this sample with:

```powershell
.\UpdateVersions.ps1 -WinAppSDKVersion 2.4.0
.\build.ps1 -Sample WindowsAIFoundry\cs-winui -Platform x64
```

Select an experimental package available in the configured NuGet feed to
include the extensions:

```powershell
.\UpdateVersions.ps1 -WinAppSDKVersion '<experimental-version>'
.\build.ps1 -Sample WindowsAIFoundry\cs-winui -Platform x64
```

See [additional instructions](./cpp-console-unpackaged/README.md) for using the
[C++ and CMake sample](./cpp-console-unpackaged/CMakeLists.txt).

## Video Scaler experimental reference

Select the public `2.6.6-experimental` package with `UpdateVersions.ps1`, then
build the solution with `build.ps1` as above. Use `-Platform x64` or
`-Platform arm64`. Run the packaged app and select **Video Scaler
(experimental)**. The existing stable **Video Scaler** page is unchanged.

The sample's cached public feed must contain the complete dependency set for
this version. If restore reports missing minimum dependency versions
(`NU1603`), hydrate the feed using `SamplesFeed-Hydration.yml` rather than
suppressing the warning or substituting newer experimental components.

1. Choose FaceFocused, TextFocused, or Gaming, an execution device, and a
   quality preference. Select **Create scaler**.
2. Select **Load image** to choose a JPG, JPEG, or PNG.
3. Select **2x** and **Scale image**. The output buffer has twice the input
   width and height; the displayed pixel dimensions show actual upscaling,
   not just a larger XAML image. **1x** preserves the input dimensions.

Start with a small image when testing CPU processing. An explicit device
request can fail if that scenario or hardware does not support it; the page
reports the error rather than silently changing devices. Automatic selection
uses the API's scenario-specific policy. A quality preference is not a promise
of a particular model or frame rate.

Errors include the operation and HRESULT even when a native exception has no
message. Opening a selector without changing its value preserves the current
scaler and output. Changing output scale clears old output and its success
message. The displayed code is a plain C# snippet so copying it does not
include Markdown fence markers.

Changing creation options invalidates the scaler and previous output. Create
it again before processing; input images and output scale can change without
recreating the scaler. The sample calls `CreateAsync` directly and handles its
failures: readiness checks are optional and do not prepare a device or guarantee
successful creation. Processing runs off the UI thread. **Cancel** and leaving
the page cancel initialization/loading or discard a pending processing result.
A synchronous `ScaleImageBuffer` call must finish before its resources can be
released; cancellation does not forcibly interrupt inference.

Stabilization is intentionally omitted: it requires an ordered video stream
and cannot be demonstrated meaningfully by processing one still image.
Camera input, video playback/export, and a native C++ example are outside this
C# extension's scope.

This sample targets the public `2.6.6-experimental` API. When targeting another
SDK release, update the version gate, API calls, dependencies, runtime
requirements, and validation together.

### Validation checklist

- Build x64 and ARM64 against `2.6.6-experimental`; verify the extra page is
  present. Build the stable configuration and verify it remains absent.
- Process a known image at 1x and 2x and check the output pixel dimensions.
- Change scenario/device/quality, recreate, and process again. Verify rejected
  selections show an error and allow another selection.
- Cancel initialization/loading/processing, navigate away during work, and
  return. No canceled result should appear or resources be disposed in flight.
- Replace the input or change output scale and verify old output is cleared.
- Switch back to stable and verify experimental extension outputs are removed.

## Special Considerations for Unpackaged and Self-Contained modes with Windows AI APIs

- Unpackaged app configuration is no longer supported. Every app using Windows AI APIs must have a package identity which can be granted to [apps with an external location](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/grant-identity-to-nonpackaged-apps) to achieve that with unpackaged binaries.
- Self-contained mode is fully supported by Windows AI APIs as well.
- The following command demonstrates how to run the app as an ARM64 application in packaged self-contained mode (for both WinAppSDK and .NET):
```powershell
dotnet run -p:Configuration=Debug -p:Platform=ARM64 -p:WindowsAppSDKSelfContained=true -p:SelfContained=true.
```