# Build the 5160's BlueSCSI firmware (USB host build) and keep a named copy; the name is built into the FW Version line.
#   pwsh tools\bluescsi\fw_build.ps1 wch2      -> C:\bs\P2H21_wch2.bin and .uf2
# The log's "FW Version" line is the build's identity: it comes from __DATE__ __TIME__ in
# BlueSCSI_log.cpp, which an incremental build does not recompile, so that file is touched first.
param([Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]+$')][string]$Name,
      [string]$Src = 'C:\bs\src', [string]$Build = 'C:\bs\P2H21bt')
$ErrorActionPreference = 'Stop'
$out = "C:\bs\P2H21_$Name"
if (Test-Path "$out.bin") { throw "$out.bin exists: pick a new name" }
(Get-Item "$Src\src\BlueSCSI_log.cpp").LastWriteTime = Get-Date
$cmake = (Select-String -Path "$Build\CMakeCache.txt" -Pattern '^CMAKE_COMMAND:INTERNAL=(.*)').Matches[0].Groups[1].Value
& $cmake -S $Src -B $Build "-DBLUESCSI_BUILD_NAME=$Name" | Out-Null
if ($LASTEXITCODE -ne 0) { throw "configure failed: $LASTEXITCODE" }
& 'C:\Users\lycet\bluescsi-toolchain\ninja\ninja.exe' -C $Build
if ($LASTEXITCODE -ne 0) { throw "build failed: $LASTEXITCODE" }
Copy-Item "$Build\BlueSCSI_Pico_2_DaynaPORT.bin" "$out.bin"
Copy-Item "$Build\BlueSCSI_Pico_2_DaynaPORT.uf2" "$out.uf2"
$v = [regex]::Match([IO.File]::ReadAllText("$out.bin", [Text.Encoding]::ASCII), '\d{4}\.\d\d\.\d\d-\w+ \w{3} [ \d]\d \d{4} \d\d:\d\d:\d\d( build \w+)?').Value
"$out.bin  md5 $((Get-FileHash "$out.bin" -Algorithm MD5).Hash.ToLower())  FW Version: $v"
# RAM taken for good, against the build before: a feature that is not in use should hold none
$size = (Get-ChildItem C:\Users\lycet\bluescsi-toolchain -Recurse -Filter arm-none-eabi-size.exe | Select-Object -First 1).FullName
$ram = [int]((& $size "$Build\BlueSCSI_Pico_2_DaynaPORT.elf")[1].Trim() -split '\s+')[2]
$list = 'C:\bs\ram_by_build.txt'
$prev = if (Test-Path $list) { [int]((Get-Content $list -Tail 1) -split '\s+')[1] } else { $ram }
Add-Content $list "$Name $ram"
"fixed RAM $ram bytes, $('{0:+#;-#;0}' -f ($ram - $prev)) against the build before"
