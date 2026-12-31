# Original effect renderer

Draws `.mse` effects of the original client to PNG files, without the client. The pictures are the reference for the imported Unreal effects.

```powershell
python Scripts/LegacyEffects/reference.py list.txt Saved/LegacyEffects
```

Each line of the list is `path below the dump|camera distance|height it looks at|time,time,...`, for example:

```text
ymir work/pc/warrior/effect/geom_sword_loop.mse|360|100|0.10,0.25,0.50
```

One picture per effect, 220 pixels per time, in front of a gray background. `MT2_CLIENT_DUMP` sets the unpacked client. Needs `numpy` and `Pillow`.
The rules are described in [visual effects](../../Docs/OldGameResearch/VisualEffects.md).
