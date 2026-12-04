# 编译本固件。用法： .\tools\compile.ps1 [-BuildPath D:\_build\t2can]
param([string]$BuildPath = "D:\_build\t2can")

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

$env:ARDUINO_DIRECTORIES_DATA = if ($env:ARDUINO_DIRECTORIES_DATA) { $env:ARDUINO_DIRECTORIES_DATA } else { "D:\arduino15" }
$env:ARDUINO_DIRECTORIES_USER = if ($env:ARDUINO_DIRECTORIES_USER) { $env:ARDUINO_DIRECTORIES_USER } else { "D:\arduino-user" }

$fqbn = "esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=custom,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,DFUOnBoot=default,MSCOnBoot=default,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default"

# build-path 必须是纯 ASCII，中文用户名下否则链接失败
arduino-cli compile --fqbn $fqbn --build-path $BuildPath $root
