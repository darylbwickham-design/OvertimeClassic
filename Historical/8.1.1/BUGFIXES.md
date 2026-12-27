# Overtime bugfix list

## Local dev.5 torch check

- In dev.5 the Rolling Mill rear panel reflected the player torch while the Storage Container stayed black. The inner walls now fade over 74 cm to an opaque unlit back panel. Check the transition with the torch aimed at the inner rim. Verify both close up with the torch on, then check from an angle while items enter. Watch for bright edges, reflections and changes to the amber and green markers.

## Local dev.5 changes awaiting playtesting

- Checked 80 machine bodies. Removed 2,654 duplicate triangles across 13 and repeated the duplicate test on the cleaned geometry. Check partial overlaps, animated components and distance transitions in game.
- Verify the recessed belt markers and darker entrances alongside a Miner Mk.1. Check belt and pipe chevrons while switching recipes, including idle and blocked outputs.
- Test the Smelting Furnace with Workshop iron reduction. Every six seconds, six crushed siderite and one charcoal make five iron billets and one furnace slag. Both output lights should be green. Switch to Rich iron smelt and verify that the unused outlet turns grey. Check each label in Production against the actual belt carrying that product.
- Both editions preserve the approved ore and crushed ore icons and model files. Check the new packaging, material finishes and lighting at belt scale.

## Open

- [ ] **Bring the remaining parts up to the Ground Chalk sack’s level of realism**

  Leave raw and crushed ores unchanged. Use the Ground Chalk sack as the benchmark for individual modelling and material detail. Give each part visible signs of how it was made or packed, such as machined edges, winding patterns, folded seams or straps that follow the load. Match the surface finish to the material. Check the silhouette at inventory size and the close-up conveyor model under daylight and factory lighting.

- [ ] **Check every machine for Z-fighting** · Reported after the 8.0.0-dev.4 release

  The affected surfaces and installed version are unconfirmed. Identify the flickering surfaces and record the camera angle and distance. Check for overlapping faces at each level of detail and during animation. Verify the fix in game from the same viewpoints.

- [ ] **Review conveyor openings and direction markers on every machine**

  Match the deep, near-black interior of the vanilla Miner Mk.1 on belt entrances and exits. Let the interior fade into shadow behind the lip so the back panel disappears. Keep the frame, direction markers and passing items readable. Compare in daylight and at night with a belt attached.

  After construction, compare the [Miner Mk.1 outlet](Design/BugReports/miner-built-outlet.png) and [Ore Crusher inlet](Design/BugReports/crusher-built-inlet.png) at night. The miner’s paired chevrons show flow direction. The crusher’s three bars give no directional cue, and its flat back panel makes the inlet look sealed. Recess the opening into the housing and check that ore visibly travels inside before disappearing. Use directional markers on both sides of the frame. Keep their shape legible even when grey and unlit, so players can read direction separately from recipe assignment.

  Compare the [Ore Crusher inlet](Design/BugReports/crusher-inlet-hologram.png) with the [Miner Mk.1 outlet](Design/BugReports/miner-outlet-hologram.png) during placement. The crusher’s orange panel appears close to the outer lip, while the miner’s green panel sits deeper inside the housing. Use the miner as the reference for recess depth. Keep the input and output colours and arrow directions distinct.

  Compare both from matching side and front angles. Check the panel sits inside the frame, the arrows align with the belt centreline and a snapped belt meets the opening without gaps or clipping.

  Check entrances and exits with belts attached and detached, during placement and after construction. Align the markers with the recessed openings and belt snap points. Check that frames, hazard stripes and arrows are easy to read by day and at night. See the [two outlets at night](Design/BugReports/conveyor-outlets-night.png).

- [ ] **Light the outlets assigned to the selected recipe**

  Both openings currently show the same blue markers. Use a light green glow for each assigned outlet and leave unused outlets grey and unlit. Follow the recipe assignment even when the machine is idle, the output is full or no belt is attached. Update the lights when the recipe changes or is cleared.

- [ ] **Show each product’s destination inside the Production screen**

  Dev.5 binds the marker to the manufacturing output slot. Check unpowered Rolled Sheet, then switch recipes and verify the green chevron follows the assigned port. Check the Outlet layout and Outlet marker log entries if the row is blank.

  Put the outlet position and type beside each product in the output panel. Match the physical lights and include a text label so colour alone is never required. Use the perspective of someone facing the outlets. The current guide at the top is easy to miss in the [Crushed Siderite screenshot](Design/BugReports/crushed-siderite-production.png).

  Verify Crushed Siderite on the two-outlet Ore Crusher. The guide says “Right belt” while the screenshot shows a belt attached on the left. Confirm which outlet actually carries the product, then check that the label and light agree. Repeat with multiple products, mixed belts and pipes, and side outlets.

## Awaiting in-game verification

In 8.0.0-dev.4 the scanner and bench use new mineral meshes, smaller crushed fragments and separate HD and compact icon renders. The compact renders have been checked against orange, dark and inventory backgrounds at UI scale. Confirm both reports in the packaged game before closing them.

- [ ] **Bundle straps stand clear of the ingots** · 8.0.0-dev.4 preview

  The original Tin Ingot preview had vertical straps outside its narrower upper layer. Updated the tin, aluminium and steel bands to follow their casting profiles, and wrapped the copper rod bands around the outer bars. Checked front, side and underside renders. Confirm the wraps survive belt LOD transitions.

- [ ] **Ore icons look blocky in the resource scanner** · 8.0.0-dev.3 · Windows Steam CL 588266

  Open the resource scanner and highlight Siderite. Siderite, Chalk and Chalcopyrite appear as clusters of sharply pointed, flat triangular shapes. See the [player screenshot](Design/BugReports/ore-scanner-dev3.png).

  The installed Profiles .ucas and .utoc files match both the full-detail and upload ZIPs byte for byte. The source Siderite icon already shows the faceting. Its model has 84 triangles. Check the source art before changing compression.

  Verify all ten ore icons at scanner size against both the orange selection and dark background. Check that raw ores are easy to distinguish from their crushed products in the inventory.

- [ ] **Crushed ore icons look like large angular shards** · 8.0.0-dev.3

  Open the Crafting Bench and expand Raw Materials. Crushed Siderite and Crushed Chalcopyrite show broad triangular faces. In Relevant Items, raw and crushed Siderite have similar silhouettes. See the [Crafting Bench screenshot](Design/BugReports/crushed-ores-bench-dev3.png).

  Review all crushed ores at actual recipe-list and inventory size. Each should read as a pile of smaller fragments, retain the parent ore’s colours and be easy to tell apart from raw ore with the item count visible.
