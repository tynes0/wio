param(
    [string]$Version,
    [string]$PackageRoot,
    [string]$PackageZip,
    [string]$OutputDir,
    [string]$InnoCompiler
)

$ErrorActionPreference = "Stop"

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $scriptRoot
$issPath = Join-Path $repoRoot "installer\WioInstaller.iss"

function Resolve-FullPath([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) {
        return $null
    }

    if (Test-Path -LiteralPath $Path) {
        return [System.IO.Path]::GetFullPath((Resolve-Path -LiteralPath $Path).Path)
    }

    return [System.IO.Path]::GetFullPath($Path)
}

function Get-Sha256Hex([string]$Path) {
    $stream = [System.IO.File]::OpenRead($Path)
    try {
        $sha256 = [System.Security.Cryptography.SHA256]::Create()
        try {
            $bytes = $sha256.ComputeHash($stream)
            return ([System.BitConverter]::ToString($bytes)).Replace("-", "")
        } finally {
            $sha256.Dispose()
        }
    } finally {
        $stream.Dispose()
    }
}

function Read-PackageInfoVersion([string]$Root) {
    $packageInfo = Join-Path $Root "WIO_PACKAGE_INFO.json"
    if (-not (Test-Path -LiteralPath $packageInfo)) {
        return $null
    }

    $json = Get-Content -LiteralPath $packageInfo -Raw | ConvertFrom-Json
    return $json.version
}

function Find-InnoCompiler {
    param([string]$ExplicitPath)

    if (-not [string]::IsNullOrWhiteSpace($ExplicitPath)) {
        $full = Resolve-FullPath $ExplicitPath
        if (Test-Path -LiteralPath $full) { return $full }
        throw "ISCC.exe was not found at '$ExplicitPath'."
    }

    $candidates = @()

    if (-not [string]::IsNullOrWhiteSpace(${env:ProgramFiles(x86)})) {
        $candidates += Join-Path ${env:ProgramFiles(x86)} "Inno Setup 6\ISCC.exe"
    }

    if (-not [string]::IsNullOrWhiteSpace($env:ProgramFiles)) {
        $candidates += Join-Path $env:ProgramFiles "Inno Setup 6\ISCC.exe"
    }

    $pathCommand = Get-Command "ISCC.exe" -ErrorAction SilentlyContinue
    if ($pathCommand) {
        $candidates += $pathCommand.Source
    }

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return [System.IO.Path]::GetFullPath($candidate)
        }
    }

    throw "Inno Setup compiler was not found. Install Inno Setup 6 or pass -InnoCompiler 'C:\Path\To\ISCC.exe'."
}

function Find-PackageRootInside([string]$Root) {
    $directExe = Join-Path $Root "bin\wio.exe"
    if (Test-Path -LiteralPath $directExe) {
        return [System.IO.Path]::GetFullPath($Root)
    }

    $matches = Get-ChildItem -LiteralPath $Root -Directory -Recurse -ErrorAction Stop |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName "bin\wio.exe") } |
        Select-Object -First 1

    if ($matches) {
        return [System.IO.Path]::GetFullPath($matches.FullName)
    }

    return $null
}

function Expand-PackageZip([string]$ZipPath) {
    $zipFull = Resolve-FullPath $ZipPath
    if (-not (Test-Path -LiteralPath $zipFull)) {
        throw "Package zip was not found: '$ZipPath'."
    }

    # Never replace a fixed build directory: it may contain manual files or
    # another invocation's package. The outer finally owns this unique stage.
    $script:packageExtractRoot = Join-Path $OutputDir (".wio-inno-extract-" + [Guid]::NewGuid().ToString("N"))
    $extractRoot = $script:packageExtractRoot
    New-Item -ItemType Directory -Path $extractRoot | Out-Null
    # The two-argument .NET API works in both Windows PowerShell 5.1 and pwsh,
    # including callers inheriting a different shell's PSModulePath.
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::ExtractToDirectory($zipFull, $extractRoot)

    $found = Find-PackageRootInside $extractRoot
    if (-not $found) {
        throw "Could not find a folder containing bin\wio.exe inside '$ZipPath'."
    }

    return $found
}

function Validate-PackageRoot([string]$Root) {
    $requiredPaths = @(
        "bin\wio.exe",
        "std",
        "sdk\include",
        "runtime\include",
        "cmake\WioProject.cmake",
        "QUICKSTART.md",
        "README.md",
        "LICENSE",
        "WIO_PACKAGE_INFO.json"
    )

    foreach ($relative in $requiredPaths) {
        $candidate = Join-Path $Root $relative
        if (-not (Test-Path -LiteralPath $candidate)) {
            throw "PackageRoot is not valid. Missing '$relative' under '$Root'."
        }
    }
}

function Get-VersionInfo([string]$SemanticVersion) {
    $numericVersion = ($SemanticVersion -split '[-+]', 2)[0]
    $parts = $numericVersion.Split('.')
    if ($parts.Count -eq 3 -or $parts.Count -eq 4) {
        foreach ($part in $parts) {
            if ($part -notmatch '^\d+$' -or $part.Length -gt 5 -or [int]$part -gt 65535) {
                throw "Windows file-version parts must be in 0..65535. Got '$SemanticVersion'."
            }
        }
        if ($parts.Count -eq 3) {
            return "$numericVersion.0"
        }
        return $numericVersion
    }
    throw "Version must have a three-part SemVer core or four numeric file-version parts. Got '$SemanticVersion'."
}

if (-not (Test-Path -LiteralPath $issPath)) {
    throw "WioInstaller.iss was not found at '$issPath'."
}

if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $repoRoot "artifacts\packages-release"
}
$OutputDir = Resolve-FullPath $OutputDir
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

