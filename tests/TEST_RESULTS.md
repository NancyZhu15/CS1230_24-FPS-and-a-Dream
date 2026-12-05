# Verification results

## CPU checks — passed

Compiled with GCC 14 using the bundled GLM headers and the actual Cube, Camera, CameraPath, and city scene implementations. No Qt stubs or replacement math code were used.

```text
PASS: spline loop/reverse/speed/degeneracy, cube uv frames, scaled transforms, city data, camera poses
```

Coverage:

- Empty, short, and zero-length camera paths return finite results.
- Loop positions and travel directions match across the boundary.
- Negative phases wrap to the corresponding forward phases.
- Sampled arc-length step variation is below the test's 6% bound.
- All cube face UVs are in range and tangent frames have the correct handedness.
- Rotated, nonuniformly scaled, and mirrored tangent frames remain perpendicular to their normals.
- Expanded vertex data preserves the original number of vertices.
- Invalid position/normal data is rejected.
- City transforms are invertible, all eight signs are present, and lights fit the existing eight-light shader.
- The street camera remains outside scene boxes at 1,001 sampled phases.
- Camera view and inverse-view matrices agree over the route; vertical and zero-direction look cases stay finite.

Run again without Qt:

```sh
bash tests/run_cpu_tests.sh
```

The compiler reports one pre-existing unused-parameter warning in `Cube::makeFace` when `-Wall -Wextra` is enabled. That original shape file is unchanged.

## Shader/GPU checks — passed

Rendered the exact project vertex and fragment shaders with geometry, material data, camera matrices, and lights exported from the actual C++ scene builder and Cube generator. Used a Linux headless EGL context with Mesa software OpenGL; this is not a run of the Qt GUI.

```json
{
  "shader_compile_link": "pass",
  "gl_errors": 0,
  "normal_on_off_mean_difference": 1.1867886766975309,
  "flat_vs_off_max_difference": 0,
  "zero_vs_off_max_difference": 0,
  "scroll_wrap_max_difference": 0,
  "renderer": "llvmpipe (LLVM 19.1.7, 256 bits)",
  "capture_method": "headless EGL, original shaders, exported original C++ scene"
}
```

Pixel differences are measured on 8-bit RGB channels. Zero means identical images. The enabled normal map changes lighting; a flat map and zero strength both reproduce the disabled baseline exactly. At one complete material-sign texture period, the advertisement reproduces the starting image exactly. Reverse scrolling also produced a distinct image. All sixteen renders completed without a reported OpenGL error.

Evidence files are in `tests/evidence/`. `headless_gpu.py` is optional; it requires NumPy, Pillow, system EGL/OpenGL, and a C++ compiler. Run on a suitable Linux host:

```sh
bash tests/run_headless_gpu.sh
```

## Checks still needed on the target machine

Qt 6 development headers, CMake, and Qt build tools were not available in this execution environment. The full application has **not** been compiled or launched here. Shader compilation/rendering and the CPU component tests do not substitute for a Qt application build.

Before submitting:

1. Open `CMakeLists.txt` with the same Qt 6 desktop kit used for Realtime; configure and build in a fresh directory.
2. Run the city and material test scenes; check controls, resizing, pause/resume, forward/reverse playback, and free camera movement.
3. Use the app's `--capture-tests` mode to produce the Qt viewport images described in `submission-gearup.md`.
4. Inspect the images and use the official Project 6 submission template if its required fields differ.

There are no claims here of a measured interactive frame rate or of manual Qt UI verification.
