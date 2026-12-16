param([Parameter(Mandatory)][string]$Manifest,[Parameter(Mandatory)][string]$MapDigest,[Parameter(Mandatory)][string]$IconDigest)
$ErrorActionPreference='Stop'
$dir="$env:ProgramData\Grand Studio\Grand Studio C5\Samples"
$app="$env:ProgramFiles\Grand Studio\Grand Studio C5"
$exe="$app\Grand Studio C5.exe"
$menu="$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Grand Studio"
$w=New-Object -ComObject WScript.Shell
foreach($link in (Get-ChildItem "$menu\*.lnk","$env:PUBLIC\Desktop\Grand Studio C5.lnk")){
 $s=$w.CreateShortcut($link.FullName)
 if(!(Test-Path -LiteralPath $s.TargetPath)){throw "Broken shortcut $link"}
 if($link.BaseName -eq 'Grand Studio C5' -and ($s.TargetPath -ne $exe -or $s.WorkingDirectory -ne $app)){throw 'Application link'}
 if($link.BaseName -eq 'Grand Studio C5 - Guide' -and $s.TargetPath -notlike "$app\docs\QUICK_START.*.html"){throw 'Guide link'}
 "$($link.Name) -> $($s.TargetPath)"
}
foreach($language in 'en','zh-TW'){
 $html=[IO.File]::ReadAllText("$app\docs\QUICK_START.$language.html")
 if(!$html.Contains("Grand Studio C5")){throw 'manual'}
 foreach($m in [regex]::Matches($html,'(?:src|href)="([^"]+)"')){
  if(!(Test-Path -LiteralPath (Join-Path "$app\docs" $m.Groups[1].Value))){throw "Guide resource $m"}
 }
}
if((Get-FileHash "$app\Grand.ico").Hash -ne $IconDigest){throw 'icon'}
if((Get-FileHash "$dir\regions.txt").Hash -ne $MapDigest){throw 'regions'}
$count=0
foreach($row in Get-Content -LiteralPath $Manifest){
 $hash,$name=$row -split ' ',2
 if($name -like '*.tar.bz2' -or $name -like '*Retuned.sfz'){continue}
 if((Get-FileHash -LiteralPath (Join-Path $dir $name)).Hash -ne $hash){throw $name}
 $count++
}
if($count -ne 643){throw 'inventory'}
"PASS $count content hashes + regions + icon + bilingual HTML resources"
