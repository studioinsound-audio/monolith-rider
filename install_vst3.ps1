$ErrorActionPreference = "Stop"

$buildVst3 = Join-Path $PSScriptRoot "build\MonolithRider_artefacts\Release\VST3\MONOLITH RIDER.vst3"
$distVst3  = Join-Path $PSScriptRoot "dist\MONOLITH RIDER.vst3"
$sourceVst3 = if (Test-Path $buildVst3) { $buildVst3 } else { $distVst3 }
$destRoot   = "C:\Program Files\Common Files\VST3"
$destVst3   = Join-Path $destRoot "MONOLITH RIDER.vst3"

if (-not (Test-Path $sourceVst3)) {
    Write-Error "Build VST3 nao encontrado em $buildVst3 nem em $distVst3."
    exit 1
}

try {
    if (Test-Path $destVst3) {
        Remove-Item -Recurse -Force $destVst3
    }
    Copy-Item -Recurse -Force $sourceVst3 $destVst3
    Write-Host "Instalado com sucesso em: $destVst3" -ForegroundColor Green
    Write-Host "Abra ou re-escaneie os plugins no Ableton Live ou UA LUNA." -ForegroundColor Cyan
} catch {
    Write-Warning "Permissao de Administrador necessaria para copiar para $destRoot."
    Write-Host "Execute o PowerShell como Administrador e rode: .\install_vst3.ps1" -ForegroundColor Yellow
    exit 1
}