$script:packageExtractRoot = $null
try {

    if (-not [string]::IsNullOrWhiteSpace($PackageZip)) {
        $PackageRoot = Expand-PackageZip $PackageZip
    }

    if ([string]::IsNullOrWhiteSpace($PackageRoot)) {
        $candidate = Get-ChildItem -LiteralPath $OutputDir -Directory -Filter "wio-*-windows-x64-release" -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTime -Descending |
            Select-Object -First 1
        if ($candidate) {
            $PackageRoot = $candidate.FullName
        }
    }

    $PackageRoot = Resolve-FullPath $PackageRoot
    if (-not $PackageRoot) {
        throw "No package source was found. Pass -PackageRoot or -PackageZip."
    }

    Validate-PackageRoot $PackageRoot

    if ([string]::IsNullOrWhiteSpace($Version)) {
        $Version = Read-PackageInfoVersion $PackageRoot
    }

    if ([string]::IsNullOrWhiteSpace($Version)) {
        throw "Could not determine version. Pass -Version or ensure WIO_PACKAGE_INFO.json contains 'version'."
    }

    $compiler = Find-InnoCompiler $InnoCompiler
    $versionInfo = Get-VersionInfo $Version

    Write-Host "Package root : $PackageRoot"
    Write-Host "Output dir   : $OutputDir"
    Write-Host "ISCC         : $compiler"
    Write-Host "Version      : $Version"

    $arguments = @(
        "/DAppVersion=$Version",
        "/DAppVersionInfo=$versionInfo",
        "/DPackageRoot=$PackageRoot",
        "/DOutputDir=$OutputDir",
        $issPath
    )

    $installerAlias = $null
    $installerStage = $null
    try {
        # Inno's recursive source enumeration can exceed its path budget for the
        # bundled GNU tree. Use a private junction, not a global SUBST drive and
        # never copy or rename the original package/dependency tree.
        $installerAlias = Join-Path ([System.IO.Path]::GetTempPath()) ("wio-inno-" + [Guid]::NewGuid().ToString("N"))
        $aliasItem = New-Item -ItemType Junction -Path $installerAlias -Target $PackageRoot
        if ($aliasItem.LinkType -ne 'Junction') { throw 'Installer alias is not a junction.' }
        $arguments[2] = "/DPackageRoot=$installerAlias"
        $installerStage = Join-Path $OutputDir (".wio-inno-" + [Guid]::NewGuid().ToString("N"))
        New-Item -ItemType Directory -Path $installerStage | Out-Null
        $arguments[3] = "/DOutputDir=$installerStage"
        & $compiler @arguments
        if ($LASTEXITCODE -ne 0) {
            throw "Inno Setup compiler failed with exit code $LASTEXITCODE."
        }
        $stagedSetup = Join-Path $installerStage "WioSetup-$Version-windows-x64.exe"
        $publishedSetup = Join-Path $OutputDir "WioSetup-$Version-windows-x64.exe"
        if (Test-Path -LiteralPath $publishedSetup) {
            # Windows PowerShell 5.1 coerces $null to an empty string for this
            # overload, which is an invalid backup path rather than no backup.
            [System.IO.File]::Replace($stagedSetup, $publishedSetup, [System.Management.Automation.Language.NullString]::Value)
        } else {
            [System.IO.File]::Move($stagedSetup, $publishedSetup)
        }
    } finally {
        if ($installerAlias -and (Test-Path -LiteralPath $installerAlias)) {
            $aliasItem = Get-Item -LiteralPath $installerAlias -Force
            if ($aliasItem.LinkType -eq 'Junction' -and $aliasItem.Name -like 'wio-inno-*' -and
                $aliasItem.Parent.FullName -eq [System.IO.Path]::GetTempPath().TrimEnd('\')) {
                # Non-recursive directory-link removal; never traverse PackageRoot.
                [System.IO.Directory]::Delete($installerAlias)
            } else {
                throw "Refusing to clean an unexpected installer alias: $installerAlias"
            }
        }
        if ($installerStage -and (Test-Path -LiteralPath $installerStage)) {
            $stageItem = Get-Item -LiteralPath $installerStage -Force
            if ($stageItem.Name -like '.wio-inno-*' -and $stageItem.Parent.FullName -eq $OutputDir -and
                -not ($stageItem.Attributes -band [System.IO.FileAttributes]::ReparsePoint)) {
                Remove-Item -LiteralPath $installerStage -Recurse -Force
            } else {
                throw "Refusing to clean an unexpected installer stage: $installerStage"
            }
        }
    }

    $setupExe = Join-Path $OutputDir "WioSetup-$Version-windows-x64.exe"
    if (Test-Path -LiteralPath $setupExe) {
        $hash = Get-Sha256Hex $setupExe
        Write-Host ""
        Write-Host "Built: $setupExe"
        Write-Host "SHA256: $hash"
    } else {
        Write-Warning "Build completed, but expected output was not found: $setupExe"
    }
} finally {
    if ($script:packageExtractRoot -and (Test-Path -LiteralPath $script:packageExtractRoot)) {
        $extractItem = Get-Item -LiteralPath $script:packageExtractRoot -Force
        $expectedParent = (Get-Item -LiteralPath $OutputDir -Force).FullName
        if ($extractItem.Name -match '^\.wio-inno-extract-[0-9a-f]{32}$' -and
            $extractItem.Parent.FullName -eq $expectedParent -and
            -not ($extractItem.Attributes -band [System.IO.FileAttributes]::ReparsePoint)) {
            Remove-Item -LiteralPath $extractItem.FullName -Recurse -Force
        } else {
            throw "Refusing to clean an unexpected package extract stage: $script:packageExtractRoot"
        }
    }
}
