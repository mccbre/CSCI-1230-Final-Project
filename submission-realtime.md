## Project 5: Realtime

The project handout can be found [here](https://cs1230.graphics/projects/realtime/1).

### Output Comparison

Run the program, open the specified `.json` file and follow the instructions to set the parameters.

If the output you are generating is an image, save the image with the specified file name using the "Save Image" button in the UI. Be sure to follow the instructions in the left column to set the file name. Once you save the images, they will appear in the table below.

If the output you are generating is a video, reference the [Screen Recording Guide](https://cs1230.graphics/docs/screen-recording) to capture a video of the specified interaction. Once you've recorded everything, navigate to this template file in Github, click edit, and either select or drag-and-drop each of your videos into the correct location. This will upload them to GitHub (but not include them in the repo) and automatically embed them into this Markdown file by providing a link. Make sure to double-check that they all show up properly in the preview.

We're **not** looking for your video to **exactly** match the expected output (i.e. draw the exact same shape). Just make sure to follow the instructions and verify that the recording fully demonstrates the functionality of that part of your project.

> [!NOTE]
> There may be issues with the image saving functionality, and the images may not save the exact same way as the expected outputs. This is acceptable, as long as your output demonstrates correct functionality.

|                                           File/Method To Produce Output                                            |                                                     Expected Output                                                     |                                                                     Your Output                                                                     |
| :----------------------------------------------------------------------------------------------------------------: | :---------------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------------------------------------------: |
|                Input: `unit_cone.json`<br/>Output: `unit_cone.png`<br/>Parameters: (5, 5, 0.1, 100)                |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cone.png)      |            ![Place unit_cone.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cone.png)            |
|            Input: `unit_cone_cap.json`<br/>Output: `unit_cone_cap.png`<br/>Parameters: (5, 5, 0.1, 100)            |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cone_cap.png)    |        ![Place unit_cone_cap.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cone_cap.png)        |
|               Input: `unit_cube.json`<br/>Output: `unit_cube.png`<br/> Parameters: (5, 5, 0.1, 100)                |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cube.png)      |            ![Place unit_cube.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cube.png)            |
|            Input: `unit_cylinder.json`<br/>Output: `unit_cylinder.png`<br/>Parameters: (5, 5, 0.1, 100)            |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cylinder.png)    |        ![Place unit_cylinder.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cylinder.png)        |
|              Input: `unit_sphere.json`<br/>Output: `unit_sphere.png`<br/>Parameters: (5, 5, 0.1, 100)              |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_sphere.png)     |          ![Place unit_sphere.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_sphere.png)          |
|          Input: `unit_cone.json`<br/>Output: `unit_cone_min.png`<br/>Parameters: (**1**, **3**, 0.1, 100)          |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cone_min.png)      |        ![Place unit_cone_min.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cone_min.png)        |
|      Input: `unit_cone_cap.json`<br/>Output: `unit_cone_cap_min.png`<br/>Parameters: (**1**, **3**, 0.1, 100)      |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cone_cap_min.png)    |    ![Place unit_cone_cap_min.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cone_cap_min.png)    |
|          Input: `unit_cube.json`<br/>Output: `unit_cube_min.png`<br/>Parameters: (**1**, **1**, 0.1, 100)          |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cube_min.png)      |        ![Place unit_cube_min.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cube_min.png)        |
|      Input: `unit_cylinder.json`<br/>Output: `unit_cylinder_min.png`<br/>Parameters: (**1**, **3**, 0.1, 100)      |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_cylinder_min.png)    |    ![Place unit_cylinder_min.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_cylinder_min.png)    |
|        Input: `unit_sphere.json`<br/>Output: `unit_sphere_min.png`<br/>Parameters: (**2**, **3**, 0.1, 100)        |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/unit_sphere_min.png)     |      ![Place unit_sphere_min.png in student_outputs/realtime/required folder](student_outputs/realtime/required/unit_sphere_min.png)      |
|           Input: `parse_matrix.json`<br/>Output: `parse_matrix.png`<br/>Parameters: (**3**, 5, 0.1, 100)           |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/parse_matrix.png)     |         ![Place parse_matrix.png in student_outputs/realtime/required folder](student_outputs/realtime/required/parse_matrix.png)         |
|            Input: `ambient_total.json`<br/>Output: `ambient_total.png`<br/>Parameters: (5, 5, 0.1, 100)            |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/ambient_total.png)    |        ![Place ambient_total.png in student_outputs/realtime/required folder](student_outputs/realtime/required/ambient_total.png)        |
|            Input: `diffuse_total.json`<br/>Output: `diffuse_total.png`<br/>Parameters: (5, 5, 0.1, 100)            |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/diffuse_total.png)    |        ![Place diffuse_total.png in student_outputs/realtime/required folder](student_outputs/realtime/required/diffuse_total.png)        |
|           Input: `specular_total.json`<br/>Output: `specular_total.png`<br/>Parameters: (5, 5, 0.1, 100)           |   ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/specular_total.png)    |       ![Place specular_total.png in student_outputs/realtime/required folder](student_outputs/realtime/required/specular_total.png)       |
|              Input: `phong_total.json`<br/>Output: `phong_total.png`<br/>Parameters: (5, 5, 0.1, 100)              |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/phong_total.png)     |          ![Place phong_total.png in student_outputs/realtime/required folder](student_outputs/realtime/required/phong_total.png)          |
|      Input: `directional_light_1.json`<br/>Output: `directional_light_1.png`<br/>Parameters: (5, 5, 0.1, 100)      | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/directional_light_1.png) |  ![Place directional_light_1.png in student_outputs/realtime/required folder](student_outputs/realtime/required/directional_light_1.png)  |
| Input: `directional_light_2.json`<br/>Output: `directional_light_2.png`<br/>Parameters: (**10**, **10**, 0.1, 100) | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/directional_light_2.png) |  ![Place directional_light_2.png in student_outputs/realtime/required folder](student_outputs/realtime/required/directional_light_2.png)  |
|      Input: `phong_total.json`<br/>Output: `phong_total_near_far.png`<br/>Parameters: (5, 5, **9.5**, **12**)      | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/phong_total_near_far.png) | ![Place phong_total_near_far.png in student_outputs/realtime/required folder](student_outputs/realtime/required/phong_total_near_far.png) |
|      Input: `directional_light_1.json`<br/>Output: `directional_light_1_near_far.png`<br/>Parameters: (**25**, **25**, **8**, **10**)      | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/directional_light_1_near_far.png) | ![Place directional_light_1_near_far.png in student_outputs/realtime/required folder](student_outputs/realtime/required/directional_light_1_near_far.png) |
| Input: `point_light_1.json`<br/>Output: `point_light_1.png`<br/>Parameters: (5, 5, 0.1, 100) | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/point_light_1.png) | ![Place point_light_1.png in student_outputs/realtime/required folder](student_outputs/realtime/required/point_light_1.png) |
| Input: `point_light_2.json`<br/>Output: `point_light_2.png`<br/>Parameters: (5, 5, 0.1, 100) | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/point_light_2.png) | ![Place point_light_2.png in student_outputs/realtime/required folder](student_outputs/realtime/required/point_light_2.png) |
| Input: `spot_light_1.json`<br/>Output: `spot_light_1.png`<br/> Parameters: (5, 5, 0.1, 100)  | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/spot_light_1.png)  |  ![Place spot_light_1.png in student_outputs/realtime/required folder](student_outputs/realtime/required/spot_light_1.png)  |
|  Input: `spot_light_2.json`<br/>Output: `spot_light_2.png`<br/>Parameters: (5, 5, 0.1, 100)  | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/realtime/required_outputs/spot_light_2.png)  |  ![Place spot_light_2.png in student_outputs/realtime/required folder](student_outputs/realtime/required/spot_light_2.png)  |

