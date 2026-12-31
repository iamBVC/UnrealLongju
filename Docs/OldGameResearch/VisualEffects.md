# Visual effects

## Original behavior

`EffectLib` plays a text script (`.mse`) with any number of groups:

- `Particle`: an emitter (shape, direction, curves over the seconds of its cycle) and the look of its particles (curves over the
  share of their life). Curves are linear and keep their first and last value outside their range.
- `Mesh`: an animated mesh (`.mde`) with one vertex set, opacity and texture coordinate set per frame, and a texture or a list of them (`.ifl`).

Rules that decide the look:

- Time runs in client frames of 1/60 s. Rotation of the emitter, air resistance and the stretch of particles are per frame.
- A particle is a rectangle of twice its size. Billboard types: none and full (face the camera), upright, lying, two and three crossed faces.
- `StretchEnable` turns the particle along its way and lengthens it by `1 + ln(1 + way per frame)`.
- `AttachEnable` moves living particles with the effect. Otherwise they stay where they were born.
- Colors are combined by a texture stage operation, then blended with Direct3D 8 factors, both on display values, not on light.
- The original world is right-handed. Imported meshes, bones and effects are all mirrored along X.

## Unreal implementation

- `UMT2ParticleModuleLegacyEffect` (`Source/Metin2/Effects`) is a Cascade module that runs these rules itself. An imported emitter holds only
  this module, the dynamic parameter module it writes to, and the modules Cascade requires. All values of the script are editable on it.
- Four master materials in `/Game/Materials/Effects` place the corners of sprites, play mesh frames from a texture and reproduce the blending.
  Each element has an instance `M_PS_<effect>_<nn>`; several pictures become a texture array `T_PS_<effect>_SubUV_<nn>`.
- Unreal blends light and applies a film curve afterwards. The material computes the light that gives the original's display value over an average
  background (`Background`), and over a brighter one for elements that only add light (`GlowBackground`), because these lie in layers.
  It is made for the engine's default film curve. `Brightness` scales everything.
- `UMT2MotionEffectComponent` plays the effects of animations. An effect attached to a mesh or bone needs no rotation; one placed in the world
  takes the transform of the character's mesh, which stands at the feet.

## Importing

```text
UnrealEditor-Cmd.exe <project.uproject> -run=MT2ImportEffects -Shared
UnrealEditor-Cmd.exe <project.uproject> -run=MT2ImportEffects [-Only=part+part] [-Shard=0 -Shards=4]
```

Both write assets. Run `-Shared` first: it creates the master materials, meshes and missing pictures all effects use. `-Only` takes parts of script
paths. Several processes may import different shards at the same time. The editor's import window uses the same importer.

## Comparing with the original

`Scripts/LegacyEffects/reference.py` draws scripts with the original's rules, without the client. See its
[README](../../Scripts/LegacyEffects/README.md).

## Known differences

- Many bright layers on top of each other stay slightly less bright and less saturated than in the original, and the result depends on the background.
- Blending with a separate factor per color channel uses one common factor for what is kept of the background.
- Random values are drawn from the same ranges, not in the same order.
- Some scripts name `.mde` files that the client files lack. These elements are left out; the original cannot show them either.

## Leftovers of the first importer

About 110 `PS_` assets have no `.mse` of their own: the first importer also made effects from `.mde` meshes. They and about
1500 `M_PS_`/`T_PS_` assets (12 MB) seem to be used by nothing any more. They are still in `Content`; check the references in the
editor before deleting them, because names ending in a number are stored in two parts and a text search misreads them.
