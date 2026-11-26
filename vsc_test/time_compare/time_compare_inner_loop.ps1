# time_win.ps1 - PowerShell: strip ELF .s -> .exe -> native timing, CPU pinned
# Prerequisite: ./gen_all_asm.sh (in WSL) has populated ./tmp/
# Usage:       .\time_win.bat [runs] [filter]
#   runs    : timing iterations (default 11)
#   filter  : only test cases whose filename contains this string (default "" = all)

param([int]$Runs = 11, [string]$Filter = "")

$CpuFreqPct = 100
$Disable = ""

# Windows exit code 0xC0000094 = STATUS_INTEGER_DIVIDE_BY_ZERO (integer divide-by-zero)
$STATUS_INTEGER_DIVIDE_BY_ZERO = 0xC0000094

$ErrorActionPreference = "Continue"
trap {
    Log "  [UNHANDLED ERROR] $($_.Exception.Message)"
    Log $_.ScriptStackTrace
    exit 1
}

$case = "case_inner_loop"
$ScriptDir = $PSScriptRoot
$CaseDir   = "$ScriptDir/$case"
$ScriptName = [System.IO.Path]::GetFileNameWithoutExtension($MyInvocation.MyCommand.Name)
$TmpDir    = "$CaseDir/gen_all_asm_tmp"
$Harness   = "$ScriptDir/harness_inner_loop.c"
$CpuCore   = 7
$ResultDir = "$CaseDir/result"
if (-not (Test-Path $ResultDir)) { New-Item -ItemType Directory -Path $ResultDir | Out-Null }
$LogFile   = "$ResultDir/${ScriptName}_$(Get-Date -Format 'yyyyMMdd_HHmmss').txt"
New-Item -ItemType File -Path $LogFile -Force | Out-Null

# ---- log: real-time console + file (no Start-Transcript buffering) ----
function Log {
    param([Parameter(ValueFromPipeline = $true)][string]$msg)
    process {
        [Console]::WriteLine($msg)
        Add-Content -Path $LogFile -Value $msg
    }
}

# ---- pin PowerShell to a single core (children inherit) ----
$me = Get-Process -Id $pid
$me.ProcessorAffinity = 1 -shl $CpuCore
$me.PriorityClass = "High"
Log "  [pinned to core $CpuCore, affinity=$($me.ProcessorAffinity), priority=$($me.PriorityClass)]"

# ---- lock CPU frequency (requires admin) ----
# Set processor min == max state -> frequency locked at that percentage.
# On Intel, 99% disables Turbo Boost (stays at base clock, more stable).
$HiPerfGuid = "8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c"
$SubProc    = "54533251-82be-4824-96c1-47b60b740d00"
$ThrottleMin = "893dee8e-2bef-41e0-89c6-b55d0929964c"
$ThrottleMax = "bc5038f7-23e0-4960-96da-33abaf5935ec"

powercfg /setactive $HiPerfGuid
$cur = powercfg /getactivescheme
if ($cur -notmatch "8c5e7fda") {
    Log "  [ERROR: cannot switch to High Performance. Run as Administrator.]"
    exit 1
}
powercfg /setacvalueindex $HiPerfGuid $SubProc $ThrottleMin $CpuFreqPct
powercfg /setacvalueindex $HiPerfGuid $SubProc $ThrottleMax $CpuFreqPct
powercfg /setactive $HiPerfGuid
$minQuery = powercfg /query $HiPerfGuid $SubProc $ThrottleMin
$maxQuery = powercfg /query $HiPerfGuid $SubProc $ThrottleMax
$allMin = ($minQuery | Select-String -AllMatches "0x[0-9a-fA-F]+").Matches.Value
$allMax = ($maxQuery | Select-String -AllMatches "0x[0-9a-fA-F]+").Matches.Value
$minOk = $allMin.Count -ge 2 -and [Convert]::ToInt32($allMin[$allMin.Count-2], 16) -eq $CpuFreqPct
$maxOk = $allMax.Count -ge 2 -and [Convert]::ToInt32($allMax[$allMax.Count-2], 16) -eq $CpuFreqPct
if (-not $minOk -or -not $maxOk) {
    Log "  [ERROR: failed to lock proc state. min=$($allMin[$allMin.Count-2]) max=$($allMax[$allMax.Count-2])]"
    exit 1
}
Log "  [power: High Performance, proc state locked at $CpuFreqPct%]"

