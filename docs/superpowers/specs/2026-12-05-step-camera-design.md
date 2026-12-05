# Step-by-step intervention camera

The existing work was synchronized with main, published in four English
Conventional Commits, and opened as MathTek/hackathon-xider#2 before starting this
feature, as requested. Continue on that branch with a dedicated feature commit.

Provide a guided desktop inspection of the ordered route. Suivre starts at P1;
previous/next controls visit one point at a time with a short eased camera
transition. A floating toolbar stays in front of the current view and shows the
step and marker label. Quitter or Escape restores the exact starting camera pose.
The camera frames each surface anchor from its normal, with a stable up axis and
clearance for the controls. This is inspection framing, not computed walkability.

While following or returning, disable manual camera movement, model switching,
overview transforms and plan edits. Preserve all annotations/routes and their
saved bytes. Repeated next/previous inputs remain bounded. Changing step during
a transition starts from the actual current pose. Leaving the scene cancels the
tour and requests immediate restoration on the next host update.

Use a standard-library CameraTour state/interpolation module in the shared core.
Only the desktop host's existing evan subclass changes swapchain views. Shared UI
queues plain poses and receives plain camera/lens values, with no engine binding.
Keep XR tracking unchanged; the shared UI reports desktop availability on Android.
No Python bindings, dependency changes or automatic advancement are needed.
