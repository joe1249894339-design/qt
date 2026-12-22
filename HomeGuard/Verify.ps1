$ErrorActionPreference='Stop'
$original=$env:Path
try {
    $env:Path="$env:SystemRoot\System32;$env:SystemRoot"
    $a=Start-Process -FilePath "$PSScriptRoot\HomeGuard.exe" -ArgumentList '--verify' -WindowStyle Hidden -PassThru
    $b=Start-Process -FilePath "$PSScriptRoot\SensorSim.exe" -ArgumentList '--verify' -WindowStyle Hidden -PassThru
    if(!$a.WaitForExit(18000) -or !$b.WaitForExit(18000)){throw 'Timeout'}
    Write-Output "HomeGuard exit=$($a.ExitCode)  SensorSim exit=$($b.ExitCode)"
    if($a.ExitCode -ne 0 -or $b.ExitCode -ne 0){throw 'Check failed'}
    Write-Output 'PASS: Release / local TCP / arm acknowledgement / window alarm / SQLite'
} finally {$env:Path=$original}
