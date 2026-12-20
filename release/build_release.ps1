param(
    [ValidateSet("All", "Windows", "Linux")]
    [string]$Target = "All",
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [string]$Version = "2.0.0",
    [switch]$SkipTests
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$DistDir = Join-Path $RepoRoot "dist"
New-Item -ItemType Directory -Force -Path $DistDir | Out-Null

function Build-WindowsRelease {
    $Preset = if ($Config -eq "Debug") { "windows-mingw-debug" } else { "windows-mingw" }
    Write-Host "==> Building AT Command Test v$Version ($Config) for Windows x64" -ForegroundColor Cyan

    foreach ($proc in @("AT_Command_Test", "at_command_test")) {
        $running = Get-Process -Name $proc -ErrorAction SilentlyContinue
        if ($running) {
            Stop-Process -Name $proc -Force -ErrorAction SilentlyContinue
            Start-Sleep -Milliseconds 300
        }
    }

    Push-Location $RepoRoot
    try {
        cmake --preset $Preset
        if ($LASTEXITCODE -ne 0) { throw "CMake configure failed for $Preset" }

        cmake --build --preset $Preset
        if ($LASTEXITCODE -ne 0) { throw "CMake build failed for $Preset" }

        if (-not $SkipTests) {
            ctest --preset $Preset --output-on-failure
            if ($LASTEXITCODE -ne 0) { throw "Unit tests failed for $Preset" }
        }
    } finally {
        Pop-Location
    }

    $BuildDir = Join-Path $RepoRoot "build\$Preset"
    $Suffix = if ($Config -eq "Debug") { "-debug" } else { "" }
    $StageName = "ATCommandTest-v$Version-windows-x64$Suffix"
    $StageDir = Join-Path $DistDir $StageName
    if (Test-Path $StageDir) { Remove-Item -Recurse -Force $StageDir }
    New-Item -ItemType Directory -Force -Path $StageDir, (Join-Path $StageDir "scripts") | Out-Null

    $Files = @(
        "AT_Command_Test.exe",
        "SDL2.dll",
        "libstdc++-6.dll",
        "libgcc_s_seh-1.dll",
        "libwinpthread-1.dll"
    )
    foreach ($f in $Files) {
        $src = Join-Path $BuildDir $f
        if (-not (Test-Path $src)) { throw "Missing build artifact: $src" }
        Copy-Item $src (Join-Path $StageDir $f) -Force
    }

    if ($Config -eq "Release") {
        $StripExe = "C:\Program Files\GNU Octave\Octave-11.3.0\mingw64\bin\strip.exe"
        if (-not (Test-Path $StripExe)) {
            $stripCmd = Get-Command strip -ErrorAction SilentlyContinue
            if ($stripCmd) { $StripExe = $stripCmd.Source }
        }
        if ($StripExe -and (Test-Path $StripExe)) {
            & $StripExe --strip-all (Join-Path $StageDir "AT_Command_Test.exe")
        }
    }

    $ExeSizeKB = [math]::Round((Get-Item (Join-Path $StageDir "AT_Command_Test.exe")).Length / 1KB, 1)

    Copy-Item (Join-Path $RepoRoot "scripts\*.yaml") (Join-Path $StageDir "scripts") -Force
    Copy-Item (Join-Path $RepoRoot "README.md") (Join-Path $StageDir "README.md") -Force
    Copy-Item (Join-Path $RepoRoot "GUIDELINE.md") (Join-Path $StageDir "GUIDELINE.md") -Force

    $ZipPath = Join-Path $DistDir "$StageName.zip"
    if (Test-Path $ZipPath) { Remove-Item -Force $ZipPath }
    Compress-Archive -Path $StageDir -DestinationPath $ZipPath -Force
    Remove-Item -Recurse -Force $StageDir

    $ZipSizeKB = [math]::Round((Get-Item $ZipPath).Length / 1KB, 1)
    Write-Host "==> Packaged Windows $Config`: $ZipPath (exe: $ExeSizeKB KB, zip: $ZipSizeKB KB)" -ForegroundColor Green
}

function Build-LinuxDockerRelease {
    Write-Host "==> Building AT Command Test v$Version for Linux x86_64 via Docker" -ForegroundColor Cyan

    $dockerCmd = Get-Command docker -ErrorAction SilentlyContinue
    if (-not $dockerCmd) {
        throw "Docker CLI not found. Install Docker Desktop or build on Linux using release/build_linux.sh."
    }

    $null = docker info 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "Docker Desktop daemon is not running. Start Docker Desktop, then re-run: .\release\build_release.ps1 -Target Linux -Version $Version"
    }

    Push-Location $RepoRoot
    try {
        docker build -f Dockerfile.linux -t atcommandtest-linux-release:latest .
        if ($LASTEXITCODE -ne 0) { throw "Docker image build failed" }

        $skipFlag = if ($SkipTests) { "1" } else { "0" }
        docker run --rm `
            -e "VERSION=$Version" `
            -e "SKIP_TESTS=$skipFlag" `
            -v "${RepoRoot}:/workspace:ro" `
            -v "${DistDir}:/out" `
            atcommandtest-linux-release:latest
        if ($LASTEXITCODE -ne 0) { throw "Docker Linux build failed" }
    } finally {
        Pop-Location
    }
}

function Write-Checksums {
    $archives = Get-ChildItem -Path $DistDir -File | Where-Object { $_.Extension -in ".zip", ".gz" } | Sort-Object Name
    if (-not $archives) { return }

    $sumLines = @()
    foreach ($a in $archives) {
        $hash = (Get-FileHash -Algorithm SHA256 -Path $a.FullName).Hash.ToLowerInvariant()
        $sumLines += "$hash  $($a.Name)"
    }
    $SumFile = Join-Path $DistDir "SHA256SUMS.txt"
    $sumLines | Set-Content -Path $SumFile -Encoding ASCII
    Write-Host "==> Wrote checksums: $SumFile" -ForegroundColor Green
    $sumLines | ForEach-Object { Write-Host "    $_" }
}

if ($Target -in "All", "Windows") {
    Build-WindowsRelease
}
if ($Target -in "All", "Linux") {
    Build-LinuxDockerRelease
}
Write-Checksums
