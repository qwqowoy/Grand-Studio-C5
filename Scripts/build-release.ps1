param([ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version='0.1.0')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
$cm=(Get-Command cmake -ErrorAction SilentlyContinue).Source
if(!$cm){$cm="${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"}
foreach($line in Get-Content asio-headers.sha256){
 $hash,$file=$line -split ' '
 if((Get-FileHash "build/asio/$file").Hash -ne $hash){throw $file}
}
& $cm -S . -B build/dist -A x64 -G "Visual Studio 17 2022" "-DASIO_INCLUDE_DIR=$pwd/build/asio" "-DC5_VERSION=$Version"
if($LASTEXITCODE){throw 'configure'}
& $cm --build build/dist --config Release --parallel 4
if($LASTEXITCODE){throw 'build'}
