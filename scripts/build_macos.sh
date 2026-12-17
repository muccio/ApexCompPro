#!/usr/bin/env bash
set -euo pipefail

# Build Universal Binary (Apple Silicon arm64 + Intel x86_64) VST3 + AU + Standalone on macOS
BUILD_DIR="build-macos"
cmake -B "${BUILD_DIR}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="11.0"

cmake --build "${BUILD_DIR}" --config Release --parallel

echo ""
echo "=== Build Complete ==="
echo "VST3: ${BUILD_DIR}/ApexCompPro_artefacts/Release/VST3/ApexComp Pro.vst3"
echo "AU:   ${BUILD_DIR}/ApexCompPro_artefacts/Release/AU/ApexComp Pro.component"
echo "App:  ${BUILD_DIR}/ApexCompPro_artefacts/Release/Standalone/ApexComp Pro.app"
echo ""
echo "To install locally on macOS:"
echo "  cp -R \"${BUILD_DIR}/ApexCompPro_artefacts/Release/VST3/ApexComp Pro.vst3\" ~/Library/Audio/Plug-Ins/VST3/"
echo "  cp -R \"${BUILD_DIR}/ApexCompPro_artefacts/Release/AU/ApexComp Pro.component\" ~/Library/Audio/Plug-Ins/Components/"
