# Cut Content Dialogue

Requires Asset Composition 0.9.8 or later. Bug Fixes 0.4.28 or later keeps dispatch silent outside government heat. Enable the ZIP in Vortex and deploy. In Mods > Cut Content Dialogue, choose stunt, traffic and contact reactions, faction introductions and dispatch radio. Accept changes and restart JC2. The game creates overrides from its local archives. The supported Enhanced Edition pickups are composed automatically. Other loose overrides retain priority.

## Playtest

1. Grapple to several occupied civilian cars and stay on their roofs briefly. Switch vehicles between attempts to hear different drivers.
2. Repeat with civilian motorboats. Earlier lines remain in the rotation, so test multiple drivers.
3. On an early save, collect a Reapers black box, a Roaches drug drop, and an Ular Boys skull. Check that the Sloth Demon introduces each collectible at the first native dialogue slot and that all three pickups still register.
4. Try taking civilian vehicles, passing near pedestrians, bumping into civilians on foot and grappling them. Repeat with different voices. Each option replaces selected slots and keeps the other lines in rotation.
5. If a line sounds wrong or fails to play, note the stunt or collectible, the game language, and the selected options.

## Dispatch Radio

Set Dispatch Radio to Enabled and restart. Rico's own quips share the vocal channel, and each event has a cooldown, so expect some triggers to stay silent. Repeat a step a few times before reporting it.

For diagnostics, enable Bug Fixes logging. `JC2BugFixes.log` records each dispatch line as `Played radio line <cue>` or `Muted radio line <cue>`.

1. Start a fight in a town with no heat. Within a few fights, a male dispatcher should use a new report of violence, such as "This sector is under attack".
2. Raise heat to level 2. Dispatch should say "Backup request granted" or a similar line.
3. Wait for a helicopter. The female dispatcher should answer the pilot with "Roger, air support inbound" or a similar line.
4. Break line of sight until the HUD shows search. Dispatch should say "Target lost" or "We lost track of him", or the military dispatcher "Target has escaped". Return into view and listen for "Okay, move in, we got him".
5. Escape fully. "Call off the search" or "No sign of 'em. Return to duty" should play as heat ends.
6. Raise heat to level 4. A different male voice should order "Pursue the target with everything you've got", or dispatch grants backup.
7. Play for at least 10 minutes while destroying government property. With or without heat, dispatch should now and then announce Baby Panay's increased security.
8. With no heat, wait near a police and rebel fight. With Bug Fixes installed, no dispatch line should play.
9. Set Dispatch Radio to Disabled, restart and repeat steps 1 to 6. Only stock lines should play, and helicopter replies should be silent again.
10. Report the step, the words heard and the Bug Fixes log for any line that plays at the wrong time or never plays.
