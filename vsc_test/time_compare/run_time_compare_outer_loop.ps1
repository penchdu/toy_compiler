

param([int]$Runs = 11)

$ScriptDir = $PSScriptRoot
$dir_ar = @(
	"case_outer_loop_random"
	#"case_outer_loop_random2"
	#"case_outer_loop_matrix/chain"
	#"case_outer_loop_matrix/tree"
	#"case_outer_loop_matrix/rand"
)

foreach ($sub in $dir_ar) {
    Write-Host ""
    Write-Host "############################################################"
    Write-Host "### time_compare_outer_loop.ps1 -> $sub"
    Write-Host "############################################################"
    $psArgs = @(
        "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
        "$ScriptDir/time_compare_outer_loop.ps1",
        "-Runs", "$Runs",
        "-Case", "$sub"
    )
    & powershell.exe @psArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[WARN] exit=$LASTEXITCODE for $sub"
    }
}

Write-Host ""
Write-Host "=== all done ==="