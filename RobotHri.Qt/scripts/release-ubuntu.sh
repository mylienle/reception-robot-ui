#!/usr/bin/env bash
# Build Ubuntu release packages for the Qt/C++ application.
# Run this script on the Ubuntu target architecture (amd64 or arm64).
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd "${script_dir}/.." && pwd)"
repository_dir="$(cd "${project_dir}/.." && pwd)"
build_dir="${BUILD_DIR:-${project_dir}/build-ubuntu-release}"
output_dir="${OUTPUT_DIR:-${repository_dir}/artifacts/qt-ubuntu-$(dpkg --print-architecture)}"
build_jobs="${BUILD_JOBS:-2}"

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake is required. Install the Ubuntu build dependencies first." >&2
    exit 1
fi

if ! command -v dpkg-deb >/dev/null 2>&1; then
    echo "dpkg-deb is required to create the .deb package. Run this on Ubuntu/Debian." >&2
    exit 1
fi

if ! command -v tar >/dev/null 2>&1; then
    echo "tar is required to create the portable archive." >&2
    exit 1
fi

mkdir -p "${build_dir}" "${output_dir}"

# Use the pre-3.13 CMake invocation as JetPack 4 / Ubuntu 18 ships CMake 3.10.
pushd "${build_dir}" >/dev/null
cmake "${project_dir}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DROBOT_HRI_WITH_MQTT=ON
cmake --build . -- -j"${build_jobs}"
popd >/dev/null

version="$(sed -nE 's/^project\(RobotHriQt VERSION ([^ )]+).*/\1/p' "${project_dir}/CMakeLists.txt" | head -n 1)"
version="${version:-0.1.0}"
architecture="$(dpkg --print-architecture)"
package_root="$(mktemp -d)"
deb_path="${output_dir}/robot-hri-qt_${version}_${architecture}.deb"
archive_path="${output_dir}/robot-hri-qt-${version}-Linux-${architecture}.tar.gz"

cleanup() {
    rm -rf "${package_root}"
}
trap cleanup EXIT

if grep -q 'Qt5Core_DIR:' "${build_dir}/CMakeCache.txt"; then
    runtime_dependencies="libqt5core5a, libqt5gui5, libqt5network5, libqt5qml5, libqt5quick5, libqt5quickcontrols2-5, qml-module-qtquick2, qml-module-qtquick-controls2, qml-module-qtquick-layouts, qml-module-qtquick-window2"
    mqtt_package="libqt5mqtt5"
    tts_package="libqt5texttospeech5"
else
    runtime_dependencies="libqt6core6, libqt6gui6, libqt6network6, libqt6qml6, libqt6quick6, libqt6quickcontrols2-6, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-window"
    mqtt_package="libqt6mqtt6"
    tts_package="libqt6texttospeech6"
fi

if grep -R -q 'ROBOT_HRI_HAS_QT_MQTT=1' "${build_dir}/CMakeFiles"; then
    runtime_dependencies+=", ${mqtt_package}"
fi
if grep -R -q 'ROBOT_HRI_HAS_TTS=1' "${build_dir}/CMakeFiles"; then
    runtime_dependencies+=", ${tts_package}"
fi

install -Dm755 "${build_dir}/RobotHriQt" "${package_root}/usr/bin/RobotHriQt"
install -Dm644 "${project_dir}/packaging/robot-hri-qt.desktop" \
    "${package_root}/usr/share/applications/robot-hri-qt.desktop"

installed_size="$(du -sk "${package_root}/usr" | awk '{print $1}')"
mkdir -p "${package_root}/DEBIAN"
cat > "${package_root}/DEBIAN/control" <<EOF
Package: robot-hri-qt
Version: ${version}
Section: utils
Priority: optional
Architecture: ${architecture}
Depends: ${runtime_dependencies}
Installed-Size: ${installed_size}
Maintainer: Robot HRI Team
Description: AIko Robot HRI Qt application
 Robot human-machine interface for reception, navigation and delivery.
EOF

dpkg-deb --build "${package_root}" "${deb_path}"
tar -C "${package_root}" -czf "${archive_path}" .

echo
echo "Ubuntu release artifacts:"
find "${output_dir}" -maxdepth 1 -type f \( -name '*.deb' -o -name '*.tar.gz' \) -print
