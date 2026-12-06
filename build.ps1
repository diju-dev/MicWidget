# Сборка MicWidget с помощью MinGW-w64 (WinLibs).
# Запуск:  .\build.ps1            -> build\mic_widget.exe
#          .\build.ps1 -Run       -> собрать, закрыть запущенный виджет и запустить новый
param([switch]$Run)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

# Подхватить PATH, если WinLibs поставили после открытия терминала
if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    $env:Path = [Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
                [Environment]::GetEnvironmentVariable('Path', 'User')
}
if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    throw 'g++ не найден. Установите: winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e'
}

New-Item -ItemType Directory -Force build | Out-Null

# Запущенный exe заблокирован для записи — при -Run закрываем виджет до сборки
if ($Run) {
    Get-Process mic_widget -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq (Join-Path $PSScriptRoot 'build\mic_widget.exe') } |
        Stop-Process -Force
    Start-Sleep -Milliseconds 300
}

# Ресурсы (иконка, манифест, версия). .rc в UTF-8 -> кодовая страница 65001
windres -c 65001 -O coff mic_widget.rc -o build\mic_widget.res
if ($LASTEXITCODE) { throw 'windres завершился с ошибкой' }

# GCC сам подкладывает стандартный манифест (default-manifest.o), и в exe оказывается два.
# Подменяем его пустым объектом через -B, чтобы остался только наш mic_widget.manifest.
New-Item -ItemType Directory -Force build\nm | Out-Null
if (-not (Test-Path build\nm\default-manifest.o)) {
    Set-Content build\nm\empty.c ''
    gcc -c build\nm\empty.c -o build\nm\default-manifest.o
    if ($LASTEXITCODE) { throw 'не удалось создать пустой default-manifest.o' }
}

$flags = @(
    '-B', 'build/nm/',
    '-std=c++17', '-O2', '-s', '-Wall',
    '-municode', '-mwindows',
    '-fno-exceptions', '-fno-rtti',
    '-static', '-static-libgcc', '-static-libstdc++'
)
$libs = @('-lole32', '-luser32', '-lgdi32', '-ladvapi32')

g++ @flags mic_widget.cpp build\mic_widget.res -o build\mic_widget.exe @libs
if ($LASTEXITCODE) { throw 'g++ завершился с ошибкой' }

$size = [math]::Round((Get-Item build\mic_widget.exe).Length / 1KB)
Write-Host "OK: build\mic_widget.exe ($size KB)"

if ($Run) {
    Get-Process mic_widget -ErrorAction SilentlyContinue | Stop-Process -Force   # другая копия, если была
    Start-Sleep -Milliseconds 300
    Start-Process (Resolve-Path build\mic_widget.exe)
    Write-Host 'Виджет перезапущен из build\'
}
