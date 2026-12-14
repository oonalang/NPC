# Frame performance

No Crouch and the yellow wall effect previously called their executable-memory
writer on every rendered frame, including a restore on every disabled frame.
That writer switches page permissions twice for each call. They now write
only when the requested state changes, when a patch target changes, or when a
failed transition is retried. Successful transitions also synchronize the ARM
instruction cache. Losing feature access requests the normal restore once.

The results of that optimization are not a guarantee about movement behavior:
No Crouch still has its existing `CanCrouch` semantics. If movement continues
to stutter with the new build, disable it and compare the same route with the
option off to separate the native predicate's behavior from frame overhead.

The cosmetic crosshair already uses the render viewport's center and saved
offsets. The trigger driver no longer samples the camera, clip planes, ray,
screen dimensions and projected viewport merely to draw that crosshair.
Actual target queries keep a fresh camera ray and their existing world/smoke
checks. Target hits, movement and occlusion results are not cached across
updates for this optimization.

ESP skips root/projection work for players behind the camera. For bodies
outside the viewport, it retains counters, edge alerts and snaplines while
skipping names, skeletons, health geometry and decorative styles. A margin
retains partly visible labels and limbs.

The source updater never downloads `Main.cpp`. It recognizes one exact old
toggle block and replaces only those two statements with the three switch
statements. All other bytes, including custom code and line endings, are
retained. Unrecognized or duplicated blocks stop the update before installing
files. The complete original file is backed up. Repeating the update leaves
the already-patched file alone.

Validation covers 300,000 unchanged toggle frames without code writes,
single apply/restore transitions, failed-write retries, late initialization,
offscreen/behind-camera ESP work counts, retained snaplines and counters,
the existing trigger state and world-query checks, and the targeted updater.
Actual FPS, temperatures and movement smoothness require phone measurements.
