// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

using Microsoft.Graphics.Imaging;
using Microsoft.Windows.AI.Video;
using System;
using System.Threading;
using System.Threading.Tasks;
using Windows.Graphics.Imaging;
using WindowsAISample.Util;
using VideoScalerApi = Microsoft.Windows.AI.Video.VideoScaler;

namespace WindowsAISample.Ext.VideoScaler;

internal sealed class VideoScalerModel : IDisposable
{
    private VideoScalerApi? _scaler;

    public bool IsCreated => _scaler != null;

    public async Task CreateAsync(
        VideoScalerScenario scenario,
        VideoScalerExecutionDevice device,
        VideoScalerQualityPreference quality,
        CancellationToken cancellationToken)
    {
        cancellationToken.ThrowIfCancellationRequested();
        var operation = VideoScalerApi.CreateAsync(new VideoScalerCreationOptions {
            Scenario = scenario,
            ExecutionDevice = device,
            QualityPreference = quality
        });
        using var registration = cancellationToken.Register(operation.Cancel);
        var scaler = await operation;
        if (cancellationToken.IsCancellationRequested)
        {
            scaler.Dispose();
            cancellationToken.ThrowIfCancellationRequested();
        }

        Dispose();
        _scaler = scaler;
    }

    public SoftwareBitmap Scale(SoftwareBitmap input, int scaleFactor)
    {
        var scaler = _scaler ?? throw new InvalidOperationException(VideoScalerStrings.CreateFirst);
        if (scaleFactor != 1 && scaleFactor != 2)
        {
            throw new ArgumentOutOfRangeException(nameof(scaleFactor));
        }

        int width = checked(input.PixelWidth * scaleFactor);
        int height = checked(input.PixelHeight * scaleFactor);
        int stride = checked(width * 3);
        uint size = checked((uint)(stride * height));
        var outputBuffer = new Windows.Storage.Streams.Buffer(size) { Length = size };
        var output = ImageBuffer.CreateForBuffer(outputBuffer, ImageBufferPixelFormat.Bgr8, width, height, stride);
        var inputBuffer = input.ConvertToBgr8ImageBuffer();
        var result = scaler.ScaleImageBuffer(inputBuffer, output, null);
        if (result.Status != VideoScalerStatus.Success)
        {
            throw new InvalidOperationException(string.Format(VideoScalerStrings.ScaleFailed, result.Status));
        }

        return output.ConvertBgr8ImageBufferToBgra8SoftwareBitmap();
    }

    public void Dispose()
    {
        _scaler?.Dispose();
        _scaler = null;
    }
}
