$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/../.."
$blender = if ($env:BLENDER_EXE) {$env:BLENDER_EXE} else {(Get-ChildItem "$env:ProgramFiles/Blender Foundation/Blender */blender.exe" | Sort-Object FullName -Descending | Select-Object -First 1).FullName}
if (!$blender) {throw 'Blender is required for video encoding'}
python -B Tools/Offscreen/actors.py --phase73 *> Verification/73/ActorChecks.log
if ($LASTEXITCODE) {throw 'Actor validation failed'}
./Tools/Offscreen/screens73.ps1
foreach($script in 'video73','verify_video73'){
 & $blender -b -t 4 --factory-startup --python-exit-code 1 --python "Tools/Offscreen/$script.py" *> "Verification/73/$script.log"
 if ($LASTEXITCODE) {throw "$script failed"}
}
python -B Tools/Offscreen/verify73.py *> Verification/73/Results.log
if ($LASTEXITCODE) {throw 'Review the verification log'}
python -B Tools/Offscreen/analysis73.py
if ($LASTEXITCODE) {throw 'Benchmark checks failed'}
