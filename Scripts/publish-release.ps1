param([ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version='0.1.0',[string]$OutputDir='build/out',[string]$CLI='gh',[switch]$PublishAfterReview)
$ErrorActionPreference='Stop'
$repo='qwqowoy/Grand-Studio-C5'
& "$PSScriptRoot/verify-release.ps1" -Version $Version -OutputDir $OutputDir
if((& $CLI api user --jq .login) -cne 'qwqowoy'){throw 'Account'}
$tag="v$Version"
$head=git rev-parse HEAD
if(!$head -or (git rev-parse "$tag^{commit}") -ne $head -or (git status --porcelain)){throw 'Clean tagged release checkout required'}
if((& $CLI api "repos/$repo/commits/$tag" --jq .sha) -ne $head){throw 'Remote tag mismatch'}
if(!$PublishAfterReview){
 $files=@("$OutputDir/SHA256SUMS.txt")
 foreach($line in Get-Content "$OutputDir/SHA256SUMS.txt"){$files+=Join-Path $OutputDir ($line -split '  ',2)[1]}
 & $CLI release create $tag --repo $repo --verify-tag --draft --prerelease --title "Grand Studio C5 $tag — Developer Preview" --notes-file RELEASE_NOTES.md @files
}else{
 $r=& $CLI release view $tag -R $repo --json isDraft,assets |ConvertFrom-Json
 if(!$r.isDraft -or $r.assets.Count -ne 7){throw 'Review assets'}
 foreach($a in $r.assets){
  if($a.name -notmatch '^[a-zA-Z0-9._-]+$' -or $a.digest -ne ('sha256:'+(Get-FileHash -LiteralPath "$OutputDir/$($a.name)").Hash)){throw $a.name}
 }
 if((& $CLI repo view $repo --json visibility --jq .visibility) -ne 'PUBLIC'){throw 'Complete public visibility review first'}
 & $CLI release edit $tag --repo $repo --draft=false --prerelease
}
if($LASTEXITCODE){throw 'Release failed'}
