# Usage:       .\time_compare_outer_loop.ps1 [runs] [case]
#   runs    : timed iterations per case, take median (default 11)
#   case    : case subdir (default case_outer_loop_random)

param([int]$Runs = 11, [string]$Case = "case_outer_loop_random")

$Filter = ""
$CpuFreqPct = 100
$aff = [long](Get-Process -Id $pid).ProcessorAffinity
$CpuCore = 0
while ($aff -gt 0 -and ($aff -band 1) -eq 0) { $aff = $aff -shr 1; $CpuCore++ }

# Windows exit code 0xC0000094 = STATUS_INTEGER_DIVIDE_BY_ZERO (integer divide-by-zero)
$STATUS_INTEGER_DIVIDE_BY_ZERO = 0xC0000094

$LoopRatio = 1

# .c suffix (e.g. 22var2.c) = exact match a single case; no suffix = contains match
$FilterExact = $false
$FilterName = $Filter
if ($Filter -like "*.c") {
    $FilterExact = $true
    $FilterName = $Filter.Substring(0, $Filter.Length - 2)
}

# ---------------------------------------------------------------------------
# Manually edit this array to skip cases (filename "contains" match, e.g. var4 skips all cases whose name contains var4)
# ---------------------------------------------------------------------------
$DisableList = @(
    "var4"
    #case1
)

function Test-Disabled {
    param([string]$Name)
    foreach ($d in $DisableList) {
        if (-not [string]::IsNullOrEmpty($d) -and $Name -like "*$d*") { return $true }
    }
    return $false
}

$ErrorActionPreference = "Continue"


$ScriptDir = $PSScriptRoot
$CaseDir   = "$ScriptDir/$case"
$ScriptName = [System.IO.Path]::GetFileNameWithoutExtension($MyInvocation.MyCommand.Name)
$TmpDir    = "$CaseDir/gen_all_asm_tmp"
$Harness   = "$ScriptDir/harness_outer_loop.c"
$ResultDir = "$CaseDir/result"
if (-not (Test-Path $ResultDir)) { New-Item -ItemType Directory -Path $ResultDir | Out-Null }
$LogFile   = "$ResultDir/${ScriptName}_$(Get-Date -Format 'yyyyMMdd_HHmmss').txt"
New-Item -ItemType File -Path $LogFile -Force | Out-Null

function Log {
    param([Parameter(ValueFromPipeline = $true)][string]$msg)
    process {
        [Console]::WriteLine($msg)
        if ($LogFile) { Add-Content -Path $LogFile -Value $msg }
    }
}

trap {
    Write-Host "  [UNHANDLED ERROR] $($_.Exception.Message)"
    Write-Host $_.ScriptStackTrace
    exit 1
}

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

function Patch-StackCommit {
    param([string]$Path)
    try {
        $bytes = [System.IO.File]::ReadAllBytes($Path)
        if ($bytes.Length -lt 0x40) { return }
        $e_lfanew = [BitConverter]::ToInt32($bytes, 0x3C)
        if ($e_lfanew -le 0 -or ($e_lfanew + 4 + 20 + 88) -gt $bytes.Length) { return }
        $opt = $e_lfanew + 4 + 20
        if ([BitConverter]::ToUInt16($bytes, $opt) -ne 0x20B) { return }
        $reserve = [BitConverter]::ToUInt64($bytes, $opt + 72)
        $commit  = [BitConverter]::ToUInt64($bytes, $opt + 80)
        if ($commit -lt $reserve) {
            [Array]::Copy([BitConverter]::GetBytes($reserve), 0, $bytes, $opt + 80, 8)
            [System.IO.File]::WriteAllBytes($Path, $bytes)
        }
    } catch {
    }
}

function Invoke-ExeHigh {
    param([string]$Exe)
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Exe
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $p = New-Object System.Diagnostics.Process
    $p.StartInfo = $psi
    $p.Start() | Out-Null
    try {
        $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::High
    } catch { }
    $stdout = $p.StandardOutput.ReadToEnd()
    $stderr = $p.StandardError.ReadToEnd()
    $p.WaitForExit()
    $out = @()
    if ($stdout) { $out += @($stdout.Trim() -split "`r?`n") }
    if ($stderr) { $out += @($stderr.Trim() -split "`r?`n") }
    return @{ ExitCode = $p.ExitCode; Output = $out }
}