# ---- strip ELF directives to a separate output file (do not modify source) ----
function Strip-Elf {
    param([string]$InPath, [string]$OutPath)
    $lines = Get-Content $InPath | Where-Object {
        $_ -notmatch "^\s*\.(type|size)\b" -and
        $_ -notmatch "^\s*\.cfi_"            -and
        $_ -notmatch "^\s*\.section\s+.*\.note\.GNU-stack" -and
        $_ -notmatch "^\s*\.section\s+\.note\.GNU-property" -and
        $_ -notmatch "^\s*\.addrsig"         -and
        $_ -notmatch "^\s*\.ident"
    }
    $lines | Set-Content $OutPath
}

# ---- timed run: warmup + $Runs iterations, return median ms ----
function Time-Exe {
    param([string]$Exe)
    $name = Split-Path $Exe -Leaf

    $wDiv0 = $false
    for ($w = 0; $w -lt 3; $w++) {
        $warm = & $Exe 2>&1
        if ($LASTEXITCODE -eq $STATUS_INTEGER_DIVIDE_BY_ZERO) {
            $wDiv0 = $true
            break
        }
        foreach ($line in $warm) {
            if ($line -isnot [string] -or ($line -notmatch '^\s*[\d.]+\s*$' -and $line -notmatch '^Result:')) {
                Log "    [warmup $name]: $line"
            }
        }
    }
    if ($wDiv0) {
        Log "    [div0 skip $name]"
        return @{ Time = "--"; Result = "--"; Div0 = $true }
    }

    $times = @()
    $lastResult = 0
    for ($i = 0; $i -lt $Runs; $i++) {
        $out = & $Exe 2>&1
        if ($LASTEXITCODE -eq $STATUS_INTEGER_DIVIDE_BY_ZERO) {
            Log "    [div0 skip $name]"
            return @{ Time = "--"; Result = "--"; Div0 = $true }
        }
        $raw = $out | Where-Object { $_ -is [string] -and $_ -match '^Result:\s*(-?\d+)\s+([\d.]+)' }
        if ($raw) {
            $raw -match '^Result:\s*(-?\d+)\s+([\d.]+)' | Out-Null
            $lastResult = [int]$Matches[1]
            $ms = [double]$Matches[2]
            $times += $ms
        } else {
            Log "    [no ms output from $name] (exit=0x$('{0:X8}' -f ($LASTEXITCODE -band 0xFFFFFFFF))): $out"
        }
    }
    $sorted = $times | Sort-Object
    if ($sorted.Count -eq 0) {
        Log "    [no valid timing data from $name]"
        return @{ Time = "--"; Result = $lastResult }
    }
    $median = $sorted[[math]::Floor($sorted.Count / 2)]
    return @{ Time = $median; Result = $lastResult }
}

function Fmt-Ms {
    param($v)
    if ($v -is [double]) { return [string][math]::Round($v) }
    return "$v"
}

# ---- convenience: try to time an exe, return "--" on missing ----
function Try-Time {
    param([string]$Path)
    if (Test-Path $Path) { return Time-Exe $Path }
    return @{ Time = "--"; Result = "--" }
}

# ---- read instruction count from .count file (generated by gen_all_asm_case2.sh) ----
# .count format: "loop_instr/loop_ld/loop_st total_instr/total_ld/total_st"
function Read-Count {
    param([string]$Name)
    $Path = "$TmpDir/count/$Name"
    if (Test-Path $Path) {
        $raw = (Get-Content $Path -Raw).Trim()
        if ($raw -match '^(\S+)\s+(\S+)$') {
            return @{ Loop = $Matches[1]; Total = $Matches[2] }
        }
        return @{ Loop = $raw; Total = "?/?/?" }
    }
    return @{ Loop = "?/?/?"; Total = "?/?/?" }
}

