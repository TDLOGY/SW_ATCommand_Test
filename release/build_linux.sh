#!/usr/bin/env bash
set -euo pipefail

VERSION="${VERSION:-2.0.0}"
BUILD_TYPE="${BUILD_TYPE:-Release}"
SKIP_TESTS="${SKIP_TESTS:-0}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="${SRC_DIR:-$(cd "${SCRIPT_DIR}/.." && pwd)}"

if [[ -z "${OUT_DIR:-}" ]]; then
    if [[ -d "/out" ]]; then
        OUT_DIR="/out"
    else
        OUT_DIR="${SRC_DIR}/dist"
    fi
fi

if [[ -z "${BUILD_DIR:-}" ]]; then
    if [[ "${IN_DOCKER:-0}" == "1" ]]; then
        BUILD_DIR="/tmp/atcommandtest-linux-build"
    else
        BUILD_DIR="${SRC_DIR}/build/linux-gcc"
    fi
fi

echo "==> Building AT Command Test v${VERSION} for Linux x86_64"
echo "    SRC_DIR   = ${SRC_DIR}"
echo "    BUILD_DIR = ${BUILD_DIR}"
echo "    OUT_DIR   = ${OUT_DIR}"

cmake -S "${SRC_DIR}" -B "${BUILD_DIR}" -G Ninja \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DAT_BUILD_GUI=ON \
    -DAT_BUILD_TESTS=ON

cmake --build "${BUILD_DIR}"

if [[ "${SKIP_TESTS}" != "1" ]]; then
    ctest --test-dir "${BUILD_DIR}" --output-on-failure
fi

mkdir -p "${OUT_DIR}"
STAGE_NAME="ATCommandTest-v${VERSION}-linux-x86_64"
STAGE_DIR="/tmp/${STAGE_NAME}"
rm -rf "${STAGE_DIR}"
mkdir -p "${STAGE_DIR}/scripts" "${STAGE_DIR}/assets"

cp "${BUILD_DIR}/AT_Command_Test" "${STAGE_DIR}/AT_Command_Test"
if [[ "${BUILD_TYPE}" == "Release" || "${BUILD_TYPE}" == "MinSizeRel" ]]; then
    if command -v strip >/dev/null 2>&1; then
        strip --strip-all "${STAGE_DIR}/AT_Command_Test" || true
    fi
fi
chmod +x "${STAGE_DIR}/AT_Command_Test"

cp -r "${SRC_DIR}/scripts/"*.yaml "${STAGE_DIR}/scripts/"
cp "${SRC_DIR}/assets/LOGO_TD.ico" "${STAGE_DIR}/assets/LOGO_TD.ico"
cp "${SRC_DIR}/README.md" "${STAGE_DIR}/README.md"
cp "${SRC_DIR}/GUIDELINE.md" "${STAGE_DIR}/GUIDELINE.md"

cat > "${STAGE_DIR}/run.sh" << 'EOF'
#!/usr/bin/env bash
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if command -v ldconfig >/dev/null 2>&1 && ! ldconfig -p | grep -q "libSDL2-2.0.so.0"; then
    echo "Missing runtime library libSDL2-2.0.so.0"
    echo "Install it with: sudo apt install libsdl2-2.0-0 libgl1"
    exit 1
fi
exec "${DIR}/AT_Command_Test" "$@"
EOF
chmod +x "${STAGE_DIR}/run.sh"

cat > "${STAGE_DIR}/at_command_test.desktop" << EOF
[Desktop Entry]
Type=Application
Name=AT Command Test
Comment=Cellular modem AT command and automated testing tool
Exec=bash -c 'cd "\$(dirname "%k")" && ./run.sh'
Icon=utilities-terminal
Terminal=false
Categories=Development;Utility;
EOF

ARCHIVE="${OUT_DIR}/${STAGE_NAME}.tar.gz"
rm -f "${ARCHIVE}"
tar -C "/tmp" -czf "${ARCHIVE}" "${STAGE_NAME}"
rm -rf "${STAGE_DIR}"

echo "==> Packaged Linux release: ${ARCHIVE}"
if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "${ARCHIVE}"
fi