function Time-Exe {
    param([string]$Exe)
    $name = Split-Path $Exe -Leaf

    $wDiv0 = $false
    for ($w = 0; $w -lt 3; $w++) {
        $warm = Invoke-ExeHigh $Exe
        if ($warm.ExitCode -eq $STATUS_INTEGER_DIVIDE_BY_ZERO) {
            $wDiv0 = $true
            break
        }
        foreach ($line in $warm.Output) {
            if ($line -isnot [string] -or ($line -notmatch '^\s*[\d.]+\s*$' -and $line -notmatch '^Result:')) {
                Log "    [warmup $name]: $line"
            }
        }
    }
    if ($wDiv0) {
        Log "    [div0 skip $name]"
        return @{ Time = "--"; Result = "--"; Div0 = $true }
    }

    $lastResult = 0
    $times = @()
    for ($r = 0; $r -lt $Runs; $r++) {
        $res = Invoke-ExeHigh $Exe
        if ($res.ExitCode -eq $STATUS_INTEGER_DIVIDE_BY_ZERO) {
            Log "    [div0 skip $name]"
            return @{ Time = "--"; Result = "--"; Div0 = $true }
        }
        $raw = $res.Output | Where-Object { $_ -is [string] -and $_ -match '^Result:\s*(-?\d+)\s+([\d.]+)' }
        if ($raw) {
            $raw -match '^Result:\s*(-?\d+)\s+([\d.]+)' | Out-Null
            $lastResult = [int]$Matches[1]
            $ms = [double]$Matches[2]
            $times += $ms
        } else {
            Log "    [no ms output from $name] (exit=0x$('{0:X8}' -f ($res.ExitCode -band 0xFFFFFFFF))): $($res.Output -join ' ')"
        }
    }
    if ($times.Count -eq 0) {
        Log "    [no valid timing data from $name]"
        return @{ Time = "--"; Result = $lastResult }
    }
    $sorted = $times | Sort-Object
    $mid = [math]::Floor($sorted.Count / 2)
    if ($sorted.Count % 2 -eq 1) {
        $bestMs = $sorted[$mid]
    } else {
        $bestMs = ($sorted[$mid - 1] + $sorted[$mid]) / 2.0
    }
    return @{ Time = $bestMs; Result = $lastResult }
}

function Fmt-Ms {
    param($v)
    if ($v -is [double]) { return [string][math]::Round($v) }
    return "$v"
}

function Try-Time {
    param([string]$Path)
    if (Test-Path $Path) { return Time-Exe $Path }
    return @{ Time = "--"; Result = "--" }
}

function Read-Count {
    param([string]$Name)
    $Path = "$TmpDir/count/$Name"
    if (Test-Path $Path) {
        $raw = Get-Content $Path -Raw
        if ([string]::IsNullOrWhiteSpace($raw)) {
            return @{ Loop = "?/?/?"; Total = "?/?/?" }
        }
        $raw = $raw.Trim()
        if ($raw -match '^(\S+)\s+(\S+)$') {
            return @{ Loop = $Matches[1]; Total = $Matches[2] }
        }
        return @{ Loop = $raw; Total = "?/?/?" }
    }
    return @{ Loop = "?/?/?"; Total = "?/?/?" }
}

# ---- main ----
$variantsTxt = "$TmpDir/variants.txt"

# ---- WSL paths ----
$wslDir = ($ScriptDir -replace '\\', '/').ToLower() -replace '^([a-z]):', '/mnt/$1'
$wslTmp = ($TmpDir -replace '\\', '/').ToLower() -replace '^([a-z]):', '/mnt/$1'

# ---- clean tmp dir for fresh build ----
# Log "  [WSL] rm -rf $wslTmp ..."
# wsl rm -rf "$wslTmp"
if (Test-Path $TmpDir -PathType Leaf) { Remove-Item $TmpDir -Force }
New-Item -ItemType Directory -Force -Path $TmpDir | Out-Null
Remove-Item "$TmpDir/variants.txt" -Force -ErrorAction SilentlyContinue

Log "  [WSL] ./gen_all_asm.sh ..."
Log "=== Generating .s ($case/, harness_outer_loop.c) ==="
wsl bash "$wslDir/gen_all_asm.sh" "$case" "$Filter"
if ($LASTEXITCODE -ne 0) {
    Log "  [ERROR: gen_all_asm.sh failed (exit=$LASTEXITCODE)]"
    exit 1
}
Log "  done."

