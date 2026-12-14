// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media.Imaging;
using Microsoft.UI.Xaml.Navigation;
using Microsoft.Windows.AI.Video;
using System;
using System.Threading;
using System.Threading.Tasks;
using Windows.Graphics.Imaging;
using Windows.Storage.Pickers;
using WinRT.Interop;

namespace WindowsAISample.Ext.VideoScaler;

public sealed partial class VideoScalerPage : Page
{
    private readonly VideoScalerModel _model = new();
    private SoftwareBitmap? _input;
    private SoftwareBitmapSource? _inputSource;
    private SoftwareBitmapSource? _outputSource;
    private CancellationTokenSource? _operationCancellation;
    private (VideoScalerScenario Scenario, VideoScalerExecutionDevice Device, VideoScalerQualityPreference Quality) _settings =
        (VideoScalerScenario.FaceFocused, VideoScalerExecutionDevice.Automatic, VideoScalerQualityPreference.Automatic);
    private int _scaleFactor = 2;
    private bool _initialized;
    private bool _active;

    public VideoScalerPage()
    {
        InitializeComponent();
        ScenarioSelector.ItemsSource = new[]
        {
            VideoScalerScenario.FaceFocused,
            VideoScalerScenario.TextFocused,
            VideoScalerScenario.Gaming
        };
        ScenarioSelector.SelectedItem = VideoScalerScenario.FaceFocused;
        DeviceSelector.ItemsSource = Enum.GetValues<VideoScalerExecutionDevice>();
        DeviceSelector.SelectedItem = VideoScalerExecutionDevice.Automatic;
        QualitySelector.ItemsSource = Enum.GetValues<VideoScalerQualityPreference>();
        QualitySelector.SelectedItem = VideoScalerQualityPreference.Automatic;
        _initialized = true;
        UpdateControls();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        _active = true;
    }

    protected override void OnNavigatedFrom(NavigationEventArgs e)
    {
        _active = false;
        _operationCancellation?.Cancel();
        if (_operationCancellation == null)
        {
            DisposeResources();
        }
        base.OnNavigatedFrom(e);
    }

    private void CreationSettingsChanged(object sender, SelectionChangedEventArgs e)
    {
        if (!_initialized ||
            ScenarioSelector.SelectedItem is not VideoScalerScenario scenario ||
            DeviceSelector.SelectedItem is not VideoScalerExecutionDevice device ||
            QualitySelector.SelectedItem is not VideoScalerQualityPreference quality)
        {
            return;
        }

        // ComboBox realization can raise notifications without changing the enum values.
        var settings = (scenario, device, quality);
        if (_settings == settings)
        {
            return;
        }

        _settings = settings;
        _model.Dispose();
        ClearOutput();
        ShowStatus(VideoScalerStrings.SettingsChanged);
        UpdateControls();
    }

