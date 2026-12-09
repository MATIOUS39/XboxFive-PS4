$ErrorActionPreference = "Stop"

$ExpectedName = "IV0000-BREW00112_00-XBFIVEEMU0000011.pkg"
$ExpectedSha256 = "2a66ca0c11a9476ee56673c99bc227ee3747129c727be0879cbc28d817de269f"
$Source = "C:\XboxFive\research\XboxFive_Emulator\build\ps4\package_xboxfive_original_xbox\$ExpectedName"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$DestDir = Join-Path $RepoRoot "release-assets"
$Destination = Join-Path $DestDir $ExpectedName

if (!(Test-Path -LiteralPath $Source)) {
    throw "No encuentro el PKG 00.36 en: $Source"
}

$Actual = (Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash.ToLowerInvariant()
if ($Actual -ne $ExpectedSha256) {
    throw "SHA-256 no coincide. Esperado: $ExpectedSha256 Actual: $Actual. No copio el archivo."
}

New-Item -ItemType Directory -Path $DestDir -Force | Out-Null
Copy-Item -LiteralPath $Source -Destination $Destination -Force
$Copied = (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash.ToLowerInvariant()
if ($Copied -ne $ExpectedSha256) {
    Remove-Item -LiteralPath $Destination -Force -ErrorAction SilentlyContinue
    throw "La copia no superó la verificación SHA-256."
}

$HashFile = "$Destination.sha256.txt"
@"
$ExpectedSha256  $ExpectedName
"@ | Set-Content -LiteralPath $HashFile -Encoding ASCII

Write-Host "PKG COPIADO Y VERIFICADO" -ForegroundColor Green
Write-Host $Destination
Write-Host "SHA256: $Copied"
Write-Host "Sube este archivo como asset de GitHub Release xboxfive-00.36. No lo añadas al historial normal de Git."
