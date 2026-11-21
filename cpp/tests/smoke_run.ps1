# =============================================================================
#  smoke_run.ps1
#  End-to-end smoke test for the headless executable.
#
#  1. Creates a temporary game directory containing a real NScripter script
#     (nscript.dat = Shift_JIS script bytes XOR 132) and an empty SAR archive.
#  2. Runs ccscripter_headless --dir <dir> --steps N --screenshot <bmp>.
#  3. Verifies the exit code and that a BMP screenshot was produced.
#
#  usage:
#     powershell -NoProfile -ExecutionPolicy Bypass -File cpp/tests/smoke_run.ps1
#     powershell ... -File cpp/tests/smoke_run.ps1 -Exe cpp/build/ccscripter_headless.exe
#
#  NOTE: this file is intentionally ASCII-only. Windows PowerShell 5.1 reads
#  .ps1 files without a BOM as ANSI and mangles non-ASCII string literals.
# =============================================================================
[CmdletBinding()]
param(
    [string]$Exe = "ccscripter_headless.exe",
    [int]$Steps = 500,
    [switch]$KeepTemp
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)

# --- locate the executable ---------------------------------------------------
$candidates = @()
if ($Exe) {
    if ([System.IO.Path]::IsPathRooted($Exe)) {
        $candidates += $Exe
    } else {
        $candidates += (Join-Path (Get-Location).Path $Exe)
        $candidates += (Join-Path $Root $Exe)
    }
}
$candidates += (Join-Path $Root "build/ccscripter_headless.exe")
$candidates += (Join-Path $Root "build/ccscripter_headless")
$candidates += (Get-ChildItem -Path $env:TEMP -Filter "ccscripter_headless.exe" -ErrorAction SilentlyContinue |
    ForEach-Object { $_.FullName })

$exePath = $candidates | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
if (-not $exePath) {
    Write-Host "SKIP: ccscripter_headless not found (build it first)" -ForegroundColor Yellow
    exit 2
}
Write-Host "exe: $exePath"

# --- create the game directory + script -------------------------------------
# The scratch directory lives inside the workspace: some environments sandbox
# child processes so that only the workspace tree is writable.
$buildRoot = Join-Path $Root "build"
New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
$gameDir = Join-Path $buildRoot ("smoke_" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force -Path $gameDir | Out-Null

# NScripter script (Japanese text is fine inside the generated file; only the
# .ps1 source itself must stay ASCII, hence the char codes below).
#   *define / game / *start / bg #204060,1 / textclear / texton /
#   smoke test text / wait 100 / end
$lines = @(
    "*define",
    "game",
    "*start",
    "bg #204060,1",
    "textclear",
    "texton",
    ([string][char]0x30B9 + [char]0x30E2 + [char]0x30FC + [char]0x30AF + [char]0x30C6 + [char]0x30B9 + [char]0x30C8),
    "wait 100",
    "end"
)
$scriptText = ($lines -join "`r`n") + "`r`n"

# Shift_JIS(CP932) then XOR 132 = NScripter's nscript.dat format
$sjis = [System.Text.Encoding]::GetEncoding(932).GetBytes($scriptText)
for ($i = 0; $i -lt $sjis.Length; $i++) {
    $sjis[$i] = [byte]($sjis[$i] -bxor 132)
}
[System.IO.File]::WriteAllBytes((Join-Path $gameDir "nscript.dat"), $sjis)

# Empty SAR archive (count=0, baseOffset=0) so the archive path is exercised too
[System.IO.File]::WriteAllBytes((Join-Path $gameDir "arc.sar"), [byte[]](0, 0, 0, 0, 0, 0))

$shotPath = Join-Path $gameDir "screen.bmp"

# --- run --------------------------------------------------------------------
# NOTE: PowerShell 5.1 turns stderr output into terminating errors while
# $ErrorActionPreference is "Stop", so relax it around the invocation.
$failed = $false
$savedErrorAction = $ErrorActionPreference
$ErrorActionPreference = "Continue"
try {
    $output = & $exePath --dir $gameDir --steps $Steps --screenshot $shotPath 2>&1
    $exitCode = $LASTEXITCODE
} catch {
    Write-Host "FAIL: could not run the executable: $_" -ForegroundColor Red
    $failed = $true
    $exitCode = -1
    $output = @()
} finally {
    $ErrorActionPreference = $savedErrorAction
}

Write-Host "--- program output ---"
$output | Select-Object -First 40 | ForEach-Object { Write-Host "  $_" }

if (-not $failed) {
    if ($exitCode -eq 0) {
        Write-Host "PASS: exit code 0" -ForegroundColor Green
    } else {
        Write-Host "FAIL: exit code $exitCode" -ForegroundColor Red
        $failed = $true
    }

    if (Test-Path $shotPath) {
        $bytes = [System.IO.File]::ReadAllBytes($shotPath)
        if ($bytes.Length -gt 2 -and $bytes[0] -eq 0x42 -and $bytes[1] -eq 0x4D) {
            Write-Host ("PASS: screenshot is BMP ({0} bytes)" -f $bytes.Length) -ForegroundColor Green
        } else {
            Write-Host "FAIL: screenshot is not a BMP file" -ForegroundColor Red
            $failed = $true
        }
    } else {
        Write-Host "FAIL: no screenshot was written" -ForegroundColor Red
        $failed = $true
    }
}

if (-not $KeepTemp) {
    Remove-Item -Recurse -Force $gameDir -ErrorAction SilentlyContinue
} else {
    Write-Host "temp: $gameDir"
}

if ($failed) { exit 1 }
Write-Host "RESULT: PASS" -ForegroundColor Green
exit 0
