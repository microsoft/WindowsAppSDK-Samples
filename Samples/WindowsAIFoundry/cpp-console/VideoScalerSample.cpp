// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
#include "FrameHelpers.h"
#include "SampleStrings.h"

#include <appmodel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.Windows.AI.Video.h>
#include <wil/resource.h>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace Video = winrt::Microsoft::Windows::AI::Video;
using winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DSurface;

namespace
{
struct Options
{
    std::wstring input;
    std::wstring output = L"scaled.png";
    uint32_t width = 640;
    uint32_t height = 480;
    uint32_t scale = 2;
    Video::VideoScalerScenario scenario = Video::VideoScalerScenario::FaceFocused;
    Video::VideoScalerExecutionDevice device = Video::VideoScalerExecutionDevice::Automatic;
    Video::VideoScalerQualityPreference quality = Video::VideoScalerQualityPreference::Automatic;
    Video::VideoColorRange range = Video::VideoColorRange::Full;
    Video::VideoColorMatrix matrix = Video::VideoColorMatrix::Bt601;
};

uint32_t ParseNumber(std::wstring_view value)
{
    uint32_t number = 0;
    if (value.empty())
    {
        throw std::invalid_argument(SampleStrings::InvalidNumber);
    }
    for (wchar_t digit : value)
    {
        if (digit < L'0' || digit > L'9' || number > (std::numeric_limits<uint32_t>::max() - static_cast<uint32_t>(digit - L'0')) / 10)
        {
            throw std::invalid_argument(SampleStrings::InvalidNumber);
        }
        number = number * 10 + static_cast<uint32_t>(digit - L'0');
    }
    return number;
}

Options ParseOptions(int argc, wchar_t* argv[])
{
    Options options;
    for (int i = 1; i < argc; i += 2)
    {
        std::wstring_view name = argv[i];
        if (i + 1 == argc)
        {
            throw std::invalid_argument(SampleStrings::MissingValue);
        }
        std::wstring_view value = argv[i + 1];
        if (name == L"--input" || name == L"--output")
        {
            if (value.empty())
            {
                throw std::invalid_argument(SampleStrings::EmptyPath);
            }
            (name == L"--input" ? options.input : options.output) = value;
        }
        else if (name == L"--width")
        {
            options.width = ParseNumber(value);
        }
        else if (name == L"--height")
        {
            options.height = ParseNumber(value);
        }
        else if (name == L"--scale")
        {
            options.scale = ParseNumber(value);
        }
        else if (name == L"--scenario")
        {
            if (value == L"face")
                options.scenario = Video::VideoScalerScenario::FaceFocused;
            else if (value == L"text")
                options.scenario = Video::VideoScalerScenario::TextFocused;
            else if (value == L"gaming")
                options.scenario = Video::VideoScalerScenario::Gaming;
            else
                throw std::invalid_argument(SampleStrings::InvalidScenario);
        }
        else if (name == L"--device")
        {
            if (value == L"auto")
                options.device = Video::VideoScalerExecutionDevice::Automatic;
            else if (value == L"cpu")
                options.device = Video::VideoScalerExecutionDevice::Cpu;
            else if (value == L"gpu")
                options.device = Video::VideoScalerExecutionDevice::Gpu;
            else if (value == L"npu")
                options.device = Video::VideoScalerExecutionDevice::Npu;
            else
                throw std::invalid_argument(SampleStrings::InvalidDevice);
        }
        else if (name == L"--quality")
        {
            if (value == L"auto")
                options.quality = Video::VideoScalerQualityPreference::Automatic;
            else if (value == L"performance")
                options.quality = Video::VideoScalerQualityPreference::FavorPerformance;
            else if (value == L"quality")
                options.quality = Video::VideoScalerQualityPreference::FavorQuality;
            else
                throw std::invalid_argument(SampleStrings::InvalidQuality);
        }
        else if (name == L"--range")
        {
            if (value == L"full")
                options.range = Video::VideoColorRange::Full;
            else if (value == L"limited")
                options.range = Video::VideoColorRange::Limited;
            else
                throw std::invalid_argument(SampleStrings::InvalidRange);
        }
        else if (name == L"--matrix")
        {
            if (value == L"bt601")
                options.matrix = Video::VideoColorMatrix::Bt601;
            else if (value == L"bt709")
                options.matrix = Video::VideoColorMatrix::Bt709;
            else
                throw std::invalid_argument(SampleStrings::InvalidMatrix);
        }
        else
        {
            throw std::invalid_argument(SampleStrings::UnknownOption);
        }
    }
    Sample::ValidateDimensions(options.width, options.height, options.scale);
    return options;
}
} // namespace

