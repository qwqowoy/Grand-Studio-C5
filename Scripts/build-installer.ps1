param([ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version='0.1.0',[string]$OutputDir='build/out',[switch]$QA,[string]$ISCC='build/inno/ISCC.exe')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
if(!$env:GRAND_STUDIO_C5_DIR){throw 'Set GRAND_STUDIO_C5_DIR'}
python Scripts/samples.py
if($LASTEXITCODE){throw 'samples'}
$exe=Get-Item 'build/dist/C5Live_artefacts/Release/Grand Studio C5.exe'
if($exe.VersionInfo.ProductVersion -ne $Version){throw 'Version mismatch'}
$stage='build/stage'
if(Test-Path $stage){Move-Item -LiteralPath $stage -Destination ("build/previous-"+[guid]::NewGuid())}
New-Item -ItemType Directory "$stage/docs" -Force|Out-Null
Copy-Item LICENSE,THIRD_PARTY_NOTICES.md,SAMPLE_LICENSE.md,CREDITS.md,notices $stage -Recurse
Copy-Item docs/*.png,docs/*.html,docs/USER_GUIDE.*.md "$stage/docs"
$out=New-Item -ItemType Directory $OutputDir -Force
$opts=@("/DVersion=$Version","/O$($out.FullName)","/Qp")
if($QA){$opts+='/DQA=1'}
& $ISCC @opts Installer/C5.iss
if($LASTEXITCODE){throw 'Setup compile failed'}
