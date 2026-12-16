param([ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version='0.1.0',[string]$OutputDir='build/out')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$prefix="GrandStudioC5-v$Version"
$expected=@('RELEASE_NOTES.md',"$prefix-Windows-x64-Setup.exe","$prefix-Manual.zip","$prefix-VST3.zip","$prefix-Standalone.zip","$prefix-Corresponding-Source.zip")
foreach($row in Get-Content "$OutputDir/SHA256SUMS.txt"){
 $sha,$name=$row -split '  ',2
 if($expected -cnotcontains $name){throw "Unexpected asset"}
 $expected=@($expected|Where-Object {$_ -ne $name})
 $file=Get-Item -LiteralPath "$OutputDir/$name"
 if($file.Length -ge 2GB -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne $sha){throw $name}
 if($name.EndsWith('.zip')){
  python -m zipfile -t $file.FullName
  if($LASTEXITCODE){throw 'archive'}
 }elseif($name.EndsWith('.exe') -and ($file.Length -lt 1GB -or !$file.VersionInfo.FileVersion.StartsWith($Version))){throw 'Setup'}
}
if($expected.Count){throw "Missing $expected"}
