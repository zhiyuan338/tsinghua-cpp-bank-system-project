# ==========================================
#  run_tests.ps1
#  Bank System - automatic test runner
#  Usage (run from project root):
#      powershell -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1
#  Compatible: Windows PowerShell 5.1
# ==========================================

$ErrorActionPreference = "Continue"
# 脚本位于 scripts/ 下，项目根目录是其上一级
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RootDir   = Split-Path -Parent $ScriptDir
Set-Location -LiteralPath $RootDir

# 默认可执行文件路径：相对项目根目录（保持与 VS 输出布局一致）
# 如需指定其他路径，可设置环境变量 BANK_EXE
if ($env:BANK_EXE) {
    $ExePath = $env:BANK_EXE
} else {
    $ExePath = Join-Path $RootDir "bank-system-project\x64\Debug\bank-system-project.exe"
}
$TestDir   = ".\test"
$ResultDir = ".\result"
$ExpectDir = ".\expected"
$ConfigFile = ".\src\Config.h"

function Write-Green  { param($msg) Write-Host $msg -ForegroundColor Green }
function Write-Red    { param($msg) Write-Host $msg -ForegroundColor Red }
function Write-Yellow { param($msg) Write-Host $msg -ForegroundColor Yellow }
function Write-Cyan   { param($msg) Write-Host $msg -ForegroundColor Cyan }

function Normalize-Text {
    param($path)
    $text = [string](Get-Content -LiteralPath $path -Raw -Encoding UTF8)
    $text = $text -replace "`r`n", "`n"
    $text = $text -replace "`r", "`n"
    return $text.TrimEnd("`n")
}

Write-Cyan "========================================"
Write-Cyan "  Step 1: Checking executable"
Write-Cyan "========================================"

if (-not (Test-Path -LiteralPath $ExePath)) {
    Write-Red "  ERROR: Executable not found:"
    Write-Red "    $ExePath"
    Write-Yellow "  Build the project in Visual Studio first."
    exit 1
}
Write-Green "  OK: Executable found."

Write-Cyan "========================================"
Write-Cyan "  Step 2: Preparing directories"
Write-Cyan "========================================"

if (-not (Test-Path -LiteralPath $TestDir)) {
    Write-Red "  ERROR: test/ directory not found."
    exit 1
}
if (-not (Test-Path -LiteralPath $ExpectDir)) {
    Write-Red "  ERROR: expected/ directory not found."
    exit 1
}

New-Item -ItemType Directory -Force -Path $ResultDir | Out-Null
Remove-Item -LiteralPath "$ResultDir\*.out" -Force -ErrorAction SilentlyContinue

$saveFiles = @(
    ".\fd_test_save.txt",
    ".\credit_save.txt",
    ".\security_disabled_save.txt",
    ".\security_enabled_save.txt",
    ".\investment_save.txt",
    ".\shared_save.txt"
)
foreach ($saveFile in $saveFiles) {
    Remove-Item -LiteralPath $saveFile -Force -ErrorAction SilentlyContinue
}

Write-Green "  OK: result/ directory ready."

$SecurityEnabled = $false
$InvestmentEnabled = $false
$SharedEnabled = $false
if (Test-Path -LiteralPath $ConfigFile) {
    $configText = [string](Get-Content -LiteralPath $ConfigFile -Raw -Encoding UTF8)
    if ($configText -match "const\s+bool\s+ENABLE_SECURITY\s*=\s*true\s*;") {
        $SecurityEnabled = $true
    }
    if ($configText -match "const\s+bool\s+ENABLE_INVESTMENT\s*=\s*true\s*;") {
        $InvestmentEnabled = $true
    }
    if ($configText -match "const\s+bool\s+ENABLE_SHARED_ACCOUNT\s*=\s*true\s*;") {
        $SharedEnabled = $true
    }
}

Write-Cyan "========================================"
Write-Cyan "  Step 3: Selecting tests"
Write-Cyan "========================================"

$allTests = @(Get-ChildItem -LiteralPath $TestDir -Filter "*.txt" -File | Sort-Object Name)
$tests = @()
if ($SecurityEnabled) {
    Write-Yellow "  Mode: ENABLE_SECURITY=true"
    $tests += @($allTests | Where-Object { $_.Name -like "security_enabled_*.txt" })
}
else {
    Write-Yellow "  Mode: ENABLE_SECURITY=false"
    $tests += @($allTests | Where-Object {
        $_.Name -notlike "security_enabled_*.txt" -and
        $_.Name -notlike "security_investment_enabled_*.txt" -and
        $_.Name -notlike "security_shared_enabled_*.txt" -and
        $_.Name -notlike "investment_enabled_*.txt" -and
        $_.Name -notlike "investment_disabled_*.txt" -and
        $_.Name -notlike "shared_enabled_*.txt" -and
        $_.Name -notlike "shared_disabled_*.txt"
    })
}

