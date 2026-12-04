# CSHTP unified CMake entry point.
#   .\run.ps1 -C --run  -- build and launch the CLI program
#   .\run.ps1 -G --run  -- build, deploy and launch the Qt GUI
#                          (downloads Qt 6.8.3 automatically if it is missing)
#   .\run.ps1 -T --run  -- build and run the smoke test suite
#   .\run.ps1 run       -- legacy CLI shortcut
#   .\run.ps1 test      -- legacy test shortcut
#
# CLI, tests and GUI share one CMake build tree and one cshtp_core static
# library, so core/store/service sources are compiled once and reused by all
# three targets.
param(
    [switch]$C,
    [switch]$G,
    [switch]$T,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Rest = @()
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $Root

$DoRun = $false
foreach ($Arg in $Rest) {
    switch -Regex ($Arg) {
        '^--run$' { $DoRun = $true }
        '^run$' {
            if (-not $C -and -not $G -and -not $T) { $C = $true }
            $DoRun = $true
        }
        '^test$' {
            if (-not $C -and -not $G -and -not $T) { $T = $true }
        }
        default { }
    }
}

if (-not $C -and -not $G -and -not $T) {
    $C = $true
    $DoRun = $true
}
$ModeCount = @(@($C, $G, $T) | Where-Object { $_ }).Count
if ($ModeCount -gt 1) {
    Write-Host '[ERROR] choose exactly one of -C, -G, -T.'
    exit 1
}

# ---------------------------------------------------------------------------
# Locate CMake. Prefer the pip-installed CMake: the CMake bundled with this
# VS 2022 installation crashes in CMakeFindBinUtils on this machine.
# ---------------------------------------------------------------------------
$PipCmake = Join-Path $env:APPDATA 'Python\Python310\Scripts\cmake.exe'
$CommandCmake = Get-Command cmake -ErrorAction SilentlyContinue
$VsCmake = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$Cmake = $null
if (Test-Path $PipCmake) {
    $Cmake = $PipCmake
} elseif ($CommandCmake) {
    $Cmake = $CommandCmake.Source
} elseif (Test-Path $VsCmake) {
    $Cmake = $VsCmake
}
if (-not $Cmake) {
    Write-Host '[ERROR] cmake not found. Install CMake or add it to PATH.'
    exit 1
}

# ---------------------------------------------------------------------------
# Qt location. -C and -T do not require Qt; -G does.
# If -G is used and Qt is missing, download Qt 6.8.3 with aqtinstall.
# ---------------------------------------------------------------------------
$QtRoot = if ($env:QT_ROOT) {
    $env:QT_ROOT
} elseif (Test-Path 'D:\') {
    'D:\Qt\6.8.3\msvc2022_64'
} else {
    Join-Path $env:LOCALAPPDATA 'CSHTP\Qt\6.8.3\msvc2022_64'
}
$WinDeployQt = Join-Path $QtRoot 'bin\windeployqt.exe'
$QtAvailable = Test-Path $WinDeployQt

function Install-Qt {
    param([string]$TargetRoot)

    # $TargetRoot = <install root>/6.8.3/msvc2022_64, so aqt needs <install root>.
    $InstallRoot = Split-Path -Parent (Split-Path -Parent $TargetRoot)
    $Python = Get-Command python -ErrorAction SilentlyContinue
    $PythonArgs = @()
    if (-not $Python) {
        $PyLauncher = Get-Command py -ErrorAction SilentlyContinue
        if ($PyLauncher) {
            $Python = $PyLauncher
            $PythonArgs = @('-3')
        }
    }
    if (-not $Python) {
        throw 'Python 3 not found in PATH; install Python 3.8+ first.'
    }

    # aqt/pip write progress to stderr. With the global
    # $ErrorActionPreference='Stop', PowerShell 7 can turn that into a
    # terminating NativeCommandError before aqt has finished. Keep stderr as
    # normal output here and judge success from $LASTEXITCODE instead.
    $SavedErrorAction = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        Write-Host '[INFO] Installing aqtinstall ...'
        & $Python.Source @PythonArgs -m pip install --user --upgrade aqtinstall
        if ($LASTEXITCODE -ne 0) {
            throw 'pip install aqtinstall failed.'
        }

        Write-Host '[INFO] Downloading Qt 6.8.3 (win64_msvc2022_64) ...'
        for ($Attempt = 1; $Attempt -le 2; $Attempt++) {
            & $Python.Source @PythonArgs -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O $InstallRoot -b https://download.qt.io --timeout 30
            if ($LASTEXITCODE -eq 0) {
                break
            }
            if ($Attempt -lt 2) {
                Write-Host '[WARN] Qt download failed; retrying once ...'
                Start-Sleep -Seconds 3
            } else {
                throw 'aqt install-qt failed after two attempts.'
            }
        }
    } finally {
        $ErrorActionPreference = $SavedErrorAction
    }
}

