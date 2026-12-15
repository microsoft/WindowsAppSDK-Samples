// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
#include "FrameHelpers.h"
#include "SampleStrings.h"

#include <windows.graphics.directx.direct3d11.interop.h>
#include <wincodec.h>
#include <wil/resource.h>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace Sample
{
void ValidateDimensions(uint32_t width, uint32_t height, uint32_t scale)
{
    if (scale != 1 && scale != 2)
    {
        throw std::invalid_argument(SampleStrings::InvalidScale);
    }
    if (width == 0 || height == 0 || width % 2 != 0 || height % 2 != 0 || width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION / scale ||
        height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION / scale)
    {
        throw std::invalid_argument(SampleStrings::InvalidDimensions);
    }
}

Nv12Frame ReadNv12Frame(std::wstring const& path, uint32_t width, uint32_t height)
{
    ValidateDimensions(width, height, 1);
    Nv12Frame frame{width, height, std::vector<uint8_t>(static_cast<size_t>(width) * height * 3 / 2)};
    std::ifstream input(std::filesystem::path(path), std::ios::binary);
    if (!input)
    {
        throw std::runtime_error(SampleStrings::OpenInputFailed);
    }
    input.read(reinterpret_cast<char*>(frame.pixels.data()), static_cast<std::streamsize>(frame.pixels.size()));
    if (input.gcount() != static_cast<std::streamsize>(frame.pixels.size()) || input.peek() != std::char_traits<char>::eof())
    {
        throw std::runtime_error(SampleStrings::InvalidInputSize);
    }
    return frame;
}

Nv12Frame CreateTestFrame(uint32_t width, uint32_t height, bool limitedRange)
{
    ValidateDimensions(width, height, 1);
    Nv12Frame frame{width, height, std::vector<uint8_t>(static_cast<size_t>(width) * height * 3 / 2, 128)};
    uint8_t dark = limitedRange ? 16 : 0;
    uint8_t light = limitedRange ? 235 : 255;
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            frame.pixels[static_cast<size_t>(y) * width + x] = ((x / 32 + y / 32) % 2 == 0) ? dark : light;
        }
    }
    return frame;
}

winrt::com_ptr<ID3D11Device> CreateDevice()
{
    winrt::com_ptr<ID3D11Device> device;
    winrt::com_ptr<ID3D11DeviceContext> context;
    winrt::check_hresult(D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        device.put(),
        nullptr,
        context.put()));
    return device;
}

winrt::com_ptr<ID3D11Texture2D> CreateInputTexture(ID3D11Device* device, Nv12Frame const& frame)
{
    D3D11_TEXTURE2D_DESC description{};
    description.Width = frame.width;
    description.Height = frame.height;
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_NV12;
    description.SampleDesc.Count = 1;
    description.Usage = D3D11_USAGE_DEFAULT;
    description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    // NV12 stores all Y rows first, followed by interleaved UV rows with the same pitch.
    D3D11_SUBRESOURCE_DATA data{frame.pixels.data(), frame.width, 0};
    winrt::com_ptr<ID3D11Texture2D> texture;
    winrt::check_hresult(device->CreateTexture2D(&description, &data, texture.put()));
    return texture;
}

winrt::com_ptr<ID3D11Texture2D> CreateOutputTexture(ID3D11Device* device, uint32_t width, uint32_t height)
{
    D3D11_TEXTURE2D_DESC description{};
    description.Width = width;
    description.Height = height;
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.Usage = D3D11_USAGE_DEFAULT;
    description.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

    winrt::com_ptr<ID3D11Texture2D> texture;
    winrt::check_hresult(device->CreateTexture2D(&description, nullptr, texture.put()));
    return texture;
}

winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DSurface WrapSurface(ID3D11Texture2D* texture)
{
    winrt::com_ptr<IDXGISurface> dxgiSurface;
    winrt::check_hresult(texture->QueryInterface(dxgiSurface.put()));
    winrt::com_ptr<IInspectable> inspectable;
    winrt::check_hresult(CreateDirect3D11SurfaceFromDXGISurface(dxgiSurface.get(), inspectable.put()));
    return inspectable.as<winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DSurface>();
}

void SaveTextureAsPng(ID3D11Device* device, ID3D11Texture2D* texture, std::wstring const& path)
{
    D3D11_TEXTURE2D_DESC description{};
    texture->GetDesc(&description);
    description.Usage = D3D11_USAGE_STAGING;
    description.BindFlags = 0;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    description.MiscFlags = 0;

    winrt::com_ptr<ID3D11Texture2D> staging;
    winrt::check_hresult(device->CreateTexture2D(&description, nullptr, staging.put()));
    winrt::com_ptr<ID3D11DeviceContext> context;
    device->GetImmediateContext(context.put());
    context->CopyResource(staging.get(), texture);

    D3D11_MAPPED_SUBRESOURCE mapped{};
    winrt::check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &mapped));
    auto unmap = wil::scope_exit([&] {
        context->Unmap(staging.get(), 0);
    });
    uint64_t byteCount = static_cast<uint64_t>(mapped.RowPitch) * description.Height;
    if (byteCount > std::numeric_limits<UINT>::max())
    {
        throw std::invalid_argument(SampleStrings::InvalidDimensions);
    }

    winrt::com_ptr<IWICImagingFactory2> factory = winrt::create_instance<IWICImagingFactory2>(CLSID_WICImagingFactory2);
    winrt::com_ptr<IWICStream> stream;
    winrt::check_hresult(factory->CreateStream(stream.put()));
    winrt::check_hresult(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE));
    winrt::com_ptr<IWICBitmapEncoder> encoder;
    winrt::check_hresult(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, encoder.put()));
    winrt::check_hresult(encoder->Initialize(stream.get(), WICBitmapEncoderNoCache));
    winrt::com_ptr<IWICBitmapFrameEncode> frame;
    winrt::check_hresult(encoder->CreateNewFrame(frame.put(), nullptr));
    winrt::check_hresult(frame->Initialize(nullptr));
    winrt::check_hresult(frame->SetSize(description.Width, description.Height));
    WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat32bppBGRA;
    winrt::check_hresult(frame->SetPixelFormat(&pixelFormat));
    if (pixelFormat != GUID_WICPixelFormat32bppBGRA)
    {
        throw std::runtime_error(SampleStrings::InvalidPngFormat);
    }
    winrt::check_hresult(
        frame->WritePixels(description.Height, mapped.RowPitch, static_cast<UINT>(byteCount), static_cast<BYTE*>(mapped.pData)));
    winrt::check_hresult(frame->Commit());
    winrt::check_hresult(encoder->Commit());
}
} // namespace Sample
