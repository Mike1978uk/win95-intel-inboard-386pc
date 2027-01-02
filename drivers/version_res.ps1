<#
    version_res.ps1 - put a version block in a Windows driver, after linking.
    Explorer and Device Manager show it. Use the number the driver's dist\ page gives.
      & ..\version_res.ps1 -Driver build\TMCX.MPD -Version 6 -Text 'Future Domain and Seagate SCSI'
#>
param(
    [Parameter(Mandatory)] [string] $Driver,
    [Parameter(Mandatory)] [int]    $Version,
    [Parameter(Mandatory)] [string] $Text
)
$ErrorActionPreference = 'Stop'
$windres = 'C:\msys64\mingw32\bin\windres.exe'
$File = Split-Path $Driver -Leaf
$OutDir = Split-Path $Driver
$base = [IO.Path]::GetFileNameWithoutExtension($File)
$rc  = Join-Path $OutDir "$base.ver.rc"
$obj = Join-Path $OutDir "$base.ver.obj"
@"
1 VERSIONINFO
FILEVERSION $Version,0,0,0
PRODUCTVERSION $Version,0,0,0
FILEOS 0x4L
FILETYPE 0x3L
FILESUBTYPE 0x0L
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904E4"
    BEGIN
      VALUE "CompanyName", "win95-intel-inboard-386pc\0"
      VALUE "FileDescription", "$Text\0"
      VALUE "FileVersion", "$Version\0"
      VALUE "InternalName", "$base\0"
      VALUE "LegalCopyright", "MIT licence\0"
      VALUE "OriginalFilename", "$File\0"
      VALUE "ProductName", "github.com/Mike1978uk/win95-intel-inboard-386pc\0"
      VALUE "ProductVersion", "$Version\0"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1252
  END
END
"@ | Set-Content $rc -Encoding ascii
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
& $windres -F pe-i386 -O coff -i $rc -o $obj
if ($LASTEXITCODE) { throw "windres failed: $LASTEXITCODE" }
python (Join-Path $PSScriptRoot 'version_add.py') $Driver $obj
if ($LASTEXITCODE) { throw "version_add failed: $LASTEXITCODE" }
