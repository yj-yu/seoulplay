# SeoulPlay character art

`Content/Seoul/Cast/Heads.bin` and `Art/Cast/Portrait.png` are the checked-in inputs for a game build. Building the game does not download anything. The desktop build unpacks the 4096² sRGB atlas into Desktop/data. All positions are relative to the neck joint, in metres with X forward, Y right and Z up. See [CastGeometry.h](../../Source/SeoulPlay/CastGeometry.h) for decoding, validation, smooth seams and the CPU reference for animated positions and normals.

The cast has 25 district contacts, seven street contacts, two shelter residents and five player variants. Duri and Maru retain their mechanical rigs. The player can still override the hair and skin colours independently. The visual keys are independent of the save format.

## Rebuild the art

Use Python 3.12, NumPy 2.3.5, SciPy 1.17.0, Pillow 13 and embreex 4.4.0.post1 for the offline bake. Put these archives in one folder. [source.py](../../Tools/cast/source.py) checks each SHA-256 before reading the modelling data. No add-on code runs.

| Archive | Source |
| --- | --- |
| mpfb.zip | [MPFB base mesh and targets, pinned revision](https://codeload.github.com/makehumancommunity/mpfb2/zip/232321450cb8f1090efb30dd70465c6749dc94d6) |
| makehuman_system_assets.zip | [MakeHuman system assets CC0](https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip) |
| faceunits01.zip | [Mika Suominen, CC0 face units](https://files.makehumancommunity.org/functional/faceunits01.zip) |
| hair01.zip | [Community hair CC0](https://files.makehumancommunity.org/asset_packs/hair01/hair01_cc0.zip) |

From the Unreal directory run `python3 Tools/cast/bake.py /path/to/archives`. The art bake shapes the face, fits the hair and eyebrow geometry, refines the surfaces, builds five blend channels and traces short contact shadows. The near and street meshes share vertices, with separate index sets. For quick art iteration `--mesh-only --rays 0` skips the atlas and visibility bake. Restore the default bake before distributing a build.

The applicable [MPFB art data dedication](https://github.com/makehumancommunity/mpfb2/blob/232321450cb8f1090efb30dd70465c6749dc94d6/LICENSE.md#c-the-license-for-the-bundled-assets) and pack manifests specify CC0. The two community cuts are Toigo's inverted bob with bangs and rehmanpolanski's hair bun. See [NOTICE.txt](../../../NOTICE.txt).

## Verify

```sh
g++ -std=c++20 -O2 -ISource/SeoulPlay Tests/cast_test.cpp -o /tmp/cast_test
/tmp/cast_test
```

For a contact sheet on Linux, use the SDL headers and OpenGL library from the [desktop build](../../Desktop/README.md).

```sh
g++ -std=c++20 -O2 -ISource/SeoulPlay -I"$SDL_SDK/x86_64-w64-mingw32/include/SDL2" \
  Tools/cast/contact_sheet.cpp -l:libSDL2-2.0.so.0 -l:libGL.so.1 -o /tmp/sheet
SDL_VIDEODRIVER=offscreen /tmp/sheet /tmp/cast.ppm 480 4 20 -1 9 10 11 12 26 34 47 48
```

Arguments are output, tile width, columns, yaw in degrees, blend channel and one or more cast keys. Select −1 for rest, 0 for a blink, 1 for jaw opening, 2 for smiling, 3 for lip rounding and 4 for raising the brows. This uses the desktop renderer's portrait program in studio light.
