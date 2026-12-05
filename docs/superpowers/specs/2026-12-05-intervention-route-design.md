# Manual intervention route

Extend the existing access/risk editor with one ordered route per building.
The user requested a route between access points and risk zones. The implementation
choice is a manual polyline with optional surface waypoints; a preference question
was sent, and this is the stated default pending a reply. Direct-only links are
simpler but cannot describe detours. Automatic navigation needs traversability data
that the current OBJ prototype does not contain.

Start at an existing access. Subsequent clicks snap to access/risk annotations or
add nearest-hit surface waypoints. Keep tracing until Terminer; a selected marker
can also be appended explicitly. Retirer point undoes the last step; Effacer tracé
clears only the route. Draw blue segments, direction chevrons and P1/P2 labels.
All anchors remain in original model coordinates and follow rotation/zoom.

Store annotation references by stable ID and free waypoints by position/normal.
Keep existing storage keys and read version-1 plans; version 2 extends the payload
with up to 128 route points. Never replace an unreadable plan. Every edit uses the
existing verified autosave/error/navigation protection. Deleting any referenced
annotation clears the route, with a visible message, to avoid silently connecting
across a missing intervention step. Route edits never remove annotations.

This is a manual sketch with straight segments, with no route search or metric
measurement. A draft can be saved before it reaches another annotation. UI states
show its point count and whether it is still being traced. Preserve desktop and
headset input adapters; shared code only, no Python API or dependency changes.
