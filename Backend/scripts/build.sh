# !/bin/bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT=$(realpath "${SCRIPT_DIR}/..")
BUILD_DIR="${PROJECT_ROOT}/build"
SRC_DIR="${PROJECT_ROOT}/src"

# Create / update versio.hpp file
VERSION_FILE="${SRC_DIR}/version.hpp"
VERSION=$(git describe --tags --always --dirty)
echo "#pragma once" > "$VERSION_FILE"
echo "constexpr const char *build = \"$VERSION\";" >> "$VERSION_FILE"
echo "Generated version.hpp with build version: $VERSION"


# Check if BUILD_DIR exists
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR" || exit
cmake "$PROJECT_ROOT" -G Ninja
ninja