if ($CpuCore -lt 0 -or $CpuCore -ge [Environment]::ProcessorCount) {
    Log "  [ERROR: core $CpuCore out of range (0..$([Environment]::ProcessorCount - 1))]"
    exit 1
}
$me = Get-Process -Id $pid
$origAffinity = $me.ProcessorAffinity
$pinAffinity = 1 -shl $CpuCore

if (-not (Test-Path $variantsTxt)) {
    Log "  [ERROR: $variantsTxt not found]"
    exit 1
}
$variants = @(Get-Content $variantsTxt | Where-Object { $_.Trim() -ne "" } | ForEach-Object { $_.Trim() })
$cmpBase = $variants[-2]
$cmpVsc  = $variants[-1]
Log "  [variants: $($variants -join ', ') | compare: ${cmpVsc} vs ${cmpBase}]"

$activeDisable = @($DisableList | Where-Object { -not [string]::IsNullOrEmpty($_) })
if ($activeDisable.Count -gt 0) {
    Log "  [disable: skip cases whose filename matches '$($activeDisable -join "', '")']"
}

Log "================================================================"
Log "runs=$Runs"
$t = Get-Date
Log "  $t"
Log "================================================================"
Log ""

$me.ProcessorAffinity = $pinAffinity
Log "  [pinned to core $CpuCore, affinity=$pinAffinity]"

function Get-DisplayLabel {
    param([string]$Name)
    if ($Name -eq "vsc_O1") { return "vsc" }
    return $Name
}
$variantLabels = @($variants | ForEach-Object { Get-DisplayLabel $_ })
$asmBaseLabel  = "$(Get-DisplayLabel $cmpBase)-asm"
$asmVscLabel   = "$(Get-DisplayLabel $cmpVsc)-asm"

$hf = @("| {0,-15}", "| {1,-6}", "| {2,-7}")
$ri = 3
foreach ($lb in $variantLabels) { $hf += "| {$ri,-$($lb.Length)}"; $ri++ }
$hf += "| {$ri,-$($asmBaseLabel.Length)}"; $ri++
$hf += "| {$ri,-$($asmVscLabel.Length)}"; $ri++
$hf += "| {$ri}"
$header = $hf -join " "
$headerLabels = @("case", "loops", "vs c18") + $variantLabels + @($asmBaseLabel, $asmVscLabel, "")
Log ($header -f $headerLabels)
$dashLabels = @("---------------", "------", "-------")
foreach ($lb in $variantLabels) { $dashLabels += ("-" * $lb.Length) }
$dashLabels += ("-" * $asmBaseLabel.Length), ("-" * $asmVscLabel.Length), ""
Log ($header -f $dashLabels)

$summary_win = 0; $summary_tie = 0; $summary_fail = 0; $summary_lose = 0; $summary_other = 0
$summary_ratio_total = 0.0; $summary_ratio_cnt = 0
$summary_vsc_insn_total = 0; $summary_base_insn_total = 0; $summary_insn_cnt = 0
$vs_gcc_o2_win = 0; $vs_gcc_o2_lose = 0

$cases = Get-ChildItem $CaseDir -Filter "*.c" |
    ForEach-Object { $_.BaseName } |
    Where-Object {
        $match = $false
        if ([string]::IsNullOrEmpty($Filter)) { $match = $true }
        elseif ($FilterExact) { $match = ($_ -eq $FilterName) }
        else { $match = ($_ -like "*$FilterName*") }
        $match -and (-not (Test-Disabled $_))
    } |
    Sort-Object { [int]($_ -replace '^(\d+).*', '$1') }, { $_ }

