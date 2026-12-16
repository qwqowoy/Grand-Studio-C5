param([Parameter(Mandatory)][string]$Python)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$env:GRAND_STUDIO_C5_DIR=$null
if(Test-Path "$env:APPDATA\Grand Studio C5\samples.path"){throw 'External sample preference present'}
$env:Path="$env:windir\system32;$env:windir"
& $Python -I -u installed-vst.py *> vst-test.txt
if($LASTEXITCODE){throw 'VST3 test failed'}
Get-Content vst-test.txt
