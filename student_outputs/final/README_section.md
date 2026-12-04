
## Depth Buffers

**Color render of the depth test scene (reference)** (`scenes/depth_distances.json`)

![Color render of the depth test scene (reference)](student_outputs/final/depth_color.png)

**Depth view, near 0.1 / far 10: everything past 10 units is white** (`scenes/depth_distances.json`)

![Depth view, near 0.1 / far 10: everything past 10 units is white](student_outputs/final/depth_far10.png)

**Depth view, near 0.1 / far 30: all four objects in distinct grays** (`scenes/depth_distances.json`)

![Depth view, near 0.1 / far 30: all four objects in distinct grays](student_outputs/final/depth_far30.png)

**Depth view, near 0.1 / far 100: same scene compressed into the dark end** (`scenes/depth_distances.json`)

![Depth view, near 0.1 / far 100: same scene compressed into the dark end](student_outputs/final/depth_far100.png)

**Depth view, near 3 / far 30: the near red sphere is clipped** (`scenes/depth_distances.json`)

![Depth view, near 3 / far 30: the near red sphere is clipped](student_outputs/final/depth_near3.png)

**Edge case: empty scene, every pixel at the far plane (white)** (`scenes/depth_empty.json`)

![Edge case: empty scene, every pixel at the far plane (white)](student_outputs/final/depth_empty.png)

**Depth view of our final scene** (`scenes/spaceship_earth_night.json`)

![Depth view of our final scene](student_outputs/final/depth_spaceship.png)


## Shadow Mapping

**Shadow mapping off (reference)** (`scenes/shadow_basic.json`)

![Shadow mapping off (reference)](student_outputs/final/shadow_off.png)

**Shadow mapping on, directional light** (`scenes/shadow_basic.json`)

![Shadow mapping on, directional light](student_outputs/final/shadow_on.png)

**Light direction: nearly overhead, short shadows** (`scenes/shadow_overhead.json`)

![Light direction: nearly overhead, short shadows](student_outputs/final/shadow_dir_overhead.png)

**Light direction: low grazing angle, long shadows** (`scenes/shadow_grazing.json`)

![Light direction: low grazing angle, long shadows](student_outputs/final/shadow_dir_grazing.png)

**Bias 0: shadow acne (self-shadowing stripes)** (`scenes/shadow_grazing.json`)

![Bias 0: shadow acne (self-shadowing stripes)](student_outputs/final/shadow_bias_0.png)

**Bias 0.005: clean shadows** (`scenes/shadow_grazing.json`)

![Bias 0.005: clean shadows](student_outputs/final/shadow_bias_0005.png)

**Bias 0.05: peter-panning (shadows detach from objects)** (`scenes/shadow_grazing.json`)

![Bias 0.05: peter-panning (shadows detach from objects)](student_outputs/final/shadow_bias_005.png)

**Shadow map 256x256: blocky edges** (`scenes/shadow_basic.json`)

![Shadow map 256x256: blocky edges](student_outputs/final/shadow_res_256.png)

**Shadow map 1024x1024** (`scenes/shadow_basic.json`)

![Shadow map 1024x1024](student_outputs/final/shadow_res_1024.png)

**Shadow map 4096x4096: crisp edges** (`scenes/shadow_basic.json`)

![Shadow map 4096x4096: crisp edges](student_outputs/final/shadow_res_4096.png)

**Spot light (perspective shadow map)** (`scenes/shadow_spot.json`)

![Spot light (perspective shadow map)](student_outputs/final/shadow_spot.png)

**Debug: directional light's depth map (orthographic)** (`scenes/shadow_basic.json`)

![Debug: directional light's depth map (orthographic)](student_outputs/final/shadowmap_view_directional.png)

**Debug: spot light's depth map (perspective)** (`scenes/shadow_spot.json`)

![Debug: spot light's depth map (perspective)](student_outputs/final/shadowmap_view_spot.png)

**Shadows in our final scene (4096 map)** (`scenes/spaceship_earth_night.json`)

![Shadows in our final scene (4096 map)](student_outputs/final/shadow_spaceship.png)


## Realtime Soft Shadows

**Hard shadows (reference)** (`scenes/shadow_basic.json`)

![Hard shadows (reference)](student_outputs/final/soft_hard.png)

**PCF radius 1 (3x3 kernel)** (`scenes/shadow_basic.json`)

![PCF radius 1 (3x3 kernel)](student_outputs/final/soft_pcf1.png)

**PCF radius 2 (5x5 kernel)** (`scenes/shadow_basic.json`)

![PCF radius 2 (5x5 kernel)](student_outputs/final/soft_pcf2.png)

**PCF radius 3 (7x7 kernel)** (`scenes/shadow_basic.json`)

![PCF radius 3 (7x7 kernel)](student_outputs/final/soft_pcf3.png)

**PCF radius 2 on the PCSS scene: same blur everywhere** (`scenes/shadow_pcss.json`)

![PCF radius 2 on the PCSS scene: same blur everywhere](student_outputs/final/soft_pcss_vs_pcf.png)

**PCSS, light size 0.005: nearly hard** (`scenes/shadow_pcss.json`)

![PCSS, light size 0.005: nearly hard](student_outputs/final/soft_pcss_0005.png)

**PCSS, light size 0.02: sharp at the pole's base, softer for higher spheres** (`scenes/shadow_pcss.json`)

![PCSS, light size 0.02: sharp at the pole's base, softer for higher spheres](student_outputs/final/soft_pcss_002.png)

**PCSS, light size 0.05: very soft penumbrae** (`scenes/shadow_pcss.json`)

![PCSS, light size 0.05: very soft penumbrae](student_outputs/final/soft_pcss_005.png)

**PCSS with the spot light** (`scenes/shadow_spot.json`)

![PCSS with the spot light](student_outputs/final/soft_pcss_spot.png)


## Soft shadow performance

`scenes/shadow_basic.json`, 1092x818, 2048 shadow map, average of 60 frames (includes frame readback, so compare rows rather than absolute values).

| Mode | Avg frame time (ms) |
|---|---|
| Shadows off | 3.19 |
| Hard | 3.36 |
| PCF r=1 (3x3) | 3.82 |
| PCF r=3 (7x7) | 5.42 |
| PCF r=5 (11x11) | 8.70 |
| PCSS (size 0.02) | 5.31 |