foreach ($c in $cases) {
    $dir  = "$TmpDir/$c"
    if (-not (Test-Path $dir)) { continue }

    $loopN = 0
    $caseFile = "$CaseDir/${c}.c"
    $firstLine = (Get-Content $caseFile -TotalCount 1).Trim()
    if ($firstLine -match '//\s*loop\s*=\s*(\d+)') {
        $loopN = [int64]$Matches[1]
    }
    $loopN = [int64]($loopN * $LoopRatio)
    if ($loopN -ge 1000000)       { $loopStr = "{0:F1}M" -f ($loopN / 1000000) }
    elseif ($loopN -ge 1000)      { $loopStr = "{0:F1}k" -f ($loopN / 1000) }
    else                          { $loopStr = "$loopN" }
    $cDisplay = $c
    if ($cDisplay.Length -gt 15) { $cDisplay = $cDisplay.Substring(0, 15) }

    $me.ProcessorAffinity = $origAffinity
    foreach ($v in $variants) {
        $s   = "$dir/${c}_${v}.s"
        $exe = "$dir/${c}_${v}.exe"
        if (-not (Test-Path $s)) { continue }
        if ((Test-Path $exe) -and ((Get-Item $exe).LastWriteTime -gt (Get-Item $s).LastWriteTime) -and ((Get-Item $exe).LastWriteTime -gt (Get-Item $Harness).LastWriteTime)) {
            Patch-StackCommit $exe
            continue
        }
        $stripS = "$dir/${c}_${v}_strip.s"
        Strip-Elf $s $stripS
        $defineN = "-DLOOP_N=$loopN"
        $gccErr = & gcc $defineN $Harness $stripS -o $exe 2>&1
        Remove-Item $stripS -ErrorAction SilentlyContinue
        if ($LASTEXITCODE -ne 0) {
            Log "    ! compile $(Split-Path $s -Leaf) failed:"
            $gccErr | ForEach-Object { Log "      $_" }
        } else {
            Patch-StackCommit $exe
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

    $me.ProcessorAffinity = $pinAffinity
    $times = @{}
    foreach ($v in $variants) {
        $times[$v] = Try-Time ("$dir/${c}_${v}.exe")
    }

    $base_cnt = Read-Count "${c}_${cmpBase}.count"
    $vsc_cnt  = Read-Count "${c}_${cmpVsc}.count"
    $base_all = $base_cnt.Total
    $vsc_all  = $vsc_cnt.Total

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
        else                                     { $flag = "  LOSE" }
    }

    $flagDisplay = $flag
    if ($flagDisplay -eq "  LOSE") { $flagDisplay = "" }
    $fv = @($cDisplay, $loopStr, $ratio)
    foreach ($v in $variants) { $fv += (Fmt-Ms $times[$v].Time) }
    $fv += $base_all, $vsc_all, $flagDisplay
    Log ($header -f $fv)

    if ($flag -eq "  FAIL") {
        $fr = @()
        foreach ($v in $variants) { $fr += "$v=$($times[$v].Result)" }
        Log ("    [FAIL] " + ($fr -join " "))
    }
    if ($ratio -ne "--" -and $flag -ne "  FAIL") {
        $summary_ratio_total += $vscTime / $baseTime * 100
        $summary_ratio_cnt++
    }
    if ($vsc_all -ne "--" -and $base_all -ne "--" -and $vsc_all -ne "?/?/?" -and $base_all -ne "?/?/?") {
        $vsc_n = [int]($vsc_all -replace '/.*$', '')
        $base_n = [int]($base_all -replace '/.*$', '')
        $summary_vsc_insn_total  += $vsc_n
        $summary_base_insn_total += $base_n
        $summary_insn_cnt++
    }
    if ($flag -eq "  WIN")    { $summary_win++ }
    elseif ($flag -eq "  TIE")  { $summary_tie++ }
    elseif ($flag -eq "  FAIL") { $summary_fail++ }
    elseif ($flag -eq "  LOSE") { $summary_lose++ }
    else                      { $summary_other++ }

    $gccO2Time = $times['gcc_O2'].Time
    if ($vscTime -lt $gccO2Time) {
        $vs_gcc_o2_win++
    } else {
        $vs_gcc_o2_lose++
    }
}

Log ""
Log "================================================================"
Log "  Done: $(Get-Date)"
if ([string]::IsNullOrEmpty($Filter)) {
    Log "------------------------------------------------"
    $total = $summary_win + $summary_tie + $summary_fail + $summary_lose + $summary_other
    Log "  Summary (${cmpVsc} vs ${cmpBase}):"
    Log "    WIN  = $summary_win"
    Log "    TIE  = $summary_tie"
    Log "    LOSE = $summary_lose"
    Log "    Total= $total"
    Log "------------------------------------------------"
    Log "  Summary (${cmpVsc} vs gcc_O2):"
    Log "    WIN  = $vs_gcc_o2_win"
    Log "    LOSE = $vs_gcc_o2_lose"
}
Log "================================================================"
Log ""