#### Camera Translation

_Instructions:_ Load `chess.json`. For about 1 second each in this order, press:

- <kbd>W</kbd>, <kbd>A</kbd>, <kbd>S</kbd>, <kbd>D</kbd> to move in each direction by itself
- <kbd>W+A</kbd> to move diagonally forward and to the left
- <kbd>S+D</kbd> to move diagonally backward and to the right
- <kbd>Space</kbd> to move up
- <kbd>Cmd/Ctrl</kbd> to move down

##### Expected Output

https://github.com/BrownCSCI1230/projects_realtime_template/assets/45575415/710ff8b4-6db4-445b-811d-f6c838741e67

##### Your Output

<!---
Paste your output on top of this comment!
-->



https://github.com/user-attachments/assets/dbf05405-25e1-4fe7-b2a7-1eb26e3d1a67



#### Camera Rotation

_Instructions:_ Load `chess.json`. Take a look around!

##### Expected Output

https://github.com/BrownCSCI1230/projects_realtime_template/assets/45575415/a14f4d32-88ee-4f5f-9843-74dd5c89b9dd

##### Your Output

<!---
Paste your output on top of this comment!
-->


https://github.com/user-attachments/assets/4bf7e8aa-c219-4c5e-b353-9feb876bd85c





### Design Choices

