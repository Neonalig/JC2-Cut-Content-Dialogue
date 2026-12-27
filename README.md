# Cut Content Dialogue

![Cut Content Dialogue](artwork/cover.png)

Civilians react to roof and boat stunts, vehicle thefts, near misses, collisions, pushes and grapples. Traffic Reactions restores 12 clips and Contact Reactions restores 11. With [Vehicle Improvements](https://github.com/Neonalig/JC2-Vehicle-Improvements) enabled, pedestrians fleeing a honking car can also shout as they run.

**Faction Introductions** restores Sloth Demon's explanations when you first collect black boxes, drug drops and ancestral skulls. The mod supports the original and [Enhanced Edition](https://github.com/Neonalig/JC2-Enhanced-Edition-FOMOD) pickup scripts. Other loose replacements take priority.

**Dispatch Radio** restores 34 police, military and soldier lines with subtitles. **Military Bases** adds alerts on entering a base with heat or starting a pursuit nearby. **Faction Voices** restores 36 lines for guerrilla attacks, searches and retreats.

The game plays the recordings from your installed voice banks. [Bug Fixes](https://github.com/Neonalig/JC2-Bug-Fixes) keeps government dispatch quiet during faction fights. See the [radio events and cooldowns](RADIO.md) and [cut dialogue reference](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2#More_civilian_dialogue).

## Installation

Requires Steam Just Cause 2, a Win32 ASI loader and [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition). Install and deploy the ZIP through Vortex. Open **Mods > Cut Content Dialogue** in the main or pause menu. Restart after changing voice pools, introductions or Dispatch Radio. Military Bases and Faction Voices apply immediately.

- [Installation and testing](INSTALL.md)
- [Find Just Cause 2 mods on Nexus Mods](https://www.nexusmods.com/games/justcause2/mods)
- [Download Vortex](https://www.nexusmods.com/site/mods/1)

## Build

Use Python 3.10+ and Node.js, with CMake and Visual Studio's Win32 C++ tools. Keep [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition), [Vortex Extension](https://github.com/Neonalig/JC2-Vortex-Extension) and [Cut Content World](https://github.com/Neonalig/JC2-Cut-Content-World) beside this repository. Run from this folder to create the ZIP in `releases/`.

```powershell
python Build-Dialogue.py --game "<game folder>"
```

The builder checks clip names against `dialog_mission_specific_lookup.bin`, builds and tests the ASI, then packages the edits.

Just Cause 2 © 2010 Square Enix Ltd. Developed by Avalanche Studios. All game assets, trademarks and other third-party materials belong to their respective owners. This unofficial project is not affiliated with or endorsed by Square Enix or Avalanche Studios.
