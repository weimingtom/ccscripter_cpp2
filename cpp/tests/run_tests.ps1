# =============================================================================
#  cpp/tests/run_tests.ps1
#  cpp/tests/*.cpp を「1 ファイル = 1 実行ファイル」としてビルドし、順に実行する。
#
#  ビルド方法:
#    * コンパイラは zig c++（バンドル Python 経由）を使う。
#      TY_CXX 環境変数で別の C++ コンパイラを指定できる。
#    * src/ 配下の .cpp は 1 度だけコンパイルして cpp/build/tests-obj に
#      キャッシュする（差分ビルド）。各テストはそのオブジェクト群とリンクする。
#    * src/tools/ と src/main.cpp は CMakeLists.txt と同じく除外する
#      （main.cpp は実行ファイル用で main() が衝突するため）。
#    * 全ツリーがまだビルドできない場合（他担当がファイル追加中など）は
#      src/foundation + src/platform/headless だけにフォールバックする。
#      どちらを対象にしたかは必ず表示する。
#
#  使い方:
#     powershell -File cpp/tests/run_tests.ps1
#     powershell -File cpp/tests/run_tests.ps1 -Only foundation_text_test
#     powershell -File cpp/tests/run_tests.ps1 -Rebuild
#     powershell -File cpp/tests/run_tests.ps1 -PrebuildOnly
#     powershell -File cpp/tests/run_tests.ps1 -SourceSet fallback
#
#  終了コード: 全テスト成功で 0、ビルド失敗またはチェック失敗があれば 1。
# =============================================================================
[CmdletBinding()]
param(
    # 実行するテスト名（拡張子なし）を絞り込む。空なら全テスト。
    [string[]]$Only = @(),
    # キャッシュを無視して全再コンパイル。
    [switch]$Rebuild,
    # オブジェクトのプリビルドのみ行う（テストは実行しない）。
    [switch]$PrebuildOnly,
    # コンパイルしたファイル名を表示する（-Verbose は共通パラメータと衝突するため別名）。
    [switch]$ShowCompiles,
    # 使用するソース集合の選択。
    #   auto     : 全ツリーを試し、ビルド/リンクできなければフォールバックする（既定）
    #   full     : 全ツリーのみ
    #   fallback : src/foundation + src/platform/headless のみ（反復作業用の高速モード）
    [ValidateSet("auto", "full", "fallback")]
    [string]$SourceSet = "auto"
)

# ネイティブコマンドの stderr を「エラー」として扱わない（終了コードで判定する）。
$ErrorActionPreference = "Continue"

$TestDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$CppRoot  = Split-Path -Parent $TestDir
$Include  = Join-Path $CppRoot "include"
$BuildDir = Join-Path $CppRoot "build"
$ObjDir   = Join-Path $BuildDir "tests-obj"
$BinDir   = Join-Path $BuildDir "tests-bin"

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
New-Item -ItemType Directory -Force -Path $ObjDir   | Out-Null
New-Item -ItemType Directory -Force -Path $BinDir   | Out-Null

# -----------------------------------------------------------------------------
#  コンパイラ
# -----------------------------------------------------------------------------
function Resolve-Compiler {
    if ($env:TY_CXX) {
        return @{ Exe = $env:TY_CXX; Prefix = @(); Label = $env:TY_CXX }
    }
    $py = Join-Path $env:USERPROFILE ".dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
    if (-not (Test-Path $py)) { $py = "python" }
    return @{ Exe = $py; Prefix = @("-m", "ziglang", "c++"); Label = "$py -m ziglang c++" }
}

$Compiler = Resolve-Compiler
$CxxFlags = @("-std=c++17", "-I$Include", "-O1", "-w")

Write-Host "compiler : $($Compiler.Label)"
Write-Host "include  : $Include"

