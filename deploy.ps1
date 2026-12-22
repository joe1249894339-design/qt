param([string]$Build="build",[string]$Output="Release")
$ErrorActionPreference="Stop"
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
foreach($file in 'HomeGuard.exe','SensorSim.exe'){
    Copy-Item -LiteralPath (Join-Path $Build $file) -Destination $dir
}
& windeployqt --release --no-translations --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw --compiler-runtime --exclude-plugins qsqlibase,qsqlmimer,qsqlmysql,qsqloci,qsqlodbc,qsqlpsql "$dir\HomeGuard.exe" "$dir\SensorSim.exe"
if($LASTEXITCODE -ne 0){throw 'windeployqt failed'}
foreach($relative in 'platforms\qwindows.dll','sqldrivers\qsqlite.dll','Qt6Sql.dll','Qt6Network.dll','Qt6Widgets.dll'){
    if(!(Test-Path -LiteralPath (Join-Path $dir $relative))){throw "Missing $relative"}
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Start.cmd') -Destination $dir
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Verify.ps1') -Destination $dir
