# Provenance and license: minecraft3d.cp

The interaction model of minecraft3d.cp is inspired by fogleman/Craft
<https://github.com/fogleman/Craft>. The upstream project is a real
first-person game: GLFW window, GLFW_CURSOR_DISABLED pointer lock,
on_key / on_char / on_mouse_button / on_scroll callbacks, WASD movement,
Space jump, left/right click block destroy/create, 1-9 block select,
E cycle, Tab walk/fly, shift zoom, F orthographic toggle, arrow-key mouse
emulation, Enter click emulation, and a yaw/pitch first-person camera with
get_motion_vector().

The C+ port preserves those behaviors using raylib's equivalent APIs
(DisableCursor + GetMouseDelta for pointer-lock look, IsKey*/IsMouseButton*
callbacks, Camera3D perspective/orthographic, GetScreenToWorldRay +
GetRayCollisionBox for voxel picking). No upstream source code is copied:
world generation, voxel physics, GPU rendering and input handling in the
port are original work written for the C+ language.

Upstream license (MIT), retained verbatim:

Copyright (C) 2013 Michael Fogleman

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

raylib 6.2 (vendored in examples/raylib/) is zlib/libpng licensed; its notice
is in THIRD_PARTY_NOTICES.md at the repository root.
