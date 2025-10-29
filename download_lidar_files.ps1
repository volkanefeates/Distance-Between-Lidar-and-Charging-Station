# PowerShell script to download LIDAR TOML files
# Kullanim: .\download_lidar_files.ps1

$baseUrl = "http://abilgisayar.kocaeli.edu.tr"
$outputDir = ".\LidarProject\toml_files"

# Klasör yoksa oluştur
if (!(Test-Path $outputDir)) {
    New-Item -ItemType Directory -Path $outputDir | Out-Null
    Write-Host "Klasor olusturuldu: $outputDir" -ForegroundColor Green
}

# 1'den 5'e kadar dosyaları indir
for ($i = 1; $i -le 5; $i++) {
    $url = "$baseUrl/lidar$i.toml"
    $outputFile = "$outputDir\lidar$i.toml"
    
    Write-Host "`nIndiriliyor: $url" -ForegroundColor Cyan
    
    try {
        Invoke-WebRequest -Uri $url -OutFile $outputFile -TimeoutSec 30 -ErrorAction Stop
        Write-Host "Basarili: $outputFile kaydedildi" -ForegroundColor Green
    }
    catch {
        Write-Host "HATA: $url indirilemedi - $($_.Exception.Message)" -ForegroundColor Red
    }
}

Write-Host "`nIslem tamamlandi!" -ForegroundColor Yellow
Write-Host "Indirilen dosyalar: $outputDir" -ForegroundColor Yellow
