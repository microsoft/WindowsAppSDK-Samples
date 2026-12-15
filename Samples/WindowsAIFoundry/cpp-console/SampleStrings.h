// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
#pragma once

namespace SampleStrings
{
inline constexpr wchar_t Usage[] =
    L"VideoScalerSample [options]\n"
    L"  --input <frame.nv12>          Optional tightly packed NV12 frame.\n"
    L"  --output <scaled.png>        PNG destination (default: scaled.png).\n"
    L"  --width <pixels>             Even input width (default: 640).\n"
    L"  --height <pixels>            Even input height (default: 480).\n"
    L"  --scale <1|2>                Output scale (default: 2).\n"
    L"  --scenario <face|text|gaming> Default: face.\n"
    L"  --device <auto|cpu|gpu|npu>   Default: auto; explicit requests never fall back.\n"
    L"  --quality <auto|performance|quality> Default: auto.\n"
    L"  --range <full|limited>       NV12 input range (default: full).\n"
    L"  --matrix <bt601|bt709>       NV12 input matrix (default: bt601).\n"
    L"  --help                      Show this help.\n"
    L"Without --input, a neutral-chroma test pattern is generated.\n"
    L"The pattern demonstrates API usage, not model quality or performance.\n"
    L"An existing output file is overwritten only after successful scaling.\n";
inline constexpr char MissingValue[] = "Every option except --help requires a value.";
inline constexpr char UnknownOption[] = "Unknown option. Use --help for supported options.";
inline constexpr char InvalidNumber[] = "Dimensions and scale must be positive decimal integers.";
inline constexpr char InvalidDimensions[] = "Input dimensions must be positive and even; input and output must fit D3D11 texture limits.";
inline constexpr char InvalidScale[] = "The sample supports --scale 1 or 2.";
inline constexpr char InvalidScenario[] = "Use --scenario face, text, or gaming. Stabilization requires an ordered video stream.";
inline constexpr char InvalidDevice[] = "Use --device auto, cpu, gpu, or npu.";
inline constexpr char InvalidQuality[] = "Use --quality auto, performance, or quality.";
inline constexpr char InvalidRange[] = "Use --range full or limited.";
inline constexpr char InvalidMatrix[] = "Use --matrix bt601 or bt709.";
inline constexpr char EmptyPath[] = "Input and output paths must not be empty.";
inline constexpr char OpenInputFailed[] = "Cannot open the NV12 input file.";
inline constexpr char InvalidInputSize[] = "The input must contain exactly one tightly packed NV12 frame of the requested dimensions.";
inline constexpr char InvalidPngFormat[] = "The PNG encoder did not accept BGRA8 pixels.";
inline constexpr wchar_t RegistrationRequired[] = L"Register this sample's sparse package with Register-Sample.ps1 before running.";
inline constexpr wchar_t GeneratedInput[] = L"Using a generated NV12 test pattern (not a quality benchmark).\n";
inline constexpr wchar_t CreatingScaler[] = L"Creating the requested VideoScaler...\n";
inline constexpr wchar_t Scaling[] = L"Scaling the D3D11 frame...\n";
inline constexpr wchar_t ScaleFailed[] = L"Scaling failed with VideoScalerStatus ";
inline constexpr wchar_t OutputNotSaved[] = L"; output was not saved.\n";
inline constexpr wchar_t Complete[] = L"Saved PNG: ";
inline constexpr wchar_t HresultFailure[] = L"Operation failed, HRESULT 0x";
inline constexpr char Failure[] = "Operation failed: ";
} // namespace SampleStrings
