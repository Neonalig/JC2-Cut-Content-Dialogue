# Cut Content Dialogue

Requires [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition) and a Win32 ASI loader. [Bug Fixes](https://github.com/Neonalig/JC2-Bug-Fixes) keeps dispatch silent outside government heat. Enable the ZIP in Vortex and deploy. In Mods > Cut Content Dialogue, choose stunt, traffic and contact reactions, faction introductions and dispatch radio. Accept changes and restart JC2. The game creates overrides from its local archives. The supported [Enhanced Edition](https://github.com/Neonalig/JC2-Enhanced-Edition-FOMOD) pickups are composed automatically. Other loose overrides retain priority.

## Playtest

1. Grapple to several occupied civilian cars and stay on their roofs briefly. Switch vehicles between attempts to hear different drivers.
2. Repeat with civilian motorboats. Earlier lines remain in the rotation, so test multiple drivers.
3. On an early save, collect a Reapers black box, a Roaches drug drop, and an Ular Boys skull. Check that the Sloth Demon introduces each collectible at the first native dialogue slot and that all three pickups still register.
4. Try taking civilian vehicles, passing near pedestrians, bumping into civilians on foot and grappling them. Repeat with different voices. Each option replaces selected slots and keeps the other lines in rotation.
5. If a line sounds wrong or fails to play, note the stunt or collectible, the game language, and the selected options.
6. With [Vehicle Improvements](https://github.com/Neonalig/JC2-Vehicle-Improvements) and Traffic Reactions enabled, drive and honk near pedestrians. Listen for scared lines from fleeing civilians and side jumps. Enable Diagnostic Logging and include `Flee near honking car` and `Side jump` voice request lines. The native voice cooldowns still apply.

## Dispatch Radio

Set Dispatch Radio, Military Bases and Faction Voices to Enabled and restart. Rico's own quips share the vocal channel, and each event has a cooldown, so expect some triggers to stay silent. Repeat a step a few times before reporting it.

For diagnostics, set Diagnostic Logging to Enabled and enable Bug Fixes logging. `CutContentDialogue.log` records each base alert as `Heat started ... Posted military.base.` or `Entered ... with heat. Posted military.base.`, and each faction voice as `Faction N heat H. Posted faction.<name>.<report>.` `BugFixes.log` records each radio line as `Played radio line <cue>` or `Muted radio line <cue>`. A `Chained to it` line names a spawner hook another mod placed first. Both mods keep running.

1. Start a fight in a town with no heat. Within a few fights, a male dispatcher should use a new report of violence, such as "This sector is under attack".
2. Raise heat to level 2. Dispatch should say "Backup request granted" or a similar line.
3. Raise heat to level 3. Soldiers may now also say "Hurry... need reinforcements", "Need backup. Send everyone!" or "We need heavier weaponry!".
4. Wait for a helicopter. The female dispatcher should answer the pilot with "Roger, air support inbound", or a soldier says "Backup has been sent. ETA 30 seconds."
5. Break line of sight until the HUD shows search. Dispatch should say "Target lost" or "We lost track of him", or the military dispatcher "Target has escaped". Return into view and listen for "Okay, move in, we got him".
6. Escape fully. "Call off the search" or "No sign of 'em. Return to duty" should play as heat ends.
7. Raise heat to level 4. A different male voice should order "Pursue the target with everything you've got", or dispatch grants backup.
8. Cause chaos until the security popup appears and the heat bar gains a segment. Dispatch should announce Baby Panay's increased security, with or without heat.
9. Start heat within 600 m of a military base, or enter one with heat. Military dispatch or a soldier should alert the base, such as "All units! Shoot on sight!" or "Stay in formation!". The log should show the base and distance.
10. With no heat, wait near a police and rebel fight. With Bug Fixes installed, no dispatch line should play.
11. Attack a Roaches, Ular Boys or Reapers patrol until they shoot back. An elite should shout an attack order such as "All roaches, attack!", "All Ulars attack!" or "All comrades, attack!" in that faction's voice, and the log should show `faction.<name>.combat` with the matching name. Break line of sight for a search line, then escape fully for a give-up line. Report it if the voice or logged name does not match the faction attacked.
12. Watch a fight between two factions without joining in. No elite line should play and the log should show no faction events.
13. Set Faction Voices to Disabled and repeat step 11 without restarting. No elite line should play.
14. Set Military Bases to Disabled and repeat step 9 without restarting. No base alert should play or appear in the log.
15. Set Dispatch Radio to Disabled, restart and repeat steps 1 to 8. Only stock lines should play, and the dispatcher's helicopter replies should be silent again.
16. Report the step, the words heard and both logs for any line that plays at the wrong time or never plays.