# ネイティブコマンドを実行して (成功, 出力) を返す。
# PowerShell 5.1 は native の stderr を error record にするため、
# $ErrorActionPreference をこの関数内だけ Continue に落として捕まえる。
function Invoke-Cxx([string[]]$Arguments, [string]$What, [int]$ShowLines = 40) {
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $lines = @()
    $code = 1
    try {
        $lines = & $Compiler.Exe @($Compiler.Prefix) @Arguments 2>&1 | ForEach-Object { [string]$_ }
        $code = $LASTEXITCODE
    } catch {
        $lines = @([string]$_)
        $code = 1
    }
    $ErrorActionPreference = $previous
    if ($code -ne 0) {
        $display = if ($Arguments.Count -gt 6) {
            "(+$($Arguments.Count) arguments, last = '$($Arguments[-1])')"
        } else {
            ($Arguments -join ' ')
        }
        Write-Host "FAIL($What): $display" -ForegroundColor Red
        $lines | Select-Object -First $ShowLines | ForEach-Object { Write-Host "   $_" }
        return @{ Ok = $false; Output = $lines }
    }
    return @{ Ok = $true; Output = $lines }
}

# -----------------------------------------------------------------------------
#  キャッシュ判定
#  ヘッダ（*.h / *.hpp / *.inc）の最新更新時刻より新しい .obj だけを再利用する。
# -----------------------------------------------------------------------------
function Get-NewestInputTime {
    param([string]$SourceFile)
    $newest = (Get-Item -LiteralPath $SourceFile).LastWriteTimeUtc
    foreach ($stamp in $script:HeaderStamp.Values) {
        if ($stamp -gt $newest) { $newest = $stamp }
    }
    return $newest
}

function Get-HeaderStamps {
    $map = @{}
    $roots = @($Include, (Join-Path $CppRoot "src"))
    foreach ($root in $roots) {
        if (-not (Test-Path $root)) { continue }
        Get-ChildItem -Path $root -Recurse -File -Include *.h, *.hpp, *.inc -ErrorAction SilentlyContinue |
            ForEach-Object { $map[$_.FullName] = $_.LastWriteTimeUtc }
    }
    return $map
}

