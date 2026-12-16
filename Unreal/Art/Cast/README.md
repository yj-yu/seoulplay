# SeoulPlay character art

The inputs for a game build are the four binaries in `Content/Seoul/Cast/` and four texture atlases plus a tiling skin map in `Art/Cast/`. Building the game does not download anything. The desktop build unpacks the 4096² colour and normal maps into Desktop/data. Head positions are relative to the neck joint, in metres with X forward, Y right and Z up. See [CastGeometry.h](../../Source/SeoulPlay/CastGeometry.h) for decoding, validation, smooth seams and the CPU reference for animated positions and normals.

The cast has 25 district contacts, seven street contacts, two shelter residents, five player variants, 24 commuters (keys 49–72) and 23 new sources (keys 73–95). Duri and Maru retain their mechanical rigs. The player can still override the hair and skin colours independently. The visual keys are independent of the save format.

[FieldContact.h](../../Source/SeoulPlay/FieldContact.h) places one source on each district approach. Mira appears in both Chungmuro and Yeouido, and Dobong features Duri 07. The two renderers share the cast, work clothes and surveyed marks. On Desktop the active source moves to the case hand-off once both scans are complete. E or LB opens an optional conversation, with a different second line for each of the two saved outcomes of that chapter. Return or A exits. F or Y still records the evidence directly at an active hand-off. The conversation changes neither case progress nor rewards. Use `--capture out 16 0 1 1600 witnessHQ 31` to check Mira, `witnessWalkHQ` for an approach and `witnessLegalHQ` or `witnessPressHQ` for the codas. The engine street scene only includes their neighbourhood appearances.

[FootTraffic.h](../../Source/SeoulPlay/FootTraffic.h) adds visual pedestrian tracks along pavements. They do not create quest participants. [Pavement.inl](../../Source/SeoulPlay/Pavement.inl) indexes the rendered pavement surfaces and [CastFooting.h](../../Source/SeoulPlay/CastFooting.h) fits each sole to the local slope. The equipment bake includes shopping bags and laptop cases from [marketbag.py](../../Desktop/marketbag.py). Rebuild the Desktop vehicle bundle as well after editing the props.

For a street-level inspection, run the desktop executable with `--capture out 24 2 1 1536 marketHQ 3`. The `commute`, `market` and `case` camera modes look for a matching track in the current district.

## Rebuild the art

Use Python 3.12, NumPy 2.3.5, SciPy 1.17.0, Pillow 13 and embreex 4.4.0.post1 for the offline bake. Put these archives in one folder. [source.py](../../Tools/cast/source.py) checks each SHA-256 before reading the modelling data. No add-on code runs.

