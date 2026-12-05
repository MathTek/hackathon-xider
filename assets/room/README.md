# Pièce 1

`room.usdz` is the complete scan supplied in `Pièce 1/Room/`. XIDER's mesh
widget loads OBJ files, so `room.obj` contains all 32 visible USD meshes with
their transforms baked into the vertex positions. No faces were discarded:
the export contains 3,051 triangles. `room.png` is a small palette made from
the diffuse colors in the USD materials. The USDZ contains no image textures.

`license.txt` contains the attributions supplied with the scan.

`room-display.obj` keeps every face of `room.obj` and turns the geometry
30 degrees around the vertical axis and 80 degrees toward a top-down view.
The Hackathon scene shows this version so the room interiors remain visible.