if ($InvestmentEnabled) {
    Write-Yellow "  Mode: ENABLE_INVESTMENT=true"
    if ($SecurityEnabled) {
        $tests += @($allTests | Where-Object { $_.Name -like "security_investment_enabled_*.txt" })
    }
    else {
        $tests += @($allTests | Where-Object { $_.Name -like "investment_enabled_*.txt" })
    }
}
else {
    Write-Yellow "  Mode: ENABLE_INVESTMENT=false"
    $tests += @($allTests | Where-Object { $_.Name -like "investment_disabled_*.txt" })
}

if ($SharedEnabled) {
    Write-Yellow "  Mode: ENABLE_SHARED_ACCOUNT=true"
    if ($SecurityEnabled) {
        $tests += @($allTests | Where-Object { $_.Name -like "security_shared_enabled_*.txt" })
    }
    else {
        $tests += @($allTests | Where-Object { $_.Name -like "shared_enabled_*.txt" })
    }
}
else {
    Write-Yellow "  Mode: ENABLE_SHARED_ACCOUNT=false"
    $tests += @($allTests | Where-Object { $_.Name -like "shared_disabled_*.txt" })
}

$tests += @($allTests | Where-Object { $_.Name -like "fd_partial_*.txt" })

$tests = @($tests | Sort-Object Name -Unique)

if ($tests.Count -eq 0) {
    Write-Red "  ERROR: No matching test/*.txt files found."
    exit 1
}

Write-Green "  OK: Selected $($tests.Count) test file(s)."

Write-Cyan "========================================"
Write-Cyan "  Step 4: Running tests"
Write-Cyan "========================================"

$Passed = 0
$Failed = 0
$Skipped = 0

foreach ($test in $tests) {
    $testName = [System.IO.Path]::GetFileNameWithoutExtension($test.Name)
    $inputFile = $test.FullName
    $outputFile = Join-Path $ResultDir ($testName + ".out")
    $expectFile = Join-Path $ExpectDir ($testName + ".out")

    if (-not (Test-Path -LiteralPath $expectFile)) {
        Write-Yellow "  [SKIP] $testName (missing expected output)"
        $Skipped++
        continue
    }

    try {
        Get-Content -LiteralPath $inputFile -Encoding UTF8 | & $ExePath > $outputFile 2>&1
    }
    catch {
        Write-Red "  [FAIL] $testName (runtime error: $_)"
        $Failed++
        continue
    }

    $expectedRaw = Normalize-Text $expectFile
    $actualRaw = Normalize-Text $outputFile

    if ($expectedRaw -eq $actualRaw) {
        Write-Green "  [PASS] $testName"
        $Passed++
    }
    else {
        Write-Red "  [FAIL] $testName"
        Write-Yellow "         result  : $outputFile"
        Write-Yellow "         expected: $expectFile"

        $expectedLines = @($expectedRaw -split "`n")
        $actualLines = @($actualRaw -split "`n")
        $maxLines = [Math]::Max($expectedLines.Count, $actualLines.Count)
        for ($i = 0; $i -lt $maxLines; $i++) {
            $e = if ($i -lt $expectedLines.Count) { $expectedLines[$i] } else { "<missing>" }
            $a = if ($i -lt $actualLines.Count) { $actualLines[$i] } else { "<missing>" }
            if ($e -ne $a) {
                Write-Yellow "         line $($i + 1): expected [$e]"
                Write-Yellow "         line $($i + 1): got      [$a]"
                break
            }
        }
        $Failed++
    }
}

Write-Cyan "========================================"
Write-Cyan "  Summary"
Write-Cyan "========================================"
foreach ($saveFile in $saveFiles) {
    Remove-Item -LiteralPath $saveFile -Force -ErrorAction SilentlyContinue
}
Write-Green "  Passed : $Passed"
if ($Failed -gt 0) { Write-Red "  Failed : $Failed" } else { Write-Green "  Failed : $Failed" }
if ($Skipped -gt 0) { Write-Yellow "  Skipped: $Skipped" } else { Write-Green "  Skipped: $Skipped" }
$Total = $Passed + $Failed + $Skipped
Write-Cyan "  Total  : $Total"
Write-Cyan "========================================"
Write-Cyan "  Output files are in result/."

if ($Failed -gt 0 -or $Skipped -gt 0) {
    exit 1
}
exit 0