| Archive | Source |
| --- | --- |
| mpfb.zip | [MPFB base mesh and targets, pinned revision](https://codeload.github.com/makehumancommunity/mpfb2/zip/232321450cb8f1090efb30dd70465c6749dc94d6) |
| makehuman_system_assets.zip | [MakeHuman system assets CC0](https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip) |
| faceunits01.zip | [Mika Suominen, CC0 face units](https://files.makehumancommunity.org/functional/faceunits01.zip) |
| hair01.zip | [Community hair CC0](https://files.makehumancommunity.org/asset_packs/hair01/hair01_cc0.zip) |

From the Unreal directory run `python3 Tools/cast/bake.py /path/to/archives`. The art bake shapes the face, fits the hair and eyebrow geometry, refines the surfaces, builds six blend channels and traces short contact shadows. The SPH5 head pack retains six shared expression channels, including lip contact for bilabial consonants. [KoreanSpeech.h](../../Source/SeoulPlay/KoreanSpeech.h) samples the active subtitles with short overlapping vowel motions, lip closures, question inflections and pauses. This uses the on-screen text as a visual cue, without recorded voices. The near and street meshes share vertices, with separate index sets. [strands.py](../../Tools/cast/strands.py) adds curved tapered locks, sixteen fibre masks and four swept brow patterns. [profiles.py](../../Tools/cast/profiles.py) defines the individual bridge, chin and cheek shapes. The desktop renderer uses two camera-relative depth tiles at speaking distance for soft contact shadows from these features and the fitted accessories. The coarse mesh omits the flyaways and retains the large clumps at half the number of segments. For quick art iteration `--mesh-only --rays 0` skips the atlas and visibility bake. Restore the default bake before distributing a build.

After a change to head topology, run `python3 Tools/cast/expressions.py /path/to/archives` after the head bake. Expressions.bin carries five sparse muscle motions and a signature of the head corners. [CastEmotion.h](../../Source/SeoulPlay/CastEmotion.h) blends the cheek, inner and outer brow and mouth corner movements with the speech channels. [CastActing.h](../../Source/SeoulPlay/CastActing.h) connects the beat to the shoulders, hands and head.

[landmarks.py](../../Tools/cast/landmarks.py) moves the eye helpers and lids together. A second pass shapes nasal length, lip position, the chin, cheek and jaw in millimetres relative to the eye frame. Both the brow sheet and its individual hairs use the same height and angle. The table keys are visual IDs. The robot has no facial control cage.

[cartilage.py](../../Tools/cast/cartilage.py) measures the floor of either nostril relative to the front and back edges of the aperture. The offline sculpt recesses the individual floors, rolls the crease around each wing and shapes the two ridges above the lip. The same control cage supplies both detail levels and expression normals. After the occlusion pass the inner lining receives less sky bounce. The cast test checks actual depth and exposure on each side, including the street mesh.

[dentition.py](../../Tools/cast/dentition.py) also seats the inner lip rims at both corners. A local contact offset releases as the jaw opens, keeping the centre independent of the corners. Rebuild both Heads.bin and Expressions.bin after a change to the face reference, including the placement of its brows.

The current bake keeps the face and hairstyle payloads in separate files. Heads.bin starts with SPH5, the total group count and group zero. The next 16 bytes are the first half of the SHA-256 digest of the eight encoded hair groups. Hair.bin contains SPG1, the style count, the same 16-byte tag and those groups in cut order. The loader checks that the tags match, validates the structure and swaps the live cast only after both streams have been consumed in full. Deploy both files together. The old single-file SPH4 and SPH3 packs are still supported.

[eyelids.py](../../Tools/cast/eyelids.py) measures each lid at the centre of its own globe, eases narrow rims open with the corresponding eye action and seats the lower lid, upper lash roots and tear film on the sculpted eye loops. Each body has a sparse, fitted replacement for the shared blink. After the pairing tag, SPH5 stores one little-endian 32-bit count, that many increasing 16-bit vertex indices, then one six-byte position and normal delta per index per face in increasing character key order, skipping Duri. SPH4 stores this record after the inline hair groups. SPH3 uses the shared blink. The close LOD adds 86 upper and 42 lower lashes per eye and 157 guard hairs per brow. The coarse atlas and raised fibres follow the same growth lines. The strands share a single pigment byte at all eight corners, with an offset for each person's hair. In earlier head packs, 255 means an unvaried tone. The PC renderer integrates subpixel coverage on top of opaque skin. The UE mesh keeps the tapered geometry and assigns the tear film to the eye material.

`Tests/cast_test.cpp` measures visible eye area in three projections through the blink on all 86 heads. At a slightly raised gaze it also rasterizes the actual eye UVs against the posed face and requires 11 mm² of the daylight pupil core to remain visible on each side. It checks whether the upper and lower lips conceal the teeth at rest, in a smile, on a lip press and with rounded lips, and that the open pose exposes enamel. `Tests/street_cast_test.cpp` checks the same per-face deltas on the vertex stream consumed by the UE renderer.

[dentition.py](../../Tools/cast/dentition.py) fits the incisor edges to the model's neutral lip seam. Each upper arch stays fixed to the head, while the lower arch follows a jaw hinge. The tongue tip and the back of the tongue respond separately to Hangul onsets and finals. These are visual timing cues for the subtitled conversations. The portable tests check tooth motion, tongue lift and both site helmets against the moving forehead.

After baking the colour atlas run `python3 Tools/cast/complexion.py` to build SkinNormal.png. [dermis.py](../../Tools/cast/dermis.py) supplies folds for both atlases. Rebuild both after a change to the folds. The face islands store a contraction mask in their alpha channel above the cutout threshold. The inside of the mouth has its own patch. Only the near mesh includes the tongue and teeth.

[epidermis.py](../../Tools/cast/epidermis.py) builds the 1024² linear Epidermis.png tile. Run `python3 Tools/cast/epidermis.py` to regenerate it without a source archive. Its red and green channels store signed slopes around shallow follicles and furrows. Blue breaks up the oily surface, while alpha models broader changes in blood supply. Preserve alpha as data. Do not premultiply the colour. A repeat covers about 9 cm of cheek. Both renderers shift it per person in face UV space to follow muscle movement. The desktop shader samples it on unit 3 during the cast batch. Unreal uses a linear BC7 texture and a second UV calculation in M_Cast_Skin. Rerun the import commandlet after updating the character materials.

In the hair islands red holds pigment and green and blue hold the doubled angle of the smoothed gradient. The two renderers can recover the local direction without flipping the highlights at a UV seam. The small grayscale tiles contain individual strands aligned with V. SkinNormal.png contains the corresponding scalp ridges as well as the face relief. [root_hairs.py](../../Tools/cast/root_hairs.py) uses Embree to trace a fitted hairline even for mesh previews. It samples the alpha of the assembled atlas before growing short fibres. Regenerate the atlas after any coverage change.

[shape_hair.py](../../Tools/cast/shape_hair.py) fits 18 variations of the fringe against a measured scalp. Both sides of a part need to survive decimation. Every layout of a given cut must keep the shared UVs and near and street index order. Longer curtains spend more samples on the arc over the crown. A change limited to these locks needs a head bake with `--mesh-only` and default rays to update shadows at the temples and across the forehead.

[CastWhiskers.h](../../Source/SeoulPlay/CastWhiskers.h) distributes facial hair by the surface area of the fitted cheek, lip and chin triangles on 28 heads. Each strand blends the movement of its three roots, including independent speech and muscle channels. The close PC mesh expands subpixel filaments in the portrait pass and caches them with the scalp detail. The Unreal fringe section uses a tapered ribbon for each pair and uploads only the animated vertices. Both draw the same underlying root shadows in the street mesh. No extra file or save data is required.

[CastFibres.h](../../Source/SeoulPlay/CastFibres.h) grows short curved strands along the open boundaries and among the fitted ribbons at high detail. It skips the two hard hats. The desktop renderer caches twelve sets of camera-facing strands. The cropped, parted and bob cuts trace each side separately against the opaque areas in the hair atlas. The side locks then sprout from the projected roots instead of the full outline of the transparent stock mesh. The bob also has a tapered leading edge. Each close UE character adds up to 22,000 vertices to its Hair section. The Hair material uses vertex alpha below 0.4 for a tapered strand and above 0.6 for the softening at an exposed edge. Reimport the materials before using the updated geometry.

Twelve residents share the silver hair swatch. Their crown, temple and forelock distributions live in `Fibres::Greying`. The original sheet carries the local mean density. Both sides of a lock receive the same continuous gradient. A filament takes a single sample for its entire length. Everything is anchored to the neutral head in metres so turning, streaming or changing mesh detail does not move the white hairs around. Player salon colours remain independent.

The applicable [MPFB art data dedication](https://github.com/makehumancommunity/mpfb2/blob/232321450cb8f1090efb30dd70465c6749dc94d6/LICENSE.md#c-the-license-for-the-bundled-assets) and pack manifests specify CC0. The two community cuts are Toigo's inverted bob with bangs and rehmanpolanski's hair bun. See [NOTICE.txt](../../../NOTICE.txt).

## Bodies, equipment and motion

From the same directory run `python3 Tools/cast/wardrobe.py /path/to/archives` for the body and equipment bake. Decals use the same Korean Noto Sans CJK Bold font and `SEOUL_FONT`, `SEOUL_FONT_INDEX` overrides as the desktop atlas. Then run `python3 Desktop/atlas.py` to refresh the raw textures. Rebuild `Desktop/models.py` in Blender when upgrading from the rigid body rigs.

Eight outfits in two fits use metre-scale bind poses and 12 body joints. [CastHands.h](../../Source/SeoulPlay/CastHands.h) adds 16 joints per hand for conversational poses and grips on bags and umbrellas. Up to four byte weights per vertex sum to 255. Each outfit has separate geometry for a staff pass, rangefinder camera, canvas apron, backpack harness, satchel strap and guide vest. The baking tool fits the webbing to each final cut with ray casts, then bakes short-range ambient occlusion. Clothing colour and tangent-space relief occupy separate atlases. A hidden left sleeve insert keeps a ceramic wrist compatible with the same gestures and hand poses.

[Wardrobe.h](../../Source/SeoulPlay/Wardrobe.h) decodes the SPW3 stream, with 16 base records followed by six banks of accessories in matching order. [CastMotion.h](../../Source/SeoulPlay/CastMotion.h) places the feet, solves knee bend and counter-rotates the shoulders. The motion uses the existing game stride, with one footfall per half cycle.

[Footwear](../../Tools/cast/footwear.py) fits the leather shaft within the trouser cuff and blends both surfaces around the same ankle pivot. Keep the tread and toe box rigid below 61 mm. This is part of the wardrobe bake, shared between desktop skinning and Unreal. The wardrobe test intersects the packed leather and cloth triangles at both mesh levels, including a rolled ankle.

[Streetwear](../../Tools/cast/streetwear.py) fits a continuous neck loop to each pass, camera and apron. The lower belt follows a second torso surface without moving sleeves. The straps enter the rear bag on the same torso joint. [Satchel](../../Desktop/satchel.py) builds the waxed courier bag and survey instrument for `LocalGear3` and `LocalGear2`. To change those rigid parts, rebuild **both** `Desktop/data/vehicles.bin` (Blender, desktop only) and `Content/Seoul/Cast/Equipment.bin` (`python3 Tools/cast/equipment.py`, Unreal). The desktop uses surface 58 for the leather grain. Unreal uses the matching warm hide and a satin roughness on the solid section. Existing pin, envelope and charm sockets stay in the torso frame.

[Neckwear](../../Tools/cast/neckwear.py) gives the formal shirt a poplin facing and two separately lofted pieces of silk. Each tie travels with the chest, with a fitted crease beneath the knot and a broader blade tucked under the lapels. Four jacquard swatches share the same bind UVs. `tieSilk` picks the same 128-pixel strip for that person in the desktop shader and the Unreal clothing section. The shirt uses the 512-pixel square at (3584, 1536), and the ties use the square at (3584, 512) in both cloth maps. Other cuts keep those charts clear. A rolled inner hem follows the shape of each neckline. The neck blends into the upper body below the moving jaw. `wardrobe_test.cpp` compares silk and shirt depth along the exposed centre of the tie at both mesh levels.

The final eight fits use [outerwear.py](../../Tools/cast/outerwear.py) to cut the 마실 hoodie, 백운 down coat, 한강 windbreaker and 새봄 pullover. Folded collars, back vents, cuffs, pockets, zipper hardware and drawstrings follow the same skin as their garments. The lower 512 rows of the fabric atlas hold six swatches and four woven labels. The two geometries per cut share UVs at every retained vertex. Commuters have individual trouser washes. In the UE Cloth layer the integer part of vertex alpha times four selects the dye response (original, coat, denim, twill) and its fractional part is roughness. Re-run the UE import after a material change.

## Wet weather

The canopy in [rainwear.py](../../Desktop/rainwear.py) is fitted in metres at the right palm. Rebuild both the desktop model pack and Equipment.bin after changing its geometry. The game picks a panel colour from the resident's seed and uses the same shoulder and elbow angles on both platforms. In the UE pool the pose follows the prop already on screen while a replacement mesh is loading.

The desktop renderer clips rain against nearby canopies, uses a shared depth buffer to occlude the drops and composites an independent R8 layer after defocus. The separate animation clock keeps the rain moving during dialogue. Water rings perturb the wet reflection ray near the camera. [puddle.h](../../Desktop/puddle.h) detects the transition to planted support, rejects discontinuous motion and stores a short world-space track for the spray. It writes no gameplay state. To see the effect, use `--capture out 3 2 16 1440 walkHQ 30` or `--capture out 12 2 1 1600 residentHQ 15`. The UE version currently shares only the umbrella and grip with these rain effects.

[WalkCamera](../../Desktop/walk_camera.h) frames the walker over one shoulder, widens on a sprint and reverses sides near the shelter. The diagonal to the camera is swept against buildings. A side wall first reduces the shoulder offset. A wall at the back shortens the boom and suppresses the avatar if it would fill the lens. The other two views and driving keep their existing framing. The small walking aperture filters distant HDR samples while the dialogue aperture still uses its own background and edge passes.

[StreetSky](../../Desktop/street_sky.h) measures how much diffuse sky is visible at pavement and face height outside. A top view of terrain, roofs and leaf crowns covers 340 m including a border for tracing. [skylight.frag](../../Desktop/shaders/skylight.frag) integrates 16 directions out to 77 m. The red channel stores sky access, green and blue the horizontal direction, and alpha the elevation of the path. Foliage is partly transmissive. Sky access shades the ground, walls, heads, hair, clothes and equipment, with a cooler upward fill in the rain. This approximation uses the highest surface per layer and cannot see under a bridge.

The 180 m area moves by 32 texels at a time. Keep the 123-texel trace radius inside the border, and leave room for hysteresis at the edge of the visible field. Changing the set of streamed tiles invalidates both slices. `checkStreetSky` in the desktop session compares partial updates in both axes with a complete render and checks the direction of light next to a building. The phone atlas occupies slot 14 again before the HUD is drawn.

## UE 5.6 street scene

After changing the face atlas run `python3 Tools/cast/complexion.py` to rebuild SkinNormal.png. After changing the accessories in Desktop/people.py, Desktop/headgear.py, Desktop/headphones.py, Desktop/safetywear.py, Desktop/packs.py, Desktop/service_robot.py or Desktop/surfaces.py run `python3 Tools/cast/equipment.py` to refresh the compact Equipment.bin. The desktop renderer uses these pieces from its existing model library. The Unreal import commandlet builds ten character materials from the four maps in this folder. Re-run the import when upgrading to the translucent lenses and unlit sensor rings. The three eyewear shapes keep the curved glass in its own section. Frames and lenses share the head joint. Rebuild both the desktop model library and Equipment.bin when changing these parts.

[HeadgearFit](../../Source/SeoulPlay/CastAccessories.h) measures each actor's rest mesh at the temples and at the inside contact of both nose pads. The lens, arm and pad geometry in [headgear.py](../../Desktop/headgear.py) use the same coordinate system in both renderers. Moving the pads or changing the lens pitch requires rechecking the contact points in `Tests/street_cast_test.cpp`. The [headphones](../../Desktop/headphones.py) scale about the centre of the ear. The crown measurement uses a narrow strip of the haircut under the band. The hinge, slides and padded cups are rigid details within that transform.

The two safety helmet fits follow separate cheek and chin contours. The service robot head uses the same neck joint. Each of its rigid body pieces follows one joint in the clothing palette. Maru 03 has a teal stripe and no parcel bay. Duri 07 wears orange and carries a separate rear case. The desktop version also displays the state of I-eum 08 and MOA on their own curved screens. Equipment record order and appearance keys live in [CastAccessories.h](../../Source/SeoulPlay/CastAccessories.h).

In dialogue light, the nose wings, the bridge and the high cheek each get a different mix of pore relief and reflected light. The desktop shader and the UE skin graph use these regions to vary the surface roughness across a face. After changing [cast_materials.py](../../Tools/cast_materials.py) regenerate the materials in the editor.

[CastSections.h](../../Source/SeoulPlay/CastSections.h) translates each look into material sections. It compacts referenced vertices, builds tangent frames and evaluates poses in metres. [CastStreet.h](../../Source/SeoulPlay/CastStreet.h) chooses appearances from the streamed sidewalks and shared district coordinates. [StreetCastRenderer.h](../../Source/SeoulPlay/StreetCastRenderer.h) handles the UE components, per-person LOD, asynchronous mesh preparation and conversion to centimetres.

Both renderers evaluate the same damped response to a step at each stride phase. The crown, tied hair and close crops are anchored. The fringe and the two sides of a bob or longer style have separate weights. Nearby UE characters update those sections with the face. The desktop shadow and colour passes use matching guide positions. The desktop also uses the speaker's head roll and dampens motion in the rain.

[Lengths](../../Tools/cast/lengths.py) gives each of the seven long cuts a different nape, shoulder depth, sweep and face-framing lengths. The sparse street mesh drops guides while retaining every bend of the long ones. [CastDrape.h](../../Source/SeoulPlay/CastDrape.h) slices the garment and the equipped straps into thirteen cross-sections. Nine planes in each section guide the ends around the shoulders as the head turns. A raised hood redirects the nape before the strands touch the coat. This is a geometric approximation of the upper body, with no per-strand physics simulation. The UE mesh, [desktop vertex shaders](../../Desktop/shaders/drape.glsl), the fine coverage pass and shadow maps share the same fitted planes. The cloth palette and the SPH4 format are unchanged.

## Dialogue rendering on desktop

A close-up uses the player's position or the approach direction for the eye line. Sideways camera placement is limited by the pavement. The head nods and the eyes follow the listener independently of the shoulder motion. In the HDR pass, foreground samples are excluded from the half-resolution background before mip filtering. This keeps the in-focus silhouette out of the defocused shop windows and street lamps. The album, pair camera, photo mode and their print formats continue to use their own framing.

At talking distance the desktop shader blends expression lines according to the face pose. [CastFeatures.h](../../Source/SeoulPlay/CastFeatures.h) sets individual pigment, stubble and lip colour on the original face islands. The skin pass stores a diffusion weight in HDR alpha above 1 and filters in metres, rejecting depth edges, eyes, hair and clothing. Enamel occupies its own alpha range and uses a shorter filter. In the UE street scene, the skin material reads individual traits, pigment marks, atlas position and muscle tension through custom primitive data. UE handles its own diffusion.

[lens_edges.h](../../Desktop/lens_edges.h) draws a crop around the focused heads at the original scene sample rate. Each fragment is depth-tested against the completed scene. The PC lens composites the premultiplied hair, brow and lash coverage over the blurred background before adding rain and exposure. To check the three hair silhouettes from the same angle on repeated runs use the following captures.

```sh
SeoulPlay.exe --capture mira 16 0 1 1840 witnessLegalHQ 119
SeoulPlay.exe --capture sion 17 0 1 1840 residentHQ 34
SeoulPlay.exe --capture taegyeong 29 0 1 1840 witnessHQ 33
```

## Verify

```sh
python3 Tests/cast_skin_test.py
python3 Tests/cast_groom_test.py
python3 Tests/cast_visibility_test.py
g++ -std=c++20 -O2 -ISource/SeoulPlay Tests/speech_test.cpp -o /tmp/speech_test
/tmp/speech_test
g++ -std=c++20 -O2 -ISource/SeoulPlay Tests/cast_test.cpp -o /tmp/cast_test
/tmp/cast_test
g++ -std=c++20 -O2 -ISource/SeoulPlay Tests/wardrobe_test.cpp -o /tmp/wardrobe_test
/tmp/wardrobe_test
g++ -std=c++20 -O2 -ISource/SeoulPlay Tests/street_cast_test.cpp -o /tmp/street_cast_test
/tmp/street_cast_test
```

For a contact sheet on Linux, use the SDL headers and OpenGL library from the [desktop build](../../Desktop/README.md).

```sh
g++ -std=c++20 -O2 -ISource/SeoulPlay -I"$SDL_SDK/x86_64-w64-mingw32/include/SDL2" \
  Tools/cast/contact_sheet.cpp -l:libSDL2-2.0.so.0 -l:libGL.so.1 -o /tmp/sheet
SDL_VIDEODRIVER=offscreen /tmp/sheet /tmp/cast.ppm 480 4 20 -1 9 10 11 12 26 34 47 48
```

Arguments are output, tile width, columns, yaw in degrees, blend channel and one or more cast keys. Select −1 for rest, 0 for a blink, 1 for jaw opening, 2 for smiling, 3 for lip rounding and 4 for raising the brows. Use 17 to inspect a lip closure and 18 to inspect hair motion on a fixed head. Use 5 for full length, 6 for an upper-body shot, 7–12 to inspect individual fitted accessories, 13–14 for a walk or sprint and 15–16 for the prosthesis. Repeat a key eight times to sample eight points of the gait. The tool uses the desktop renderer's actual shaders in studio light.