    private void OutputScaleChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_initialized && ScaleSelector.SelectedIndex is 0 or 1)
        {
            int factor = ScaleSelector.SelectedIndex + 1;
            if (_scaleFactor == factor)
            {
                return;
            }

            _scaleFactor = factor;
            ClearOutput();
            ShowStatus(string.Format(VideoScalerStrings.OutputChanged, factor));
        }
    }

    private async void CreateClicked(object sender, RoutedEventArgs e)
    {
        var settings = _settings;
        await RunOperationAsync(VideoScalerStrings.Create, async token =>
        {
            ShowStatus(VideoScalerStrings.Creating);
            await _model.CreateAsync(settings.Scenario, settings.Device, settings.Quality, token);
            token.ThrowIfCancellationRequested();
            ShowStatus(VideoScalerStrings.Created);
        });
    }

    private async void LoadClicked(object sender, RoutedEventArgs e)
    {
        await RunOperationAsync(VideoScalerStrings.Load, async token =>
        {
            var picker = new FileOpenPicker {
                ViewMode = PickerViewMode.Thumbnail,
                SuggestedStartLocation = PickerLocationId.PicturesLibrary
            };
            InitializeWithWindow.Initialize(picker, AppHost.WindowHandle);
            picker.FileTypeFilter.Add(".jpg");
            picker.FileTypeFilter.Add(".jpeg");
            picker.FileTypeFilter.Add(".png");
            var file = await picker.PickSingleFileAsync().AsTask(token);
            token.ThrowIfCancellationRequested();
            if (file == null)
            {
                ShowStatus(VideoScalerStrings.SelectionCanceled);
                return;
            }

            ShowStatus(VideoScalerStrings.Loading);
            using var stream = await file.OpenReadAsync().AsTask(token);
            var decoder = await BitmapDecoder.CreateAsync(stream).AsTask(token);
            SoftwareBitmap? bitmap = await decoder.GetSoftwareBitmapAsync(
                BitmapPixelFormat.Bgra8, BitmapAlphaMode.Premultiplied).AsTask(token);
            SoftwareBitmapSource? source = null;
            try
            {
                token.ThrowIfCancellationRequested();
                source = new SoftwareBitmapSource();
                await source.SetBitmapAsync(bitmap);
                token.ThrowIfCancellationRequested();

                InputImage.Source = source;
                _inputSource?.Dispose();
                _input?.Dispose();
                _input = bitmap;
                _inputSource = source;
                bitmap = null;
                source = null;
                InputDimensions.Text = string.Format(VideoScalerStrings.Dimensions, _input.PixelWidth, _input.PixelHeight);
                ClearOutput();
                ShowStatus(VideoScalerStrings.Loaded);
            }
            finally
            {
                source?.Dispose();
                bitmap?.Dispose();
            }
        });
    }

    private async void ScaleClicked(object sender, RoutedEventArgs e)
    {
        var input = _input ?? throw new InvalidOperationException(VideoScalerStrings.CreateFirst);
        int factor = _scaleFactor;
        await RunOperationAsync(VideoScalerStrings.Scale, async token =>
        {
            ClearOutput();
            ShowStatus(VideoScalerStrings.Scaling);
            using var bitmap = await Task.Run(() => _model.Scale(input, factor), token);
            token.ThrowIfCancellationRequested();
            SoftwareBitmapSource? source = new();
            try
            {
                await source.SetBitmapAsync(bitmap);
                token.ThrowIfCancellationRequested();
                OutputImage.Source = source;
                _outputSource = source;
                source = null;
                OutputDimensions.Text = string.Format(VideoScalerStrings.Dimensions, bitmap.PixelWidth, bitmap.PixelHeight);
                ShowStatus(VideoScalerStrings.Completed);
            }
            finally
            {
                source?.Dispose();
            }
        });
    }

    private void CancelClicked(object sender, RoutedEventArgs e)
    {
        _operationCancellation?.Cancel();
        ShowStatus(VideoScalerStrings.CancelPending);
    }

    private async Task RunOperationAsync(string operationName, Func<CancellationToken, Task> operation)
    {
        using var cancellation = new CancellationTokenSource();
        _operationCancellation = cancellation;
        UpdateControls();
        try
        {
            await operation(cancellation.Token);
        }
        catch (OperationCanceledException) when (cancellation.IsCancellationRequested)
        {
            if (_active)
            {
                ShowStatus(VideoScalerStrings.Canceled);
            }
        }
        catch (Exception ex)
        {
            if (_active)
            {
                ShowStatus(string.Format(VideoScalerStrings.OperationFailed,
                    operationName, ex.HResult, ex.Message).Trim(), InfoBarSeverity.Error);
            }
            else
            {
                System.Diagnostics.Debug.WriteLine(ex);
            }
        }
        finally
        {
            _operationCancellation = null;
            if (_active)
            {
                UpdateControls();
            }
            else
            {
                DisposeResources();
            }
        }
    }

    private void UpdateControls()
    {
        bool busy = _operationCancellation != null;
        ScenarioSelector.IsEnabled = !busy;
        DeviceSelector.IsEnabled = !busy;
        QualitySelector.IsEnabled = !busy;
        ScaleSelector.IsEnabled = !busy;
        CreateButton.IsEnabled = !busy && !_model.IsCreated;
        LoadButton.IsEnabled = !busy;
        ScaleButton.IsEnabled = !busy && _model.IsCreated && _input != null;
        CancelButton.IsEnabled = busy;
        Progress.IsActive = busy;
        Progress.Visibility = busy ? Visibility.Visible : Visibility.Collapsed;
    }

    private void ShowStatus(string message, InfoBarSeverity severity = InfoBarSeverity.Informational)
    {
        Status.Message = message;
        Status.Severity = severity;
    }

    private void ClearOutput()
    {
        OutputImage.Source = null;
        _outputSource?.Dispose();
        _outputSource = null;
        OutputDimensions.Text = string.Empty;
    }

    private void DisposeResources()
    {
        _model.Dispose();
        ClearOutput();
        InputImage.Source = null;
        _inputSource?.Dispose();
        _inputSource = null;
        _input?.Dispose();
        _input = null;
    }
}
