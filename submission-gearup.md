# Project 6: Neon City Gear Up

Add the course-required identifying information and transfer this content into the official submission template if needed.

## Features

| Feature | Points |
| --- | ---: |
| Normal mapping | 40 |
| Scrolling textures | 20 |
| Camera paths | 40 |
| Total | 100 |

## Base code

This extends the uploaded Project 5 Realtime implementation. The primitive generators, shared meshes, JSON scene reader/parser, light upload, Phong lighting, camera matrices, and free movement are reused. The layout is four simple buildings around an intersection. See `CHANGES.md` for specific edits.

## Normal mapping

The cube upload adds UV coordinates and tangent/bitangent directions to the original position/normal attributes. Each face has a consistent right-handed frame. Tangents use the model matrix; normals use its inverse transpose. The fragment shader re-orthogonalizes the tangent after interpolation, reconstructs the bitangent's orientation, decodes the sampled tangent-space normal, applies the strength control, and transforms it into world space before the existing Phong calculations.

The brick and pavement use separate normal textures. The flat texture encodes `(128,128,255)` and is decoded to exactly `(0,0,1)`. This is normal mapping using sampled normal textures, not a separate claim for height-based bump mapping. Normals were prepared as assets; the shader does not calculate height derivatives.

### Tests

Use **Material test scene** to keep camera and lighting fixed. The right wall is rotated and nonuniformly scaled, and the floor has a different orientation and normal map.

| Case | How to reproduce | Expected result | Included headless evidence |
| --- | --- | --- | --- |
| Baseline | Normal mapping off | Flat geometric surface lighting | `tests/evidence/normal_off.png` |
| Enabled | Mapping on, strength 1, flat map off | Brick edges and pavement details change the lighting | `tests/evidence/normal_on.png` |
| Flat texture | Flat normal map on | Matches the baseline | `tests/evidence/normal_flat.png` |
| Zero strength | Flat map off, strength 0 | Matches the baseline | `tests/evidence/normal_zero.png` |
| Strong effect | Strength 2 | Stronger detail without geometry changes | `tests/evidence/normal_strong.png` |

![Normal mapping off](tests/evidence/normal_off.png)
![Normal mapping on](tests/evidence/normal_on.png)

## Scrolling textures

Each sign has a texture velocity. The timer accumulates elapsed seconds, scaled by the scroll-speed control. This advances independently of camera movement and normal mapping. Before drawing, the CPU wraps the offset to `[0,1)` and uploads it to the shader. The fragment shader samples `uv * repeat + offset`. Textures use repeat wrapping and mipmaps. Pausing retains the current phase; setting speed to zero holds it; negative speed reverses it.

### Tests

Use the material scene and **Restart animation** for the common starting point. Its sign moves 0.1 repeats per second at speed 1. **Make all signs scroll vertically** changes its motion axis.

| Case | Expected result | Included headless evidence |
| --- | --- | --- |
| Time 0 | Initial advertisement alignment | `tests/evidence/scroll_t0.png` |
| Time 2.5 seconds | Shift by a quarter of a texture | `tests/evidence/scroll_t2_5.png` |
| Reverse phase -2.5 seconds | Shift in the opposite direction | `tests/evidence/scroll_reverse.png` |
| Time 10 seconds | Identical to time 0 after one full wrap | `tests/evidence/scroll_full_wrap.png` |
| Vertical mode at 2.5 seconds | Movement along V instead of U | `tests/evidence/scroll_vertical.png` |
| Pause / speed zero | Image remains fixed as time passes | Verify interactively; a single still cannot prove pausing |
| Resume | Continues without resetting to the beginning | Verify interactively |

The capture command sets exact phases rather than relying on wall-clock screenshot timing. For an interactive check, compare speeds -1, 0, 1, and 2.

## Camera paths

There are two closed Catmull–Rom splines: a street route through the intersection and a higher loop looking toward the city center. Indices wrap at the end. A cumulative distance table converts a travel fraction into a spline parameter, reducing speed variation between control points. Playback uses elapsed time, with a 30-second loop at speed 1. Negative speed reverses the route, zero holds it, and pausing hands control back to the original free camera. The street camera looks slightly ahead along the path; the overhead camera looks at the city. `Camera::setPose` updates the original view-matrix code and handles near-vertical look directions.

### Tests

| Case | Expected result | Evidence |
| --- | --- | --- |
| Four phases | Different views along the authored street route | `tests/evidence/path_0.png` through `path_3.png` |
| Overhead route | View from above, looking into the city | `tests/evidence/path_overhead.png` |
| Loop boundary | Matching endpoints and continuous direction | CPU spline tests |
| Reverse and negative phase | Same loop traversed backward, wrapping correctly | CPU tests; verify playback interactively |
| Speed 0 / 1 / 2 | Hold / 30-second loop / 15-second loop | Verify actual playback locally |
| Pause and free movement | Current pose retained, WASD/mouse usable | Verify interactively |
| Reset | Original camera pose restored | Verify interactively |
| Window resize | Correct aspect ratio maintained | Existing camera viewport code; verify locally |
| Empty, short, repeated path points | Finite fallback instead of division by zero | CPU tests |
| Street clearance | Sampled camera positions stay outside scene boxes | CPU tests, 1,001 samples |

![City starting view](tests/evidence/city_free_camera.png)
![Overhead path](tests/evidence/path_overhead.png)

## Validation status

The C++ math tests passed, and the actual shaders compiled, linked, and rendered under software OpenGL with no reported GL errors. See `tests/TEST_RESULTS.md` for measured comparisons. These headless images validate shader behavior and C++ scene data; they do not establish that the Qt interface has been built or manually exercised. Build and run in Qt Creator and perform the interactive checks above before submission.

## References

- https://cs1230.graphics/projects/final/gear-up/
- https://cs1230.graphics/projects/final/final-features/
- https://learnopengl.com/Advanced-Lighting/Normal-Mapping
- Reused course support code and uploaded Project 5 implementation; bundled GLM and GLEW.

## Limitations

Normal mapping only affects lighting. Cube UVs are used for the demo's mapped surfaces; the other primitive classes keep their original untextured behavior. The city layout and emission are supporting work, not extra feature-point claims. Paths are authored, not generated by collision avoidance. Uploaded JSON scenes retain plain Realtime materials and do not use the city route. Bloom and fog are left to group integration.
