// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

namespace WindowsAISample.Ext.VideoScaler;

public static class VideoScalerStrings
{
    public const string Title = "Video Scaler (experimental)";
    public const string Description = "Upscale a still image using the 2.6.6-experimental VideoScaler API. Choose settings, create a scaler, then load and scale an image.";
    public const string Scenario = "Scenario";
    public const string Device = "Execution device";
    public const string Quality = "Quality preference";
    public const string OutputScale = "Output scale";
    public const string Create = "Create scaler";
    public const string Load = "Load image";
    public const string Scale = "Scale image";
    public const string Cancel = "Cancel";
    public const string Input = "Input image";
    public const string Output = "Output image";
    public const string SameSize = "1x (same size)";
    public const string DoubleSize = "2x (double width and height)";
    public const string Guidance = "An explicit device request may fail if it is unsupported. Automatic selection is scenario-specific, not a guarantee of the fastest device. Stabilization needs an ordered video stream and is not demonstrated on a single image.";
    public const string CreateFirst = "Create a scaler before processing an image.";
    public const string SettingsChanged = "Settings changed. Create a new scaler to apply them.";
    public const string OutputChanged = "Output scale changed to {0}x. Process the image to generate a new result.";
    public const string Creating = "Creating the scaler...";
    public const string Created = "Scaler ready. Load an image and select Scale image.";
    public const string Loading = "Loading the image...";
    public const string Loaded = "Image loaded.";
    public const string SelectionCanceled = "Image selection canceled.";
    public const string Scaling = "Scaling the image...";
    public const string Completed = "Image scaled successfully.";
    public const string Canceled = "Operation canceled.";
    public const string CancelPending = "Cancellation requested. Waiting for the current operation to finish.";
    public const string ScaleFailed = "VideoScaler returned {0}. No output was published.";
    public const string OperationFailed = "{0} failed (0x{1:X8}). {2}";
    public const string Dimensions = "{0} x {1} pixels";
}