# ---- main ----
$variantsTxt = "$TmpDir/variants.txt"
# ---- ensure .s files are up to date via WSL ----
$wslDir = ($ScriptDir -replace '\\', '/').ToLower() -replace '^([a-z]):', '/mnt/$1'
$wslTmp = ($TmpDir -replace '\\', '/').ToLower() -replace '^([a-z]):', '/mnt/$1'

# ---- clean tmp dir for fresh build ----
# Log "  [WSL] rm -rf $wslTmp ..."
# wsl rm -rf "$wslTmp"
if (Test-Path $TmpDir -PathType Leaf) { Remove-Item $TmpDir -Force }
New-Item -ItemType Directory -Force -Path $TmpDir | Out-Null

Log "  [WSL] ./gen_all_asm.sh ... $case"
Log "=== Generating .s (test func only, -mno-red-zone, no .cfi/.ident) ==="
wsl bash "$wslDir/gen_all_asm.sh" "$case" "$Filter"
if ($LASTEXITCODE -ne 0) {
    Log "  [ERROR: gen_all_asm.sh failed (exit=$LASTEXITCODE)]"
    exit 1
}
Log "  done."
Log "================================================================"
Log "  VSC vs gcc vs LLVM - Windows .exe native ($Runs runs)"
$t = Get-Date
Log "  $t"
Log "================================================================"

# ---- print enabled LLVM passes from passes.txt (written by gen_all_asm.sh) ----
$passesFile = "$TmpDir/passes.txt"
$onPasses = @()
if (Test-Path $passesFile) {
    $onPasses = Get-Content $passesFile | Where-Object { $_.Trim() -ne "" } | ForEach-Object { $_.Trim() }
}
if ($onPasses.Count -gt 0) {
    Log "  [LLVM passes ON ($($onPasses.Count))]: $($onPasses -join ', ')"
} else {
    Log "  [LLVM passes ON (0)]: none"
}

if (-not (Test-Path $variantsTxt)) {
    Log "  [ERROR: $variantsTxt not found]"
    exit 1
}
$variants = @(Get-Content $variantsTxt | Where-Object { $_.Trim() -ne "" } | ForEach-Object { $_.Trim() })
$cmpBase = $variants[-2]
$cmpVsc  = $variants[-1]
Log "  [variants: $($variants -join ', ') | compare: ${cmpVsc} vs ${cmpBase}]"
Log ""

$hf = @("| {0,-10}", "| {1,-6}")
$ri = 2
foreach ($v in $variants) { $hf += "| {$ri,-$($v.Length)}"; $ri++ }
$hf += "| {$ri,-13}"; $ri++
$hf += "| {$ri,-13}"; $ri++
$hf += "| {$ri}"
$header = $hf -join " "
$headerLabels = @("case", "vs c18") + $variants + @("${cmpBase}-asm", "${cmpVsc}-asm", "")
Log ($header -f $headerLabels)
$dashLabels = @("----------", "------")
foreach ($v in $variants) { $dashLabels += ("-" * $v.Length) }
$dashLabels += "-------------", "-------------", ""
Log ($header -f $dashLabels)

$summary_win = 0; $summary_win_star = 0; $summary_tie = 0; $summary_fail = 0; $summary_other = 0

$cases = Get-ChildItem $CaseDir -Filter "*.c" |
    ForEach-Object { $_.BaseName } |
    Where-Object { ([string]::IsNullOrEmpty($Filter) -or $_ -like "$Filter*") -and ([string]::IsNullOrEmpty($Disable) -or $_ -notlike "*$Disable*") } |
    Sort-Object { [int]($_ -replace "^(\d+)_.*", "`$1") }, { $_ }

if (-not [string]::IsNullOrEmpty($Disable)) {
    Log "  [disable: skip cases whose filename matches '*$Disable*']"
}

