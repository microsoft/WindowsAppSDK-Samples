// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
#pragma once

#include <d3d11.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <cstdint>
#include <string>
#include <vector>

namespace Sample
{
struct Nv12Frame
{
    uint32_t width;
    uint32_t height;
    std::vector<uint8_t> pixels;
};

void ValidateDimensions(uint32_t width, uint32_t height, uint32_t scale);
Nv12Frame ReadNv12Frame(std::wstring const& path, uint32_t width, uint32_t height);
Nv12Frame CreateTestFrame(uint32_t width, uint32_t height, bool limitedRange);
winrt::com_ptr<ID3D11Device> CreateDevice();
winrt::com_ptr<ID3D11Texture2D> CreateInputTexture(ID3D11Device* device, Nv12Frame const& frame);
winrt::com_ptr<ID3D11Texture2D> CreateOutputTexture(ID3D11Device* device, uint32_t width, uint32_t height);
winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DSurface WrapSurface(ID3D11Texture2D* texture);
void SaveTextureAsPng(ID3D11Device* device, ID3D11Texture2D* texture, std::wstring const& path);
} // namespace Sample
