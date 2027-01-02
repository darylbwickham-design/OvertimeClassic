# Classic Overtime 8.2.6 release candidate

## RC8

New games with onboarding enabled now begin with the CryoPod 0.3.0 wake-up and transfer. The seat docks in the starting pod before the RC7 monitor briefing. Its movie, separate ADA and effects tracks, captions and landing cue are unchanged. The final pod exit still uses the game's existing sequence.

The transfer is part of Classic. Disable any standalone CryoPod prototype before testing. Back up saves first and test existing Classic saves separately. Compatibility across mod versions is unconfirmed. Use DirectX 12.

## RC7

Play through onboarding to see the revised Pod 03 monitor sequence, including the headset touch and strap grip. The briefing uses separate ADA and display effects tracks, plus 17 English captions. The game still handles the descent and pod exit. Overtime's “Landing confirmed” remains the first custom instruction after landing.

The monitor uses the existing cinematic and does not replace game files. The Master, Dialogue and Sound Effects sliders control the new tracks. The monitor applies a gentler gain curve at high volumes. Gameplay ADA and proximity playback keep the RC6 settings.

## RC6

All 55 ADA radio recordings and all ten artefact proximity recordings now receive a 6 dB gain increase at playback, after the existing recording limiter. Master and Dialogue still control both channels. Start with a lower volume if your settings are near maximum.

Mercer Sphere and Somersloop proximity voices play as audio only. They display no text. Regular ADA subtitles are unchanged. The 55 boosted ADA WAVs are retained, and the artefact WAVs are unchanged.

## RC5

Wild Mercer Spheres and Somersloops can now imitate ADA with the Revision 3 recordings. These messages are lures. They do not update objectives, appear in the message history or replace the last replayable instruction. Real dialogue takes priority. Alt+F8 silences the current line. Nine recordings are eligible. The Survey Control message stays dormant until receipt of a photograph can be verified.

RC4 predates this change.

This development build also balances radio and artefact speech against the recorded vanilla landing dialogue. Each recording has its own gain and peak protection. Master and Dialogue changes apply during playback, including the optional native kit announcement. Pausing the game pauses the lines.

For Satisfactory CL 588266 and SML 3.12.1 on Windows. This is the single Highwater plugin. Test on a new disposable world. Keep the original game and saves separate. Satisfactory Mod Manager can overwrite a manual installation.

## Known issue on Windows

**Vulkan may crash or hang when you quit Satisfactory.** We recommend DirectX 12 for Classic Overtime 8.2.6. In our tests, Vulkan rendered the full Rift sequence before crashing on exit. A separate Vulkan test with only Satisfactory Mod Loader enabled also stalled during shutdown. The cause is still under investigation.

## Changes to test

- Updated 78 machine bodies, belt and pipe connections, housing trim, clearance and moving parts. The Rolling Mill inputs are four metres apart. The Powered Miner pivots around its node near foundations.
- Workshop construction checks the site and reserves a free drive before the build gun commits. Dismantling releases the drive immediately. The starting pool still contains eight drives.
- Compact drills match the output filter to the selected ore, including chalk. Existing stacks and the choice between local deposits are retained.
- Outpost and drill recipes now register before a save loads. This keeps a working drill from losing its selected recipe during loading. Lessons and delivery tiers still control availability.
- Outpost placement samples the Classic footprint for raised terrain. The resource seam uses the revised strata material.
- The Outpost tile and detail panel show the deployed platform and folded Rift.
- Overtime’s “Landing confirmed” replaces the vanilla congratulations at pod exit. The equipment objective still unlocks. Vanilla ADA and alien messages are filtered during gameplay. Kit guidance can start while the Build Gun is open.
- Overtime speech gains 3 dB of trim with peak protection. Master and dialogue volume controls still apply. The existing radio remains the default. The experimental kit presentation is available with `-HWNativeAdaProbe`.

## Testing status

This candidate is for testing on disposable saves. A muted DX12 test build completed two autosaves with a Field Drill and the native kit message in player history. Both load and new-game transitions completed from the menu and from an active world. Neither historical crash occurred in those tests. Later offscreen tests with audio enabled confirmed Overtime speech for landing, kit recovery, deployment and the first upgrade. Signed-in session changes remain unverified. See the test ledger for the limits of these checks. Older saves can have old connector endpoints. Reconnect affected runs only on a disposable copy.
