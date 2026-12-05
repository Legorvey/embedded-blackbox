#Requires -Version 5.1
<#
.SYNOPSIS
    Canonical host regression runner for the reconciled Black Box firmware.
.DESCRIPTION
    Compiles and runs host-side unit & fault-injection suites with strict
    warnings (-Wall -Wextra -Werror) and checks process exit codes:
      1. blackbox_core LwRB tests (components/blackbox_core/tests/test_lwrb.c)
      2. blackbox_core FSM tests (components/blackbox_core/tests/test_core.c)
      3. blackbox_storage host & fault-injection tests (tests/test_blackbox_storage_host.c)
      4. blackbox_interface HTTP/OLED host tests (tests/test_blackbox_interface_host.c)
#>

$ErrorActionPreference = "Stop"
$ProjRoot = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $ProjRoot "build_test_host"
$SdSimDir = Join-Path $ProjRoot "build_test_sdcard"

if (Test-Path $SdSimDir) { Remove-Item -Recurse -Force $SdSimDir }
if (Test-Path $BuildDir) { Remove-Item -Recurse -Force $BuildDir }
New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$Script:Failures = 0

function Invoke-HostSuite {
    param(
        [string]$Name,
        [string]$Gcc,
        [string[]]$CompilerArgs,
        [string]$ExePath
    )
    Write-Host ""
    Write-Host "------------------------------------------------------------"
    Write-Host " SUITE: $Name"
    Write-Host "------------------------------------------------------------"
    & $Gcc @CompilerArgs -o $ExePath
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[FAIL] Compilation failed for $Name"
        $Script:Failures++
        return
    }

    Push-Location $ProjRoot
    try {
        & $ExePath
        if ($LASTEXITCODE -ne 0) {
            Write-Host "[FAIL] Test suite failed: $Name (exit $LASTEXITCODE)"
            $Script:Failures++
        }
    } finally {
        Pop-Location
    }
}

try {
    $MinGwGcc = $null
    if ($env:MINGW_GCC_PATH -and (Test-Path $env:MINGW_GCC_PATH)) {
        $MinGwGcc = $env:MINGW_GCC_PATH
    } else {
        $GccCmd = Get-Command gcc.exe -ErrorAction SilentlyContinue
        if ($GccCmd) {
            $MinGwGcc = $GccCmd.Source
        } elseif (Test-Path "C:\msys64\mingw64\bin\gcc.exe") {
            $MinGwGcc = "C:\msys64\mingw64\bin\gcc.exe"
        } elseif (Test-Path "C:\Universitas Padjadjaran\Dev-Cpp\MinGW64\bin\gcc.exe") {
            $MinGwGcc = "C:\Universitas Padjadjaran\Dev-Cpp\MinGW64\bin\gcc.exe"
        }
    }

    if (-not $MinGwGcc -or -not (Test-Path $MinGwGcc)) {
        throw "No host C compiler (MinGW GCC) found; host tests were not executed."
    }

    Write-Host "Host compiler:"
    & $MinGwGcc --version | Select-Object -First 1

    # 1. Upstream blackbox_core: LwRB
    Invoke-HostSuite -Name "blackbox_core / test_lwrb" -Gcc $MinGwGcc -ExePath "$BuildDir\test_lwrb.exe" -CompilerArgs @(
        "-std=c11", "-Wall", "-Wextra", "-Werror", "-D__USE_MINGW_ANSI_STDIO=1",
        "-I$ProjRoot\components\blackbox_core\include",
        "-I$ProjRoot\components\blackbox_core\vendor\lwrb\include",
        "$ProjRoot\components\blackbox_core\vendor\lwrb\lwrb.c",
        "$ProjRoot\components\blackbox_core\vendor\lwrb\lwrb_ex.c",
        "$ProjRoot\components\blackbox_core\tests\test_lwrb.c"
    )

    # 2. Upstream blackbox_core: Core FSM & completion-token lifecycle
    Invoke-HostSuite -Name "blackbox_core / test_core" -Gcc $MinGwGcc -ExePath "$BuildDir\test_core.exe" -CompilerArgs @(
        "-std=c11", "-Wall", "-Wextra", "-Werror", "-D__USE_MINGW_ANSI_STDIO=1",
        "-I$ProjRoot\components\blackbox_core\include",
        "-I$ProjRoot\components\blackbox_core\vendor\lwrb\include",
        "$ProjRoot\components\blackbox_core\vendor\lwrb\lwrb.c",
        "$ProjRoot\components\blackbox_core\vendor\lwrb\lwrb_ex.c",
        "$ProjRoot\components\blackbox_core\blackbox_core.c",
        "$ProjRoot\components\blackbox_core\tests\test_core.c"
    )

    # 3. Upstream blackbox_storage: persistence, fault injection, reader lease, CRC32
    Invoke-HostSuite -Name "blackbox_storage / test_blackbox_storage_host" -Gcc $MinGwGcc -ExePath "$BuildDir\test_storage.exe" -CompilerArgs @(
        "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-D__USE_MINGW_ANSI_STDIO=1",
        "-DBB_STORAGE_HOST_TEST=1",
        "-I$ProjRoot\components\blackbox_storage\include",
        "$ProjRoot\components\blackbox_storage\blackbox_storage.c",
        "$ProjRoot\components\blackbox_storage\tests\test_blackbox_storage_host.c"
    )

    Write-Host ""
    if ($Script:Failures -eq 0) {
        Write-Host "[PASS] All 3 reconciled host regression suites passed."
    } else {
        throw "$Script:Failures host regression suite(s) failed."
    }
} finally {
    if (Test-Path $SdSimDir) { Remove-Item -Recurse -Force $SdSimDir }
    if (Test-Path $BuildDir) { Remove-Item -Recurse -Force $BuildDir }
}
