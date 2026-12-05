#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "$0")/.." && pwd)"
test_dir="$(mktemp -d)"
trap 'rm -rf "$test_dir"' EXIT
cd "$project_dir"
"${CXX:-c++}" -std=c++20 -I. -Isrc tests/export_scene.cpp src/gearup/camerapath.cpp src/gearup/cityscene.cpp src/camera.cpp src/shapes/Cube.cpp -o "$test_dir/export_scene"
python3 tests/headless_gpu.py "$test_dir/export_scene" "${1:-tests/evidence}"
