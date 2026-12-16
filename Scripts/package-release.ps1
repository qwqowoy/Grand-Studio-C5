param([string]$Version='0.1.0',[string]$OutputDir='build/out')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
python Scripts/package.py $Version $OutputDir
if($LASTEXITCODE){throw 'package'}
& "$PSScriptRoot/verify-release.ps1" -Version $Version -OutputDir $OutputDir
