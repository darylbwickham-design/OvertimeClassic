# Overtime development build

**7.0.2 remains the agreed release.** This directory contains private development work for 8.0.0-dev.3. Keep it separate from release installs, saves, SMM uploads and the public website. Both builds use the same technical plugin name, Highwater.

## Connection changes

This revision moves belt and pipe sockets on development machines. Test in a fresh world or a copy of a dev save. Previously attached lines may need rebuilding. The mesh exporter and native socket table share Tools/Art/district/siting.cjs. The Pipe rack view shows rear ports. End views show the remaining connections.

## Scope

The development catalogue includes 80 buildings, 769 recipes and 103 MAM studies. Its 279 mapped processes cover 52.9% of the 527-recipe plan. Of these, 263 preserve the planned input and output rates. Sixteen more processes connect the new lines to existing production. The development build reaches into era five. Eras six through nine still use the previous campaign where applicable.

There are 32 separate industrial HUB milestones across tiers 1 to 5. The first shipment includes backfill and reinforcing bar. See First-shift.md for the opening route. The second now calls for lifting equipment and utility connections. The third brings rail and road freight into the factory. The fourth needs reinforced belts and tank wagons. The final order includes glass fibre, hoses and thermal skids. Optional research into oxygen conversion, chemical pulping and polymers requires Pattern Cards from the Drawing Archive.

The 32 original machines keep their motion rigs. Eleven have new connection banks. There are 48 additional machines with foundations in Tools/Art/district. Machine-review.md lists the transferred recipes. The designs share structural families, port hardware and related mechanisms. Batch motion follows production progress. Independent rotating equipment coasts under power loss. The game uses the first solid ingredient and product on fitted conveyors and the first matching fluid for sight glass colour. Central tool paths represent the machine's operation and can be shared across recipes. The offline viewer displays a sample recipe for each machine. Vehicles made as freight orders are inventory items. Power generator behaviour and map replacement remain separate work. There is no claim of save compatibility or in-game validation.

## Rebuilding on this workstation

Run these commands from the development directory in PowerShell. The build uses the installed Satisfactory CommunityResources, CSS Unreal toolchain and SML 3.12.1 workspace. The existing 7.0.2 ZIP provides the shared content and is opened read-only. The final packer verifies its checksum.

```powershell
$env:HW_ART6=(New-Item -ItemType Directory -Force ../../tmp/OTDistrictMerged).FullName
node Tools/catalog.cjs
node Tools/cross-check.cjs
node Tools/first-shift.cjs
node Tools/check-goods.cjs
node Tools/fieldbook7.cjs
node Tools/Art/render-parts.cjs
node Tools/district-art.cjs
node Tools/refit.cjs
node Tools/district-volumes.cjs
node Tools/codegen.cjs
node Tools/profile-gallery.cjs
node Tools/district-audit.cjs
node Tools/district-access.cjs
node Tools/district-lines.cjs
node Tools/machine-review.cjs
node Tools/district-viewer.cjs
node Tools/test-district-viewer.cjs
& ./Tools/build.ps1 -Parallel 3 *> ../../tmp/devbuild.log
& ./Tools/cook.ps1 -ReuseGeometry -StockPatch
py Tools/pack-stock.py
$env:HW_ART6=(Resolve-Path ../../tmp/OTProfiles).Path
& ./Tools/cook.ps1 -ReuseGeometry -StockPatch
py Tools/pack-profiles.py
py Tools/dev-package.py
```

Check each exit code before continuing. The development ZIP, coverage ledger, sample lines and searchable register belong in `output/Overtime-Dev`. The campaign proof checks dependencies and port capacity. It cannot certify factory throughput, sustained power supply or in-world movement.
