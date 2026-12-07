# Starts the Cyber Buddy backend so the ESP32 can reach it over Wi-Fi.
#
# Usage (from this folder):
#   .\start_server.ps1            normal start (use this for demos)
#   .\start_server.ps1 -Reload    restart automatically when main.py changes
# Or just double-click start_server.bat.

param(
    [switch]$Reload,
    [int]$Port = 8000
)

$ErrorActionPreference = 'Stop'
Set-Location -Path $PSScriptRoot

function Write-Ok($text)   { Write-Host "  [OK]   $text" -ForegroundColor Green }
function Write-Warn($text) { Write-Host "  [WARN] $text" -ForegroundColor Yellow }
function Write-Fail($text) { Write-Host "  [FAIL] $text" -ForegroundColor Red }

Write-Host ""
Write-Host "=== Cyber Buddy backend ===" -ForegroundColor Cyan

# ---- 1. .env with the API key and robot token (values are never printed) ----
if (-not (Test-Path '.env')) {
    Write-Fail ".env not found. Copy .env.example to .env and fill in your keys."
    exit 1
}
$envText = Get-Content '.env' -Raw
foreach ($name in 'OPENROUTER_API_KEY', 'ROBOT_TOKEN') {
    if ($envText -match "(?m)^$name=\S+") { Write-Ok "$name is set" }
    else { Write-Fail "$name is missing in .env"; exit 1 }
}

# ---- 2. Python virtual environment ----
$python = Join-Path $PSScriptRoot 'venv\Scripts\python.exe'
if (-not (Test-Path $python)) {
    Write-Warn "venv not found, creating it (first run only)..."
    python -m venv venv
    & $python -m pip install --quiet -r requirements.txt
}
Write-Ok "Python venv ready"

# ---- 3. Network: same Wi-Fi as the ESP32, and Private ----
$wifiProfile = Get-NetConnectionProfile -ErrorAction SilentlyContinue |
    Where-Object { $_.InterfaceAlias -like '*Wi-Fi*' } | Select-Object -First 1

if ($null -eq $wifiProfile) {
    Write-Warn "Wi-Fi is not connected. Connect to the same network as the ESP32 (your hotspot)."
}
else {
    Write-Ok ("Wi-Fi network: " + $wifiProfile.Name)
    if ($wifiProfile.NetworkCategory -eq 'Public') {
        Write-Warn "This network is set to PUBLIC, so Windows Firewall will block the ESP32."
        Write-Warn "If this is your own hotspot: Settings > Network & internet > Wi-Fi > (network) > Private."
    }
    else {
        Write-Ok ("Network profile: " + $wifiProfile.NetworkCategory)
    }

    $ip = (Get-NetIPAddress -InterfaceAlias $wifiProfile.InterfaceAlias -AddressFamily IPv4 -ErrorAction SilentlyContinue |
        Select-Object -First 1).IPAddress
    if ($ip) {
        Write-Ok "Laptop IP: $ip"
    }
}
Write-Ok ("Computer name: " + $env:COMPUTERNAME + "  (the ESP32 looks for " + $env:COMPUTERNAME + ".local)")

# ---- 4. Port free? ----
if (Get-NetTCPConnection -LocalPort $Port -State Listen -ErrorAction SilentlyContinue) {
    Write-Fail "Something is already using port $Port. Is the server already running in another window?"
    exit 1
}

# ---- 5. Start ----
Write-Host ""
if ($ip) {
    Write-Host "Phone test:  http://${ip}:$Port/health   (should show {""status"":""online""})" -ForegroundColor Cyan
}
Write-Host "Keep this window open during the demo. Press Ctrl+C to stop the server." -ForegroundColor Cyan
Write-Host ""

$uvicornArgs = @('-m', 'uvicorn', 'main:app', '--host', '0.0.0.0', '--port', "$Port")
if ($Reload) { $uvicornArgs += '--reload' }

& $python @uvicornArgs
