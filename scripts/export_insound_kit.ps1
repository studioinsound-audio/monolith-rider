param(
    [Parameter(Mandatory = $true)]
    [string]$TargetDir,

    [ValidateSet("MONOLITH", "MAGMA", "BASALT", "AETHER")]
    [string]$Line = "MONOLITH"
)

$ErrorActionPreference = "Stop"

$kitRoot = Split-Path -Parent $PSScriptRoot
$resolvedTarget = [System.IO.Path]::GetFullPath($TargetDir)

if ($resolvedTarget.TrimEnd('\', '/') -ieq $kitRoot.TrimEnd('\', '/')) {
    Write-Error "TargetDir nao pode ser a propria pasta raiz ($kitRoot)."
    exit 1
}

New-Item -ItemType Directory -Force -Path $resolvedTarget | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $resolvedTarget "libs") | Out-Null

# Copia apenas a identidade visual e engenharia compartilhada da InSound audio
$singleFiles = @("AGENTS.md", "logo.svg", ".gitignore", "NEW_PLUGIN_GUIDE.md")
foreach ($file in $singleFiles) {
    $src = Join-Path $kitRoot $file
    if (Test-Path -LiteralPath $src) {
        Copy-Item -LiteralPath $src -Destination (Join-Path $resolvedTarget $file) -Force
    }
}

$uiSrc = Join-Path $kitRoot "libs\obelisk_ui"
$uiDest = Join-Path $resolvedTarget "libs\obelisk_ui"
if (Test-Path -LiteralPath $uiDest) {
    Remove-Item -LiteralPath $uiDest -Recurse -Force
}
Copy-Item -LiteralPath $uiSrc -Destination $uiDest -Recurse -Force

$juceRootCandidate = Join-Path $kitRoot "third_party\JUCE"
$juceMonolithCandidate = Join-Path $kitRoot "MONOLITH\VocalRider\third_party\JUCE"
$jucePathHint = if (Test-Path -LiteralPath $juceRootCandidate) {
    $juceRootCandidate
} elseif (Test-Path -LiteralPath $juceMonolithCandidate) {
    $juceMonolithCandidate
} else {
    Join-Path $kitRoot "third_party\JUCE"
}

Write-Host ""
Write-Host "Kit InSound audio copiado com sucesso para: $resolvedTarget" -ForegroundColor Green
Write-Host "Linha selecionada: $Line" -ForegroundColor Yellow
Write-Host ""
Write-Host "Proximos passos:" -ForegroundColor Cyan
Write-Host "1. Abra a pasta '$resolvedTarget' no Antigravity em uma NOVA conversa."
Write-Host "2. Peca para criar o novo plugin da linha $Line seguindo o AGENTS.md e a paleta em libs/obelisk_ui/."
Write-Host "3. (Opcional para compilar no Windows) Crie um atalho para o JUCE local para nao duplicar 100 MB:"
Write-Host "   New-Item -ItemType Directory -Force '$resolvedTarget\third_party' | Out-Null"
Write-Host "   cmd /c mklink /J '$resolvedTarget\third_party\JUCE' '$jucePathHint'"
Write-Host ""
