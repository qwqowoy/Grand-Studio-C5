param([Parameter(Mandatory)][string]$Setup,[Parameter(Mandatory)][string]$Root)
$ErrorActionPreference='Stop'
if(Test-Path -LiteralPath $Root){throw 'Choose a fresh isolated directory'}
New-Item -ItemType Directory -Path $Root|Out-Null
$os=Get-CimInstance Win32_OperatingSystem
$cpu=Get-CimInstance Win32_Processor|Select-Object -First 1
@($os.Caption,$os.Version,"firmware=$($cpu.VirtualizationFirmwareEnabled) SLAT=$($cpu.SecondLevelAddressTranslationExtensions)","sandbox=$(Test-Path $env:windir\System32\WindowsSandbox.exe)","HyperV=$(!!(Get-Command Get-VM -ErrorAction SilentlyContinue))","VMware=$(!!(Get-Command vmrun -ErrorAction SilentlyContinue))")|Set-Content "$Root/environment.txt"
Copy-Item -LiteralPath $Setup -Destination "$Root/Setup.exe"
Copy-Item "$PSScriptRoot/test-*.ps1","$PSScriptRoot/installed-vst.py" $Root
if((Get-FileHash $Setup).Hash -ne (Get-FileHash "$Root/Setup.exe").Hash){throw 'Setup copy'}
Get-Content "$Root/environment.txt"
# No OS image acquisition, feature enablement or host network changes.
