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

if ! command -v cpack >/dev/null 2>&1; then
    echo "cpack is required. Install the complete CMake package first." >&2
    exit 1
fi

mkdir -p "${build_dir}" "${output_dir}"

# Use the pre-3.13 CMake invocation as JetPack 4 / Ubuntu 18 ships CMake 3.10.
pushd "${build_dir}" >/dev/null
cmake "${project_dir}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DROBOT_HRI_WITH_MQTT=ON
cmake --build . -- -j"${build_jobs}"
cpack -B "${output_dir}"
popd >/dev/null

echo
echo "Ubuntu release artifacts:"
find "${output_dir}" -maxdepth 1 -type f \( -name '*.deb' -o -name '*.tar.gz' \) -print
