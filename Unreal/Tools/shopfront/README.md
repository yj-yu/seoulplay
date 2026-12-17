# Street-level glass and interiors

These shops are scenery seen through the windows. The sets do not create new
playable interiors or change collision, saves or interactions. A tile has
one extra mesh batch for all the shop glass and fascias. The original signs
are still available for older Unreal builds missing the new material.

## Projecting signs

`python3 Tools/shopfront/lanterns.py` rebuilds the blade, emblem and fascia sheet
with the same Hangul faces and paints as the shops. In the upper 2048 × 2048
pixels, two bands hold 32 vertical signs. The rest fits 16 upstairs nameplates,
32 square emblems and eight station panels. The lower half of the sheet pairs
eight organisations with 1024 × 256 nameplates and 256 × 1024 ad prints.
Each print has at least five pixels of padding. The two targets
use the same linear samples and apply the transfer curve in `shoproom.glsl`.

`StreetType.h` fits real brackets and cases to the local roofline, testing for
other plots and ground clearance on both sides of each door. Each blade carries
two prints facing in opposite directions. UV ranges 4–5, 6–7 and 8–9 separate
them from the normal window and fascia quads. Keep these prints out of the shop
counter scan. Merge them into the same batch immediately afterwards.

## Commercial entrances

`Podium.h` checks the remaining spans of commercial buildings on wide roads.
Existing openings get priority, including the concert hall. Split long walls
into level units, sample five sill heights, check for plots and the carriageway
under the canopy and limit the number of tall lobbies to one per building.
UV ranges 10–11, 12–13 and 14–15 select the new nameplates, vertical prints
and foyers. `atrium.glsl` projects the ceiling, lift, railings, pendants and
reception desk in metres. The UE import script uses the same shader body.
Citywide geometry checks run with `Tests/shopfront.cpp --all`.

## Authoring

Run from `Unreal`. The game ships with `Art/Shoprooms.png` and `Art/QuarterSigns.png`.
To edit a prop, use the matching set constructor in `interiors.py`.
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
python3 Tools/shopfront/handouts.py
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

## Staff behind the glass

In the desktop build, up to four nearby windows have live shop staff.
`CastRetail.h` assigns a look from the commuter cast, an outfit, a position
and a shift to each address. During the night preset the late businesses
retain their staff. The other shop displays stay lit after closing.

`counter_view.h` builds an off-axis view per station from the player's eye.
Each view draws the actual wardrobe and head meshes, hands and work item.
The glazing shader samples the result between the rear wall and the counter.
Rain refraction, the two display layers, door hardware and the reflected
street stay in front.

The UE 5.6 PC source assigns one capture to the strongest nearby counter.
`ShopCounter.h` keeps a list only for resident tiles. `ShopCapture.h` draws
the same cast, two-handed pose and printed prop into one 288 × 384 HDR
target with a cropped reversed-Z projection. The worker meshes are visible
to captures only. Two movable lamps use lighting channel 1. The direct
camera and the other shops receive the ordinary street lighting. The
material compares address, distance to pane centre and depth before
compositing inverse opacity behind the display. The stage stops outside
the viewing range and during flight. Changing stores reuses its components.

Run `Build.ps1` again after updating. Without the new folio material the
UE game keeps its static shops. In the editor check a lit shop from both
sides, turn away and switch districts, and check that a closed shop at
night still has its display. The standalone tests exercise camera math
and skinning. Check exposure, HDR alpha and lighting channels on the
target GPU.

`CastFolio.h` solves the arms against a rigid sleeve, order pad, book or
clipboard. Hand placement follows the two edges through the rotation,
including thumb opposition. Prints reuse the original artwork in the sets.
`Art/Folios.png` occupies the retired shop-window region in the right half
of `Desktop/avenue.py` and leaves the transport and food panels intact.
These people are scenery. They have no dialogue, collisions or save entries.

## Checks

```sh
c++ -std=c++20 -O2 -ISource/SeoulPlay Tests/shopfront.cpp -o /tmp/shopfront
/tmp/shopfront --all
c++ -std=c++20 -O2 -ISource/SeoulPlay Tests/shop_counter.cpp -o /tmp/shop_counter
/tmp/shop_counter
```

The survey checks the city pack, including unchanged transport signs,
window dimensions, neighbouring repetitions and mesh codes. It uses the
current tile only so an adjacent tile streaming in never moves a store.
`Tests/shop_mirror.cpp` checks the reflected camera, clipping plane and
perspective over a range of pane widths and view directions. Use the
desktop SDL2 include and link settings to build it and `Tests/shop_staff.cpp`.
The latter exercises the projections, night schedules, gesture continuity
and the ten fingertip clearances on both body types.

For a native desktop capture on Windows, run from the folder with the executable.

```text
SeoulPlay.exe --capture shop-proof 3 1 1 1600 storeR1HQ 0
```

Use `store` for a frontal view, `storeL` or `storeR` for an angle, or
`storeC` for the hardware detail. Use `storeT` to inspect the staff from the pavement. The number selects a room from 0 to 15.
The capture searches real streamed geometry. It can fail if the selected
neighbourhood lacks a suitable frontage.
