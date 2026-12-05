# Project 6: Final Project Gear Up

The project handout can be found [here](https://cs1230.graphics/projects/final/gear-up/).

## Features Implemented

| Feature | Points |
| --- | ---: |
| Normal mapping | 40 |
| Scrolling textures | 20 |
| Camera paths | 40 |
| **Total** | **100** |


### Normal Mapping

| Test | Instructions | Expected Output |
| --- | --- | --- |
| Disabled | Uncheck Normal Mapping | Brick colors remain, but the bumpy lighting disappears |
| Enabled | Enable Normal Mapping with strength 1 | Brick edges and pavement show additional surface lighting detail |
| Zero strength | Keep mapping enabled and set strength to 0 | Looks like normal mapping is disabled |
| Different strengths | Compare 0.5, 1, and 2 | Higher strength exaggerates the effect |
| Rotated/scaled wall | Inspect the right wall | Surface detail follows the transformed wall |

#### Existing Output: Mapping Off

<img width="1892" height="1428" alt="image" src="https://github.com/user-attachments/assets/be33f6e9-56f8-45e5-b96a-5963ef9b72ed" />


#### Existing Output: Mapping On

<img width="1900" height="1424" alt="image" src="https://github.com/user-attachments/assets/02b7f30e-2f1c-4850-9981-ea247c99ee77" />


#### Existing Output: Zero Strength

<img width="2500" height="1542" alt="image" src="https://github.com/user-attachments/assets/c05e665e-99d1-45d5-baff-72d76232e8d6" />


#### Existing Output: Stronger Mapping
<img width="2500" height="1616" alt="image" src="https://github.com/user-attachments/assets/d96c1914-c2c5-4892-8aa7-c1ce40edc86b" />


<img width="2538" height="1652" alt="image" src="https://github.com/user-attachments/assets/1794cfa5-2962-4e00-891c-3becac939b3c" />


### Scrolling Textures

| Test | Instructions | Expected Output |
| --- | --- | --- |
| Horizontal sign | Enable scrolling at speed 1 with the vertical override off | The wide advertisement moves horizontally |
| Vertical sign | View a tall city sign with its default velocity | The portrait cat advertisement moves vertically |
| Pause/resume | Toggle Scrolling textures off and on | Motion stops and resumes without resetting |
| Zero speed | Set speed to 0 | Image stays still |
| Reverse | Compare speed 1 with -1 | Motion reverses |
| Faster motion | Compare speed 1 with 2 | Speed 2 moves the image faster |
| Wrapping | Watch a complete repeat | The image wraps without an empty interval |

The material-test sign moves 0.1 repeats per animation second at speed 1. Its texture position after 10 seconds matches the starting position.

Testing the speed, reversal, horizontal, vertical, wrapping and scrolling

https://github.com/user-attachments/assets/765cd584-5bf0-4c86-adfa-925d5143ef39



### Camera Paths

| Test | Instructions | Expected Output |
| --- | --- | --- |
| Street sequence | Play from the beginning | Approaches, pauses, looks left/right, turns right, and continues along the street |
| Height | Watch the street tour | Camera stays at Y = 3 |
| Curved turn | Watch the right turn | Position follows the Bezier curve and the view follows its tangent |
| Straight section | Watch after the turn | Position and viewing direction continue along +X |
| Transitions | Inspect the joins between stages | No position jumps or sudden direction snaps |
| Pause/resume | Disable playback, then enable it without moving manually | Camera holds its pose and then continues |
| Speed | Compare 0.5, 1, and 2 | Same route at different playback speeds |
| Zero speed | Set speed to 0 | Camera holds its current pose |
| Reverse | Advance along the street route, then set speed to -1 | Progress rewinds toward the start |
| Restart | Restart during playback | Camera returns to the beginning |
| Endpoint | Let the street tour finish | Camera holds at the endpoint |
| Overhead route | Enable Use overhead loop and restart | Camera follows a closed route above the city |
| Free controls | Disable playback and use WASD/mouse | Original camera controls work |
| Resize | Resize the window | Projection aspect ratio updates |

#### Camera path auto output

https://github.com/user-attachments/assets/74fe18fe-4ebc-44e8-9a52-77030ea310da

#### Camera speed + reversal + overhead camera

https://github.com/user-attachments/assets/a8f0e193-3e83-4828-a6b2-2a91edd9034f

#### WASD + MOUSE MOVEMENT


https://github.com/user-attachments/assets/271ef7c9-5261-4e81-be7d-f3c03376176b



## Design Choices

- **Scene**
  - I reused the cube mesh for buildings, roads, windows, sidewalks, signs, and crosswalks. ( EVERY THING IS MADE OF CUBES CUBES)
  - `box()` adds each object's transformation, material, texture repeat, emission, and scrolling velocity.
  - The smaller material scene makes it easier to compare the effects.

- **Mesh and Normal Mapping**
  - I kept the shape generators unchanged.
  - `GearUp::texturedVertices()` adds cube UV coordinates, tangents, and bitangents afterward.
  - Each uploaded vertex has 14 floats: position, normal, UV, tangent, and bitangent.
  - Tangents use the model transform, while normals use its inverse transpose.
  - The fragment shader corrects the tangent frame after interpolation.
  - The sampled normal is converted from tangent space to world space before the existing Phong lighting calculations.
  - Strength 0 removes the sideways tilt and gives flat-surface lighting.

- **Textures**
  - `CityTextures` loads the PNG resources, creates mipmaps, and handles texture binding and cleanup.
  - Color textures use unit 0, and normal textures use unit 1.
  - The horizontal sign and vertical cat sign use separate images so the artwork fits each sign.

- **Scrolling**
  - The timer advances the animation using elapsed time.
  - Each sign's velocity produces a UV offset.
  - The shader adds that offset when sampling the image.
  - `GL_REPEAT` lets the image wrap around continuously.
  - The sign geometry does not move.

- **Camera**
  - The street tour uses cubic Bezier curves in `Realtime::updatePathCamera()`.
  - It pauses near the intersection to look left and right before turning.
  - During the turn, the view follows the curve's tangent.
  - After the turn, the camera moves and looks straight along the right-hand street.
  - Walking is faster while the glances remain slower.
  - Street progress clamps at the endpoints.
  - The overhead route uses the closed Catmull-Rom spline in `CameraPath`.
  - Its distance table helps reduce speed variation.
  - `Camera::setPose()` reuses the existing view-matrix calculations.

- **Realtime**
  - I reused the original lights, camera controls, scene parser, and shared meshes.
  - The render loop uploads each object's texture settings and scrolling offset before drawing.
  - `finish()` deletes the added textures while the OpenGL context is active.

## Automated Testing

The initial implementation passed the bundled CPU and shader tests.

| Check | Recorded Result |
| --- | --- |
| Original spline looping, reverse wrapping, and degenerate paths | Passed |
| Cube UV ranges and tangent-frame orientation | Passed |
| Camera view/inverse-view consistency | Passed |
| Vertex and fragment shader compilation/linking in headless OpenGL | Passed |
| Flat normal texture compared with mapping off | Maximum RGB channel difference 0 |
| Zero strength compared with mapping off | Maximum RGB channel difference 0 |
| Original sign at time 0 compared with time 10 | Maximum RGB channel difference 0 |

The test code is in:

- `tests/math_tests.cpp`
- `tests/export_scene.cpp`
- `tests/headless_gpu.py`

## Collaboration/References

I reused my Realtime implementation, including parsing, camera matrices, shape generators, Phong lighting, and mesh setup, along with course support code and work carried over from earlier labs.


## Known Bugs / Limitations

- Complete the local checks above before treating the latest version as fully verified.
- Normal mapping changes lighting, not the mesh silhouette or geometric depth. (ABYSS)
- The city is finite, and the street tour stops at its endpoint.
- Resuming playback after moving the free camera returns it to its stored route position.
- Negative street speed holds at the start if progress is already zero. Advance first to test reversing.
- The original headless camera images and street-clearance test do not cover the revised street tour.
- Bloom, fog, deferred lighting, and instancing are not claimed for this individual submission.

## Extra Credit

N/A. The selected features total 100 points.
