# Cut Content Dialogue

Restores unused civilian reactions to vehicle stunts. The mod adds the cut reactions to the stock roof and boat voice pools. Each reaction uses the original civilian voice and localization.

The pickup options restore the Sloth Demon explanations for black boxes, drug drops, and ancestral skulls. Each clip uses the first dialogue slot in the corresponding pickup script. Separate options support the Steam originals and the Enhanced Edition pickup bundles.

[Installation and playtest](INSTALL.md) · [Cut dialogue reference](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2#More_civilian_dialogue)

Building requires Python 3.10+, Node.js and the sibling Vortex Extension repository.

```powershell
python Build-Dialogue.py --game 'path/to/Just Cause 2'
```

The builder reads `soundeventmap.bin` and the three stock pickup templates. It verifies every restored clip name against `dialog_mission_specific_lookup.bin`. The package uses the installed game voice banks.

Add `--enhanced-pickups 'path/to/Enhanced Edition/dropzone'` to include the Enhanced Edition option. The builder checks the three input bundles against their supported hashes.

Traffic Reactions restores 12 unused clips for vehicle thefts, near misses and collisions. Contact Reactions restores 11 for pushes and grapples. Both replace selected slots in the original voice pools. Select Stock Lines for either group to leave those events unchanged.
