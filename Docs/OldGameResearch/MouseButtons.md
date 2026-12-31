# Old Client: Mouse Buttons

Sources studied: `uitaskbar.py`, `mousemodule.py`, `game.py`, `uiscript/taskbar.py`,
`uiscript/mousebuttonwindow.py`, `uiscript/rightmousebuttonwindow.py` in the client dump, and
`PythonPlayerInput.cpp` / `PythonPlayerInputMouse.cpp` in the client source.

## Original behavior

The buttons at both sides of the quick slots show what the left and right mouse buttons do. Clicking one opens
its menu above the bar; choosing an entry closes it and changes the picture and tooltip.

| Function | Left | Right | Effect |
|---|---|---|---|
| Attack | default | yes | One strike per click, and more while the button is held |
| Attack automatically | yes | no | One click attacks until the target dies or another click ends it |
| Camera | yes | default | Dragging turns the camera |
| Skill | no | yes | Casts the chosen skill. The menu offers up to six learned active skills |

- Both attack functions walk to the clicked ground, and while held they follow the cursor.
- Ctrl with Attack strikes on the spot. Ctrl with Skill turns the camera instead.
- The middle button always turns the camera.
- With something on the cursor, the left button puts it down and the right button gives it up.
- Attack, automatic attack and camera are remembered in `mouse.cfg`. A chosen skill is not.

## This project

- `UMT2MouseButtonSubsystem` (local player) holds both functions. They are saved in `GameUserSettings.ini`, section `[MT2Mouse]`.
- `AMT2PlayerCharacter::PressMouseButton` / `ReleaseMouseButton` carry them out.
- `/Game/UI/MT2TaskBar` holds the two buttons and `CurrentSkillSlot`, shown in place of the right button while it casts a skill.
- `/Game/UI/MT2MouseButtonMenu` holds both menus. It is a screen of its own so that it stays above the chat.
  Layout, pictures and tooltips are edited in the Blueprint; C++ only fills the skills and reacts to clicks.
- `MT2GenerateUIBlueprintsCommandlet -ItemWindows` creates the menu if it is missing and leaves an existing one alone.

Differences from the original:

- The camera picture shown over the right button while Ctrl is held appears only when that button casts a skill.
- Clicking quickly carries the combo on, as holding the button does.
- Clicking a friendly player walks up to them and stops next to them.

Tried with simulated clicks in a test world and in rendered pictures, not yet in a running game.
