$ErrorActionPreference = "Stop"

# Build Windows x64 VST3 + Standalone using Visual Studio 2022 / MSVC
$BuildDir = "build-windows"
cmake -B $BuildDir -G "Visual Studio 17 2022" -A x64
cmake --build $BuildDir --config Release --parallel

Write-Host ""
Write-Host "=== Build Complete ==="
Write-Host "VST3: $BuildDir\ApexCompPro_artefacts\Release\VST3\ApexComp Pro.vst3"
Write-Host "App:  $BuildDir\ApexCompPro_artefacts\Release\Standalone\ApexComp Pro.exe"
Write-Host ""
Write-Host "To install VST3 on Windows (run as Administrator):"
Write-Host "  Copy-Item -Recurse -Force `"$BuildDir\ApexCompPro_artefacts\Release\VST3\ApexComp Pro.vst3`" `"C:\Program Files\Common Files\VST3\`""