function Get-ObjectPath {
    param([string]$RepoPath, [string]$Suffix)
    $relative = $RepoPath.Substring($CppRoot.Length).TrimStart('\', '/')
    $flat = ($relative -replace '[\\/]', '_') + $Suffix
    return Join-Path $ObjDir $flat
}

function Build-Source {
    param([string]$SourceFile)
    $obj = Get-ObjectPath -RepoPath $SourceFile -Suffix ".obj"
    $upToDate = $false
    if (-not $script:Rebuild -and (Test-Path $obj)) {
        $objTime = (Get-Item -LiteralPath $obj).LastWriteTimeUtc
        if ($objTime -ge (Get-NewestInputTime -SourceFile $SourceFile)) { $upToDate = $true }
    }
    if ($upToDate) {
        if ($ShowCompiles) { Write-Host "cached: $SourceFile" }
        return @{ Ok = $true; Object = $obj }
    }
    $arguments = $CxxFlags + @("-c", $SourceFile, "-o", $obj)
    $result = Invoke-Cxx -Arguments $arguments -What "compile"
    return @{ Ok = $result.Ok; Object = $obj }
}

# -----------------------------------------------------------------------------
#  ソース集合（フル／フォールバック）
#  CMakeLists.txt と同じ規則で tools と main.cpp を除外する。
# -----------------------------------------------------------------------------
function Get-SourceFiles {
    param([string[]]$Directories)
    $files = @()
    foreach ($directory in $Directories) {
        $path = Join-Path $CppRoot $directory
        if (-not (Test-Path $path)) { continue }
        $files += Get-ChildItem -Path $path -Recurse -Filter *.cpp -File |
            Where-Object { $_.FullName -notmatch "\\tools\\" } |
            Where-Object { $_.Name -ne "main.cpp" } |
            ForEach-Object { $_.FullName }
    }
    $files = $files | Sort-Object -Unique
    return $files
}

# コアオブジェクト群がリンクできるか（= main() の衝突などが無いか）を確かめる。
# 実際のテストを 1 つリンクする代わりに、最小の main で probe する。
function Test-CoreLink {
    param([string[]]$Objects)
    $probeSource = Join-Path $ObjDir "ty_probe_main.cpp"
    $probeObject = Join-Path $ObjDir "ty_probe_main.obj"
    $probeExe = Join-Path $BinDir "ty_probe.exe"
    $probeText = "int main() { return 0; }`r`n"
    if (-not (Test-Path $probeSource) -or
        ([System.IO.File]::ReadAllText($probeSource) -ne $probeText)) {
        [System.IO.File]::WriteAllText($probeSource, $probeText, (New-Object System.Text.UTF8Encoding($false)))
    }
    $compile = Invoke-Cxx -Arguments ($CxxFlags + @("-c", $probeSource, "-o", $probeObject)) -What "probe compile"
    if (-not $compile.Ok) { return $false }
    $link = Invoke-Cxx -Arguments (@($probeObject) + $Objects + @("-o", $probeExe)) -What "probe link" -ShowLines 20
    return $link.Ok
}

if ($Rebuild) {
    Write-Host "rebuild  : clearing $ObjDir"
    Get-ChildItem -Path $ObjDir -File -ErrorAction SilentlyContinue |
        Remove-Item -Force -ErrorAction SilentlyContinue
}

$script:Rebuild = [bool]$Rebuild
$script:HeaderStamp = Get-HeaderStamps
Write-Host "headers  : $($script:HeaderStamp.Count) files tracked"
Write-Host ""

$SourceGroups = @(
    @{ Label = "full tree (src/**, tools と main.cpp を除く)";
       Directories = @("src") },
    @{ Label = "fallback (src/foundation + src/platform/headless)";
       Directories = @("src/foundation", "src/platform/headless") }
)
if ($SourceSet -eq "full") {
    $SourceGroups = @($SourceGroups[0])
} elseif ($SourceSet -eq "fallback") {
    $SourceGroups = @($SourceGroups[1])
}

$coreObjects = $null
$usedLabel = ""

foreach ($group in $SourceGroups) {
    $files = Get-SourceFiles -Directories $group.Directories
    if ($files.Count -eq 0) { continue }

    Write-Host "sources  : $($files.Count) .cpp -- $($group.Label)"
    $objects = @()
    $failed = @()
    foreach ($file in $files) {
        $result = Build-Source -SourceFile $file
        if (-not $result.Ok) {
            $failed += $file
            continue
        }
        $objects += $result.Object
    }
    if ($failed.Count -gt 0) {
        Write-Host ""
        Write-Host "WARNING: $($failed.Count) source(s) failed to compile ($($group.Label))." -ForegroundColor Yellow
        foreach ($file in $failed) { Write-Host "   $file" -ForegroundColor Yellow }
        Write-Host "必要なら次のソース集合で再試行します..." -ForegroundColor Yellow
        Write-Host ""
        continue
    }

    if ($PrebuildOnly) {
        # プリビルドはキャッシュを温めるのが目的なので、リンク可否までは判定しない。
        $coreObjects = $objects
        $usedLabel = $group.Label
        break
    }

    if (-not (Test-CoreLink -Objects $objects)) {
        Write-Host ""
        Write-Host "WARNING: the object set does not link ($($group.Label))." -ForegroundColor Yellow
        Write-Host "必要なら次のソース集合で再試行します..." -ForegroundColor Yellow
        Write-Host ""
        continue
    }

    $coreObjects = $objects
    $usedLabel = $group.Label
    break
}

if ($null -eq $coreObjects) {
    Write-Host "BUILD FAILED: no usable object set was produced." -ForegroundColor Red
    if ($SourceSet -eq "full") {
        Write-Host "  src/** (tools と main.cpp を除く) はまだリンクできません。" -ForegroundColor Yellow
        Write-Host "  -SourceSet fallback を使うと foundation + platform/headless のみで実行できます。" -ForegroundColor Yellow
    }
    exit 1
}

Write-Host "included : $usedLabel"
Write-Host "objects  : $($coreObjects.Count)"
Write-Host ""

if ($PrebuildOnly) {
    Write-Host "prebuild only: done."
    exit 0
}

# -----------------------------------------------------------------------------
#  テストのビルドと実行
# -----------------------------------------------------------------------------
$tests = @(Get-ChildItem -Path $TestDir -Filter *.cpp -File | Sort-Object Name)
if ($Only.Count -gt 0) {
    $tests = $tests | Where-Object {
        $Only -contains [IO.Path]::GetFileNameWithoutExtension($_.Name)
    }
}
if ($tests.Count -eq 0) {
    Write-Host "no test sources found." -ForegroundColor Yellow
    exit 1
}

$passed = 0
$failedTests = @()

foreach ($test in $tests) {
    $name = [IO.Path]::GetFileNameWithoutExtension($test.Name)
    $exe = Join-Path $BinDir ($name + ".exe")
    $obj = Get-ObjectPath -RepoPath $test.FullName -Suffix ".obj"
    $needBuild = $true
    if (-not $Rebuild -and (Test-Path $exe) -and (Test-Path $obj)) {
        $exeTime = (Get-Item -LiteralPath $exe).LastWriteTimeUtc
        $newest = $test.LastWriteTimeUtc
        $support = Join-Path $TestDir "test_support.h"
        if (Test-Path $support) {
            $supportTime = (Get-Item -LiteralPath $support).LastWriteTimeUtc
            if ($supportTime -gt $newest) { $newest = $supportTime }
        }
        $newestHeader = $null
        foreach ($stamp in $script:HeaderStamp.Values) {
            if ($null -eq $newestHeader -or $stamp -gt $newestHeader) { $newestHeader = $stamp }
        }
        if ($null -ne $newestHeader -and $newestHeader -gt $newest) { $newest = $newestHeader }
        if ($exeTime -ge $newest -and $exeTime -ge (Get-Item -LiteralPath $obj).LastWriteTimeUtc) {
            $needBuild = $false
        }
    }
    if ($needBuild) {
        $compile = Invoke-Cxx -Arguments ($CxxFlags + @("-c", $test.FullName, "-o", $obj)) -What "compile test"
        if (-not $compile.Ok) {
            $failedTests += $name
            Write-Host "$name : BUILD FAILED" -ForegroundColor Red
            continue
        }
        $link = Invoke-Cxx -Arguments (@($obj) + $coreObjects + @("-o", $exe)) -What "link"
        if (-not $link.Ok) {
            $failedTests += $name
            Write-Host "$name : LINK FAILED" -ForegroundColor Red
            continue
        }
    }

    # --- 実行 -------------------------------------------------------------
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $runOutput = @()
    $code = 1
    try {
        $runOutput = & $exe 2>&1 | ForEach-Object { [string]$_ }
        $code = $LASTEXITCODE
    } catch {
        $runOutput = @([string]$_)
        $code = 1
    }
    $ErrorActionPreference = $previous

    $summaryLine = ""
    foreach ($line in $runOutput) {
        if ($line -match '^.+:\s*\d+\s+checks?,\s*\d+\s+failures?$') {
            $summaryLine = $line
        }
    }
    if ($code -eq 0) {
        $passed++
        if ($summaryLine -eq "") { $summaryLine = "$($test.Name): (no summary printed)" }
        Write-Host "PASS $summaryLine" -ForegroundColor Green
    } else {
        $failedTests += $name
        Write-Host "FAIL $name (exit $code)" -ForegroundColor Red
        foreach ($line in $runOutput) { Write-Host "   $line" }
    }
}

Write-Host ""
Write-Host "================================================================"
Write-Host ("tests: {0}  passed: {1}  failed: {2}" -f $tests.Count, $passed, $failedTests.Count)
if ($failedTests.Count -gt 0) {
    foreach ($name in $failedTests) { Write-Host "  FAILED: $name" -ForegroundColor Red }
    Write-Host "RESULT: FAIL" -ForegroundColor Red
    exit 1
}
Write-Host "RESULT: PASS" -ForegroundColor Green
exit 0
