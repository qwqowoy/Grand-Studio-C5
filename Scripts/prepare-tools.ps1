$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
New-Item -ItemType Directory build/asio -Force|Out-Null
function Get-CheckedFile($URL,$File,$SHA){
 if(!(Test-Path $File)){Invoke-WebRequest $URL -OutFile $File}
 if((Get-FileHash $File).Hash -ne $SHA){throw "Unverified download $File"}
}
Get-CheckedFile 'https://codeload.github.com/juce-framework/JUCE/zip/refs/tags/8.0.8' 'build/juce.zip' '69CBE15FC43C258CFE5E1C7475D5F476DEC7565B22793B03E241BD4D5BA61C46'
if(!(Test-Path JUCE-8.0.8)){Expand-Archive build/juce.zip .}
foreach($line in Get-Content asio-headers.sha256){
 $hash,$file=$line -split ' '
 Get-CheckedFile "https://raw.githubusercontent.com/juce-framework/JUCE/8.0.14/modules/juce_audio_devices/native/asio/$file" "build/asio/$file" $hash
}
Get-CheckedFile 'https://github.com/jrsoftware/issrc/releases/download/is-6_4_3/innosetup-6.4.3.exe' 'build/innosetup-6.4.3.exe' 'F3C42116542C4CC57263C5BA6C4FEABFC49FE771F2F98A79D2F7628B8762723B'
Write-Output 'Install Inno Setup 6.4.3 and pass its ISCC.exe path using -ISCC.'
