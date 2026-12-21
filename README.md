# Cut Content Dialogue

Restores unused civilian reactions to vehicle stunts. The mod adds the cut reactions to the stock roof and boat voice pools. Each reaction uses the original civilian voice and localization.

The dispatch options restore 34 unused government dispatch, military dispatch and soldier radio lines with their original subtitles. They join stock vocal pools in `rico_voiceover.bin` or answer game events the stock voiceover leaves silent. `CutContentDialogue.asi` raises the events the game lacks: military base alerts and faction elite voices.

The pickup options restore the Sloth Demon explanations for black boxes, drug drops, and ancestral skulls. Each clip uses the first dialogue slot in the corresponding pickup script. Pickup changes support the stock game and the verified Enhanced Edition pickup bundles. Other loose overrides retain priority.

[Installation and playtest](INSTALL.md) · [Cut dialogue reference](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2#More_civilian_dialogue)

Building requires Python 3.10+, Node.js, CMake, MSVC for Win32 and the sibling Vortex Extension, Asset Composition and Cut Content World repositories.

```powershell
python Build-Dialogue.py --game 'path/to/Just Cause 2'
```

The builder reads `soundeventmap.bin`, `rico_voiceover.bin` and the three stock pickup templates, then builds and tests the ASI. It verifies every restored clip name against `dialog_mission_specific_lookup.bin`. The package uses the installed game voice banks.

The package contains deltas and in-game settings. Enable the settings from Mods > Cut Content Dialogue and restart JC2.

Traffic Reactions restores 12 unused clips for vehicle thefts, near misses and collisions. Contact Reactions restores 11 for pushes and grapples. Both replace selected slots in the original voice pools. Select Stock Lines for either group to leave those events unchanged.

Preview 0.6.7 requests an evade voice when a civilian starts fleeing within 45 m of Rico's honking car in free roam. The native side-jump voice and the restored traffic voice pool use the same event. Install Vehicle Improvements 0.8.16 for pedestrian horn alerts. Diagnostic Logging records flee and side-jump voice requests.

## Dispatch Radio

Dispatch Radio applies after a restart. Military Bases, Faction Voices and Diagnostic Logging apply at once.

| Event | Lines | Cooldown | Probability |
| --- | --- | --- | --- |
| Heat goes straight to combat | Stock pool plus `govdispatch_m_xx_32`, `34` to `36`, reports of violence | Stock | Stock |
| Undetected Rico is spotted | Stock pool plus `govdispatch_f_xx_22`, `23`, hostile spotted | Stock | Stock |
| Heat rises to level 3 | Stock pool plus `govgrunt1_m_xx_17`, `19`, `24`, soldiers call for reinforcements | Stock | Stock |
| Helicopter spawns | `govdispatch_f_xx_16` to `19`, air support inbound, replacing the missing `m_xx` names, plus `govgrunt1_m_xx_23`, backup ETA | Stock | Stock |
| Search turns into combat | `govdispatch_f_xx_02`, `04`, `22`, `23` | 30 to 120 s | 0.8 |
| Combat turns into search | `govdispatch_f_xx_07` to `09`, target lost, `mildispatch_m_xx_01`, target escaped | 30 to 120 s | 0.75 |
| Search ends | `govdispatch_f_xx_10` to `12`, search called off | 60 to 300 s | 0.8 |
| Heat rises to level 2 | `govdispatch_f_xx_21`, `24`, `m_xx_33`, `37`, backup granted | 30 to 120 s | 1 |
| Heat rises to level 4 or 5 | `mildispatch_m_xx_02`, `03`, pursue the target, plus the level 2 lines | 30 to 120 s | 1 |
| Security increases | `govdispatch_f_xx_20`, Baby Panay orders increased security | 10 to 60 s | 1 |
| Heat starts within the base radius, or Rico enters a base with heat | `mildispatch_m_xx_02`, `03`, plus `govgrunt1_m_xx_11`, `25` to `29`, base alerts | 60 to 240 s | 1 |

An event cannot play again until its minimum cooldown passes and always can after its maximum. Probability applies in between. The game also spaces all of Rico's vocal events 10 to 30 seconds apart, so a trigger during that gap stays silent.

The security increase is the game's `ply.heat.increased` event. It fires when chaos crosses the next threshold, alongside the security popup and the extra heat bar segment.

The military base alert needs the plugin and Military Bases. It uses the Cut Content World base list and its Base Response Radius, 600 m by default, and waits 2 minutes between base entries.

Heat level events also fire for faction heat. Install Bug Fixes to keep dispatch silent outside government heat. Bug Fixes lets the security order play at any time.

## Faction Voices

The plugin follows each guerrilla faction's heat on Rico and posts a faction event as it changes. Faction heat only rises when that faction turns on Rico, so fights between factions stay silent. Bug Fixes does not mute these lines.

| Event | Roaches, `f1elite1` | Ular Boys, `f2elite1` | Reapers, `f3elite1` | Cooldown | Probability |
| --- | --- | --- | --- | --- | --- |
| Faction heat rises from zero, or rises again after a search | `07` to `12`, attack | `07` to `12`, attack | `07` to `12`, attack | 30 to 120 s | 1 |
| Faction heat falls for 4 s, the faction lost sight of Rico | `04` to `06`, find him | `01` to `03`, find him | `01` to `03`, search the area | 30 to 120 s | 0.8 |
| Faction heat returns to zero | `01` to `03`, give up | `04` to `06`, give up | `04` to `06`, give up | 60 to 300 s | 1 |

Faction heat index 1 speaks the Roaches lines, 2 the Ular Boys and 3 the Reapers, the order of the game's `msy.fN.popular` events and the voice file names.