int wmain(int argc, wchar_t* argv[])
try
{
    if (argc == 1 || (argc == 2 && std::wstring_view(argv[1]) == L"--help"))
    {
        std::wcout << SampleStrings::Usage;
        return EXIT_SUCCESS;
    }
    Options options = ParseOptions(argc, argv);
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    auto apartment = wil::scope_exit([] {
        winrt::uninit_apartment();
    });

    UINT32 packageNameLength = 0;
    LONG packageStatus = GetCurrentPackageFullName(&packageNameLength, nullptr);
    if (packageStatus == APPMODEL_ERROR_NO_PACKAGE)
    {
        throw winrt::hresult_error(HRESULT_FROM_WIN32(packageStatus), SampleStrings::RegistrationRequired);
    }
    if (packageStatus != ERROR_INSUFFICIENT_BUFFER)
    {
        winrt::check_hresult(HRESULT_FROM_WIN32(packageStatus));
    }

    Sample::Nv12Frame inputFrame =
        options.input.empty() ? Sample::CreateTestFrame(options.width, options.height, options.range == Video::VideoColorRange::Limited)
                              : Sample::ReadNv12Frame(options.input, options.width, options.height);
    if (options.input.empty())
    {
        std::wcout << SampleStrings::GeneratedInput;
    }

    winrt::com_ptr<ID3D11Device> device = Sample::CreateDevice();
    winrt::com_ptr<ID3D11Texture2D> inputTexture = Sample::CreateInputTexture(device.get(), inputFrame);
    winrt::com_ptr<ID3D11Texture2D> outputTexture =
        Sample::CreateOutputTexture(device.get(), options.width * options.scale, options.height * options.scale);
    IDirect3DSurface inputSurface = Sample::WrapSurface(inputTexture.get());
    IDirect3DSurface outputSurface = Sample::WrapSurface(outputTexture.get());

    Video::VideoScalerCreationOptions creationOptions;
    creationOptions.Scenario(options.scenario);
    creationOptions.ExecutionDevice(options.device);
    creationOptions.QualityPreference(options.quality);
    std::wcout << SampleStrings::CreatingScaler;
    Video::VideoScaler scaler = Video::VideoScaler::CreateAsync(creationOptions).get();

    Video::VideoScalerOptions frameOptions;
    frameOptions.InputColorRange(options.range);
    frameOptions.InputColorMatrix(options.matrix);
    std::wcout << SampleStrings::Scaling;
    // Keep the scaler outside a real stream's frame loop and retain both textures until Scale returns.
    Video::VideoScalerStatus status = scaler.Scale(inputSurface, outputSurface, frameOptions).Status();
    scaler.Close();
    if (status != Video::VideoScalerStatus::Success)
    {
        std::wcerr << SampleStrings::ScaleFailed << static_cast<int32_t>(status) << SampleStrings::OutputNotSaved;
        return EXIT_FAILURE;
    }

    Sample::SaveTextureAsPng(device.get(), outputTexture.get(), options.output);
    std::wcout << SampleStrings::Complete << options.width << L" x " << options.height << L" -> " << options.width * options.scale
               << L" x " << options.height * options.scale << L" pixels.\n";
    return EXIT_SUCCESS;
}
catch (winrt::hresult_error const& error)
{
    std::wcerr << SampleStrings::HresultFailure << std::hex << std::setw(8) << std::setfill(L'0')
               << static_cast<uint32_t>(error.code().value) << L". " << error.message().c_str() << L"\n";
    return EXIT_FAILURE;
}
catch (std::exception const& error)
{
    std::cerr << SampleStrings::Failure << error.what() << "\n";
    return EXIT_FAILURE;
}
