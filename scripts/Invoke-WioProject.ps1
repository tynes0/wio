param(
    [string]$Project = ".",
    [string]$Config,
    [string]$BuildDir,
    [string]$WioExecutable,
    [switch]$Configure,
    [switch]$NoRun,
    [switch]$Describe
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path $PSScriptRoot -Parent

# Project operations never build the toolchain. Bootstrap explicitly before
# invoking this compatibility wrapper when no built compiler is available.
if ($Describe -and $Configure) {
    [Console]::Error.WriteLine("-Describe cannot be combined with -Configure.")
    exit 2
}

$candidates = @()
if (-not [string]::IsNullOrWhiteSpace($WioExecutable)) {
    $candidates += [IO.Path]::GetFullPath($WioExecutable)
} else {
    foreach ($relative in @(
        "bin/wio.exe", "bin/wio",
        "build/current/app/wio.exe", "build/current/app/wio",
        "build/current/app/Release/wio.exe", "build/current/app/Debug/wio.exe",
        "build/app/wio.exe", "build/app/wio",
        "build/app/Release/wio.exe", "build/app/Debug/wio.exe"
    )) {
        $candidates += Join-Path $repoRoot $relative
    }
}

$wioExe = $candidates | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
if (-not $wioExe) {
    [Console]::Error.WriteLine("No built Wio CLI was found. Install/build Wio first or pass -WioExecutable. Project operations do not bootstrap the compiler.")
    exit 1
}

$subcommand = if ($Describe) { "describe" } elseif ($NoRun) { "build" } else { "run" }
$toolArgs = @("project", $subcommand, "--project", $Project)
if (-not [string]::IsNullOrWhiteSpace($Config)) {
    $toolArgs += @("--config", $Config)
}
if (-not [string]::IsNullOrWhiteSpace($BuildDir)) {
    $toolArgs += @("--build-dir", $BuildDir)
}
if ($Configure) {
    $toolArgs += "--rebuild"
}

& $wioExe @toolArgs
exit $LASTEXITCODE
