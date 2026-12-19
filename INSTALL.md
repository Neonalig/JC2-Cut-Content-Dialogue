# Cut Content Dialogue

Requires Asset Composition 0.9.8 or later and a Win32 ASI loader. Enable the ZIP in Vortex and deploy. In Mods > Cut Content Dialogue, choose stunt, traffic and contact reactions, faction introductions and dispatch radio. Accept changes and restart JC2. The game creates overrides from its local archives. The supported Enhanced Edition pickups are composed automatically. Other loose overrides retain priority.

## Playtest

1. Grapple to several occupied civilian cars and stay on their roofs briefly. Switch vehicles between attempts to hear different drivers.
2. Repeat with civilian motorboats. Earlier lines remain in the rotation, so test multiple drivers.
3. On an early save, collect a Reapers black box, a Roaches drug drop, and an Ular Boys skull. Check that the Sloth Demon introduces each collectible at the first native dialogue slot and that all three pickups still register.
4. Try taking civilian vehicles, passing near pedestrians, bumping into civilians on foot and grappling them. Repeat with different voices. Each option replaces selected slots and keeps the other lines in rotation.
5. If a line sounds wrong or fails to play, note the stunt or collectible, the game language, and the selected options.

## Dispatch Radio

Set **Diagnostic Logging** to Enabled. `JC2CutContentDialogue.log` in the game folder records each trigger as `Requested <event>` and each restored line as `Played <line> for <event>`, `Muted <line> ...` or `The radio channel refused ...`. Rico's own quips share the vocal channel, so a request can take up to 30 seconds to play.

1. Start the game and check the log opens with `dispatch active` and the three dispatch settings.
2. Start a fight in a town with no heat. Within a few fights, a male dispatcher should use one of the new reports of violence, such as "This sector is under attack" or "Calling all units in the area".
3. Raise heat to level 2. Dispatch should say "Backup request granted" or another escalation line, and the log should show `Heat level rose from 1 to 2`.
4. Wait for a helicopter. The female dispatcher should answer the pilot with "Roger, air support inbound" or a similar line.
5. Break line of sight until the HUD shows search. Dispatch should say "Target lost" or "We lost track of him". Return into view and listen for "Okay, move in, we got him".
6. Escape fully. "Call off the search" or "No sign of 'em. Return to duty" should play as heat ends.
7. Raise heat to level 4, or start heat within 600 m of a military base. A different male voice should order "Pursue the target with everything you've got". Escaping at level 4 should give "Target has escaped. Get him!".
8. Cause enough chaos to raise the max heat level, or save just before a threshold and finish it. With or without heat, the dispatcher should announce Baby Panay's increased security, and the log should show `Max heat tier rose from N to N+1`. Loading a save should not play the announcement.
9. With no heat, wait near a police and rebel fight. No restored line should play. A `Muted` line in the log means a trigger fired without government heat.
10. Turn off each dispatch setting in turn and repeat the matching steps. Escalation applies after a restart; the other two apply at once.
11. Report the step, the log and the words heard for any line that plays at the wrong time or never plays.

