# Classic Overtime source history

The 24 original commits from `cf9a420` through `e031c01` retain their original IDs, parents, authors, dates and trees. The first nine commits visible in the old shallow checkout began at the prototype. Its real parent was the 8.2.5 checkout tip `22fe55a`. That checkout stopped at `a1a3070`. Its parent `8f02774` connects to the original Highwater root.

## Recovered checkpoints

Except for the existing `v8.2.2` tag, these are new labels on existing source commits. They do not imply release dates, publication or a build at every commit.

| Tag | Commit | Provenance |
| --- | --- | --- |
| `classic/7.0.0` | `cf9a420` | Oldest Git source and production assets in the chain |
| `classic/7.0.2-rename` | `c7a1492` | Highwater became Overtime. The plugin kept its internal name |
| `v8.2.2` | `a1a3070` | Exact tag in the recovered Classic checkout. The descriptor at this commit still says 7.0.2 |
| `classic/8.2.5-source` | `043d966` | First 8.2.5 descriptor, after editable content and Rift rig were added in `d07f4e1` |
| `updater/1.1.0` | `3f3eb1f` | Separate installations and shortcuts |
| `updater/1.1.1` | `e4fe28b` | Themed interface and second profile |
| `updater/1.1.2` | `35a9431` | Persist and launch selected installations |
| `updater/1.1.3` and `classic/8.2.5-baseline` | `22fe55a` | Profile names and the direct parent of the 8.2.6 prototype |
| `classic/8.2.6-prototype` | `f1bccaf` | Native kit notification experiment |
| `classic/8.2.6-rc1` | `f824bde` | Initial complete candidate, originally archived without an RC suffix |
| `classic/8.2.6-rc2` | `9ecec8a` | DX12 tests following the save validation repair at `b223b6d` |
| `classic/8.2.6-rc3` | `c5d62b9` | Gameplay radio filtering and the Outpost thumbnail |
| `classic/8.2.6-rc4` | `e031c01` | Early fade of the final pod announcement and audio regression checks |

The 7.0.1 patch notes, earlier 8.2.1 publication, 8.2.3 candidate and 8.2.4 fixes do not establish distinct source revisions in this chain. Historical packaging sometimes used a different version label from the source. No missing revision has been inferred from a filename. The 8.2.5 tag here identifies the source baseline, without asserting a byte-identical rebuild of its distributed package.

## Earlier files without Git ancestry

The [recovery branch](https://github.com/darylbwickham-design/OvertimeClassic/tree/archive/classic-sources/Historical) adds one archival commit to RC4. Its 4,146 indexed files include 8.1.1 development material, available candidate code from 8.2.1 through 8.2.5, original 8.2.2 files, historical packaging scripts and editable art. It preserves 78 pre-alignment models, 78 corrected models, their saved records and the layout. The archive identifies the one normalized include and records nine older package digests. No independent Git commit was recovered for these snapshots. The 8.2.0 record is a package digest only.

The archive adds about 5.5 GB of files when checked out. For the current plugin and its full development history alone, use `git clone --single-branch --branch development-8.2.6 https://github.com/darylbwickham-design/OvertimeClassic.git`.

## What the candidate receipts establish

The [receipts](classic-8.2.6-receipts.json) record the Git ID embedded in each local source ZIP, the corresponding tree, file count, byte lengths and SHA-256 values. Every file in each source archive was compared with its Git blob. The only differences were text line endings. The 8.2.5 baseline and four 8.2.6 Windows packages passed detached signature verification with the [updater public key](../Installer/Updater/Release.pub). Payload hashes are included where a detailed package inventory was available.

The first candidate included the 78 corrected machine bodies, grid and connector changes, workshop and drive accounting, output filters, terrain fitting and dialogue work. Later checkpoints cover the saved recipe definitions, UI and radio fixes. [The ledger](../CLASSIC-TEST-LEDGER.md) separates these tests from the remaining crash, Vulkan, multiplayer and Epic runtime gaps. A separate Water-Tube Boiler interaction UI report was unverified at handover. No new testing or implementation was done for the Git backup.

The Git trees retain the editable content, design sources, art and rig inputs, voice assets, source code, regression tests, updater source and build tools. Repeated source ZIPs would duplicate those trees. The large Windows payloads, SDKs, game files, test profiles, personal logs and private signing material are excluded.

## Scope of the repair plan

These are the original acceptance targets, updated for the RC4 dialogue decision. Check the [test ledger](../CLASSIC-TEST-LEDGER.md) for which combinations actually ran. Keep industrial progression, research gates, drive accounting and the single Highwater plugin intact.

| Area | Checks |
| --- | --- |
| Placement | Verify all 78 bodies and 229 belt lanes. Exercise the first 14 early machines on foundations, including belts, pipes, animation and clearance. Check Rolling Mill spacing and Powered Miner rotation about the node. |
| Workshop | Reserve a workshop seat and drive through construction. Check kiln removal and press placement, 23 replacements, rejection, refunds, dismantling and persistence. |
| Drill | Match the output filter to chalk and other selected products. Retain existing stacks and multi-deposit selection through power cycles and saves. |
| Terrain | Check the single Outpost in desert and Grass Fields, cliff rejection, the Rift crane and displays, and resource seam rendering on DX12 and Vulkan. |
| Audio | Follow an unskipped descent through Overtime's landing acknowledgement and first objective. Check suppression of vanilla gameplay dialogue, alien proximity speech, subtitles, Overtime onboarding, unrelated sounds and reloads. |
| Stability | Track the worker save fault and session cleanup crash separately. Compare 8.2.5 and both probe settings through early progress, Field Drill, autosave, manual save, reload, travel and exit. Allow at least ten minutes after the native line and keep the Vulkan exit investigation separate. |
| Progression | Check MAM prerequisites, icons, multi-parent research, Machine Diagnostics, Production Monitor, Heavy Rolling and Industrial Polymers. Reopen and reload. Measure stale HUD ingredient warnings after milestone completion and preserve shopping lists. |
| Packaging | Check both native clients, complete cooked content, updater compatibility and an isolated new world. Record store and graphics API coverage, warning rates, warm-cache behavior and remaining blockers. |
