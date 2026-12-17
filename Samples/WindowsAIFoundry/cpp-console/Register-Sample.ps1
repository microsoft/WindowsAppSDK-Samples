# Copyright (c) Microsoft Corporation.
# Licensed under the MIT License.
<#
.SYNOPSIS
Registers the built VideoScaler console sample with package identity.
.DESCRIPTION
Registers a sparse package for the current user, using the self-contained build
directory as its external location. It does not install a Windows App Runtime
framework package or change other samples.
.PARAMETER Platform
The architecture of the build to register: x64 or ARM64.
.PARAMETER Configuration
The build configuration to register: Debug or Release.
.EXAMPLE
powershell -NoProfile -File .\Register-Sample.ps1 -Platform x64 -Configuration Release
#>
[CmdletBinding()]
param(
    [ValidateSet('x64', 'ARM64')]
    [string]$Platform = 'x64',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$directory = Join-Path $PSScriptRoot "bin\$Platform\$Configuration"
$manifest = Join-Path $directory 'AppxManifest.xml'
$executable = Join-Path $directory 'VideoScalerSample.exe'
if (-not (Test-Path -LiteralPath $manifest) -or -not (Test-Path -LiteralPath $executable)) {
    throw 'Build the requested sample configuration before registering it.'
}

Add-AppxPackage -Path $manifest -ExternalLocation $directory -Register -ForceUpdateFromAnyVersion
Write-Output 'Registered the VideoScaler C++ sample for the current user.'