foreach ($c in $cases) {
    $dir  = "$TmpDir/$c"
    if (-not (Test-Path $dir)) { continue }

    # ---- assemble + link .s -> .exe (skip if exe newer than .s) ----
    foreach ($v in $variants) {
        $s   = "$dir/${c}_${v}.s"
        $exe = "$dir/${c}_${v}.exe"
        if (-not (Test-Path $s)) { continue }
        if ((Test-Path $exe) -and ((Get-Item $exe).LastWriteTime -gt (Get-Item $s).LastWriteTime) -and ((Get-Item $exe).LastWriteTime -gt (Get-Item $Harness).LastWriteTime)) {
            continue
        }
        $stripS = "$dir/${c}_${v}_strip.s"
        Strip-Elf $s $stripS
        $gccErr = & gcc $Harness $stripS -o $exe 2>&1
        Remove-Item $stripS -ErrorAction SilentlyContinue
        if ($LASTEXITCODE -ne 0) {
            Log "    ! compile $(Split-Path $s -Leaf) failed:"
            $gccErr | ForEach-Object { Log "      $_" }
        }
    }

    $g0exe = "$dir/${c}_gcc_O0.exe"
    if (Test-Path $g0exe) {
        $null = & $g0exe 2>&1
        if ($LASTEXITCODE -eq $STATUS_INTEGER_DIVIDE_BY_ZERO) {
            Log "| ${c}  | SKIP (div0) |"
            continue
        }
    }

    # ---- time each ----
    $times = @{}
    foreach ($v in $variants) {
        $times[$v] = Try-Time ("$dir/${c}_${v}.exe")
    }

    # ---- read instruction counts from .count files ----
    $base_cnt  = Read-Count "${c}_${cmpBase}.count"
    $vsc_cnt   = Read-Count "${c}_${cmpVsc}.count"
    $base_loop = $base_cnt.Loop
    $vsc_loop  = $vsc_cnt.Loop

    # ---- ratio / flag ----
    $baseTime = $times[$cmpBase].Time
    $vscTime  = $times[$cmpVsc].Time
    if ($vscTime -eq "--" -or $baseTime -eq "--") {
        $ratio = "--"
        $flag = ""
    } else {
        $ratio = "{0:F1}%" -f ($vscTime / $baseTime * 100)
        if ($times[$cmpVsc].Result -ne $times['gcc_O0'].Result) { $flag = "  FAIL" }
        elseif ($vscTime -lt $baseTime * 0.98)    { $flag = "  WIN" }
        elseif ($vscTime -le $baseTime * 1.02)    { $flag = "  TIE" }
        else                                     { $flag = "" }
    }

    $gccO2Time = $times['gcc_O2'].Time
    if ($flag -eq "  WIN" -and $gccO2Time -ne "--" -and $vscTime -lt $gccO2Time) {
        $flag += "*"
    }

    $fv = @($c, $ratio)
    foreach ($v in $variants) { $fv += (Fmt-Ms $times[$v].Time) }
    $fv += $base_loop, $vsc_loop, $flag
    Log ($header -f $fv)

    if ($flag -eq "  FAIL") {
        $fr = @()
        foreach ($v in $variants) { $fr += "$v=$($times[$v].Result)" }
        Log ("    [FAIL] " + ($fr -join " "))
    }
    if ($flag -eq "  WIN")    { $summary_win++ }
    elseif ($flag -eq "  WIN*") { $summary_win_star++ }
    elseif ($flag -eq "  TIE")  { $summary_tie++ }
    elseif ($flag -eq "  FAIL") { $summary_fail++ }
    else                      { $summary_other++ }
}
Log "================================================================"
Log "  Done: $(Get-Date)"
if ([string]::IsNullOrEmpty($Filter)) {
    Log "------------------------------------------------"
    $total = $summary_win + $summary_win_star + $summary_tie + $summary_fail + $summary_other
    Log "  Summary (${cmpVsc} vs ${cmpBase}):"
    Log "    WIN  = $($summary_win + $summary_win_star)"
    Log "    TIE  = $summary_tie"
    Log "    WIN* = $summary_win_star"
    Log "    Total= $total"
}
Log "================================================================"