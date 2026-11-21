# =============================================================================
#  build.ps1
#  CMake を使わずに zig c++（または環境の clang++ / g++）でビルドする簡易スクリプト。
#
#  usage:
#     .\build.ps1                 # すべてコンパイルしてテンポラリ exe を作る
#     .\build.ps1 -SyntaxCheck    # 全 .cpp のシンタックスチェックのみ
#     .\build.ps1 -Filter TYStage # 名前に TYStage を含むファイルだけチェック
# =============================================================================
[CmdletBinding()]
param(
    [switch]$SyntaxCheck,
    [string]$Filter = "",
    [string]$Configuration = "Release",
    [string]$OutExe = "build/ccscripter_headless.exe",
    [switch]$Verbose
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Include = Join-Path $Root "include"

# --- コンパイラの決定 -------------------------------------------------------
function Resolve-Compiler {
    $candidates = @()
    if ($env:TY_CXX) { $candidates += ,@($env:TY_CXX, @()) }
    $py = Join-Path $env:USERPROFILE ".dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
    if (-not (Test-Path $py)) { $py = "python" }
    $candidates += ,@($py, @("-m", "ziglang", "c++"))
    $candidates += ,@("clang++", @())
    $candidates += ,@("g++", @())
    foreach ($c in $candidates) {
        $exe = $c[0]
        $pre = $c[1]
        if (-not (Get-Command $exe -ErrorAction SilentlyContinue)) {
            if (-not (Test-Path $exe)) { continue }
        }
        try {
            $out = & $exe @pre "--version" 2>&1
            if ($LASTEXITCODE -eq 0) {
                return @{ Exe = $exe; Prefix = $pre; Version = ($out | Select-Object -First 1) }
            }
        } catch { }
    }
    throw "C++ コンパイラが見つかりません。TY_CXX 環境変数で指定してください。"
}

$cc = Resolve-Compiler
Write-Host "compiler: $($cc.Exe) $($cc.Prefix -join ' ')  ($($cc.Version))"

$stdFlags = @("-std=c++17", "-I$Include")
if ($Configuration -eq "Release") {
    $stdFlags += @("-O2")
}

# --- 対象ファイル収集 -------------------------------------------------------
$sources = @()
$sources += Get-ChildItem -Path (Join-Path $Root "src") -Recurse -Filter *.cpp -File |
    Where-Object { $_.FullName -notmatch "\\tools\\" } |
    Where-Object { $Filter -eq "" -or $_.Name -match $Filter } |
    ForEach-Object { $_.FullName }
$tests = Get-ChildItem -Path (Join-Path $Root "tests") -Recurse -Filter *.cpp -File |
    Where-Object { $Filter -eq "" -or $_.Name -match $Filter } |
    ForEach-Object { $_.FullName }

if ($sources.Count -eq 0 -and $tests.Count -eq 0) {
    Write-Host "対象ファイルがありません。"
    exit 0
}

$failed = @()
$checked = 0

function Invoke-Compile([string[]]$argumentsOverride) {
    & $cc.Exe @($cc.Prefix) @argumentsOverride
}

if ($SyntaxCheck) {
    foreach ($file in ($sources + $tests)) {
        $checked++
        $obj = Join-Path $env:TEMP ("tycheck_" + [IO.Path]::GetFileNameWithoutExtension($file) + ".obj")
        $args = @("-std=c++17", "-I$Include", "-c", $file, "-o", $obj)
        $out = Invoke-Compile $args 2>&1
        if ($LASTEXITCODE -ne 0) {
            $failed += $file
            Write-Host "FAIL: $file" -ForegroundColor Red
            $out | Select-Object -First 30 | ForEach-Object { Write-Host "   $_" }
        } elseif ($Verbose) {
            Write-Host "ok: $file"
        }
    }
    Write-Host ""
    Write-Host "checked=$checked failed=$($failed.Count)"
    if ($failed.Count -gt 0) {
        $failed | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }
    exit 0
}

# --- リンクまで行う ---------------------------------------------------------
$buildDir = Join-Path $Root "build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
$objs = @()
foreach ($file in $sources) {
    $obj = Join-Path $buildDir (([IO.Path]::GetFileNameWithoutExtension($file)) + ".obj")
    $objs += $obj
    $args = @("-std=c++17", "-I$Include", "-O2", "-c", $file, "-o", $obj)
    $out = Invoke-Compile $args 2>&1
    if ($LASTEXITCODE -ne 0) {
        $failed += $file
        Write-Host "FAIL: $file" -ForegroundColor Red
        $out | Select-Object -First 30 | ForEach-Object { Write-Host "   $_" }
    }
}
if ($failed.Count -gt 0) {
    Write-Host "compile failed: $($failed.Count) file(s)" -ForegroundColor Red
    $failed | ForEach-Object { Write-Host "  $_" }
    exit 1
}

$exePath = Join-Path $Root $OutExe
$args = @($objs) + @("-o", $exePath)
$out = Invoke-Compile $args 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Host "link failed" -ForegroundColor Red
    $out | Select-Object -First 40 | ForEach-Object { Write-Host "   $_" }
    exit 1
}
Write-Host "built: $exePath" -ForegroundColor Green
