# Shows whether the Cyber Buddy server is running. Double-click check_server.bat.
$port = 8000
Write-Host ""
$listening = Get-NetTCPConnection -LocalPort $port -State Listen -ErrorAction SilentlyContinue
$healthy = $false
try {
    $r = Invoke-WebRequest -UseBasicParsing -TimeoutSec 3 "http://127.0.0.1:$port/health"
    $healthy = ($r.StatusCode -eq 200)
} catch {}

if ($listening -and $healthy) {
    Write-Host "  SERVER: RUNNING" -ForegroundColor Green
} elseif ($listening) {
    Write-Host "  SERVER: something is using port $port but not answering like Cyber Buddy" -ForegroundColor Yellow
} else {
    Write-Host "  SERVER: NOT RUNNING  (double-click start_server.bat)" -ForegroundColor Red
}

$wifi = Get-NetConnectionProfile -ErrorAction SilentlyContinue | Where-Object { $_.InterfaceAlias -like '*Wi-Fi*' } | Select-Object -First 1
if ($wifi) {
    $ip = (Get-NetIPAddress -InterfaceAlias $wifi.InterfaceAlias -AddressFamily IPv4 -ErrorAction SilentlyContinue | Select-Object -First 1).IPAddress
    Write-Host ("  Wi-Fi:  " + $wifi.Name + " (" + $wifi.NetworkCategory + ")")
    Write-Host ("  IP:     " + $ip)
    if ($wifi.NetworkCategory -eq 'Public') {
        Write-Host "  WARNING: network is Public, the ESP32 will be blocked." -ForegroundColor Yellow
    }
} else {
    Write-Host "  Wi-Fi:  not connected" -ForegroundColor Yellow
}
Write-Host ""
