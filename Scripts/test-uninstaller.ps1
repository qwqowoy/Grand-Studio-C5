param([Parameter(Mandatory)][string]$Target)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if((Get-Content installed.txt -First 1) -ne $Target -or (Resolve-Path -LiteralPath $Target).Path -ne $Target){throw 'Not the test installation'}
$key=Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{F24E5162-D8E6-46B2-A3F7-B3689761CB25}_is1'
$exe="$Target\unins000.exe"
if($key.UninstallString.Trim('"') -ne $exe){throw 'Uninstaller mismatch'}
$qa="$PSScriptRoot\Temp\GrandStudioC5-DesktopAcceptance\LiveQA"
$saved=Get-FileHash "$qa/User/A01.json","$qa/session-3.json","$qa/device-3.xml"
$p=Start-Process $exe -Verb RunAs -ArgumentList "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG=`"$PSScriptRoot\remove.log`"" -WindowStyle Hidden -PassThru -Wait
if($p.ExitCode){throw 'uninstall'}
foreach($f in $saved){if((Get-FileHash $f.Path).Hash -ne $f.Hash){throw 'Profile changed'}}
foreach($path in "$Target\Grand Studio C5.exe","$env:ProgramData\Grand Studio\Grand Studio C5\Samples","$env:CommonProgramFiles\VST3\Grand Studio C5.vst3","$env:PUBLIC\Desktop\Grand Studio C5.lnk","$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Grand Studio"){if(Test-Path $path){throw "Remaining $path"}}
'PASS removed, test profile retained'|Tee-Object -Append summary.txt
