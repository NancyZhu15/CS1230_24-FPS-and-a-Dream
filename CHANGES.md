# Changes from the uploaded Realtime project

## Modified original files

- `CMakeLists.txt`
- `README.md`
- `resources/shaders/default.frag`
- `resources/shaders/default.vert`
- `src/camera.cpp`
- `src/camera.h`
- `src/main.cpp`
- `src/mainwindow.cpp`
- `src/mainwindow.h`
- `src/mesh.cpp`
- `src/mesh.h`
- `src/realtime.cpp`
- `src/realtime.h`
- `src/settings.h`
- `src/utils/sceneparser.h`

## New implementation files

- `resources/textures/brick_color.png`
- `resources/textures/brick_normal.png`
- `resources/textures/flat_normal.png`
- `resources/textures/pavement_color.png`
- `resources/textures/pavement_normal.png`
- `resources/textures/sign_color.png`
- `src/gearup/camerapath.cpp`
- `src/gearup/camerapath.h`
- `src/gearup/cityscene.cpp`
- `src/gearup/cityscene.h`
- `src/gearup/textures.cpp`
- `src/gearup/textures.h`
- `src/gearup/vertexdata.h`
- `tools/make_textures.py`

## Reused unchanged

All eight files in `src/shapes/`, the original scene traversal/parser implementation (`sceneparser.cpp`), the scene reader, `scenedata.h`, `settings.cpp`, `shaderloader.h`, and the aspect-ratio widget are byte-for-byte unchanged. Existing scene assets and bundled GLM/GLEW sources are retained. `sceneparser.h` gains the additional per-shape material fields; its parser interface is retained.

Mesh upload still draws one shared GPU mesh per primitive type; it appends UV/tangent information instead of changing the old generators. Realtime still uploads the same light types and uses the original camera matrices and free movement. The original Phong fragment code is extended around its existing lighting calculation.

## Other small changes

- The CMake project/executable is named `projects_gearup`; new sources and textures are added, and Linux explicitly links OpenGL.
- The default scene is the city, and the default far plane is 100 so it is visible.
- The old unused Extra Credit controls are replaced with actual feature controls in a scrollable sidebar.
- The original screenshot helper now preserves its framebuffer/packing state, correctly handles arbitrary RGB row widths, and cleans up after an incomplete framebuffer.
- The default OpenGL format is set before constructing QApplication, and an optional viewport test-capture command is added.
- Old build caches, compiled executables, editor settings, and Git history are not included in this new copy.

## Tests and documentation

`README.md`, `submission-gearup.md`, `tests/TEST_RESULTS.md`, CPU tests, optional headless GPU checks, and sixteen rendered evidence images are included. The full Qt application still needs a local Qt Creator build and interactive check.
