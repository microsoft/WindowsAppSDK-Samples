#Requires -Version 7.0
# Copyright (c) Microsoft Corporation.
# Licensed under the MIT License.
<#
.SYNOPSIS
Runs focused VideoScaler console sample smoke tests.
.DESCRIPTION
Checks input validation, native NV12 surface processing, and PNG output sizes.
Processing tests request CPU execution and run serially. The sample must already
be built and registered. Test files and logs are retained in a unique directory.
.PARAMETER Platform
The architecture of the executable to test on a compatible Windows device.
.PARAMETER Configuration
The executable's build configuration.
.PARAMETER OutputDirectory
Parent directory for retained test artifacts. Defaults to test-output beside
the sample source.
.EXAMPLE
pwsh -File .\Test-Sample.ps1 -Platform x64 -Configuration Release
#>
[CmdletBinding()]
param(
    [ValidateSet('x64', 'ARM64')]
    [string]$Platform = 'x64',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'test-output')
)

$ErrorActionPreference = 'Stop'
$executable = Join-Path $PSScriptRoot "bin\$Platform\$Configuration\VideoScalerSample.exe"
if (-not (Test-Path -LiteralPath $executable)) {
    throw 'Build and register the requested sample configuration before testing it.'
}
$runDirectory = Join-Path $OutputDirectory ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runDirectory -Force | Out-Null
$results = [Collections.Generic.List[object]]::new()

function Invoke-SampleCase {
    param(
        [string]$Name,
        [string[]]$Arguments,
        [bool]$ExpectSuccess,
        [int]$Width = 0,
        [int]$Height = 0
    )

    $output = Join-Path $runDirectory "$Name.png"
    $startInfo = [Diagnostics.ProcessStartInfo]::new($executable)
    $startInfo.UseShellExecute = $false
    $startInfo.CreateNoWindow = $true
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    $startInfo.WorkingDirectory = $runDirectory
    foreach ($argument in $Arguments) {
        $startInfo.ArgumentList.Add($argument)
    }
    if ($Name -notin @('help', 'no-arguments')) {
        $startInfo.ArgumentList.Add('--output')
        $startInfo.ArgumentList.Add($output)
    }
    $process = [Diagnostics.Process]::Start($startInfo)
    try {
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(180000)) {
            Stop-Process -Id $process.Id -Force
            $process.WaitForExit()
            throw "Timed out: $Name"
        }
        $text = $stdout.GetAwaiter().GetResult() + $stderr.GetAwaiter().GetResult()
        $text | Set-Content -LiteralPath (Join-Path $runDirectory "$Name.log") -Encoding utf8
        $exitCode = $process.ExitCode
        $passed = ($ExpectSuccess -and $exitCode -eq 0) -or (-not $ExpectSuccess -and $exitCode -ne 0)
        if ($ExpectSuccess -and $Width -gt 0) {
            if (-not (Test-Path -LiteralPath $output)) {
                $passed = $false
            }
            else {
                $png = [IO.File]::ReadAllBytes($output)
                $passed = $passed -and $png.Length -ge 24
                if ($png.Length -ge 24) {
                    $actualWidth = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($png, 16))
                    $actualHeight = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($png, 20))
                    $passed = $passed -and
                        [BitConverter]::ToString($png, 0, 8) -eq '89-50-4E-47-0D-0A-1A-0A' -and
                        $actualWidth -eq $Width -and $actualHeight -eq $Height
                }
            }
        }
        if (-not $ExpectSuccess -and (Test-Path -LiteralPath $output)) {
            $passed = $false
        }
        $results.Add([pscustomobject]@{ Name = $Name; Passed = $passed; ExitCode = $exitCode })
        Write-Output "$Name : $(if ($passed) { 'PASS' } else { 'FAIL' })"
    }
    finally {
        $process.Dispose()
    }
}

Invoke-SampleCase -Name 'help' -Arguments @('--help') -ExpectSuccess $true
Invoke-SampleCase -Name 'no-arguments' -Arguments @() -ExpectSuccess $true
Invoke-SampleCase -Name 'invalid-scale' -Arguments @('--scale', '3') -ExpectSuccess $false
Invoke-SampleCase -Name 'odd-width' -Arguments @('--width', '641') -ExpectSuccess $false
Invoke-SampleCase -Name 'zero-height' -Arguments @('--height', '0') -ExpectSuccess $false
Invoke-SampleCase -Name 'numeric-overflow' -Arguments @('--width', '42949672960') -ExpectSuccess $false
Invoke-SampleCase -Name 'invalid-quality' -Arguments @('--quality', 'unknown') -ExpectSuccess $false
Invoke-SampleCase -Name 'unsupported-stabilization' -Arguments @('--scenario', 'stabilization') -ExpectSuccess $false

$truncated = Join-Path $runDirectory 'truncated.nv12'
[IO.File]::WriteAllBytes($truncated, [byte[]]@(128))
Invoke-SampleCase -Name 'truncated-input' -Arguments @('--input', $truncated) -ExpectSuccess $false
Invoke-SampleCase -Name 'missing-input' -Arguments @('--input', (Join-Path $runDirectory 'missing.nv12')) -ExpectSuccess $false

Invoke-SampleCase -Name 'text-cpu-1x' -Arguments @('--scenario', 'text', '--device', 'cpu', '--scale', '1') -ExpectSuccess $true -Width 640 -Height 480
Invoke-SampleCase -Name 'text-cpu-2x-padded' -Arguments @('--scenario', 'text', '--device', 'cpu', '--width', '642', '--height', '482') -ExpectSuccess $true -Width 1284 -Height 964
Invoke-SampleCase -Name 'face-cpu-2x' -Arguments @('--scenario', 'face', '--device', 'cpu') -ExpectSuccess $true -Width 1280 -Height 960

$rawFrame = Join-Path $runDirectory 'limited-bt709.nv12'
$pixels = [byte[]]::new(640 * 480 * 3 / 2)
[Array]::Fill($pixels, [byte]128)
[IO.File]::WriteAllBytes($rawFrame, $pixels)
Invoke-SampleCase -Name 'raw-limited-bt709' -Arguments @('--input', $rawFrame, '--scenario', 'text', '--device', 'cpu', '--range', 'limited', '--matrix', 'bt709') -ExpectSuccess $true -Width 1280 -Height 960
Invoke-SampleCase -Name 'gaming-cpu-rejected' -Arguments @('--scenario', 'gaming', '--device', 'cpu') -ExpectSuccess $false

$results | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $runDirectory 'results.json') -Encoding utf8
if (@($results | Where-Object { -not $_.Passed }).Count -gt 0) {
    throw 'One or more sample tests failed. Inspect the retained test logs.'
}
