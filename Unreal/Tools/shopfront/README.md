# Street-level glass and interiors

These shops are scenery seen through the windows. The sets do not create new
playable interiors or change collision, saves or interactions. A tile has
one extra mesh batch for all the shop glass and fascias. The original signs
are still available for older Unreal builds missing the new material.

## Authoring

Run from `Unreal`. The checked-in `Art/Shoprooms.png` is enough to build the
game. To edit a prop, use the matching set constructor in `interiors.py`.
The models, packaging, branding, sleeve designs, book covers and travel
prints are original procedural art. The photo studio prints are six crops
of SeoulPlay's own character renderer. See `Tools/cast/source.py` for the
MakeHuman CC0 source data used for the characters.

These bakes used Blender Cycles via the bpy 5.3.1 Python package, CPU, Open
Image Denoise, Pillow, NumPy and Noto Sans CJK Bold/Regular and Serif CJK
Bold (Korean TTC face 1, SIL Open Font License). Set `SEOUL_FONT_B`,
`SEOUL_FONT_R` and `SEOUL_FONT_S` to the respective TTC paths if they are
not installed in the default Linux font directory.

```sh
python3 Tools/shopfront/bake.py /tmp/cycles-rooms --threads 4 --samples 72
python3 Tools/shopfront/pack.py /tmp/cycles-rooms
python3 Desktop/atlas.py
python3 Tests/shoprooms_test.py
```

For iteration, append `--shops 1 8` to the first command to rebuild just the
record store and bookshop. All sixteen sets must be present to pack.
Render a single preview with `--shops 1 --layers rear --scale 2 --samples 8`
in a different folder. Half-size passes cannot be packed into the final
atlas. The scripts run without the Blender UI.

## Layout and rendering

The coordinates are metres. Looking in, X points right, Y points away from
the street and Z is height. Each 8.48 × 5.30 × 3.18 m set is exposed seven
times. For each exposure the other furniture is hidden from the camera but
still contributes to bounce, occlusion, shadows and reflections. The rear
wall, two end walls, floor and ceiling form a box. The counter and display
are alpha composites at 3.13 m and 1.14 m with a slight overhead view. The
fascia has a separate full-width strip. The inner eight texels at each
edge repeat the adjacent colour so a trilinear sample through mip four
does not cross into a different cell.

Each 1024 × 2048 cell contains one set. Four columns by four rows fit in
one 4096 × 8192 RGBA image. Store the atlas without automatic sRGB conversion.
The cutouts carry alpha-weighted pigment. `Desktop/shaders/shoproom.glsl`
decodes the channels and intersects the interior in both the desktop shader
and the Unreal custom material built by `Tools/metro_materials.py`.
`Shopfront.h` encodes width in 1/24 m, room number and the variation seed in
the vertex RGB bytes. Two quads per store share those bytes.

The desktop renderer also estimates area light colour from these layers,
samples the local street probe and reflects nearby pedestrians in the most
visible pane. F7 includes additional reflected scenery. Unreal uses its own
lit materials and reflection pipeline. Reimport the city materials after
updating the shader or texture. The atlas does not describe a full mesh
behind the glass. At very oblique angles the display shelves have limited
parallax, and a secondary window can reflect static scenery without people.

## Checks

```sh
c++ -std=c++20 -O2 -ISource/SeoulPlay Tests/shopfront.cpp -o /tmp/shopfront
/tmp/shopfront --all
```

The survey checks the city pack, including unchanged transport signs,
window dimensions, neighbouring repetitions and mesh codes. It uses the
current tile only so an adjacent tile streaming in never moves a store.
`Tests/shop_mirror.cpp` checks the reflected camera, clipping plane and
perspective over a range of pane widths and view directions. Use the
desktop SDL2 include and link settings to build it.

For an in-engine Windows capture, run from the folder with the executable.

```text
SeoulPlay.exe --capture shop-proof 3 1 1 1600 storeR1HQ 0
```

Use `store` for a frontal view, `storeL` or `storeR` for an angle, or
`storeC` for the hardware detail. The number selects a room from 0 to 15.
The capture searches real streamed geometry. It can fail if the selected
neighbourhood lacks a suitable frontage.
