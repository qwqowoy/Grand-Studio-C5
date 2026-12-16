param([Parameter(Mandatory)][string]$Target,[Parameter(Mandatory)][string]$SHA256,[ValidateSet('en','zh')]$Language='en',[switch]$Interactive,[switch]$Upgrade)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$setup="$PSScriptRoot\Setup.exe"
if((Get-FileHash $setup).Hash -ne $SHA256){throw 'digest'}
$lnk="$env:PUBLIC\Desktop\Grand Studio C5.lnk"
$menu="$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Grand Studio"
$shared="$env:ProgramData\Grand Studio\Grand Studio C5\Samples"
$bundle="$env:CommonProgramFiles\VST3\Grand Studio C5.vst3"
$reg="HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{F24E5162-D8E6-46B2-A3F7-B3689761CB25}_is1"
$exe="$Target\Grand Studio C5.exe"
$qa="$PSScriptRoot\Temp\GrandStudioC5-DesktopAcceptance\LiveQA"
if(!$Upgrade){
 foreach($p in $Target,$shared,$bundle,$lnk,$reg,$menu){if(Test-Path -LiteralPath $p){throw "Existing path $p"}}
}else{
 if(!(Test-Path $exe) -or (Get-Content .\installed.txt -First 1) -ne $Target){throw 'Not this test'}
 $saved=Get-FileHash "$qa/User/A01.json","$qa/session-3.json","$qa/device-3.xml"
 $before=(Get-Item "$shared\SalamanderGrandPianoV3_48khz24bit\48khz24bit\A0v1.wav").CreationTimeUtc
}
$log="$PSScriptRoot\install-$Language.log"
$opts="/NORESTART /NOCLOSEAPPLICATIONS /LANG=$Language /DIR=`"$Target`" /LOG=`"$log`""
if(!$Interactive){$opts+=' /VERYSILENT /SUPPRESSMSGBOXES'}
$t=[Diagnostics.Stopwatch]::StartNew()
$style=if($Interactive){'Normal'}else{'Hidden'}
$p=Start-Process $setup -ArgumentList $opts -Verb RunAs -Wait -WindowStyle $style -PassThru
if($p.ExitCode){throw "Setup $($p.ExitCode)"}
$actual=(Get-ItemProperty -LiteralPath $reg).InstallLocation.TrimEnd('\')
if($actual -ne $Target){throw "Wizard chose $actual, expected $Target"}
$target|Set-Content installed.txt
$links=Get-ChildItem $menu -Filter *.lnk
if($links.Count -ne 3){throw 'Start links'}
$sc=(New-Object -ComObject WScript.Shell).CreateShortcut($lnk)
if($sc.TargetPath -ne $exe -or $sc.WorkingDirectory -ne $Target){throw 'Desktop target'}
foreach($path in $exe,"$Target\Grand.ico","$bundle\Contents\Resources\moduleinfo.json","$bundle\Contents\x86_64-win\Grand Studio C5.vst3","$shared\regions.txt","$Target\docs\QUICK_START.$($Language.Replace('zh','zh-TW')).html"){if(!(Test-Path -LiteralPath $path)){throw $path}}
if((Get-ChildItem $shared -Filter *.wav -Recurse).Count -ne 641){throw 'WAV count'}
if($Upgrade){
 foreach($f in $saved){if((Get-FileHash $f.Path).Hash -ne $f.Hash){throw 'Profile changed'}}
 if((Get-Item "$shared\SalamanderGrandPianoV3_48khz24bit\48khz24bit\A0v1.wav").CreationTimeUtc -ne $before){throw 'Replaced unchanged sample'}
}
$bytes=(Get-ChildItem $Target,$bundle,$shared -Recurse -File|Measure-Object Length -Sum).Sum
"PASS $Language $($t.Elapsed.TotalSeconds) sec $bytes bytes, 641 WAVs, 3 start links, 1 desktop link, icon source $($sc.IconLocation)"|Tee-Object -Append summary.txt
