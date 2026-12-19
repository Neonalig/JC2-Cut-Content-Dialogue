# Cut Content Dialogue

Restores unused civilian reactions to vehicle stunts. The mod adds the cut reactions to the stock roof and boat voice pools. Each reaction uses the original civilian voice and localization.

The dispatch options restore 24 unused government and military radio lines with their original subtitles. They join Rico's vocal events in `rico_voiceover.bin`, and `JC2CutContentDialogue.asi` raises the events the game lacks.

The pickup options restore the Sloth Demon explanations for black boxes, drug drops, and ancestral skulls. Each clip uses the first dialogue slot in the corresponding pickup script. Pickup changes support the stock game and the verified Enhanced Edition pickup bundles. Other loose overrides retain priority.

[Installation and playtest](INSTALL.md) · [Cut dialogue reference](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2#More_civilian_dialogue)

Building requires Python 3.10+, Node.js, CMake, MSVC for Win32 and the sibling Vortex Extension, Asset Composition and Cut Content World repositories.

```powershell
python Build-Dialogue.py --game 'path/to/Just Cause 2'
```

The builder reads `soundeventmap.bin`, `rico_voiceover.bin` and the three stock pickup templates, then builds and tests the ASI. It verifies every restored clip name against `dialog_mission_specific_lookup.bin`. The package uses the installed game voice banks.

The package contains deltas and in-game settings. Enable the settings from Mods > Cut Content Dialogue and restart JC2.

Traffic Reactions restores 12 unused clips for vehicle thefts, near misses and collisions. Contact Reactions restores 11 for pushes and grapples. Both replace selected slots in the original voice pools. Select Stock Lines for either group to leave those events unchanged.

## Dispatch Radio

| Setting | Lines | Trigger |
| --- | --- | --- |
| Dispatch Announcements | `combat_govdispatch_f_xx_20`, Baby Panay orders increased security | The max heat level rises with chaos during play. Plays with or without heat. |
| Dispatch Escalation | `m_xx_32`, `34` to `36`, reports of violence | Joins the stock pool when heat goes straight to combat. |
| | `f_xx_22`, `23`, hostile spotted | Joins the stock pool when an undetected Rico is spotted. |
| | `f_xx_02`, `04`, `22`, `23` | Search turns back into combat. |
| | `f_xx_07` to `09`, target lost | Combat turns into search, 3 times in 4. |
| | `f_xx_10` to `12`, search called off | Search ends. Plays up to 15 seconds after heat ends. |
| | `f_xx_21`, `24`, `m_xx_33`, `37`, backup granted | Heat rises to level 2, or 4 and 5 without Military Dispatch. Level 3 keeps the stock lines. |
| | `f_xx_16` to `19`, air support on the way | Replace the stock helicopter replies, which name missing `m_xx` clips. |
| Military Dispatch | `combat_mildispatch_m_xx_02`, `03`, pursue the target | Heat rises to level 4 or 5, starts near a military base, or Rico enters a base with heat. |
| | `combat_mildispatch_m_xx_01`, target escaped | Combat turns into search at level 4 or higher or near a military base. |

Restored combat lines play only during government heat. The game spaces all of Rico's vocal events 10 to 30 seconds apart, so the plugin re-posts a missed trigger every 2.5 seconds until a line plays or the trigger expires. Each event also keeps its own cooldown. Military bases use the Cut Content World base list and its Base Response Radius, 600 m by default.