**Code organization.** Each part of the pipeline has its own class. `Realtime` only handles orchestration: loading scenes, reacting to settings, and the render loop.

| Component | Files | Responsibility |
|---|---|---|
| Scene parser | `src/utils/sceneparser.cpp` | Depth-first traversal of the scene graph. Each node's CTM is `parentCTM * T1 * T2 * ...`, applied in listed order. Produces `RenderShapeData` (primitive + CTM) and `SceneLightData`, with light positions (`ctm * (0,0,0,1)`) and directions (`ctm * (dir, 0)`) transformed to world space. |
| Transform helpers | `src/utils/transforms.h` | Hand-written `translate`, `scale` and Rodrigues `rotate`. None of `glm::translate/rotate/scale/lookAt/perspective/reflect/mix/distance` are used. |
| Camera | `src/camera/camera.{h,cpp}` | Owns position, look, up, height angle, aspect ratio and near/far. Caches the view and projection matrices and rebuilds each only when an input it depends on changes. |
| Shapes | `src/shapes/shape.{h,cpp}`, `src/shapes/primitives.{h,cpp}` | `Shape` base class with interleaved position/normal output. Sphere, cone and cylinder share one `RevolvedShape` sweep (see below). |
| GPU buffers | `src/gl/shapebuffer.{h,cpp}` | Wraps one VAO + VBO (attribute 0 = position, 1 = normal): `create`, `upload`, `draw`, `destroy`. |
| Shaders | `resources/shaders/default.{vert,frag}` | Vertex shader transforms into world and clip space; fragment shader computes Phong lighting per fragment in world space. |

**Camera matrices.**
- **View:** an orthonormal basis `w = -look`, `v = up - (up·w)w`, `u = v × w`. The view matrix is `R(u, v, w) * T(-pos)`.
- **Projection:** built as in lecture: `remap * unhinge * scale`.
  - `scale` maps the frustum to the canonical volume with the far plane at z = -1, using `tanW = aspect * tan(heightAngle/2)`.
  - `unhinge` uses `c = -near/far`.
  - `remap` maps z from [-1, 0] to OpenGL's [-1, 1].
- Near/far changes from the sliders and window resizes only rebuild the projection matrix.

**Tessellation.** Sphere, cone and cylinder are all built by revolving a 2D profile (points in the r–y plane, each with an outward normal) around the y-axis, so each shape only defines its profile:
- **sphere:** a semicircle with `param1` steps;
- **cylinder:** top cap, side and bottom cap segments, each with `param1` steps;
- **cone:** a slanted side, with normal (2, 1)/√5 in the r–y plane, plus the bottom cap.

`param2` is the number of slices around the axis. The shared sweep code handles three details:
- the cone tip gets the normal of each slice's middle angle, so it shades smoothly;
- zero-area triangles at the poles and cap centres are skipped;
- winding is counter-clockwise for back-face culling.

The cube builds each face as a `param1 × param1` grid from a (normal, up) pair. Minimum parameters stop shapes from disappearing: sphere 2×3, cone and cylinder 1×3, cube 1.

**VAOs/VBOs.** There is exactly one VAO/VBO per primitive type (4 total), independent of scene size. Every object of a type is drawn from the same buffer with its own model matrix. When a slider changes, the 4 buffers are regenerated only if a tessellation parameter actually changed.

