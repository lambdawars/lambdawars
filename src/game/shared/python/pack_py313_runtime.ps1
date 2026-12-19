#====== Lambda AI Works ======================================================#
#
# Packs the stock Python 3.13 runtime into one resource blob for client.dll or
# server.dll. The game DLLs unpack that blob at startup. Game scripts stay in
# lambdawars\python.
#
#=============================================================================#

param(
	[Parameter(Mandatory = $true)][ValidateSet("client", "server")][string]$Flavor,
	[Parameter(Mandatory = $true)][string]$ProjectDir,
	[Parameter(Mandatory = $true)][string]$IntDir
)

$ErrorActionPreference = "Stop"

$projectDir = $ProjectDir.TrimEnd("\", "/", ".")
$intDir = $IntDir.TrimEnd("\", "/", ".")
if (-not [System.IO.Path]::IsPathRooted($intDir)) {
	$intDir = Join-Path $projectDir $intDir
}
New-Item -ItemType Directory -Force -Path $intDir | Out-Null

$devRoot = (Resolve-Path (Join-Path $projectDir "..\..\..\..")).Path
$tools = Join-Path $devRoot "py313-win32\tools"
$dlls = Join-Path $tools "DLLs"
$zip = Join-Path $devRoot "py313-embed\python313.zip"
foreach ($required in @($tools, $dlls, $zip)) {
	if (-not (Test-Path $required)) {
		throw "Python 3.13 runtime input is missing: $required"
	}
}

function Get-PatchedBytes([string]$Path, [bool]$PatchServer) {
	$bytes = [System.IO.File]::ReadAllBytes($Path)
	if (-not $PatchServer) {
		return $bytes
	}
	$from = [System.Text.Encoding]::ASCII.GetBytes("python313.dll")
	$to = [System.Text.Encoding]::ASCII.GetBytes("python3_s.dll")
	for ($i = 0; $i -le $bytes.Length - $from.Length; $i++) {
		$match = $true
		for ($j = 0; $j -lt $from.Length; $j++) {
			if ($bytes[$i + $j] -ne $from[$j]) {
				$match = $false
				break
			}
		}
		if ($match) {
			for ($j = 0; $j -lt $to.Length; $j++) {
				$bytes[$i + $j] = $to[$j]
			}
			$i += $from.Length - 1
		}
	}
	return $bytes
}

$files = New-Object System.Collections.Generic.List[object]
function Add-PackedFile([string]$Name, [byte[]]$Bytes) {
	$files.Add([pscustomobject]@{ Name = $Name; Bytes = $Bytes })
}

$patchServer = $Flavor -eq "server"
Add-PackedFile "python313.zip" ([System.IO.File]::ReadAllBytes($zip))

Get-ChildItem $dlls -File | Where-Object { $_.Name -ne "python.cat" } | Sort-Object Name | ForEach-Object {
	$bytes = Get-PatchedBytes $_.FullName $patchServer
	Add-PackedFile $_.Name $bytes
}

$packPath = Join-Path $intDir "srcpy_py313_runtime.pack"
$stream = [System.IO.File]::Create($packPath)
$writer = New-Object System.IO.BinaryWriter $stream
try {
	$writer.Write([System.Text.Encoding]::ASCII.GetBytes("LWPY3131"))
	$writer.Write([uint32]$files.Count)
	foreach ($file in $files) {
		$nameBytes = [System.Text.Encoding]::UTF8.GetBytes($file.Name)
		$writer.Write([uint16]$nameBytes.Length)
		$writer.Write($nameBytes)
		$writer.Write([uint32]$file.Bytes.Length)
		$writer.Write($file.Bytes)
	}
}
finally {
	$writer.Dispose()
	$stream.Dispose()
}

$rcPath = Join-Path $intDir "srcpy_py313_runtime.rc"
$packForRc = $packPath.Replace("\", "\\")
@(
	"#include `"srcpy_py313_pack.h`""
	"IDR_SRCPY_PY313_RUNTIME RCDATA `"$packForRc`""
) | Set-Content -Path $rcPath -Encoding ASCII

Write-Host "Packed $($files.Count) Python runtime files for $Flavor into $packPath"
