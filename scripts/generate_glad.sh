#!/bin/bash
set -e

echo "============================================"
echo " GLAD OpenGL Loader Generator"
echo "============================================"
echo ""

if ! command -v python3 &> /dev/null; then
    echo "[ERROR] Python 3 not found. Please install Python 3.x"
    echo "  macOS:   brew install python3"
    echo "  Linux:   sudo apt install python3-pip"
    exit 1
fi

PYTHON="python3"

echo "[1/3] Installing glad Python package..."
$PYTHON -m pip install --quiet glad2

mkdir -p deps/glad/include
mkdir -p deps/glad/src

echo "[2/3] Generating GLAD for OpenGL 3.3 Core..."
$PYTHON -m glad --api="gl:core=3.3" --generator="c" --out-path="deps/glad" --reproducible

if [ $? -eq 0 ]; then
    echo ""
    echo "[SUCCESS] GLAD files generated in deps/glad/"
    echo "  Include: deps/glad/include/"
    echo "  Source:  deps/glad/src/glad.c"
else
    echo ""
    echo "[ERROR] GLAD generation failed."
    echo "Alternative: visit https://glad.dav1d.de/"
    echo "  Language: C/C++"
    echo "  Specification: OpenGL"
    echo "  API: gl=3.3 (Core)"
    echo "  Options: Generate a loader"
    echo "Then extract to deps/glad/"
    exit 1
fi