**Uniforms.**
- **Once per scene load:** the global coefficients (`ka`, `kd`, `ks`) and up to 8 lights, as a `uniform Light lights[8]` array of structs plus `numLights`.
- **Once per frame:** view, projection and camera position.
- **Per object:** the model matrix, normal matrix and material (`cAmbient`, `cDiffuse`, `cSpecular`, `shininess`). Each object's normal matrix (inverse-transpose of the CTM's upper 3×3) is precomputed once at load time.

Uniform locations that are used every frame are looked up once in `initializeGL`.

**Lighting.** Per-fragment Phong in world space: `ka·cAmbient + Σ f_att · lightColor · (kd·cDiffuse·(N·L) + ks·cSpecular·(R·V)^n)`.
- **Directional lights** use `L = -direction`.
- **Point lights** use attenuation `min(1, 1/(c1 + c2·d + c3·d²))`.
- **Spot lights** add an angular falloff. They are at full intensity inside `angle - penumbra`, zero outside `angle`, and follow `1 - (-2t³ + 3t²)` in between, the same as the ray tracer.
- **Reflection** is computed by hand: `R = 2(N·L)N - L`.
- **`pow`** is only evaluated when `R·V > 0`, which avoids the undefined `pow(0, 0)` when shininess is 0.
- **Final color** is clamped to [0, 1].

**Camera movement.**
- **Keys:** W/S move along `look`; A/D move along `±normalize(look × up)`; Space and Ctrl (Cmd on macOS) move along world ±y. Speed is 5 world units per second, scaled by `deltaTime` in `timerEvent`.
- **Mouse:** while the left button is held, horizontal mouse movement rotates `look` about world +y, and vertical movement rotates it about the camera's right vector. Both use 0.005 radians per pixel. A rotation that would make `look` nearly parallel to `up` is rejected, so the camera can't flip.

**Stability and memory.**
- `MainWindow` calls `settingsChanged()` before the OpenGL context exists. Both `settingsChanged()` and `sceneChanged()` therefore skip GL work until `initializeGL()` has run (the slider values are read from `settings` there), and they call `makeCurrent()` before any GL calls.
- `finish()` deletes every VAO, VBO and the shader program.
- Scenes with more than 8 lights use the first 8 and print a warning.

**Generating outputs.** All output images were rendered with the program's batch mode: `projects_realtime --batch <repo root>`, implemented in `src/main.cpp`. Batch mode creates the same `Realtime` widget as the GUI, sized so the images are exactly 1092×818 (the reference size) on any display, and for each output in the table above:
1. sets the tessellation, near/far and extra-credit settings;
2. loads the scene;
3. calls the stencil's `saveViewportImage` to save the image.

It produces the same images as setting the parameters by hand and clicking Save Image. Launching the program without `--batch` runs the normal GUI.

### Collaboration/References

