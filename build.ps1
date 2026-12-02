param([switch]$SkipSourceBuild)
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'build-unified.ps1') -SkipSourceBuild:$SkipSourceBuild
