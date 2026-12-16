param([switch]$ReadOnly)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$env:GRAND_STUDIO_C5_DIR=$null
$env:TEMP=$env:TMP=(New-Item -ItemType Directory -Force "$PSScriptRoot\Temp").FullName
$env:Path="$env:windir\system32;$env:windir"
$exe="$(Get-Content installed.txt -First 1)\Grand Studio C5.exe"
$lnk="$env:PUBLIC\Desktop\Grand Studio C5.lnk"
if((New-Object -ComObject WScript.Shell).CreateShortcut($lnk).TargetPath -ne $exe){throw 'wrong shortcut'}
if(Test-Path "$env:APPDATA\Grand Studio C5\samples.path"){throw 'External sample preference present'}
$qa="$env:TEMP\GrandStudioC5-DesktopAcceptance\LiveQA"
$modes=if($ReadOnly){'read'}else{'write','read'}
foreach($mode in $modes){
 $start=Get-Date
 $p=Start-Process $lnk -ArgumentList "--p3-qa-$mode --isolated-desktop" -WindowStyle Hidden -PassThru
 if($p -and !$p.WaitForExit(110000)){throw 'timeout'}
 $file=Get-Item "$qa\--p3-qa-$mode --isolated-desktop.txt"
 if($file.LastWriteTime -lt $start -or (Get-Content $file.FullName -Tail 1) -ne 'PASS'){throw $mode}
 Get-Content $file.FullName|Tee-Object -Append summary.txt
}