- I did not collaborate with other students on this project.
- I used Claude (Anthropic's AI assistant) while implementing and debugging this project, in accordance with the course's collaboration policy.
- References: CS 1230 lecture notes on camera, projection and transformation matrices; Labs 3, 8, 9 and 10; the Project 5 handout.

### Known Bugs

- No known bugs in the required features.
- Mesh primitives (`"type": "mesh"`) are skipped with a console message. Meshes are only part of the optional extra credit.
- On macOS, Qt maps `Qt::Key_Control` to the **Cmd** key, so moving down uses Cmd rather than Ctrl (as noted in the translation instructions above).

### Extra Credit

All features are toggled by the labelled checkboxes in the sidebar. Whenever the
tessellation changes, the console prints the parameters actually used, e.g.
`Tessellation: sliders (20, 20) -> count LOD (7, 7) for 256 objects`.

#### 1. Adaptive level of detail by distance to the camera (checkbox **EC1: Distance LOD**)

- **What it does:** objects farther from the camera are drawn with fewer triangles. Each primitive type has 3 detail levels: level 0 uses the slider parameters, level 1 halves them, and level 2 quarters them (clamped to each shape's minimum). Each frame, every object picks a level from its *apparent size*: its world-space bounding radius divided by its distance from the camera. Above 0.08 it gets level 0, above 0.03 level 1, otherwise level 2. Using apparent size rather than raw distance means large objects keep their detail from farther away than small ones do.
- **Still responds to the sliders:** all three levels are regenerated from the slider values whenever they change.
- **Memory:** levels 1–2 are only generated while EC1 is on; when it's off they are emptied. That is 12 VAO/VBOs total (4 types × 3 levels), independent of scene size.
- **Code:**
  - `Realtime::lodLevel()` chooses the level.
  - `Realtime::updateTessellation()` builds the levels.
  - `Realtime::paintGL()` draws each object from `m_shapeBuffers[type][lod]`.
  - `DrawObject::center` and `radius` are precomputed in `Realtime::loadScene()`.

| Test | Output |
|---|---|
| `lod_distance_row.json`, (20, 20), wireframe, EC1 **off**: every sphere has the same density | ![](student_outputs/realtime/extra_credit/distance_lod_off_wire.png) |
| Same, EC1 **on**: near spheres keep 20×20, mid-range use 10×10, far use 5×5 | ![](student_outputs/realtime/extra_credit/distance_lod_on_wire.png) |
| Same, EC1 on, shaded: visually almost identical to full detail | ![](student_outputs/realtime/extra_credit/distance_lod_on.png) |
| Parameter edge case: sliders at (5, 5), EC1 on: far levels clamp to the shape minimum (sphere 2×3), so nothing disappears | ![](student_outputs/realtime/extra_credit/distance_lod_on_wire_p5.png) |
| Video: flying down the row with W; spheres gain triangles as the camera approaches | *
https://github.com/user-attachments/assets/bb40e3f7-8d1e-4641-8ed5-769b1ba68461
|

#### 2. Adaptive level of detail by object count (checkbox **EC2: Object-count LOD**)

- **What it does:** scenes with more than 30 objects get proportionally lower tessellation. Triangles per shape grow with `param1 × param2`, so both parameters are scaled by `sqrt(30 / objectCount)`. This keeps the scene's total triangle count about the same as a 30-object scene. Scenes with 30 or fewer objects are unchanged.
- **Still responds to the sliders:** the scale is applied to the slider values.
- **Stacking:** the scaled values become the base for distance LOD when both are on.
- **Code:** `Realtime::updateTessellation()` (`kObjectBudget` in `realtime.h`). It is re-run on scene load because the object count changes.

| Test | Output |
|---|---|
| `lod_count_256.json` (256 objects), (20, 20), wireframe, EC2 **off** | ![](student_outputs/realtime/extra_credit/count_lod_off_wire.png) |
| Same, EC2 **on**: parameters drop to (7, 7) | ![](student_outputs/realtime/extra_credit/count_lod_on_wire.png) |
| Edge case: `lod_count_16.json` (16 objects, under the budget), EC2 on: unchanged at (20, 20) | ![](student_outputs/realtime/extra_credit/count_lod_16_unchanged_wire.png) |
| EC1 + EC2 together on 256 objects: (7, 7) base, with far objects reduced further | ![](student_outputs/realtime/extra_credit/both_lods_wire.png) |

#### 3. Custom scene file: `extra_credit_scenes/spaceship_earth_night.json`

A nighttime Epcot Spaceship Earth. It has:
- a reflective sphere on three tilted legs, on a round plaza;
- a lake in the foreground;
- trees and lamp posts built from template groups;
- two firework bursts in the sky.

It uses all 8 light slots: moonlight (directional), two coloured uplights on the sphere (spot lights with penumbra), three lamp-post point lights, and a point light in each firework. It uses all four primitive types, template groups and nested transforms.

| Test | Output |
|---|---|
| (25, 25, 0.1, 100) | ![](student_outputs/realtime/extra_credit/custom_scene.png) |
| Same, wireframe | ![](student_outputs/realtime/extra_credit/custom_scene_wire.png) |

#### Debug aid (checkbox **EC3: Wireframe view**)

Draws with `glPolygonMode(GL_LINE)` so the triangle counts in the test cases above are visible. This isn't claimed as extra credit by itself.