if ($G -and -not $QtAvailable) {
    Write-Host "[INFO] Qt not found at $QtRoot."
    Write-Host '[INFO] Downloading Qt 6.8.3 automatically ...'
    try {
        Install-Qt -TargetRoot $QtRoot
        $QtAvailable = Test-Path $WinDeployQt
        if (-not $QtAvailable) {
            throw 'Qt installation finished, but windeployqt.exe was not found.'
        }
        Write-Host "[OK] Qt installed at $QtRoot"
    } catch {
        Write-Host "[ERROR] $($_.Exception.Message)"
        Write-Host '        Set $env:QT_ROOT to a Qt MSVC x64 directory and retry,'
        Write-Host '        or install Qt 6.8.3 manually.'
        exit 1
    }
}

$BuildDir = Join-Path $Root 'build'
$BinDir = Join-Path $BuildDir 'bin\Release'
$ConfigureArgs = @('-S', $Root, '-B', $BuildDir, '-G', 'Visual Studio 17 2022', '-A', 'x64')
if ($QtAvailable) {
    $ConfigureArgs += "-DCMAKE_PREFIX_PATH=$QtRoot"
}

Write-Host 'Configuring CMake ...'
& $Cmake @ConfigureArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host '[ERROR] CMake configure failed.'
    exit $LASTEXITCODE
}

function Build-Target {
    param([string]$Target)
    Write-Host "Building target $Target ..."
    & $Cmake --build $BuildDir --config Release --target $Target --parallel 4
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] build target $Target failed."
        exit $LASTEXITCODE
    }
}

# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
if ($C) {
    Build-Target 'cshtp'
    $CliExe = Join-Path $BinDir 'CSHTP-CLI.exe'
    Write-Host ''
    Write-Host "[OK] $CliExe"
    Write-Host ''
    if ($DoRun) {
        & $CliExe
        exit $LASTEXITCODE
    }
    exit 0
}

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if ($T) {
    Build-Target 'cshtp_tests'
    $TestExe = Join-Path $BinDir 'cshtp_tests.exe'
    Write-Host ''
    Write-Host 'Running smoke tests ...'
    Write-Host ''
    & $TestExe
    $Code = $LASTEXITCODE
    Write-Host ''
    if ($Code -eq 0) {
        Write-Host '[OK] all smoke tests passed.'
    } else {
        Write-Host "[ERROR] smoke tests failed (exit code $Code)."
    }
    exit $Code
}

# ---------------------------------------------------------------------------
# GUI
# ---------------------------------------------------------------------------
Build-Target 'cshtp_gui'
$GuiExe = Join-Path $BinDir 'CSHTP.exe'
if (-not (Test-Path $GuiExe)) {
    Write-Host "[ERROR] GUI executable not found: $GuiExe"
    exit 1
}

Write-Host 'Deploying Qt runtime ...'
# windeployqt writes non-fatal warnings (missing dxcompiler/VCINSTALLDIR) to
# stderr; do not let PowerShell's Stop preference abort deployment for them.
$SavedErrorAction = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
& $WinDeployQt --release --no-translations --no-system-d3d-compiler --no-opengl-sw $GuiExe
$DeployExit = $LASTEXITCODE
$ErrorActionPreference = $SavedErrorAction
if ($DeployExit -ne 0) {
    Write-Host "[ERROR] windeployqt failed (exit code $DeployExit)."
    exit $DeployExit
}

Write-Host ''
Write-Host "[OK] $GuiExe"
Write-Host ''
if ($DoRun) {
    & $GuiExe
    exit $LASTEXITCODE
}
exit 0
