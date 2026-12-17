# Cut Content Dialogue

Restores unused civilian reactions to vehicle stunts. The mod adds the cut reactions to the stock roof and boat voice pools. Each reaction uses the original civilian voice and localization.

[Installation and playtest](INSTALL.md) · [Cut dialogue reference](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2#More_civilian_dialogue)

Build the preview from a Steam installation with Python 3.10 or later.

```powershell
python Build-Dialogue.py --game 'path/to/Just Cause 2'
```

The builder reads `soundeventmap.bin` and verifies the restored clip names against `dialog_mission_specific_lookup.bin`. The package uses the installed game voice banks.
