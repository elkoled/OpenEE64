# Deviations

Where this build departs from the original game on purpose. Each is display, input or sound on the local machine:
the simulation never reads any of it, so games stay in step with the original. Every line of code that departs carries
a `DEVIATION` comment at the site; this file says why. A fix of a mistake the port introduced is not a deviation and
is not listed (it goes back to the original's behaviour).

## Hor+ field of view (widescreen)

- **Code:** `EEHorPlusAngle` and its one caller, `EECameraControl::Update`
  (`src/Empire Earth/Empire Earth/EECameraControl.cpp`).
- **The original's behaviour:** the camera gives the viewport a horizontal angle tuned for 4:3. On a wider view the
  width stays what it was and the top and bottom are cut off: at 16:9 a quarter of the height is lost and the game
  looks zoomed in.
- **What we do:** the angle is widened to keep 4:3's vertical coverage at the view's aspect,
  `fov' = 2 * atan(tan(fov / 2) * aspect / (4 / 3))`. The view's height sets the scale; a wider view shows more at the
  sides and nothing is stretched. The viewport builds its planes from the angle, so its culling widens with it.
- **Off switch:** none.

## Max Zoom

- **Code:** `EECameraZoomOutScale` and its callers in `EECameraControl::SetClippingDistances`, `MoveTo` and `Scroll`
  (`src/Empire Earth/Empire Earth/EECameraControl.cpp`); the setting `mMaxZoom` (`include/ee/EEGamePreferences.h`,
  "Max Zoom" in config.ini) and its slider on the settings' Interface tab; `DX7Rasterizer::DrawTerrainMaterial`
  (`src/Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer DrawTerrain.cpp`), which draws a
  texture's terrain in batches of at most the vertex buffer's 0x98a vertices, as Art of Conquest's does: a farther
  camera gives a texture more triangles than the buffer holds, and the original's one lock wrote past its end.
- **The original's behaviour:** the playing camera zooms out to 20.5 units from its focus, and draws to 35 units.
- **What we do:** Max Zoom, in percent (to 100 in steps of 10, to 500 in steps of 50, to 1000 in steps of 100), lets the camera zoom out that much farther: the
  farthest distance, the rear clipping distance, the scroll step and the speed at which the camera's distance moves
  (`EECameraControl::GoTo`, so a zoom takes the original's time) grow by the same scale, and every angle (the
  pitch, the Hor+ field of view) stays the original's. 0 is the original's camera. The free camera, the far rear
  clipping and the cinematics' camera keep their own distances. The default is 50; the slider names 0 Classic.
- **Off switch:** Max Zoom 0 (Classic).

## The terrain kept on the GPU

- **Code:** `DX7Ground` (`include/dx7/DX7Ground.h`, `src/Low-Level Engine/Graphics Engine/DX7 Display
  Plug-ins/Common/DX7Ground.cpp`), drawn by `DX7Rasterizer::Draw(GETerrainMesh&)` and `DrawWater` and lit by
  `DX7Rasterizer::Light` (`DX7Rasterizer DrawTerrain.cpp`); `GETerrainMesh::GetTilePasses` (Art of Conquest's
  version in its mod), its change journal (`TakeChanges`, marked by the setters that change the ground) and its
  `GetTileReferenceCounts`, `GetWaterTextureIndex` and `GetIsAllVisible`; GX's optimized vertex buffers and its
  ground shading (`GXGROUNDSTATE`, `GXDevice::SetGroundState`, `SetGroundVisibility`).
- **The original's behaviour:** each time the camera moves, the visible terrain is rebuilt on the CPU: its polygons
  texture by texture (`UpdateVisibleTerrain`), every vertex lit (`Light`), moved to camera space and its water and
  seabed rippled (`TransformToCamera`), then copied to the device at every frame (`DrawTerrainMaterial`). The cost
  grows with what the camera sees.
- **What we do:** the map is cut into chunks of 32 by 32 tiles, each built once, in world space, into vertex buffers
  kept on the GPU, and built again only when its ground changes (a building levels it, the editor paints it); the black
  skirt round the map is built once, out to 1024 tiles. The chunks' triangles of one texture are one layer, a buffer for
  the whole map with room for each chunk's in chunk order, so a frame draws a texture's chunks in view side by side in
  one draw (the whole map, zoomed out, a draw a texture); the textures in the original's order, the order it drew its
  materials in, so each tile's layers lie as they did. The GPU lights each vertex as `Light` does (the ambient light and
  the directional lights against its normal, the sum clamped, times its colour), darkens it by the fog of war as
  `UpdateFogOfWar` does (an eighth for each explored tile round the point, a quarter for each in sight, from a texture
  of the tiles' sight given when it changes), and ripples the water and the seabed as `TransformToCamera` does. Each
  tile's textures, their opacities at its corners and their coordinates are the original's (`GetTilePasses`, the rule
  `UpdateVisibleTerrain` had in place, which it now calls), cut into triangles as `AddTilePolys` cuts them and drawn
  texture after texture in the original's order, so the picture is the original's. The differences: a vertex's colour
  table colour is rounded to a byte before it is lit, not after (at most one step of 255); the ripple's sine is the
  GPU's; the skirt reaches the same black horizon from fixed geometry (a space map's only behind it, as Art of Conquest
  lays it).
- **Art of Conquest's space maps:** a space tile's pieces are the original's (`GETerrainMesh::GetTileFaces`, Art of
  Conquest's version in its mod): the fog of war's black over the tile (its quad of alpha -1: as opaque as its corners
  are unexplored, `GXGROUND_FOG`), the shoreline's texture, and the cliff face under the shoreline's line, drawn before
  the ground's textures as its materials 1 to 8 were; no water. Two fixes of the cliff face:
  - its top lies on the ground there (the height of the tile's triangles at the line's end). The original took the
    height of the point the end rounds to, less 0.02 or 0.05: on a slope the face stood above the ground or left a gap
    into space beside it, and on flat ground a slit under the edge;
  - it is lit, by its own normal: level, out into space (away from the corners of the tile that touch land), and at
    each end turned with the faces of the tiles round it that end there, so the light bends round the shore's corners.
    The original drew it white and unlit, as bright turned from the sun as towards it.
- **What the original still does, and what it no longer does:** while the chunks draw, the mesh is told its polygons are
  not wanted (`GETerrainMesh::SetPolygonsWanted`): `UpdateVisibleTerrain` (Empire Earth's and Art of Conquest's) still
  finds the visible tile rows and points, which the units, the ground highlights and the grid read, but lays no
  textures, water, skirts or space pieces; `Light` gathers the lights but lights no vertex; `TransformToCamera` still
  moves the terrain's points to camera space (the highlights and the grid draw on them) but not the water's, and between
  the camera's moves only advances the ripple's clock.
- **The fog of war worked out only when it changes:** the original worked out each visible point's fog of war at every
  frame (`UpdateFogOfWar`), and the terrain kept on the GPU read every tile's sight count at every frame to give the
  device its fog texture (`DX7Ground::UpdateVisibility`). The mesh now counts the changes of the sight counts
  (`GETerrainMesh::GetSightSerial`, moved on by `ReferenceTile`, `DereferenceTile` and `SetTileReferenceCount`) and the
  runs of `UpdateVisibleTerrain` (both versions); `UpdateFogOfWar` leaves the fog as it is while neither, the ground's
  change count and its argument stay as they were, and the texture is given again only once a sight count changed (or
  for another map). The fog drawn is the same.
- **The visible rows are the whole view's:** the original cut the visible tile rows to the span its point arrays hold
  (257 points a side), and zoomed far out over a large map (Max Zoom) the units and trees past it were not drawn.
  While the mesh's polygons are not wanted the rows stay whole (`UpdateVisibleTerrain`, both versions): only the points
  in the arrays' span are made and counted, and the check that stops a view whose polygons overflow the buffers runs
  only while the polygons are made. The visible terrain is also made again when the mesh's `GetPolygonsWanted` has
  changed since it was last made (`EERenderObject::Fn10E8D1`, both versions): the renderer says so at its first draw,
  after the first rows were made, and those stayed cut until the camera next moved.
- **Off switch:** none.

## The models drawn as parts kept on the GPU

- **Code:** `DX7Rasterizer::DrawModelHierarchy` (`DX7Rasterizer DrawModel.cpp`); GX's parts (`GXPART`,
  `GXDevice::DrawPart`, `GXFlushParts`, the `vertex_part` entry points of the fixed-function and caster shaders).
- **The original's behaviour:** each material of each model is drawn on its own every frame: its vertices of the
  model's current frame (blended with the next frame's on the CPU while an animation is between frames) are copied
  into the shared vertex buffer, the material set, and one indexed draw made from the copy. The cost grows with the
  models in view: a whole map, zoomed out, is thousands of draws a frame.
- **What we do:** each material is a part (`GXPART`): the addresses of its vertices in the model's frames, the
  fraction between them, its triangles, its world transform and its colours. GX copies a model's vertices and triangles
  to the GPU once, by their address (a change to the first or the last of them copies them again), and blends the two
  frames in the vertex shader. The parts drawn while the rest of the device's state stays as it was are drawn
  together: one instanced draw for all those with the same texture and triangles. The game blends its models whole (to
  fade them), so blended parts that write Z are grouped too; only the soft edges where two of them overlap may come
  out in another order. Blended parts that write no Z keep their order. A part added to the picture while the fire
  light gathers what glows is drawn as before, its vertices blended on the CPU, as that light is taken from them. The
  sun's shadows take the parts' triangles from the same copies. The picture is the original's.
- **Off switch:** none.

## A graphic's later uses counted first

- **Code:** `EEGraphicObject::LoadMedia` (`src/Empire Earth/Data Pre-Loading Thread/EEGraphicObject.cpp`).
- **The original's behaviour:** each call made the locals of a first load (fifteen maps of frames, the textures'
  descriptions and more) before it looked whether the graphic was loaded already; a later use then only counted
  itself. The render lists call it for every unit and object in view at every frame (`EERenderObject::FillUnit`,
  `FillObject`), a tenth of a far zoom's frame.
- **What we do:** a later use is counted (and waits for the first load) before those locals are made, as the
  original's own path for it does. The first load is unchanged.
- **Off switch:** none.

## The unit picker looks its units up

- **Code:** `EEUnitPicker::Contains`, `AddUnit` and `Clear` (`src/Empire Earth/Graphics Thread/EEUnitPicker.cpp`),
  its set `mUnits` (`include/ee/EEUnitPicker.h`).
- **The original's behaviour:** `Contains` searched the picker's entries one by one, from the last. The render lists
  ask it of every unit they draw at every frame (`EERenderObject::FillRenderLists`), and the entries are as many as
  the units in view: zoomed out, about a million comparisons a frame.
- **What we do:** the picker keeps its entries' units in a set too (added with an entry, emptied with them), and
  `Contains` looks the unit up there. Its answer is the original's.
- **Off switch:** none.

## The render lists are kept lists

- **Code:** `EERenderList`, `EERenderUnitMap` and `EERenderShadowMap` (`include/ee/EERenderLists.h`), filled by
  `EERenderObject::FillUnit`, `FillObject` and the doppelgangers' and drawn by `EEROUnits` and `EEROGroundShadows`.
- **The original's behaviour:** the six lists of units and objects to draw were `std::multimap`s by texture, emptied
  and filled again at every frame: a tree node made and freed for each unit and object in view.
- **What we do:** each is a list that keeps its room from frame to frame, sorted the first time it is walked by
  texture and, within one, in the order the units were added (a stable sort): the multimap's order, so the draws come
  in the original's order. The readers are unchanged.
- **Off switch:** none.

## A model's view test reads the view in place

- **Code:** `GEPhysicalModel::Intersects` (`src/Low-Level Engine/Graphics Engine/GEPhysicalModel.cpp`).
- **The original's behaviour:** it copied the whole viewport (its matrices and planes) to read it, for every unit and
  object the render lists test at every frame (`EERenderObject::IsUnitDrawn`).
- **What we do:** it reads the viewport given; the answer is the same.
- **Off switch:** none.

## The render lists skip empty tiles and keep what they work out for the trees

- **Code:** `EERenderObject::FillRenderLists`, `IsUnitDrawn`, `FillObject` and `GetTreeRecord` (`EERenderObject.cpp`);
  `RTSMap::mTileUsed` and `IsTileUsed`, `RTSTile::mUsed` (`include/ee/EEMap.h`), set by `EETile::AddUnit` and
  `AddDoppelganger` and cleared by `RTSTile::RemoveUnit`, `RemoveAllUnits` and `EETile::RemoveDoppelganger`;
  `GEPhysicalModel::GetViewSphere` and `IsSphereInView` (`GEPhysicalModel.cpp`); `GETerrainMesh::GetChangeSerial`.
- **The original's behaviour:** at every frame it read every visible tile and asked whether the tile is seen
  (`IsVisibleTo`) before looking at its units, most tiles having none; zoomed far out over a large map, a hundred
  thousand tiles. For every tree in view it found the ground's height under it twice (`GetMeshZ`), placed its model and
  tested its bounding sphere against the view (`GEPhysicalModel::Intersects`), and placed it again for the picker.
- **What we do:** the map keeps a byte a tile, set as a unit or a building image goes onto the tile and cleared as its
  last leaves; the walk passes a tile whose byte is clear without reading it, and a tile with no unit and no image
  before its sight test. The same tiles give the same units in the same order. A tree's ground height, its bounding
  sphere in the world and its placing for the picker are kept per tile, each with the camera's yaw, the model and the
  scale it was worked out from, and worked out again when one of them differs, when another tree stands there or when
  the ground changes (the mesh's change count moves on). `Intersects` is two steps, the sphere (`GetViewSphere`) and
  its test against the view (`IsSphereInView`), the original's arithmetic in its order; a kept sphere is tested with the
  second alone, so every answer is the original's. In the orthographic view the test is the original's whole.
- **Off switch:** none.

## The render pools and the unit picker grow

- **Code:** `EERenderLists::mRenderUnits`, `mRenderShadows` and `GrowFullPools` (`include/ee/EERenderLists.h`), read by
  `EERenderObject::FillRenderLists`, `IsUnitDrawn` and the doppelgangers' fills (`EERenderObject.cpp`);
  `EEUnitPicker::Reset` (`EEUnitPicker.cpp`).
- **The original's behaviour:** a frame drew at most 0x200 units and 0x600 map objects (the trees), and the picker held
  at most 0x600 units; the rest, farthest by the order the tiles are walked, were not drawn and could not be pointed at.
  Zoomed far out over a large map (Max Zoom), the trees stopped at a line across the view.
- **What we do:** each pool starts at the original's size and, at the start of a frame after one that filled it,
  holds twice as many (no entry of the last frame is held then); the picker the same. Every unit and tree in view is
  drawn.
- **Off switch:** none.

## The command line's randommap starts a random map

- **Code:** `EERandomMapFromCommandLine` (`src/Empire Earth/Empire Earth/EECommandLine.cpp`), `EEUIEMSEOpen` and
  `EEUIEMSEStartRandomMap` (`EEUIEMainScreenEvents.cpp`, `EEUIESinglePlayerLoadEvents.cpp`), `EEWorld`'s start
  (`EEWorld.cpp`, `gCommandLineRevealMap`).
- **The original's behaviour:** no such command.
- **What we do:** `-randommap <map size> [<seed>]` (0 Tiny to 5 Gigantic; the values bare or in quotes,
  `EECommandValues`) starts, as the main screen first opens, a
  new random map game of the last game's options at that size, the local player and one computer, with that seed (the
  same seed, the same map). The local player has the whole map explored and in sight, as with "my name is methos", and
  the view starts on the map's middle: a map to measure the drawing of the whole of it by.
- **Off switch:** none (without the command, nothing changes).

## The command line's loadgame loads from the main screen

- **Code:** `EELoadGameFromCommandLine` (`src/Empire Earth/Empire Earth/EECommandLine.cpp`), `EEUIEMSEOpen`
  (`EEUIEMainScreenEvents.cpp`), `EEStartLoadingSavedGame` (`EEUIESinglePlayerLoadEvents.cpp`, the Load button's
  loading as a function of its own).
- **The original's behaviour:** `-loadgame "<file>"` starts a local server loading the saved game while the game is
  still starting, before its interface runs, then opens the main menu. In this build the game never came: the main
  menu stayed.
- **What we do:** the saved game is remembered and the game starts as without a command. The main screen, as it first
  opens, posts an event (`EEUIEMSELoadSavedGame`) that loads it from the interface's loop with the Load button's own
  code (the file found as the original finds it, in Saved Games): the screen first opens before that loop runs, and
  a load started then never came either. The name may be given bare as well as in quotes (`-loadgame My Game`, the
  rest of the argument: `EECommandValues`), and without its extension, which is then added (`.ees`,
  `gSavedGameExtension`); the original took only a quoted name, whole. A name with a dash in it is still given in
  quotes: the command line's arguments end at a dash outside quotes.
- **Off switch:** none (without the command, nothing changes).

## Skip Intro Movies

- **Code:** `EEGamePreferences::mSkipIntroMovies` (`include/ee/EEGamePreferences.h`, `EEPreferences.cpp`, "Skip Intro
  Movies" in config.ini), read where `WinMain` plays the intro movies (`src/Empire Earth/Empire Earth/Empire
  Earth.cpp`).
- **The original's behaviour:** the intro movies play at every start, unless the command line hosts or joins a game.
- **What we do:** with "Skip Intro Movies = 1" in config.ini they are not played either (a test that starts the game
  over and over). There is no switch for it in the settings screen.
- **Off switch:** off at first ("Skip Intro Movies = 0").

## A scroll does not end a zoom

- **Code:** `EECameraControl::Scroll` (`src/Empire Earth/Empire Earth/EECameraControl.cpp`).
- **The original's behaviour:** every scroll step makes the camera jump to its whole new pose at once, so scrolling
  while a zoom is still moving ends the zoom there and then.
- **What we do:** while a zoom is moving, a scroll moves the focus at once and leaves the zoom's own move as it is (its
  start, end, progress and speed): the camera's distance and pitch go on to the zoom's end as they would without the
  scroll. With no zoom moving, a scroll is the original's.
- **Off switch:** none.

## The isometric zoom looks down 35 degrees, and the zoom mode is kept

- **Code:** `EEIsIsometricView` and `kCameraIsometricPitch` with their users `EECameraControl::GetPitch`, `MoveTo` and
  `Scroll` (`src/Empire Earth/Empire Earth/EECameraControl.cpp`); `EEGamePreferences::SetZoomStyle`
  (`EEPreferences.cpp`), called by `EEUIEMGTogglePerspective::ProcessEvent` (F2, `EEUIEMainGameEvents.cpp`); the end
  of `EEInitializePart2` (`Empire Earth.cpp`).
- **The original's behaviour:** F2 cycles the camera through the normal, epic and isometric zoom modes (0, 1, 2). In
  the isometric mode the camera keeps the pitch it had when the mode began, mostly the epic zoom's at whatever zoom it
  was, and the wheel moves it in and out along that line. The choice is config.ini's `[Game]` `ZoomStyle`, written
  only when the settings are next saved and read only when the scenario editor closes: each run starts in mode 0.
- **What we do:** the player's isometric mode looks down 35 degrees, turned the default 45 (the scenario editor's
  opening view), at every zoom, scroll and unit followed, however it was reached. Mode 2 of the scenario editor's free
  camera and of a cinematic's camera object (the scenario's `EEACenterCamera`) keeps its own angle. F2 writes
  `ZoomStyle` to config.ini at once, as Alt+Enter writes `Full Screen`, and the camera starts each run in that mode
  (0 when the value is not 0, 1 or 2).
- **Consequences:** the view only; nothing of the simulation, saves or network.
- **Off switch:** none; `ZoomStyle = 0` starts in the normal mode.

## The camera moves at every frame

- **Code:** `EEGraphics::FrameStarting` (`src/Empire Earth/Graphics Thread/EEGraphics.cpp`), `EEPhysics::Tick`
  (`src/Empire Earth/Physics Thread/EEPhysics.cpp`, and Art of Conquest's version in its mod);
  `EEUIEKeyboardScroll::ProcessEvent`, `EEScrollHeldKeys` and `EEHoldScrollDirection`
  (`src/Empire Earth/UI Events/EEUIEScrollZoomEvents.cpp`), `UIHotKey::GetKey` (`include/lle/UIHotKey.h`);
  `EEAScroll::Update` and `EEScrollEdges` (`src/Empire Earth/Actions/EEAScroll.cpp`, and Art of Conquest's texts of
  both in its mod, `src/Art of Conquest/Empire Earth/Actions/EEAScroll.cpp`).
- **The original's behaviour:** the simulation's thread moved the camera (`EECameraControl::Update`) once a pass, by
  the tick's seconds: about 45 times a second here. A held arrow key scrolled one step a pass of the interface thread
  (its speed was the passes' rate: about 470 a second on a 1 ms sleep, another on another machine), and the screen
  edges one step a 25 ms poll (the action `EEAScroll::Update` posted, `Virtual4`). The original's frames came no
  faster than its ticks; at a higher refresh rate most frames showed the frame before's view and the view moved in
  steps, a judder at any frame rate, and a frame saw however many of the interface's steps had come since the last.
- **What we do:** the renderer, at the start of each frame, before the frame reads the view: scrolls for the held arrow
  keys and the screen edges by the seconds the frame is shown for, then moves the camera by them. Those seconds are
  whole frame periods (the median of the last 31 frames' times apart: the display's refresh while the frames keep up
  with it), as many as the time since the frame before covers, the rest carried to the next frame (at most a tenth of a
  second). Under a frame limit (`[Graphics]` `Frame Limit`, below) they are the time from the frame before's slot to
  this one's. The time a frame starts wanders by a few milliseconds (the locks, the thread's turn) while the display
  shows frames at a steady pace: moved by the time gone, the picture moved unevenly from one shown frame to the next,
  about one shown frame in six off by over a quarter of its step on a 180 Hz display. The tick no longer moves it (the
  camera feeds no simulation: only the sound's Doppler pitch reads it). The arrow keys' hotkey event marks its direction
  held (the hotkey fires it each pass while its key is down and the form takes keys); the scroll goes on while the key
  is down and the event came within a tenth of a second. A direction a mod holds (`EEHoldScrollDirection`, through
  `ee.ui.scroll_camera` and `EEModScrollCamera`, `include/ee/EEModUI.h`) counts as its key held, for a tenth of a second
  from its last ask; without a mod none is. Its speed is the original's step for each 1/470 s. The edge
  scroll's `Update` finds the edges the pointer is on and no longer posts the action; the renderer scrolls by them while
  the interface keeps updating them, at the original's step for each 25 ms. Both scroll as fast as before, scaled by the
  zoom and the settings as before, and every frame's step is its time's: the speed is the same at every frame. The
  camera's own moves (a zoom, a jump to a unit, a cinematic's path) advance by real time as they advanced by the ticks'
  seconds. The free camera is moved by the interface thread as before (the scrolls are the renderer's there too). Art of
  Conquest's edge scroll is its own (its mod overrides the action's three functions, and posts it).
- **Off switch:** none.

## The renderer's thread yields between frames instead of sleeping

- **Code:** `RTSGraphics::Main` (`src/RTS Engine/Graphics/RTSGraphics.cpp`); `TSReadWriteLock::WriteLock` and
  `GetWritersWaiting` (`src/Low-Level Engine/Thread System/TSReadWriteLock.cpp`, `include/lle/TSReadWriteLock.h`).
- **The original's behaviour:** after each frame the thread slept a millisecond (`Sleep(1)`): a timer tick, 1 to 2 ms
  here. At a 180 Hz refresh that is a third of the 5.6 ms a frame has, and the frames that ran over the rest missed
  their refresh (about 35 a second). The sleep was also the other threads' turn at the locks each frame takes (the
  world's, the interface's).
- **What we do:** after a frame of a game being played (its simulation's timer running) that took 2 ms or more (the
  presentation's vertical sync paces those), the thread yields (`Sleep(0)`) for 0.15 ms, and on, for at most 2 ms,
  while a writer waits for a read/write lock: the read/write locks count their waiting writers. The gap is the
  waiters' turn: a waiter needs tens of microseconds to wake, and a lock taken again sooner starved it (with no gap a
  load never ended). Any other pass (a load, a menu, a paused game, the lobby) sleeps as before; the test harness's
  frame cap still caps at the call. The simulation runs its ticks as before (45 a second here).
- **Off switch:** none.

## A failed verification and an abort say where

- **Code:** `ESShowVerification`, `ESInitialize` and `ESRecordAbortStack` (`src/Low-Level Engine/Error System/Error
  System.cpp`).
- **The original's behaviour:** a failed verification (`ESVERIFY`) aborted the process without a word, and an uncaught
  exception or a pure virtual call ended it the same way.
- **What we do:** the verification's text (file, line, expression), or for an abort its call stack (each frame's module
  and offset in it, for the link map), goes to the error log (`ESReportMessage`) and the error output first. The
  process still ends as before.
- **Off switch:** none.

## The error log is written

- **Code:** `ESReportMessage` (`src/Low-Level Engine/Error System/Error System.cpp`); called by `ESShowVerification`,
  `ESRecordAbortStack` and the renderer's wgpu error callback (`OnError`, GX.cpp).
- **The original's behaviour:** every start opens a numbered error log in the game's folder (`0_Error.log` to
  `2_Error.log`, in turn: `ESBeginRecording`), but `ESReportMessage`, its writer, was empty in the retail build: the
  log stayed empty.
- **What we do:** `ESReportMessage` writes the message to that log at once. A failed verification, an abort's call
  stack and the renderer's errors go there: the game keeps one error log, its own.
- **Off switch:** none.

## A frame limit

- **Code:** `RTSFrameSlot` and `RTSFrameReady`, called from `RTSGraphics::Main` and `RTSGraphics::Render`
  (`src/RTS Engine/Graphics/RTSGraphics.cpp`), `gRTSFrameClock` and `gRTSFrameLimited` (`include/ee/RTSGraphics.h`),
  read by `FrameSeconds` (`src/Empire Earth/Graphics Thread/EEGraphics.cpp`).
- **The original's behaviour:** no limit: the frames came as fast as the presentation took them.
- **What we do:** config.ini's `[Graphics]` `Frame Limit` (frames a second; 0, the default, is none) gives each frame
  of a game being played a slot on a steady beat at the limit. The frame waits for its slot just before it is
  presented, and the camera moves by the time from slot to slot. On a variable-refresh display (G-Sync, FreeSync),
  which shows a frame when it is presented, a frame's motion is then its time on the screen; without a limit the
  frames run at the display's top rate, where it paces them by vertical sync, and a late frame is shown late with an
  on-time frame's motion. A frame that starts after its slot starts the beat again a period on. Menus, loads and a
  paused game are not limited.
- **Off switch:** `Frame Limit = 0` (the default).

## The civilization builder's frame and backdrop

- **Code:** `kFormBackgroundAnchors` (`src/Empire Earth/User Interface Thread/EEUIAnchorRules.cpp`), read by
  `UIAnchor::AnchorBackground`; `EEAddCivBuilderBackdrop` and `EEUIBBackdrop` in the constructor of `EEUIManager`
  (`src/Empire Earth/User Interface Thread/EEUIManager.cpp`).
- **The original's behaviour:** the civilization builder's picture (`textures\civbuilder_back`) is laid over the whole
  window, like the pictures behind the other menus. It is the frame the builder's lists sit in, so on a window wider
  than 4:3 it stretched away from the lists, which stay with the screen's centred design.
- **What we do:** the frame is held with the design, its height fitted to the window and centred, and a parchment
  (`textures\EEBackground`, the in-game options' picture) is stretched over the whole window behind it, so the
  sides show parchment instead of black.
- **Off switch:** none.

## No minimise under a passing overlay

- **Code:** the focus-lost case of `EEUserInterface::HandleEvent`
  (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`); `PlatWindowMinimizeInBackground`
  (`src/Platform/SDL/PlatWindow.cpp`); `RTSMouseGameDrawsPointer` (ours, `src/RTS Engine/Graphics/RTSMouse.cpp`),
  read by `RTSGraphics::Render` and `RTSMousePointer::Main`.
- **The original's behaviour:** the game minimises itself the moment it stops being the active application. The
  snipping tool (Win+Shift+S), the Game Bar, the emoji panel and the task switcher all take the foreground for a
  moment, so each of them put the game away.
- **What we do:** a windowed game stays on screen. A full-screen game is minimised only once the foreground has gone
  to something that is not such an overlay: a watch looks every 200 ms and drops the request when the game is in
  front again. The rest of the original's handling (input suspended, the pointer recentred and its thread stopped) is
  unchanged. On Linux, macOS and Android the window is not minimised at all (`PlatWindowMinimizeInBackground` does
  nothing there): on Android the controls editor's dialogs take the focus, and minimising would send the player home.
  While the input is suspended the game draws no pointer of its own. The system's pointer shows the game's picture,
  and with the input suspended that was taken as the game's turn to draw its own, at the middle of the window where
  focus loss puts it. The frames and the menus' pointer thread then drew it into the same screen, each saving the
  other's picture as the ground under it, and the picture stayed in the menus once the system's pointer was back (a
  second pointer, still, after Alt+Tab: issue #5). The game's own pointer is drawn only while the mouse is tracked and
  the system's cannot show it (held, frozen, or a picture no system pointer is made of).
- **Off switch:** none.

## The pointer follows the system's pointer

- **Code:** `RTSMouse::Update` (`src/RTS Engine/Graphics/RTSMouse.cpp`); `ISMouse::GetPointer`, `HoldPointer`,
  `Resume` and `Suspend` (`src/Low-Level Engine/Input System/ISMouse.cpp`); one line of
  `EEUserInterface::UpdateInterface`.
- **The original's behaviour:** the game takes the mouse exclusively and never reads the system's pointer. It sums
  the raw movement of the mouse, scaled by the screen's size over the desktop's, the sensitivity setting and the
  smallest movement seen so far. Raw counts ignore the system's pointer speed and acceleration, so on a current mouse
  the pointer drifts and lags.
- **What we do:** the game's pointer is where the system's pointer is, mapped from the part of the window the game's
  picture is shown in onto the screen the game draws. The system's own pointer is hidden over the window, as before,
  and in full screen it is kept inside the picture while the game has the focus, so it cannot wander into the black
  beside a picture of another shape or onto a second display. While the game freezes its pointer (the
  camera's free look, the grab scroll) the system's pointer is held in place and raw movement is read, as those
  controls expect; it comes back where it was.
- **Consequences:** the mouse sensitivity setting no longer changes the pointer's speed (the system's setting does);
  it is still stored. In a window the game's pointer stops at the edge while the system's pointer is outside.
- **Off switch:** none.

## The music's general MIDI instruments are built in

- **Code:** `SEConductor::Resolve` (`src/Low-Level Engine/Sound Engine/SEConductor.cpp`); the set itself is
  `EE.sf2`, embedded by `SEGeneralMIDI.c` next to it.
- **The original's behaviour:** six of the eight songs play some of their parts on general MIDI instruments (harp,
  vibraphone, choir, oboe, orchestra, triangle). The game's files do not contain them: the system's music component
  supplied them from its own collection (`gm.dls`), which exists on Windows only.
- **What we do:** those instruments come from a SoundFont built into the program, the same on every system. It holds
  only what the songs play. A `gm.dls` placed in the music folder (a collection, or a SoundFont under that name) is
  used in its place.
- **Consequences:** those parts sound close to the original's but not identical.
- **Off switch:** none (the file in the music folder).

## Movies are MPEG-1

- **Code:** `DX7Movie::PlayMovie` (`src/Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Movie.cpp`);
  `EEPlayIntroMovies` (both games' texts, `Empire Earth/Empire Earth.cpp`).
- **The original's behaviour:** the movies are Bink files (`.bik`), played by the Bink library; the intro looks up
  `Movies\Sierra.bik` and the others on the data path and skips one it does not find.
- **What we do:** the movies are MPEG-1 program streams (`.mpg`), converted from the installs' Bink files by the
  installer (or `tools/convert_movies.py`) and played by pl_mpeg. The player opens `X.mpg` for whatever name it is
  given; the intro's list names the `.mpg` files, which are what the data holds (it has no `.bik`), so the lookup
  finds them. A full-screen movie (the intro's, a scenario's) is drawn as large as the back buffer allows with its
  shape kept, centred, with black bars on the sides or above and below: the original's intro asked for 640x480, its
  whole screen then, and our back buffer is the chosen resolution ("One screen size"), so the intro asks for the
  whole screen instead, and the black it shows between and after the movies covers the whole back buffer too.
- **Off switch:** none (a movie that is not there is skipped, as before).

## One screen size: the chosen resolution everywhere

- **Code:** the graphics' start, `EEInitializeGraphics`, and the end of the intro movies, `EEPlayIntroMovies`
  (`src/Empire Earth/Empire Earth/Empire Earth.cpp`); `ChangeRasterizer`, `LeaveMap`, `EnterScenarioEditor`,
  `StartLoadingFromEditor` and the game-cancelled case of `HandleMessage`
  (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`); the settings' OK from the main menu,
  `EEUIEGSEOutOfGameOk::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`), and the message
  it posts, 0x4e0 in `EEUserInterface::HandleMessage`.
- **The original's behaviour:** the screen changes size as the game moves between its parts: it opens at 640x480,
  the menus and the scenario editor run at 1024x768, and only a game runs at the resolution chosen in the settings.
- **What we do:** each of those seven calls asks for the chosen resolution, so the game opens at it and the menus,
  the editor and a game all run at it. The calls themselves stay, forced where they were forced, so every screen is
  still set up again where the original set it up.
  A resolution changed in the settings from the main menu is applied when OK is pressed (a message of ours asks for
  the same change of screen); in the original it waited for the next game's start.
  The default resolution is the display's, at 32 bits (`EEInitializeDefaultSettings`,
  `src/Empire Earth/Empire Earth/EEPreferences.cpp`): a first start takes it and the settings' Reset Defaults shows
  it. The original's default is 800x600 at 16 bits, which the game still falls back to when the display's is not
  among the screen's modes.
- **Consequences:** screens laid out in pixels for 1024x768 (the scenario editor) fill only that part of a
  larger screen.
- **Off switch:** none.

## Widescreen layout (UI anchoring)

- **Code:** `UIAnchor` (`src/Low-Level Engine/User Interface/UIAnchor.cpp`, `include/lle/UIAnchor.h`), called as the
  UI tables load (`UIControlsTable`'s constructor, `UIBackgroundTable::Create`); the layout types
  `kLayoutAnchorLeft`, `kLayoutAnchorCenter` and `kLayoutAnchorRight` with `UILayoutUtility::GetHorizontalPoint` and
  `GetDesignWidth`; `UIBackground::GetDesignedWidth` and its use in `UIStretchedTiledBackground::DrawBackground`; the
  HUD's rules, `src/Empire Earth/User Interface Thread/EEUIAnchorRules.cpp`, given to the engine by `EEUIManager`'s
  constructor; `UIAnchor::AnchorForm`, called by `UIForm`'s constructor; `UIAnchor::GetPoint`, used where the game
  places things in code beside the HUD (`EEROUserInterface::SceneStarting`, `EEROUnits::DrawLabels`); the message
  box, which the game lays out in code (`GetDesignScreen`, the constructor and `Open` of `EEUIFError`,
  `src/Empire Earth/User Interface Thread/EEUIFError.cpp`); the frames' pieces (`EEUIBGenericBackground::Open`); the
  post-game screen's epoch bars (`ShowEpochs`, `src/Empire Earth/UI Events/EEUIEPostGameSummaryEvents.cpp`).
- **The original's behaviour:** every control and background of the UI database is laid out as fractions of the
  window, across by its width and down by its height. The design is 4:3, so in a wider window everything is
  stretched sideways.
- **What we do:** the height's scale is used across as well, so nothing is stretched. Each element of the HUD is held
  at the window's left edge, its centre or its right edge, or spans between both edges: the unit panel and the
  production buttons left, the resources and the epoch title centred, the mini map and the control groups right, the
  top bar and the bottom strip across. A group the rule by position would split is listed by id in the rules; the
  rest go by where they lie. A strip that spans the window shows more tiles instead of wider ones, and the strip
  beside the resource bar runs to the right edge behind it. Every other form (menus, set-up screens, pop-ups) keeps
  its composition, centred, but for the controls listed as held at an edge (`kFormControlAnchors`,
  `UIAnchor::SetFormControlRules`: the main menu's build line in the window's top left corner and its copyright notice at the middle of its bottom, held at the window's edges even where the UI scale leaves margins around the design, `UIAnchor::CalculateControlRectangle`; `UIForm::DrawBackground` redraws a rectangle in those margins with the full picture, which draws over its form's rectangle, not only its own); a form that is itself a part of the window (a pop-up) is centred at its 4:3 width, so the
  picture drawn over it is not widened. The two areas of the view the game does not clear because the unit panel and
  the mini map cover them, and the margin unit labels keep from those panels, follow the panels. The message box,
  which the game lays out in code as fractions of the window, is laid out in the centred 4:3 part of it, and the room
  it keeps for a message's lines follows the window's height as the message's font does. A frame's corners, edges and
  ornaments take the height's scale across as well (they took the width's: a 28x38 corner drawn 52x53 at 1920x1080,
  where 39x53 keeps its shape). The post-game screen's epoch bars lie in the centred design. In a window that is
  4:3 or narrower every edge lies where the original puts it, but for that one strip's right edge, which is behind
  the resource bar and the mini map there.
- **Consequences:** a picture that fills the window behind a centred form is still stretched to the window.
- **Off switch:** none.

## The menu buttons' end caps follow the window's height

- **Code:** `UIScalableButton::DrawPolygons` (`src/Low-Level Engine/User Interface/UIScalableButton.cpp`).
- **The original's behaviour:** the wide menu buttons are drawn in three parts: a left and a right end cap and a
  middle stretched between them. The caps are as tall as the button but always as wide as their source pixels. The
  art is drawn for 1024x768, where the menus always ran, so it never showed; at any other height the caps are
  squeezed or widened (at 1080 they are 1.4 times taller and no wider).
- **What we do:** the caps' width is scaled by the window's height over the form's designed height, the scale the
  fonts already take, so the caps keep their shape. At the designed height the scale is 1 and they are drawn as in the
  original.
- **Off switch:** none.

## What a form sizes in pixels takes the form's scale

- **Code:** `UIAnchor::GetScale` (`src/Low-Level Engine/User Interface/UIAnchor.cpp`) and `UIScrollBar::GetWidth`,
  which every user of the 20-pixel size now calls: `UIScrollBar`'s constructor and `SetLocation`, `UIScrollButton`'s
  constructor and its `DrawPolygons` (ours), the scroll bar's strip in `UIListBox` (`include/lle/UIListBox.h`),
  `UITextLabel` and `UIEditBox`, a combo box's row (`UIControlsTable::CreateComboBox`, `UIComboBox::ChangeWidth`,
  `UIFileComboBox`'s constructor) and `UICheckBox`.
- **The original's behaviour:** a scroll bar is 20 pixels wide and its arrows 20 pixels square whatever the window's
  size, and so are a check box and a combo box's row unless their record asks to be scaled to the control. The menus
  were shown at 1024x768 only, where that is their drawn size; in a larger window they stay 20 pixels while
  everything around them grows.
- **What we do:** those sizes are multiplied by the form's scale, the window's height over the height the form was
  designed for (to a whole pixel). The HUD is shown by the original at every size of window with these parts at one
  size, so they have a window height of their own they are made for, 600 (`kMainGamePixelHeight`,
  `include/ee/EEUIAnchorRules.h`; the entry below says why), which stands in for the designed height. The scale is
  1 for a form made in code that gives no designed size (the scenario editor).
- **Consequences:** a form designed for 800x600 took these parts at 20 pixels in a 1024x768 window; it now takes
  them at 26. Radio buttons and three-state check boxes are not changed: the tables' radio buttons all ask to be
  scaled already, and the others are the scenario editor's.
- **Off switch:** none.

## A font its record does not scale takes the form's scale

- **Code:** `UIControlsTable::SetupFont` (`src/Low-Level Engine/User Interface/UIControlsTable.cpp`).
- **The original's behaviour:** a control's record says whether its font is scaled with the window. The records of
  the forms shown in a game say so; most of the menus' do not (the set-up screen, the main menu and its sub-menus),
  as the menus were shown at 1024x768 only. In a larger window their text stays at its 1024x768 size.
- **What we do:** such a font is scaled by the form's scale (`UIAnchor::GetScale`, the entry above), which is what
  a record that asks gets. The HUD's unscaled text (a queued unit's count on its button, a scenario's dialog
  message, the message log) has one size at every size of window in the original, small in a large window. It is
  scaled from the window height it is in proportion at, 600: the HUD's design is twice 800x600, and at that size the
  fonts its records do scale come out at their table sizes (Tahoma 14 in the chat lines, Tahoma 12 in the clock,
  Tahoma 10 in the resource amounts), so the unscaled fonts of the same table beside them fit.
- **Consequences:** in a window higher than 600 the HUD's unscaled text is larger than the original shows it
  (at 1024x768 by 28 %).
- **Off switch:** none.

## Windowed mode

- **Code:** `EEGamePreferences::Load`, `Save` and `SetFullScreen` (`src/Empire Earth/Empire Earth/EEPreferences.cpp`);
  the window's creation and the stored size's check in `WinMain`, `EESetVideoMode` and `EEResizeGameScreen`
  (`src/Empire Earth/Empire Earth/Empire Earth.cpp`); `EEUserInterface::WindowSized`, `WindowSizing`, `RunPass` and
  `ResizeWindow`, `SetFullScreen`, `SwitchScreen`, the world's lock in `ResizeGameScreen`, the mark in `RunPass`,
  messages 0x4e1 and 0x4e2 and the keystroke in `EEPumpWindowEvent` (`src/Empire Earth/User Interface
  Thread/EEUserInterface.cpp`); `FillModes` and the in-game OK (`src/Empire Earth/UI
  Events/EEUIEGameSettingsEvents.cpp`); `GERasterizer::ResizeScreen` (`DX7Rasterizer::ResizeScreen`, `src/Low-Level
  Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer.cpp`); the sleep in `RTSGraphics::Main` (`src/RTS
  Engine/Graphics/RTSGraphics.cpp`); `PlatWindowSetSizeWatch`, `PlatWindowGetPictureSize`, `PlatWindowSetResizable`
  and `PlatWindowCenter` (`src/Platform/SDL/PlatWindow.cpp`); `PrimaryBlt` (`src/Low-Level Engine/Graphics Engine/DX7
  Display Plug-ins/GX/GX.cpp`).
- **The original's behaviour:** the game has a full-screen flag and starts in a framed 640x480 window when it is off,
  but loading the settings sets the flag whatever was stored, so the game always takes the whole screen.
- **What we do:** the flag is stored as `Full Screen` in the configuration (1, the default, is the original's). With 0
  the game runs in a framed window that opens at the chosen resolution; a resolution chosen in the settings resizes
  it. A window the display has no room for is made as large as fits, in the same shape, and the game's picture is
  scaled into it. The window does not minimise when it loses the focus and the pointer is not confined to it (both
  were already so for a window), and its edges do not scroll the map (`EEAScroll::Update`): the pointer leaves by
  them. The game's size is the window's: it follows the window's edge while the player drags it (800x600 at the
  least). Windows and macOS keep the thread that polls the window's events in a loop of their own during the drag, so
  each size is taken from inside that loop, where the UI thread handles no message. That thread is the UI thread: the
  pass its loop makes (its messages, such as a scenario's next dialog line, and the interface's update) is made from
  inside the system's loop too, every tenth of a second, so the game's interface does not stand still for as long as
  the edge is held. The size and the forms' rectangles change together under the UI's lock: a game's start swaps the
  main game form in from another thread, and the swap tells the forms the new one covers by their rectangles. For a
  size only the screen's back buffer and Z-buffer are made again and the forms laid out again: the screen stays set
  up, with its textures, the camera keeps its zoom, and the game view the rectangle it was last given (the whole view,
  or what a cinematic's bars leave of it). The window's edge and its picture go in step: the frame at a size is shown
  before the next size is taken, and a frame drawn before the size changed is not shown (the renderer shows frames of
  the size the window's picture is set to), so that the window's swap chain is set up once for a size. Between two
  sizes of a drag the graphics thread is held, and let run again when the window's size rests; a pause or a resume it
  is asked for is taken without its loop's sleep. Alt+Enter (on macOS Control+Command+F as well) changes between full
  screen and a window while the game runs: the setting is written to the configuration as its one row, and the window
  is made the other kind at once (a window takes the chosen resolution, but no more than four fifths of the display
  each way, in the middle of its display; the game's size is then that window's). The screen is then set up again as
  for another resolution; a game goes on through it with its camera's zoom and its view. That set-up loads every
  texture again, so while a game is loaded (or a movie plays, or the graphics thread is paused) it waits, the game's
  picture being shown in the window as it is, and is made when the load is over, unless the window has been changed
  back by then. With a game going on the world is held for the whole set-up (`ResizeGameScreen`; the original holds it
  for the mini map's redraw only): the simulation loads textures too, and there is no screen to load them onto
  meanwhile. The keystroke is not passed on to the game. On the online lobby's screens the keystroke does the same
  (the lobby calls `SetFullScreen` itself, and the screen is set up again under the lobby's lock). The resolution
  chosen in the settings is not changed by a window's size: it stays one of the listed ones, the full screen's
  resolution and the size a window opens at, and a window takes it again when another one is chosen. The original
  keeps one value for the game's size and the chosen resolution; they are kept apart (`gGameWindowWidth`,
  `gGameWindowHeight`).
- **Consequences:** the game is laid out again for the sizes the window passes through; its controls lay their parts
  out again with it (the two entries below).
- **Off switch:** `Full Screen = 1`.

## A control laid out again lays out its parts

- **Code:** `UIControlsTable::RelayoutControl`, `SetupFont`, `CalculateControlRectangle`,
  `CalculateComboBoxRectangle`, `StretchBitmap` and `StretchBitmaps`; `UIComboBox::Arrange`, `ChangeFont` and its
  three `Get...Rectangle`; `ChangeFont`, `CenterBitmap` and `GetLabelRectangle` of `UICheckBox` and `UIRadioButton`;
  `UILBString::ChangeFont`; `UIScrollBar::SetLocation`; `UIEditBox::ChangeFont`, `Arrange` and
  `ComputeTextRectangle`; `UIGraph::ChangeFont`; `UITLScrolling::ChangeFont` and `SetRectangle`;
  `UITextLabel::CopyData`; `UIForm::SetFormRelayoutEvent` and its use in `RelayoutForm` (all in
  `src/Low-Level Engine/User Interface/`).
- **The original's behaviour:** `RelayoutControl` gives a control made from the tables its new rectangle
  (`SetRectangle`) and font (`ChangeFont`). Most controls only move with that: what they work out when they are made
  stays as it was. A check box's and a radio button's label keeps its rectangle and font and the box its place in
  the row; a combo box keeps its button's size and pictures, its text box's and list's size
  and its font, and is given the table's whole rectangle (the box with its list open); a list keeps its font and line
  height; a scroll bar's arrows keep their size; an edit box keeps its text's rectangle, line count and wrapped
  lines; a graph and a scrolling label keep their font; a picture the table stretched over a button or a bitmap keeps
  its size. A form shows right again once it is closed and opened.
- **What we do:** the window's size now changes while a form is shown (windowed mode), so each of these is worked
  out again from the new rectangle and font, by the arithmetic of the control's constructor (moved into small
  functions both call). A combo box is given the closed rectangle and list height it is made with (`Arrange`);
  `SetRectangle` stays the original's. The civilization builder's lists' font is set up as the game sets it up
  when it makes them. A table's picture is stretched again only while its scale still is what the table gave it, so
  one the game gave the control since, or one it shares, is left alone. The controls keep their text, selection,
  lines and check state. A form can be given a relayout event, which `RelayoutForm` processes last: a form that
  places controls by code, by where its tables' controls lie, places them again there.
- **Consequences:** a combo box's open list is closed by a new layout; a multi-line edit box loses its selection (its
  caret is kept); a scrolled multi-line label stays at the line it showed.
- **Off switch:** none.

## The game's own controls follow a relayout

- **Code:** `EEUIFMainGame::RelayoutForm` and `CopyData`
  (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`);
  `EEUIFError::RelayoutForm`, `LayoutControls` and `CreateMessageFont` (`EEUIFError.cpp`);
  `EEUIBGenericBackground::RelayoutBackground` and `ComputeScale` (`EEUIBGenericBackground.cpp`);
  `EEUIBUpgrade::SetRectangle`, `PlaceCount` and `kUpgradeBorderThickness` (`EEUIBUpgrade.cpp`,
  `include/ee/EEUIBUpgrade.h`); `EEUIFMGStatusBar::SetRectangle`, `GetPartRectangles` and `CreateValueFont`
  (`EEUIFMGStatusBar.cpp`); `EEUIFMGAttribute::SetLocation` and `ChangeFont` (`EEUIFMGAttribute.cpp`);
  `EEUICPortrait::SetRectangle`, `PlaceParts` and `CreateLevelFont` (`EEUICPortrait.cpp`);
  `EEUICUnitIconBar::SetRectangle` and `SetIconRectangle` (`EEUICUnitIconBar.cpp`);
  `EEUIFMGStatusButton::SetRectangle`, `ChangeFont` and `StretchDither` (`EEUIFMGStatusButton.cpp`);
  `EEUICChatLine::ChangeFont` (`EEUICChatLine.cpp`); `EEUICPing::SetRectangle` and `PlaceBars` (`EEUICPing.cpp`);
  `EEUIEPGSERelayout::ProcessEvent`, set by `EEUIEPGSEOpen`, and the star's picture in `AddStatusBar`
  (`src/Empire Earth/UI Events/EEUIEPostGameSummaryEvents.cpp`).
- **The original's behaviour:** when the forms are laid out again (`UIManager::RelayoutAllForms`), a control of the
  tables is given its new rectangle and font and nothing else. The game's own controls work their parts out in their
  constructors, from the rectangle and the font they are made with, and keep them: the selected unit's status bars
  keep their icon, bar and two numbers where they were, the portrait its picture, level number and bars, the
  attribute buttons their level number, the icon bar its icon size and frame, the command buttons their dither and
  the font of their count, the chat lines their fonts, the ping meter its bars. The framed backgrounds keep the scales
  of the window their form was opened in, the main game form its edge-scroll area, the message box its buttons and
  message. All of it is right again once the form has been closed and opened, which makes its controls again.
- **What we do:** each of these controls lays its parts out again when it is given a rectangle or a font, with the
  arithmetic of its constructor, which is moved into one function that both use; what it shows (the unit, the
  values, the counts) is kept. An improvement button's own rectangle is made of the table's as its constructor makes
  it (a pixel less each way), and its parts are placed by the border it is made with, which a button that cannot be
  bought has lost. The framed backgrounds' scales are worked out at each relayout. The main game form sets its
  edge-scroll area again, and with it a shown information message's portrait stretch and chat offset; a fifth of a
  second after its last relayout it has the saved groups' portraits stretched again and resets its panel groups, so
  that the selected unit's panel is filled again as the game does after a
  research: the pictures the status box, the icon bar and the command buttons stretch when they are filled are
  stretched for the new sizes then. Filling the panel lets go of each picture and loads it again, so it is not done
  for every size a dragged window passes through. The message box lays its controls out as when it opens. The
  post-game summary, which makes every player's row of bars, stars and epoch times by code from the first player's
  row of the tables, places them again by it with the form's relayout event, and shows the page it showed.
- **Consequences:** once a resize has settled the selected unit's panel is filled again: its command buttons are
  shown again and the panel's hot keys set again; until then its pictures keep the size they were filled at. An
  information message that is showing while the window changes keeps its portrait's size and the chat lines' place
  under it until it ends.
- **Off switch:** none.

## A scrolling text's time does not depend on its wrapping

- **Code:** `UITLScrolling::ScrollText`, `CopyData`, `GetScrolledPixels`, `AdvanceClock`, `PauseScrolling`,
  `ResumeScrolling` and `StopScrolling` (`src/Low-Level Engine/User Interface/UITLScrolling.cpp`,
  `include/lle/UITLScrolling.h`). The label's one user is the main game form's information message: a scenario's
  dialog line (`EEUIFMainGame::ShowInformation`).
- **The original's behaviour:** when a line is shown, `ScrollText` is given a time (the voice's length and 0.3
  seconds, or the line's duration when it has no sound) and an end delay (the line's duration, or none), and works
  three delays out of them from the lines as the text is wrapped at that moment. Lines that all fit stand for the
  time, then for the end delay. Of more lines than fit the first stand for a start delay, the lines scroll at half a
  line a second, and the end delay is what is left of the time (the one given is dropped). Three polls run the delays,
  the scroll's moving the text a pixel a tick, and the end delay starts when the last line has come into the
  rectangle. So how long a line stays depends on how its text is wrapped: by the end delay given, between a text that
  fits and one that does not; and a text whose lines take longer to scroll than the time has an end delay below zero,
  which in unsigned arithmetic is 49 days: its scrolling never reports its end, the scenario shows no further line,
  and a cinematic that waits for it does not end. The original's layouts wrap the campaigns' lines so that this does
  not happen; a narrow window does not.
- **What we do:** a line stays for the time and the end delay it is given, however its text is wrapped. One clock runs
  from `ScrollText`, and where the lines are is worked out from it at each draw. Lines that fit stand still. Of more
  lines than fit the first stand for the original's start delay, then the lines scroll at the original's half a line a
  second, or as much faster as it takes to have the last line in the rectangle when the time is up, and stand for the
  end delay. A text wrapped again while it is shown (a window resized) is where it would be had it always been wrapped
  so; its time does not change.
- **Consequences:** a text of more lines than fit stays for the end delay it is given as well, which the original
  dropped for it. The original's other `ScrollText` (0x10080383: a speed, two delays and two offsets), which only this
  one called, is gone with the three polls.
- **Off switch:** none.

## The mouse pointer has a scale (the owner's authorship, 2026-11-25)

- **Code:** `RTSMouse::BeginFrame`, `SaveUnder`, `Draw`, `Load`, `GetPointerScale` (ours), `gMouseScale` (ours)
  (`src/RTS Engine/Graphics/RTSMouse.cpp`, `include/ee/EEMouse.h`); `mCursorScale` of `EEGameSettings` (`Cursor
  Scale` in the configuration's `[Game]` section, `EEGamePreferences::Load` and `Save`); the third of the settings'
  scale sliders (`OpenScaleTest`, `ApplyScaleTest`, `src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`).
- **The original's behaviour:** the pointer's 32 x 32 art is copied to the screen pixel for pixel over a 32 x 32
  save-under surface, at every resolution: the larger the screen, the smaller the pointer on it.
- **What we do:** the pointer is drawn at a scale, taken once a frame. `Cursor Scale` is the percent of the art's
  size (100: the original's pixels); 0, the default, fits the pointer to the window's height, where a window 768
  high shows the art at its own size (1024x768: the original's picture exactly) and any other window as large a
  part of itself. The art is stretched over the scaled rectangle, with its top left corner, the hot spot, where
  it was; the save-under surfaces are 192 a side, and the scale ends at 6 (and at a quarter). The settings' slider
  sets it beside the two UI scales (Fit, 50 to 200) and it holds from the pointer's next frame.
- **Consequences:** a pointer at a scale other than 1 is stretched art: smoothed (the renderer leaves the
  transparent colour out of the smoothing), or in blocks with `Texture Filtering = 0`.
- **Off switch:** `Cursor Scale = 100`.

## The UI scale

- **Code:** `UIAnchor` (`SetScale`, `GetShare`, `GetScreen`, `GetDesign`, `CalculateRectangle`,
  `CalculateFormRectangle`, `GetVerticalPoint`, `GetHasMargins`;
  `src/Low-Level Engine/User Interface/UIAnchor.cpp`). Where the tables' layouts become rectangles: `UIForm::Open`
  and `RelayoutForm`, `UIBackground::Open`, `RelayoutBackground` and `GetDesignedWidth`,
  `UIControlsTable::CreateControl`, `RelayoutControl` and `SetupFont`, `EEUIManager::CreateUserDefinedControl`. What
  the game sizes in code beside them: `EEUIBGenericBackground::Open`; the message box (`EEUIFError`'s constructor,
  `Open` and layouts, with `UIForm::SetDesignedSize`); `ShowEpochs` and the gap between the series' bars in
  `src/Empire Earth/UI Events/EEUIEPostGameSummaryEvents.cpp`; `EESetGameViewRectangle`; the letterbox's clears in
  `src/Empire Earth/Graphics Thread/EERenderObject.cpp`; `EEROUserInterface::SceneStarting`; `GetMapScale` in
  `src/Empire Earth/User Interface Thread/EEUIMiniMap.cpp`; the black under a menu in `UIManager::DrawPolygons`. The
  settings: `mMenuUIScale` and `mHUDUIScale` of `EEGameSettings` (`Menu UI Scale` and `HUD UI Scale` in the
  configuration), given to the engine by `EEChangeGameScreen` and applied by the settings' OK (`UIScaleChanged`,
  `src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`; message 0x4e0 in `EEUserInterface::HandleMessage`).
- **The original's behaviour:** every form is laid out as fractions of the window, so its design always fills the
  window, and its art is drawn larger or smaller than its own pixels as the window differs from the size the form
  was drawn for (1024x768 for the menus, 800x600 for most forms shown in a game, 1600x1200 for the HUD).
- **What we do:** two settings give a scale in percent, one for the HUD and one for every other form: 100 shows a
  form's art at its own size, 200 at twice that. 0, the default, fits the form to the window as the original does.
  At a scale, the design of a menu or a pop-up takes the middle of the window: a form that covers the window still
  covers it, so the picture behind a menu fills the window, and a pop-up shrinks about the centre. Such a form is
  not made larger than the window, so a scale above its fit is its fit. The HUD keeps its elements at the window's
  edges: each edge of an element that lies above the middle of the design is held at the window's top and each edge
  below it at the window's bottom, so the bars and panels shrink or grow against their edges and a layer over the
  whole view still covers it. The HUD may be larger than its fit, until its design is as wide as the window or its
  upper and lower thirds meet. The 3D view's rectangle, the two areas of it the game does not clear, the unit labels'
  margin and the mini map's content follow the HUD. What the HUD sizes in pixels (the entries above) takes the
  HUD's share of the window.
- **Consequences:** the letterbox of a cinematic is measured in the HUD's design, so its bars follow the HUD's scale.
  A menu whose backgrounds do not cover the window is drawn over black. A form that is open when the scale changes
  is laid out again, but keeps what it built at its old size (a frame's pieces, pictures made for a control) until it
  is opened again. Text the game draws with its own fixed fonts does not follow the scale, and neither does the
  scenario editor, which is laid out in code in pixels. The mini map's content took the window's width over 800
  across whatever the window's shape; in a window wider than 4:3 it now takes the height's scale across, as the
  widescreen layout holds its frame.
- **Off switch:** both settings at 0 (the default): every rectangle is the one its layout gives.

## A picture is sampled on its own texels

- **Code:** `DX7Rasterizer::Draw` of a bitmap and `SetSampleLimits` above it
  (`src/Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer Draw2D.cpp`); the limit itself is
  the port's: the texture-stage values `GXTSS_SAMPLEMINU` to `GXTSS_SAMPLEMAXV` (`include/gx/GX.h`) and the one
  sampling line of the shader in `GXDevice.cpp`.
- **The original's behaviour:** most of the UI's pictures are cut edge to edge from sheets that hold many of them.
  Smooth sampling reaches half a texel past a cut, so a picture drawn larger than its source takes a little of its
  neighbour in the sheet along its edges: faint lines around buttons and seams between a frame's pieces. The menus
  never showed it, being drawn at their own size; with one screen size they are enlarged, and they do.
- **What we do:** every picture's samples are kept inside its own cut, half a texel in from each edge, so its edge
  shows its own outermost texels and nothing of the neighbour's. A picture that repeats its texture (coordinates
  outside 0..1) is left alone.
- **Consequences:** none at a picture's own size or smaller: no sample reaches the limit there.
- **Off switch:** none.

## One colour depth

- **Code:** `FillModes` and `ShowVideo`'s list in `src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`;
  `EEGamePreferences::Load` (`src/Empire Earth/Empire Earth/EEPreferences.cpp`). The list of sizes itself is the
  port's (`GXDirectDraw::EnumDisplayModes`, `GX.cpp`).
- **The original's behaviour:** the settings' resolution list holds every mode the display driver reports, each in 16
  and in 32 bits ("1024 x 768 x 16 Bit"), and "Game Bit Depth" in the settings file is whatever was chosen.
- **What we do:** the list holds each size once, written with its shape, "1024 x 768 (4:3)", and it is the 32-bit
  mode; the sizes are grouped by shape, the display's own shape first, then from the widest shape to the narrowest
  (the original sorts by width alone); a settings file
  that says 16 is read as 32. The sizes come from the display: the fixed 4:3 and 16:9 sizes (and 1366x768,
  1280x1024, 1920x1200) that fit it, its own size, its own size's half, third and quarter (the smaller sizes whose
  pixels fall on whole display pixels) down to 720 lines, and the 4:3 and 16:9 size of its own height when that
  width is a whole number.
- **Consequences:** a game can no longer be put in 16 bits from the settings. The renderer presents 32-bit frames
  whatever the mode; 16 bits only made the game's own surfaces coarser. The 16-bit modes are still enumerated below
  the settings screen (the original's start-up probe looks one up), and "Texture Bit Depth" is untouched.
- **Off switch:** none.

## The media classes keep their shared parent

- **Code:** `EEGraphicObject`, `EESoundObject`, `EEMusicObject`, `EEGraphicEffect` (`include/ee/`), their parent
  `EEMedia` (`include/ee/EEMedia.h`); `RTSTechTree` (`include/ee/EEPlayer.h`).
- **The original's behaviour:** the base game has no `EEMedia` (its type information names none, and the name is not
  in its exe). There a graphic object and a sound object stand alone, with a virtual destructor and plain
  `LoadMedia`/`UnloadMedia` members called directly; an effect and a song are `UReferenceCounter`s only, 4 bytes
  smaller, without `LoadMedia`/`UnloadMedia`; the media table read by index holds graphic objects. Art of Conquest
  put the four under one parent, `EEMedia`, with `LoadMedia`/`UnloadMedia` virtual, for its list of the media a
  player has loaded. Likewise the base game's `RTSTechTree` is a template, used as `RTSTechTree<long>`, and Art of
  Conquest's a plain class.
- **What we do:** Empire Earth keeps Art of Conquest's arrangement: the four classes derive from `EEMedia`, and
  `RTSTechTree` is the plain class. The functions that load and unload media are one text for both games.
- **Consequences:** none in play. The same functions run on the same objects, reached through the virtual table
  where the base game calls them directly; an effect and a song are one pointer larger. The simulation does not
  read any of it.
- **Off switch:** none.

## Shadow quality

- **Code:** `EEGameSettings::mShadowQuality` (`include/ee/EEGamePreferences.h`, was `mDisplayShadows`) and
  `gShadowQuality` (`include/ee/EERenderObject.h`, was `gDrawGroundShadows`); its loading, saving and default
  (`EEPreferences.cpp`, both games); the settings screen's shadows box (`EEUIEGameSettingsEvents.cpp`, both games);
  `EEROGroundShadows::RenderScene` (`src/Empire Earth/Graphics Thread/EEROGroundShadows.cpp`).
- **The original's behaviour:** "Display Shadows" is on or off. On, the ground shadows are drawn: a round blob or the
  unit's shadow model flattened onto the ground, and the static shadows of trees and other map objects.
- **What we do:** the setting is `[Graphics] Shadow Quality` in config.ini: 0 no shadows, 1 the ground shadows as in the
  original, 2 sun shadows (the default), 3 high sun shadows (sharper: about 512 MB of video memory). At 2 and 3 the
  rasterizer is asked for its sun shadows (`kGECapSunShadows`, below, with `kGESunShadowsStandard` or
  `kGESunShadowsHigh`) and they take the ground shadows' place; a rasterizer without them draws the ground shadows. The settings screen keeps its one shadows box: ticked for 1 to 3; unticking
  sets 0, ticking sets 1, and a ticked box leaves a 2 or a 3 as it is. The byte stays where `mDisplayShadows` was,
  so the settings record keeps its layout. The ground effects that `RenderScene` draws (a farm's field and its crop)
  are drawn with `kGECapGroundDecal` on: they take the sun shadows as the ground does and cast none (a waving crop
  shadowed itself in bands).
- **Consequences:** none in play: the simulation does not read it. "Display Shadows" is no longer read (config.ini is
  made again at the first start).
- **Off switch:** `Shadow Quality = 1` (the default is 2).

## Rasterizer effects

- **Code:** `GERasterizer`'s `kGECap*`, `SetEffect` and `SetSunLight` (`include/lle/GERasterizer.h`);
  `DX7Rasterizer::GetCaps`, `DX7Rasterizer::SetEffect` and `DX7Rasterizer::SetSunLight` (`DX7 Display
  Plug-ins/Common/DX7Rasterizer.cpp`); the two calls of `EEApplyGraphicsEffects` after the rasterizer's start-up
  states (`src/Empire Earth/Empire Earth/Empire Earth.cpp`); `SetSunLight` each frame at the end of
  `EERenderObject::Fn10C036` (`Graphics Thread/EERenderObject.cpp`).
  The effects themselves are GX's (`GX/GXEffects.cpp`, `GX/GXDevice.cpp`) and the settings' reader is ours
  (`src/Empire Earth/Empire Earth/EEGraphicsEffects.cpp`).
- **The original's behaviour:** the rasterizer draws the fixed-function picture. `GetCaps` was never asked anything
  and answered 0; the game's antialiasing setting is forced off and the T&L rasterizer's render state did nothing.
- **What we do:** a rasterizer may draw effects besides the original's picture. The game asks `GetCaps` for each
  (`kGECapAntiAliasing`, `kGECapAmbientOcclusion`, `kGECapPixelLighting`, `kGECapSunShadows`, `kGECapFireLight`,
  `kGECapTextureFiltering`, `kGECapWaterReflections`) and
  switches it with the
  new last virtual `SetEffect`; a rasterizer that has none keeps `GERasterizer`'s, which ignores it. The switches are
  config.ini's `[Graphics]` (`Anti Aliasing` 0 off, 1 FXAA, 2 MSAA 4x; `Ambient Occlusion`,
  `Pixel Lighting`, `Fire Light` and `Water Reflections` 0 or 1; `Texture Filtering` 1 as each texture asks, the
  original's picture, 0 every texture point sampled, the menus' and the units' alike; a missing one written at its
  best) and its `Shadow Quality`
  2 (above). The DX7 rasterizer has all seven, drawn by GX: a 3D view multisampled or smoothed along its edges, the
  ground darkened softly around what stands on it, lit models lit per pixel with a sun highlight, shadow-mapped
  shadows of the lit models from the game's light of the hour (the sun's, the moon's at night: `SetSunLight` hands
  over the light `Fn10C036` picks and the ambient light, as bright as the terrain is lit with them; a shadow takes
  from a surface the sun's share of its light, the moon's shadows 75% of that, so the shadows go and come with the
  light where it hands over between the sun and the moon, and fade as a slope turns from the sun),
  and the light of what the game draws added to its picture (its fires, blasts and beams) on what is around it. What a
  unit only glows with is no such light: the glow sprite batch (`FlushEffectBatch`: lamps, 2D particles, fire trails),
  `EEE3DParticle`, `EEE3DAdditivePass` and `EEE3DIcon` draw with `kGECapLightSource` switched to 0 and back to 1. The
  shadows, the occlusion and the lights darken and light the picture as it is when they are applied, so the game says
  when its world is drawn: `EEROUnits::RenderScene` sets `kGECapShade` to `kGEShadeWorld` after the last of its models,
  before the ghosts, the bars and the effects' pass 5, which are then drawn over the darkened picture in the order they
  always were. `EEROWater::RenderScene` draws the water with `kGECapShadowReceiver` at 1 and sets `kGECapShade` to
  `kGEShadeReceivers` after it: the water's surface takes the shadows by its alpha (the ground beneath it has them as
  the world's). The water mirrors the world over it: the terrain and the lit models, mirrored about the water's level
  into a picture of half the view's size each way, drawn when the world is (`kGEShadeWorld`), rippled by GX's own
  waves and fading to nothing at the shore; `DX7Rasterizer::SetEffect` tells the terrain kept on the GPU
  (`DX7Ground::SetReflecting`) to draw its chunks out of the view whose mirror images are in it, into the reflection
  only.
- **Consequences:** none in play: they change only the picture, and they are on unless switched off. Off, the picture is the
  original's.
- **Off switch:** the `[Graphics]` values at 0 (their defaults are on) and `Shadow Quality` at 1 (its default is 2).

## The sun shadows of what is out of the view

- **Code:** `EERenderObject::FillShadowCasters`, `StretchTiles` and `EEDrawsSunShadows` (new), `IsUnitDrawn`'s
  `inViewTest`, the
  `mCasterOnly` of `FillUnit` and `FillObject` and its field in `EERenderFrameInfo`, `FillRenderLists` (the casters
  filed after the view's own) (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`); `EERenderLists`'
  `mCasterUnits`, `mCasterObjects`, `mMirrorUnits` and `mMirrorObjects` (`include/ee/EERenderLists.h`);
  `EEReflectsWater` (`src/Empire Earth/Empire Earth/EEGraphicsEffects.cpp`); `EEROUnits::RenderScene` (they are
  drawn there);
  `GERasterizer`'s `kGECapShadowCaster`, `DX7Rasterizer::SetEffect` and `DrawModelHierarchy` (a caster only is not
  left out by the models' own view test), and GX's `GXEFFECT_CASTER`.
- **The original's behaviour:** only the units and map objects in the view are drawn (`IsUnitDrawn`: the tiles under
  the view, then each model's bounding sphere against the view's sides). It had no sun shadows.
- **What we do:** while the sun shadows are drawn (Shadow Quality 2 and 3), the units and map objects out of the view
  whose shadows may fall into it are drawn into the shadows only: those on the view's tiles and on the tiles around
  them up to 24 tiles towards the sun (a shadow is at most about 1.7 times as long as its caster is tall: the sun's
  light is laid no lower than 30 degrees), by `IsUnitDrawn`'s rules but for the view's own test (only what the player
  could see on that tile, no dead unit, foundation or flare), and not drawn already. A cloaked unit and one rotting away
  cast none (seen through, they are drawn faded). They are filled as a drawn unit is, but are not picked or selected, do
  not show a range circle and give no ground shadow, and do not count for the battle music or the ambient sounds; the
  rasterizer is told (`kGECapShadowCaster` at 1) that what it is given next only casts shadows. Before, a tower just
  out of the view took its shadow on the ground in view with it. While the water mirrors the world (`[Graphics]`
  `Water Reflections`), what the rasterizer is given so goes into the reflection too, and the units and map objects
  on the tiles up to 8 tiles ahead of the camera that only the reflection reaches (and those on the view's own tiles,
  without the sun shadows) are filed apart and drawn with `kGECapShadowCaster` at 2: into the reflection only, a
  ship's mirror image in the view before the ship.
- **Consequences:** none in play: they change only the picture.
- **Off switch:** `Shadow Quality` at 1 and `Water Reflections` at 0 (nothing is filed).

## Mods

- **Code:** `EEModManager` (`include/ee/EEModManager.h`), `src/Empire Earth/Mods/`, Lua 5.4.7
  (`src/ThirdParty/lua`, unchanged). The openings in the game's own code:
  - `EEShowSinglePlayerScreen` (`Empire Earth.cpp`): the running mods' `Data` folders are put on the data search
    path, ahead of the game's.
  - `EEDbFindFile` (`Database/EEDataTextFile.cpp`, itself not the original's): a db table a mod's script changed is
    served as the mods leave it.
  - `SaveGameToFile` (`Persistent/EESaveLoad.cpp`): the running simulation mods are written after the saved game's
    own bytes.
  - `EEUIESPLELoadFile::ProcessEvent` (`UI Events/EEUIESinglePlayerLoadEvents.cpp`): a save whose mods are not the
    ones running is asked about before it loads.
  - the lobby's join (`EELobbyGame::GetJoinGameRequestHook`, `HandleJoinGameRequestHook`): one of our players' join
    request carries the running simulation mods' checksum (their ids and versions and the values of their settings
    read while the data loads, Startup) after the original's fields, and a host of ours takes one of our players only
    with its own, so a game takes only players of ours with the same simulation mods, in the same order, set the same
    where it matters at start. A setting marked Cosmetic (it changes only how the game looks) never counts, and is
    never sent: each player keeps their own. Their other settings are the host's for a game ("A game with other
    players: the host's settings, a refusal that names the mods, the registry of message kinds", under "## Art of
    Conquest as a mod"). Retail players are matched by the retail identity alone ("The join check of a retail
    install").
  - `EEUIManager::EEUIManager` (`User Interface Thread/EEUIManager.cpp`): the mods' interface events (`ee.ui.on`)
    are one more control event factory and one more form event factory, after the game's; they answer only event ids
    from 0x10000000 (`Mods/EEModUI.cpp`).
  - `EEUIFMainGame::ShowAllBackgrounds` (`User Interface Thread/EEUIFMainGame.cpp`): after it shows every piece of
    the HUD again (a cinematic ends), the resource bar's items a mod hid (`ee.ui.show_item`) are hidden again and the
    others closed up (`EEModUIApplyHUDLists`, `Mods/EEModUI.cpp`). With no item hidden it changes nothing.
  - `EEUserInterface::RunPass` (`User Interface Thread/EEUserInterface.cpp`): after `UpdateInterface`, the open
    forms' "command" handlers run (`EEModUIRunCommandHandlers`, `Mods/EEModUI.cpp`), on the interface's thread as the
    mods' other screen handlers, and their "tick" handlers once after each pass in which the game ran a tick. With no
    mod's "command" or "tick" handler it does nothing.
  - `EEUIManager::CreateUserDefinedControl` (`User Interface Thread/EEUIManager.cpp`): a row of the control type
    0x7e01 (`kModUIArtControl`, which no row of the game's has) is a mod's art control (`ee.ui.control`'s art,
    `EEModUICreateArtControl` in `Mods/EEModUI.cpp`): it draws a list of rectangles of textures, each where the mod's
    define puts it. Art of Conquest's text of the function (its module's override) makes it at the same place.
  - `GEBitmap` (`include/lle/GEBitmap.h`, `GEBitmap.cpp`): two members after the original's, a saturation (1) and a
    round flag (off), set by the art control alone; `DX7Rasterizer::Draw(GEBitmap*)` and the 2D batch (`DX7Rasterizer
    Draw2D.cpp`) give them to the device as stage states of ours (`GXTSS_SATURATION` .. `GXTSS_ROUNDMAXV`): the
    texture's colour mixed toward its grey, and only the ellipse inside the bitmap's texture coordinates drawn, or
    inside the bounds the art control gives (a picture cut at the control's edge keeps its whole ellipse). A bitmap of
    the original's keeps all of them at their start and is drawn as before.
  - `UIForm::RefreshMouseOverControl` (`include/lle/UIForm.h`): public, the control under the pointer set again
    (`SetMouseOverControl`, private), so the art control, whose areas each have their own tip, restarts the tip as
    the pointer moves from one area to another. Nothing of the original calls it.
  - `UIStretchedTiledBackground` (`include/lle/UIStretchedTiledBackground.h`): its count of tiles across is read and
    set (`GetHorizontalCount`, `SetHorizontalCount`), so the resource bar's strip a mod shortens (`ee.ui.show_item`)
    keeps its tiles' width. Nothing of the original calls them.
  - the Game Settings screen (`UI Events/EEUIEGameSettingsEvents.cpp`): its open, its three tab events, OK (in and
    out of a game), Cancel and Reset Defaults each call the Mods page (`Mods/EEModSettingsPage.h`).
  - `WinMain` and the POSIX `main` (`Empire Earth.cpp`): `EEModWaitForRestart` first. A copy of the game the Mods
    page's Restart started (`PlatSystemStartAgain`, platform/PlatMessage.h: Windows starts the program, macOS opens
    the app bundle as a new instance) waits there for the closing one, which would still hold the single-instance
    lock (`PlatSystemWaitForPrevious`). Nothing without a Restart.
  - `ConfigParser::OpenFile` (`WONAPI/WONConfig/ConfigParser.cpp`): the running mods' lines for the config file go
    over the file's own text.
  - `ComponentConfig::GetResourceFile` (`WONAPI/WONGUI/ComponentConfigResource.cpp`) and `ConfigObject::IncludeFile`
    (`WONAPI/WONConfig/ConfigObject.cpp`): a lobby file a running mod has at the same place below its folder stands
    for the game's (`EEModManager::FindStandIn`), the files the lobby's configs name and the configs they include
    alike, and a mod's own lobby file includes the game's files the mod does not have. So the Art of Conquest mod's
    `_GameResource.cfg`, which the game's master file includes, picks its backgrounds. Nothing without a mod that
    has lobby files.
  - `AuthContext` (`WONAPI/WONAuth/AuthContext.cpp`): a running mod's own verifier key stands for the game's.
- **The original's behaviour:** the game has no mods. Its data is its own files, a saved game is a length and that
  many bytes, the load screen loads the selected save, the Game Settings screen has three tabs, and the lobby reads
  its config files as they are.
- **What we do:** a folder in `Mods\` with a `mod.ini` is a mod. the `[Mods]` section of the game's `config.ini` says which run and in which
  order; a mod not listed yet is added off. A running mod's `Data` folder stands for the game's files of the same
  names, and its Lua files (its `main.lua`, or every one when it has none) change the db tables in memory by row and field name before the game reads them.
  Nothing is written to the game's files. A saved game names the simulation mods it was made with, in a block the
  original never reads. While `Mods\` holds a mod, running or not, the Game Settings screen has a fourth tab, Mods:
  the mods in load order with their on / off boxes and Up / Down, and the chosen mod's own settings (its
  `config.ini`); its controls are copies of the screen's own, added to the UI tables in memory. A running mod's
  `Config` folder gives lines for the lobby's config files and a verifier key. Its `Strings\<language>.txt` (UTF-8,
  `key = text`) and its scripts' `ee.text` give the game's strings other texts and add new strings, by key: a string's
  name in `ee/EEStringIDs.h` by one rule (`Mods/EEModStrings.cpp`, `tools/lang_strings.py`); the ids stay the game's
  (`UResourceFile::GetString` asks the mods first, `UResourceFile::sStringOverride`).
- **Consequences:** none without a `Mods` folder: no file is read or written for them, every table is the game's own
  file, a saved game is the original's file byte for byte, the mods' checksum a join request carries is 0, the load screen asks
  nothing about a save made without mods, and the Game Settings screen is the original's.
  With a `Mods` folder holding mods that are all off, only the Game Settings screen differs (its fourth tab, the
  three tabs narrower). With a mod on, the game is what the mod makes it.
- **Off switch:** no `Mods` folder; every line of the `[Mods]` section of the game's `config.ini` at 0 leaves only the Mods tab.

## Data in memory

Where the game holds its data in a shape of our own in place of the original's, so that a mod can say what the
original's shape cannot. Each case is a rule that turns the game's own files into that shape as they load: the
files are not changed, nothing of them is in this repository, and no rule names a row. A mod's script meets the
data in this shape and under these names, never in the original's. With no mod running, every case must leave
the game's answers the original's; each entry says how that was shown. One entry per case.

### The tech tree's prerequisites are a list

- **Code:** `RTSTechTreeNodeData::mPrerequisites`, `EETechTreeNode::mPrerequisiteFlags` (`include/ee/EEPlayer.h`,
  `include/ee/EETechTreeTechID.h`); in both games' units `EETechTreeNode::Load` and `SetPrerequisite`
  (`Tech Tree/EETechTreeNode.cpp`) and `EETechTreeEpoch::Load`; shared: `EETechTreeNode::DependsOn`, `MakeAvailable`,
  `SetScenEditorObsoleted`, `EETechTree::SumCosts`; new: `EETechTreeNode::HasAllPrerequisites`, `RequiresFirstEpoch`,
  `EETechTree::TellModDependents`, and the mods' side (`EEModGetPrerequisites`, `EEModGetDependents`,
  `Mods/EEModDatabase.cpp`; a script's `prerequisites` of a tech tree row, `Mods/EEModScript.cpp`). Art of Conquest's
  three reads of the first field (`EECPDefenseCommander.cpp`, `EEMessage.cpp`, `EEUCBasicCitizen.cpp`) ask
  `GetFirstPrerequisite`.
- **The original's behaviour:** a tech has four prerequisite fields (the record's +0x9c .. +0xa8, the node data's
  +0x5c .. +0x68), an empty one 0, and a byte of flags: 1 for its epoch, 2 / 4 / 8 / 0x10 for the four; the tech is
  available at 0x1f. Loading sets the bits of the empty fields. A researched tech is told to the techs that need it
  by its researched event, whose effects name them.
- **What we do:** a tech holds one list of prerequisites, of any length, and one flag per entry after the epoch's.
  The loader puts the record's four fields into the list in their order and leaves out the empty ones (the db
  file's form is not changed: this is the rule that turns the game's data into ours, and it names no row). A
  running mod's script may give a tech a list of its own (`row.prerequisites = { ... }`, ids or rows' names); the
  loader takes that list in place of the record's, and a researched tech is told to the techs whose script-given
  list names it (the original's own are still told by their events).
- **What is kept exactly:** only the first entry that names a researched tech is met (the original's `else if`
  over the four fields: a tech naming one prerequisite twice never becomes available; Art of Conquest's Epoch Space
  is the one such record, four times -1, and an epoch's own flags are never asked); the order of the entries;
  `DependsOn`'s ways out (a prerequisite that is the tech itself or names no tech ends the walk).
- **What is said differently:** an empty field was tech 0, the first epoch, so every tech with an empty field
  "depended on" the first epoch in the scenario editor's two walks (`DependsOn`, un-obsoleting a tech's
  prerequisites). The list has no empty fields; `RequiresFirstEpoch` states the rule: every tech does, unless one of
  its prerequisites is the tech itself or names no tech. For a record with four filled fields that all name techs
  the original said no; neither game has such a record. `SumCosts` (the computer player's research costs) no longer
  asks for tech 0's cost once per empty field: the first epoch is researched from the start of a game, so that
  call added nothing.
- **Consequences:** none without a mod that gives a tech a list. Measured: three games of Empire Earth and two of
  Art of Conquest (two computer players, seeds 2 / 7 / 13 and 2 / 7), each about 7,300 physics ticks, recorded tick
  by tick on the build before and after: every whole-number, floating-point, terrain, random-number and unit-count
  column the same. With a mod: a second-epoch tech given five prerequisites was researched by the computer after
  the fifth was met, and with a fifth it never researches stayed at four of five and was not researched.
  A mod's list is the simulation's: it belongs to a simulation mod, which both players of a game must have.
- **Off switch:** no running mod whose script sets `prerequisites`.

### A tech's epoch is its epoch field

- **Code:** `EETechTreeNode::mEpoch`, `RTSTechTreeNodeData::mHasNoEpoch` / `mNeedsTechWithoutEpoch` /
  `IsOutsideEpochs`, `EETechTree::GetEpochOf`, `IndexPlacedNodes`, `FindTechsOutsideEpochs`, `mPlacedNodes`, the
  inline `EETechTree::Get` (`include/ee/EEPlayer.h`, `Tech Tree/EETechTree.cpp`); in both games' units
  `EETechTreeEpoch::IndexPlacedNodes`, `Unlock`, `ResearchAll`, `ResearchKind`, `EETechTreeNode::Load`,
  `ResearchNode`; Empire Earth's `EETechTreeEpoch::FindNode`, `Research`, `SetPrerequisite`, `MakeObsolete`; the
  computer player's queues (`EECPBuildManager.cpp`, `EECPUnitManager.cpp`, `EECPResearchManager.cpp`) and the
  scenario editor's tech list (`EESEUITechListBox.cpp`); the mods' side (`EEModGetHasNoEpoch`,
  `Mods/EEModDatabase.cpp`; a script's `epoch` of a tech tree row, `Mods/EEModScript.cpp`,
  `EEModTable::MoveToGroup`).
- **The original's behaviour:** a tech's epoch is computed from its id wherever it is asked, `id / 1000 - 1`, and
  Empire Earth finds a tech at the place `id - the epoch's first id` of its epoch: an epoch holds at most the
  thousand ids after its own, and a tech is researched only with an id of 1000 .. 14999 (Art of Conquest: 15999).
  The record has an epoch field, which the game reads for the epochs' own records only; for a tech it is not read,
  and it does not agree with the id for some of them. Art of Conquest's record has two more fields, "available
  with the epoch" and "researched with the epoch", which its `Unlock`, `ResearchAll` and `ResearchKind` ask.
- **What we do:** a tech's epoch is the epoch the table lists it under, which is what the epoch field says once the
  table is read (`IndexPlacedNodes` writes it to every tech), and the game asks that (`GetEpochOf`). A tech whose
  id would not have found it (listed under another epoch than `id / 1000 - 1`, or not at `id - first`) is held by
  the tree by its id (`mPlacedNodes`); `Get` and Empire Earth's `FindNode` look there when the id's own place does
  not hold the tech. Any id above the epochs' is a tech's. A tech may have no epoch: no epoch then makes it
  available outright or researches it, nor a tech that needs it, directly or through its prerequisites
  (`FindTechsOutsideEpochs`). Art of Conquest's two fields are turned into that as the table loads: a tech whose
  record says "not researched with the epoch" and names no prerequisite has no epoch (the rule names no row); the
  field "available with the epoch" is not asked. A running mod's script reads and writes a tech row's `epoch`: a
  number puts the row under that epoch, `nil` gives the tech none; the record's three fields are not a script's.
- **What is kept exactly:** every tech of both games' tables is listed under the epoch its id gives, in the order
  of its id, at its place: `mPlacedNodes` is empty and every lookup is the original's. Art of Conquest's two fields
  are off for the same 44 techs, and those are the 18 that name no prerequisite and every tech that needs one of
  them, to the end of the chains: `IsOutsideEpochs` says of each tech what the fields said. A tech without an epoch
  stays where the table lists it, which is its place in saved games and in the checksum, and gets the epoch as met
  when that epoch unlocks, as the original's techs not available with their epoch did. An empty place of Empire
  Earth's epochs is still what a lookup of its id gets.
- **Consequences:** none without a mod. Measured with the entry below.
- **Off switch:** no running mod whose script sets a tech's `epoch` or gives a tech an id outside its epoch's.

### The start of a game decides first what it will research

- **Code:** `EETechTree::DecideStartResearch`, `IsAvailableAtStart`, `BlocksAtStart`, `WaiveStartPrerequisites`,
  `mStartResearch` (`Tech Tree/EETechTree.cpp`); both games' `EETechTree::ResearchToEpoch`,
  `EETechTreeEpoch::Unlock`, `EETechTreeNode::IsResearchedAtStart`. `EETechTree::LogStartState` is TEST ONLY.
- **The original's behaviour:** to start a game in an epoch, every epoch before it is unlocked and researched, the
  start epoch is unlocked and its techs of kind 7 researched. Unlocking an epoch makes every tech of it available
  with all its prerequisites met, whatever they are (Art of Conquest: every tech marked available with its epoch);
  the research then walks the techs once, in the order of their ids, and researches the available ones. A tech is
  so available at the start without what it needs.
- **What we do:** before anything is researched the tree works out what the whole of the start's research will
  have researched: the techs it takes whose prerequisites are all among them, to the end of every chain. Unlocking
  an epoch makes available the techs none of whose prerequisites blocks: a prerequisite blocks when it is a tech,
  the scenario has not switched it off, and the start will not have researched it. The others get the epoch as met
  and wait for the rest. The research itself is the original's walk.
- **What is kept exactly:** the order in which the techs are researched and their events run. For both games'
  tables the techs made available are the original's, for every start epoch: each prerequisite of a tech of an
  epoch up to the start is one the start researches, or one switched off by default.
- **Consequences:** none without a mod but for the one case below. A mod's tech that needs something the start does not research (a
  building) is not available at the start of a game that begins in or after its epoch.
- **Measured (this entry, the one above and the one below, in one build):** every tech's available, researched
  and obsolete state and prerequisite flags after the start's research, for each start epoch (14 of Empire Earth,
  15 of Art of Conquest): the same as the build before. Three games of each (two computer players; start epochs
  0 / 8 / 12 and 0 / 9 / 14), about 7,000 physics ticks each, recorded tick by tick: every whole-number,
  floating-point, terrain, random-number and unit-count column the same. With a mod, Empire Earth, start epoch 8:
  a tech of id 50001 listed under the second epoch was researched with it; its event, the table's 1501st, ran its
  effect, the table's 2001st; a tech taken out of the epochs was not researched, nor the three techs that need it.
  A script's `epoch`: the same new tech given epoch 3 was listed under it and researched with it; a tech given
  `nil` was not researched, nor the techs that need it.
  Art of Conquest's techs outside the epochs, as the running game holds them, are the 44 its two fields are off
  for, tech by tech, for every player: what asks the fields (the start, the computer player entering an epoch)
  gets the same answer whoever owns a civilization power.
- **Saved games and scenarios:** they build a player's tree the way a new game does (`ApplySavedState`: the
  scenario's switches, then the start's research for the start epoch, then the saved research, which makes every
  recorded tech available), so the start's answers above are theirs. Read, not run.
- **The one difference from the original, kept on purpose (the owner's decision: a fix):** a tech whose
  prerequisite is a research of the start epoch itself, where a scenario has switched both on and they are off by
  default. The start researches the upgrades of its epoch, not its researches, so the prerequisite is not
  researched; the original made the tech available all the same, since it asked no prerequisite at the start,
  and here it waits. The tables hold one such pair, in Art of Conquest's thirteenth epoch, and the prerequisite's
  record has no researched event, so nothing in the original could ever meet it: there the tech existed only by
  the start's blanket. Worked out for every player of every campaign scenario of both games from the scenario
  files, with each scenario's switches and recorded research (37 scenarios and 236 players of Empire Earth, 18
  and 134 of Art of Conquest): no tech differs in Empire Earth; in Art of Conquest that one tech does, for 8
  players of three scenarios of one campaign, each a player whose saved research does not record it. A player
  whose saved research records it has it as before (played: one of the three scenarios).
- **Off switch:** none. Without a mod the answers are the original's but for the one case above.

### The number of epochs is what the table holds

- **Code:** `gEpochCount`, `EEEpochArray` (`include/ee/EETechTreeTechID.h`, `Tech Tree/EETechTree.cpp`);
  `EETechTree::mEpochs`, `EETechTree::Load`, `operator=`; the computer player's `EECPBuildManager::mQueues`,
  `EECPResearchManager::mEpochIDs`, `EECPUnitManager::mRequests`; `EEMusicObject::mInEpoch`, `sSongs`, `sShuffled`;
  every place that counted the epochs or asked whether an id is an epoch's (the tech tree, the computer player,
  the game options, the lobby, the scenario editor and scenario objects, the post-game summary).
- **The original's behaviour:** the number of epochs is a constant of the program, 14 in Empire Earth and 15 in Art
  of Conquest, written out wherever the epochs are counted, as the size of seven arrays, and as one less (the last
  epoch) or one more (the lobby's list with its "random" line) in a few places. The tech tree's loader reads that
  many epochs from the table.
- **What we do:** one number, `gEpochCount`, read where the constant was. It starts as the original's and becomes
  the number of epochs the table holds when the tech tree is read: the loader reads the original's number, then on
  to the file's end (an epoch's id is its place). The arrays are made with the count as it stands. The music's
  lists are made before the tech tree is read, so `EEMusicObject::ClearAll` empties the lists there are, not
  `gEpochCount` of them (Art of Conquest's table raises it to 15: the game crashed as it quit).
- **What is kept exactly:** the saved-game forms that name a count of their own (Art of Conquest reading a save of
  the 14 epochs) keep their number; the music table's record keeps its 14 flags (the file's form).
- **Not yet:** nothing puts right what was made before the table was read when the table holds another number than
  the original's (the game options' "random epoch" value, lists already made). The game's own tables hold the
  original's number, so there is nothing to put right; a table with more epochs is not supported until the rest of
  the epoch work.
- **Consequences:** none: the tables hold 14 and 15 epochs. Measured: three games of each (start epochs 0 / 8 / 12
  and 0 / 9 / 14, about 7,000 physics ticks each) recorded tick by tick, every column the same as the build before;
  every tech's state after the start for three start epochs of each, the same.
- **Off switch:** none.

### The epochs are a chain

- **Code:** `EETechTree::OrderEpochs`, `GetEpochStableID`, `GetEpochNumber`, `GetReachableEpochCount`,
  `mEpochStableIDs`, `mReachableEpochs`, `EETechTree::Load` (`include/ee/EEPlayer.h`, `Tech Tree/EETechTree.cpp`).
- **The original's behaviour:** an epoch's number is its place in the table and its id; the next epoch is that
  number plus one. Each epoch's record has a next-epoch field, which the game loads and never asks.
- **What we do:** the order of the epochs is the chain those fields make, from the table's first epoch on. An
  epoch's number in the game is its place in the chain, so the game's counting on from an epoch and its
  comparisons of epochs hold whatever the chain is. An epoch's stable id is its place in the table: what data and
  saved games are to name. An epoch the chain does not reach comes after the reached ones, where no game gets (its
  techs stay its own); the last epoch of a game is the last the chain reaches. When the chain is not the table's
  order the table is read a second time, each epoch into its place of the chain.
- **What is kept exactly:** both games' tables chain their epochs in the table's order, so nothing is moved or
  read twice.
- **What follows the chain** (each names an epoch by its stable id and is turned into the game's number where it
  comes in, or the other way where it goes out; `EEEpochNumber`, `EEEpochStableID`, `EEEpochFrom`,
  `include/ee/EETechTreeTechID.h`):
  - data: a unit class's epoch (`EEUnitClass`'s constructor), a tech's obsolete epoch and the prerequisites that
    name an epoch (`EETechTree::NumberEpochReferences`), an event effect whose tech is an epoch
    (`EEEvent::LoadEvents`); the music's lists stay by stable id and are asked by it (`EEMusicObject::GetRandom`);
  - the epochs the code names (`kTechEpoch...`, 119 uses): each asks `EEEpochFrom`, and the ten `switch`es over an
    epoch switch on its stable id. An epoch the chain does not reach counts as the first reached epoch after it in
    the table, so "from this epoch on" holds; an epoch a mod adds takes a `switch`'s default;
  - saved games: the tech tree's epochs (its tech ids that are epochs, the current, start and end epoch, the
    epochs' own states in the stable ids' order), the game options' start and end epoch, the computer player's
    per-epoch build, unit and research lists and its research epoch. With the original's chain the bytes are the
    original's;
  - the names on screen: an epoch's string is found by its stable id (14 places).
  - the epochs a game can be in are the chain's (`gEpochChoiceCount`): the lobby's and the scenario editor's lists,
    the game options' start and end epoch and their "random epoch" value, which the original put at the number of
    epochs; the options made before the table was read are put right, the lobby's and the player's last game's
    (`EEEpochChoicesChanged`); a saved option
    keeps the original's value for random (`EEEpochToSaved`);
  - an epoch's name on screen: `EETechTree::GetEpochName`, a running mod's name for it before the original's
    string;
  - a building's techs that are epochs (`EEUnitClass`'s constructor); an epoch a mod added is researched where the
    epoch it was made from is, and has that epoch's music;
  - scenario files: a trigger's tech that is an epoch (`EESMCondition`, `EESMEffect`) and the scenario objects'
    selectors by epoch, which count from the original's number of epochs (`kOriginalEpochCount`).
- **An epoch's internal name** (`EEEpochNameFromLabel`, `EETechTreeEpoch::mName`): its row's label in the tech
  tree's table without a leading "Epoch ", in lower case, what is no letter or digit an underscore. It is read off
  the table by that one rule (no list of names is kept anywhere), never changes, and is what a script, a saved game
  and the text tables know an epoch by. The name shown on screen is another thing (its title).
- **A script's words** (`Mods/EEModScript.cpp`): a script holds an epoch itself, never a number or a name to look
  up. `ee.epochs.NAME` is the epoch of that internal name (an error when there is none). `ee.epochs.add(name, title,
  { after | before = epoch, from = epoch })` makes one (a new group at the table's end, the copy of another epoch's
  row without its events); `epoch:after(other)`, `epoch:before(other)` and `epoch:remove()` place it in the chain or
  take it out; `epoch.title` is the name it is shown by, `epoch:name()` its internal name, `epoch.next` the next
  epoch. A tech's `epoch` and `obsolete` and a unit's `epoch` are epochs; the numbers the records keep for them are
  not a script's. `ee.text(key, text)` replaces one of the game's strings by its key (`UResourceFile::sStringOverride`).
- **What the code decides by epoch** (its `switch`es over an epoch: the computer player's choices): a mod's epoch
  counts as the epoch it was made from (`EEEpochAsOriginal`). Which epochs are the game's own is one number,
  `EEModOwnEpochCount`: the original game's whose save layout stands (Art of Conquest's 15 under its mod, so that its
  Space, which its data adds to Empire Earth's table, is its game's own and not Nano again), else Empire Earth's 14;
  it is the number the game's saves are written by. A unit class's records list the game's own epochs themselves; only
  an epoch past that number is added where its source is.
- **Saved games** (`EETechTree::WriteSavedEpochs`, `ReadSavedEpochs`, `EESavedEpochNumber`): the original's epochs
  are saved by their numbers, as the original saves them. When the game has an epoch a mod added, each player's
  tree writes those epochs' internal names after its epoch count, and a game reading the save finds each by its
  name, whatever number it has this time; an epoch the save names that the game does not have is taken for the
  epoch before it. A saved game without an added epoch has nothing more than the original's. The original's epochs are
  the file layout's original game's (`EEModSavedEpochCount`: Empire Earth's 14; under the Art of Conquest mod's layout,
  its 15, so that a save of Art of Conquest's, which names none, reads as its own: with 14 the exe took its Space
  for an added epoch and read a name that is not there, and every player after it read 4 bytes late). Shown with the
  original Empire Earth: it loads its own save, and that save with bytes added after its end (where the mods'
  block is); it refuses that save with one more tagged section named in the header; it loads a save of the Empire
  Earth build and plays it tick for tick as it plays its own save of the same tick (seed, unit count and unit
  check, 11,045 ticks). The Empire Earth build wrote Art of Conquest's version number (250) into its saves until
  then, which the original Empire Earth refuses as newer than itself: it writes 231 now and still takes its own
  earlier saves (since "The save version is a value" under "Art of Conquest as a mod": those without a mods block).
- **Consequences:** none without a mod. Measured: three games of each, recorded tick by tick, every column the
  same as the build before; every tech's state after the start for two start epochs of each; Art of Conquest
  against the original's recording, every column the same over 10,288 ticks; two games of Empire Earth played to
  their end by the original and by the build side by side (79,590 and 51,100 ticks): the same random state and
  unit count every tick, the same units on the same tiles at every snapshot, the same winners on the same tick.
  The two recorded matches of the original replayed in the build (BigMatch, 137,085 ticks; GiganticMatch, 59,370):
  the random state the recording's at every tick. (The first BigMatch replay of this work stopped on a heap fault
  after 111,416 matching ticks. Its cause was the test's replay, not the game: it handed a recorded selection to
  the game without the user interface's lock, so the graphics thread could copy the map's area outlines while the
  selection rebuilt them. The replay takes the lock now, `EETestFixture.cpp`. Found with the address checker,
  `build.py --sanitize-address`; BigMatch then ran to the end seven times, six of them under the checker, and once
  with every list and array index checked, `--sanitize-bounds`: no index that is no epoch's.)
  With a mod that adds an epoch after
  the fourth, gives the first another title and removes the second: the lobby's lists were the chain's, under the
  new titles, with the random line; two computer players went from the first epoch to the third of the table, as
  they go to the second without the mod in the same time; a game started in the new epoch researched the chain up
  to it and was played to its end; its saved game named the new epoch, and loaded and played to its end.
- **Not shown:** a computer player researching the new epoch in play; a saved game read with the mods in another
  order; a scenario with epoch triggers under a changed chain; the scenario editor's lists; the text tables with
  the internal names written in them (the converter still writes the labels and numbers as they are).
- **Off switch:** no running mod whose script uses `ee.epochs` or changes an epoch's next epoch.

### The event and effect tables grow

- **Code:** `EEEvent::sEvents`, `gEventEffects`, `EEEvent::LoadEvents`, `IsTableEvent`, `Get`, `GetEventEffect`,
  `kEventTechAvailable`, `kEventEpochAvailable` (`include/ee/EEEvent.h`, `Scenario Manager/EEEvent.cpp`); both
  games' `EEEvent::Trigger` and `RunEffect`.
- **The original's behaviour:** 1500 events and 2000 effects, the size of its two tables and of the two db files,
  which hold no count. An event or effect past them is refused. The tech tree fires events 0x7d1 (a tech became
  available) and 0x7d2 (an epoch became available), which are past the table and so do nothing.
- **What we do:** the tables hold what the data holds: the loader reads the 1500 and the 2000, then on to the
  files' ends. A running mod's script adds its rows at the tables' ends (a row's place is its number). 0x7d1 and
  0x7d2 are named and stay no event of the table, whatever its length.
- **Consequences:** none without a mod: the game's files end at 1500 and 2000. Before, a mod's row past them was
  dropped without a word.
- **Off switch:** no running mod whose script adds a row to `dbevents` or `dbeffects`.

## Hole punching

- **Code:** `NEHolePunch` (`src/Low-Level Engine/Network Engine/TCP Protocol/NEHolePunch.h`); `CreateSocket`,
  `ResolveAddress`, `NPIMConnect` and `NPIMReceiveFrom` in `TCP Protocol.cpp`; `ConfigParser::OpenFile`
  (`WONAPI/WONConfig/ConfigParser.cpp`); `PlatSocketGetTTL`, `PlatSocketSetTTL`, `PlatSocketIgnoreDatagramErrors`
  (`include/platform/PlatSocket.h`).
- **The original's behaviour:** a hosted game binds its sockets to the fixed game port (33334) and a joiner sends to
  that port of the host's address, so a host behind a router is reached only when the port is forwarded. The lobby's
  config reader stops at a key it does not know.
- **What we do:** when the lobby's settings (`WONLobby.cfg`, a mod's lines included) say `HolePunching: true`, the
  datagram socket of a game hosted for the online lobby (an Internet game, `EELobbyHostGame`; not a single player's
  game, which makes a server too, nor a LAN game) is bound through an exchange with a rendezvous server (first a check
  whether the game port is reachable as it is; else a registration under the player's lobby name, and a thread that
  opens the router towards each joiner the server announces), and a joiner asks the server for the host's port. The
  messages are NeoEE's client's. Where NeoEE's client opens the way towards a joiner once, at a time-to-live of 2,
  ours opens it again every half second until the hosted game receives the joiner's first datagram (`NPIMReceiveFrom`
  tells `NEHolePunch::Arrived`) or `HolePunchDataTimeout` has passed, at a time-to-live of 16: a joiner's packets that
  reach the host's router before the host's do are dropped, and a phone hotspot's carrier router lies beyond 2 hops.
  The host's keys and the joiner's key are datagrams, any of which may be lost: ours are sent again every half second
  until the server answers. An answer to the host's registration that begins with 1 means the server relays the host's
  game itself; nothing is punched then, and the log says so.
  The `HolePunch...` lines are taken out of the text the lobby's reader gets.
- **Consequences:** none without the line: the sockets are bound and addressed as the original does, and the config
  text is untouched. With it, the player's lobby name goes to the rendezvous server, and a failed exchange falls
  back to the game port. Run against NeoEE's server and its original clients, hosting and joining, from a phone
  hotspot too.
- **Off switch:** no `HolePunching: true` line.

## Hooks

The moments of the game a mod can act on (`include/ee/EEModEvents.h`). The game announces an event at the place it
happens; the running mods that asked to hear of it (a script's `ee.on`, a native module's `EEModHost::mOn`) are called
in load order, a mod's handlers in the order it asked. A question (`damage_dealt`, `conversion_chance`, `tech_cost`,
`payment`, `unit_opacity`, `can_afford`, `can_convert`, `selection_card`, `selection_card_number`, `production_number`,
`command_marker`, `unit_limit_step`, `can_buy_civ_attribute`, `editor_can_place`, `editor_paint_tile`,
`camera_follow_ends`, `camera_pitch`) gives each handler the answer so far, the game's own first, and the game takes the
last one; a presentation event (`unit_opacity`, `command_buttons`, `selection_card`, `selection_card_number`,
`production_number`, `camera_follow_ends`, `camera_pitch`, `frame_shown`) changes only what one player sees. No
notification is announced while a saved game loads; a question is asked then too, so that its value is the mod's
whenever the game computes it (`include/ee/EEModEvents.h`). The game's flow is announced around a load: `game_started`
or `game_loaded`, one of the two for every game that begins, where its load is over; `game_saving` before a game is
written; `tick_end` after each tick. The table of the events is `kModEvents` (`src/Empire Earth/Mods/EEModEvents.cpp`),
each with its id in `kModEventID`. Each event is an opening in the game's own code at ONE place of a function
(`can_afford`, `unit_action_changing`, `game_loaded`, `editor_paint_tile` and `camera_follow_ends` in two functions,
`game_started` in three, which their entries name) and has its entry here; `tools/mod_events.py check` runs with every
build and refuses a table, an id, an announcing line or an entry that the others do not have, an event marked twice in
one function, and one marked in a function its entry does not name. At its place an event without a handler costs one
test: its list of handlers (`gModHandlers`) is empty. Without a `Mods` folder nothing is announced. A mod left out of a
start (its native module or its script failed) loses its handlers and classes with it (`EEModDropRegistrations`), and so
do the running mods that require it.

### `lobby_key_needed`

- **Where:** `AccountLogic`'s login (`src/Empire Earth/WONAPI/WONLobby/AccountLogic.cpp`), the call of
  `LobbyUseModKey` (new, `WONLobby/LobbyServiceSupport.cpp`) right before the CD key check; and
  `WONLobbyPrv::InitAuth` (`WONLobby/WONLobbyPrv.cpp`), which takes a running mod's stored key when the lobby starts.
- **The original's behaviour:** the lobby loads the game's CD key once, when it starts, and a login sends that key.
- **What we do:** a running mod may keep a key of its own for the player (`[Lobby] CDKey` in the mod's
  `Mods\<folder>.ini`): the lobby then uses that one. At a login, when no running mod has one, the event is
  announced first, so a mod of an online service that is not the original's can get its key there (NeoEE's does:
  `mods/NeoEE/key.lua`), and the key it stored is the one the login sends.
- **Consequences:** none without a mod that stores a key or listens. With NeoEE on and no key stored, the first
  login asks the player once whether the mod may read the machine's serial numbers and use the network, and on Yes
  sends one request to NeoEE's key server. The game's own key is neither read by the mod nor replaced.
- **Off switch:** no running mod with a stored key or a handler of the event.

### `unit_placed`

- **Where:** `EEPlayer::UnitPlaced` (`src/Empire Earth/Player/EEPlayer.cpp`), at its end.
- **The original's behaviour:** a unit placed while the game screen is up is counted in its player's heroes, town,
  herd and walls; nothing else hears of it.
- **What we do:** after that, the running mods' handlers of the event are called with the unit.
- **Consequences:** none without a handler (the event's list is empty: one test).
- **Off switch:** no running mod with a handler of the event.

### `unit_completed`

- **Where:** `EEPlayer::UnitCompleted` (`src/Empire Earth/Player/EEPlayer.cpp`), before its test of a loading game
  and of the game screen.
- **The original's behaviour:** a finished unit raises its player's population limit, is registered as a wonder or
  a vital building, its footprint and construction site are cleared, then (in a game under way) its town and walls
  are told.
- **What we do:** between the two, the running mods' handlers of the event are called with the unit.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `unit_removed`

- **Where:** `EEPlayer::UnitTaken` (`src/Empire Earth/Player/EEPlayer.cpp`), at its start.
- **The original's behaviour:** a unit leaving its player (it dies, is converted, a resource runs out) is taken out
  of its player's population, limits, wonders, town, herd, heroes, capitols and walls.
- **What we do:** first, the running mods' handlers of the event are called with the unit (a resource too: the
  handler's type takes an `EEUnit`). Not while the world is cleared at a game's end (`gWorldClearing`, which the
  function itself tests): it runs then for every unit of every player, with players and towns half taken down.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `unit_killed`

- **Where:** `EEComplexUnit::Kill` (`src/Empire Earth/Units/EEComplexUnit.cpp`), after the death statistics.
- **The original's behaviour:** a unit killed or removed records its death statistics, then lets go of its last
  attacker, its owner, cargo, garrison, holder, paths and goals, and dies.
- **What we do:** for a unit killed (not removed), once for a unit of several parts (its first part, as the
  statistics count it), and not while the game shuts down (the statistics' own condition), the running mods'
  handlers of the event are called with the unit and the unit that hit it last, before that one is let go.
- **Consequences:** none without a handler (one test, made before the kill's own three).
- **Off switch:** no running mod with a handler of the event.

### `unit_damaged`

- **Where:** `EEUnit::TakeHit` (`src/Empire Earth/Units/EEUnit.cpp`), after the player is told of the damage.
- **The original's behaviour:** a hit's damage, changed by area effects and morale, is told to the player
  (`DamageTaken`), an attack event is added, and the unit's hit points are lowered (or it dies).
- **What we do:** after `DamageTaken`, the running mods' handlers of the event are called with the unit, the
  attacker (none for damage nothing dealt, a calamity's) and the damage.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `unit_converted`

- **Where:** `EEConvertUnit` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`), before
  it returns.
- **The original's behaviour:** a copy of the unit is made for the other player, takes over its state, and the old
  unit is removed.
- **What we do:** then the running mods' handlers of the event are called with the old unit and the new one.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `unit_action_changed`

- **Where:** `EEComplexUnit::StartAction` (`src/Empire Earth/Units/EEComplexUnit.cpp`), after the action is set.
- **The original's behaviour:** the unit takes its class's action of that number (a dying unit refuses any other).
- **What we do:** after it took it, the running mods' handlers of the event are called with the unit and the
  action's number.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `research_queued`

- **Where:** `EEComplexUnit::QueueResearch` (`src/Empire Earth/Units/EEComplexUnit.cpp`), at its end.
- **The original's behaviour:** a technology or a unit the player can afford is put in the building's queue and paid
  for.
- **What we do:** after that, the running mods' handlers of the event are called with the building and the
  technology's id. (A technology refused, unaffordable or over the hero limit, is not announced.)
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `research_cancelled`

- **Where:** `EEComplexUnit::RemoveResearch` (`src/Empire Earth/Units/EEComplexUnit.cpp`), where an entry is taken
  out of the queue.
- **The original's behaviour:** each queue entry taken out is allowed again and its cost given back.
- **What we do:** after the cost is given back, the running mods' handlers of the event are called with the building
  and the technology's id (the queue is being rebuilt at that moment: what was before the entry is out of it).
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `research_completed`

- **Where:** `EETechTree::OnResearched` (`src/Empire Earth/Tech Tree/EETechTree.cpp`), at its end.
- **The original's behaviour:** a researched technology or epoch is told to the player (the computer players catch
  up to a human's epoch) and counted in its statistics.
- **What we do:** then the running mods' handlers of the event are called with the player and the technology's id.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `epoch_advanced`

- **Where:** `EETechTreeEpoch::Research` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`), where the epoch itself
  is researched, at the end of that case.
- **The original's behaviour:** the epoch is researched: its event fires, it becomes the current epoch, outdated
  nodes go obsolete, the interface and the player are told and its units' media are loaded.
- **What we do:** after that, the running mods' handlers of the event are called with the player and the epoch's id.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `shot_fired`

- **Where:** `EEUnitClass::FireShot` (`src/Empire Earth/Units/EEUnitClass.cpp`), after the hit or the launch.
- **The original's behaviour:** the shot is given to its target (or to what blocks the line) or its projectile is
  launched, then the muzzle and shot effects play and ammunition is used up.
- **What we do:** between the two, the running mods' handlers of the event are called with the unit and the target
  (none for a shot at the ground). A projectile that comes down fires its own shot here too.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `projectile_hit`

- **Where:** `EEUCProjectile::ActionChanged` (`src/Empire Earth/Units/EEUCProjectile.cpp`), the dying case, after the
  projectile's shot.
- **The original's behaviour:** a projectile that comes down plays its effects and sound, fires its shot and is set
  dead.
- **What we do:** after its shot, the running mods' handlers of the event are called with the projectile.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `cargo_loaded`

- **Where:** `EEComplexUnit::LoadCargo` (`src/Empire Earth/Units/EEComplexUnit.cpp`), after the class is told.
- **The original's behaviour:** a unit with room is taken aboard and off the map, and the container's class is told
  (`CargoAdded`).
- **What we do:** then the running mods' handlers of the event are called with the container and the cargo.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `cargo_unloaded`

- **Where:** `EEComplexUnit::UnloadCargoAt` (`src/Empire Earth/Units/EEComplexUnit.cpp`), before the cargo's
  reference is let go.
- **The original's behaviour:** the cargo is put at its place, set idle, taken out of the container's list and its
  room given back.
- **What we do:** then the running mods' handlers of the event are called with the container and the cargo.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `players_created`

- **Where:** `EEWorld::CreatePlayers` (`src/Empire Earth/Empire Earth/EEWorld.cpp`), at its end.
- **The original's behaviour:** the game state's players are installed: their units placed, tech trees and epoch
  ranges set, media loaded.
- **What we do:** then the running mods' handlers of the event are called, with nothing (not for a loaded game: no
  event is announced while a save loads).
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `civilization_applied`

- **Where:** `EEMCivUpgradesPurchased::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`), after the
  upgrades are applied; and `EEApplyCivilizationFile` (`src/Empire Earth/Civilization Builder/EECBCivilizationFiles.cpp`),
  after a civilization file is applied. Both functions are one text for both games: the event is announced in both
  builds.
- **The original's behaviour:** the civilization a player chose (its name and bought upgrades) is applied to the
  player, once when civilizations are bought; a civilization file is applied to a player: the computer player's
  random one as it starts (`EEComputerPlayer::ChooseCivilization`), a campaign's, and the scenario editor's choice.
- **What we do:** then the running mods' handlers of the event are called with the player. Not in the scenario
  editor (`EEModAnnounceCivilizationApplied`): no game runs there, and its players' civilizations are the scenario's.
- **Consequences:** none without a handler, or a mod that declares a civilization's tag or trait, whose traits are
  applied first (`EEModHearsCivilizationApplied`, one test; the entry "A civilization to the mods").
- **Off switch:** no running mod with a handler of the event.

### `player_tick`

- **Where:** `EEPhysics::Tick` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`), after the civ timer.
- **The original's behaviour:** a tick updates the active units, the civ timer, the weather, the paths, the area
  effects, the units, the effects, the calamities, the AI and the scenario.
- **What we do:** after the civ timer, the running mods' handlers of the event are called once for every player of
  the world in turn, nature (player 0) first.
- **Consequences:** none without a handler (one test).
- **Off switch:** no running mod with a handler of the event.

### `damage_dealt`

- **Where:** `EEUnitClass::ApplyHit` (`src/Empire Earth/Units/EEUnitClass.cpp`), before the target takes the hit.
- **The original's behaviour:** the direct hit's damage is computed (to-hit factor, armour, height, at least one
  point; nothing, or a tenth for a herd animal, against a friend) and the target takes it.
- **What we do:** a question: the running mods' handlers are given the attacker, the target and that damage, each
  the answer of the one before, and the target takes the last answer. The area damage before it is not asked.
- **Consequences:** none without a handler (one test; the damage is the original's).
- **Off switch:** no running mod with a handler of the event.

### `conversion_chance`

- **Where:** `EEUCBasicPriest::UpdateConversion` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`), the once-a-second
  roll.
- **The original's behaviour:** the game's generator is rolled against the target's resistance, its owner's factor
  and the priest's rate, multiplied in one expression.
- **What we do:** the product is held in a double local first, and is a question: the running mods' handlers are
  given the priest, the target and the chance (a double: a native handler's type, and a script's number), and the
  roll is made against the last answer.
- **Consequences:** none without a handler (one test). The double local is the precision the expression is
  evaluated at (the game's units are built with `-ffp-eval-method=double`, as the original kept the product on its
  53-bit x87 stack, unrounded), so the draw (a double) is compared to the same value as before; the generator is
  rolled once, as before.
- **Off switch:** no running mod with a handler of the event.

### `tech_cost`

- **Where:** `EETechTreeNode::GetCost` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`), before it returns.
- **The original's behaviour:** a node's cost in one resource, for a unit class, scaled by the wonder epoch, the cost
  set and the upgrades' cost scale.
- **What we do:** a question: the running mods' handlers are given the node (a script: its player, its id and the
  resource) and that cost, and the last answer is returned.
- **Consequences:** none without a handler (one test). The interface asks it too (a button's cost, for the local
  player only): a script's handler that keeps a Lua global of its own there can make the players' games differ.
  That gap stays open until a Lua global written from a simulation handler is refused (the design's section 34,
  item 4).
- **Off switch:** no running mod with a handler of the event.

### `payment`

- **Where:** `EEPlayer::Pay` (`src/Empire Earth/Player/EEPlayer.cpp`), at its start.
- **The original's behaviour:** a technology's or a unit's cost (scaled by the fraction) is taken from the player's
  resources.
- **What we do:** a question: whether the game takes it (the game's answer: yes). The running mods' handlers are
  given the player, the node, the unit class, the scale (the fraction) and that answer; when the last answer is no,
  the game takes nothing (a native module's handler that answers no has dealt with the payment itself). A no also
  skips the game's lowering of the technology's required statistic (`mSavedGroups.Lower`), which is part of the
  payment. The improvements' payment (`PayImprovement`) is not asked. The shape the owner ruled (2026-11-23, the
  design's section 53): the cost of each resource is `tech_cost`'s, asked where the game checks and where it pays;
  whether other resources may pay it is `can_afford`'s where the game checks (an unaffordable purchase made
  possible) and this question's where it pays (a native handler takes the payment from them itself), each given
  the same player, node, unit class and scale.
- **Consequences:** none without a handler (one test; the payment is the original's).
- **Off switch:** no running mod with a handler of the event.

### `unit_opacity`

- **Where:** `EERenderObject::GetUnitOpacity` (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`), before it
  returns.
- **The original's behaviour:** a unit's opacity this frame (see-through modes, rotting, cloaking, a building in
  front of the camera), and whether it is drawn translucent.
- **What we do:** presentation, a question: the running mods' handlers are given the unit (as const) and that
  opacity, and the unit is drawn at the last answer, translucent when it is below 1 and not the game's own answer
  (the game's answer keeps the game's choice: a rotting unit below 1 is not drawn translucent). Only the drawing
  reads it.
- **Consequences:** none without a handler (one test; the picture is the original's). With one that gives back the
  game's answer, the picture is the original's too. With another, only what the watching player sees changes, but
  for a script's handler a known gap: it runs in its mod's one script state, on the watching player's machine
  alone, so a Lua global it writes can be read by that mod's simulation handlers and the players' games then
  differ. A native handler is held to it by const. The gap stays open until a Lua global written from a simulation
  handler is refused (the design's section 34, item 4).
- **Off switch:** no running mod with a handler of the event.

### `command_buttons`

- **Where:** `EEUIFMGMainGroup::ShowCommands` (`src/Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp`), at its
  end.
- **The original's behaviour:** the command and research buttons of the player's selected unit are laid out.
- **What we do:** presentation: after them, the running mods' handlers of the event are called with the group (a
  native module may show buttons of its own on it) and the unit (as const).
- **Consequences:** none without a handler (one test; the buttons are the original's). With one, only what the
  local player sees changes, with the same known gap as `unit_opacity` for a script's handler (a Lua global it
  writes can reach the mod's simulation handlers) until section 34, item 4 of the design is built.
- **Off switch:** no running mod with a handler of the event.

### `can_gather`

- **Where:** `EEUIFMainGame::GetCommandOnUnit` (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`), where
  the gather pointer is chosen, and `EEAMouseClick::Execute` (`src/Empire Earth/Actions/EEAMouseClick.cpp`), where a
  right-click becomes a gather: one marked line in each. Art of Conquest's texts of the two ask it at the same place.
- **The original's behaviour:** a citizen selection over a target it can gather shows the gather pointer, and a
  right-click there sends the gather command.
- **What we do:** presentation, a question: the running mods' handlers are given the local player, the target, its
  resource and yes; with a no the pointer is the red X (`Invalid Calamity Pointer`, 0xe) and the right-click sends
  the move to the point the original sends for open ground. Only the command the player gives changes, and it goes
  to every machine as any command does.
- **Consequences:** none without a handler (one test at each place).
- **Off switch:** no running mod with a handler of the event.

### `can_afford`

- **Where:** `EEPlayer::CanAffordSingleResource` and `EEPlayer::CanAffordScaled` (`src/Empire Earth/Player/
  EEPlayer.cpp`), before each returns: one marked line in each (the two tests of what a player can afford).
- **The original's behaviour:** whether a player has the resources for a technology or a unit: one resource alone
  (the node's cost resource or any of the five, the required statistic reached), or every resource its own part at
  a scale, for a count of it. `CanAfford` asks the second, then the first; `Pay` takes from the single resource
  when the first answers yes.
- **What we do:** a question: the running mods' handlers are given the player, the node, the unit class, the scale
  (1 for the single resource), the count, which of the two tests it is and the test's answer, each the answer of the
  one before, and the test returns the last answer. It is the other half of `payment`: what a purchase costs in
  each resource is `tech_cost`'s (asked in `GetCost`, which the tests and the payment both call, so they cannot
  disagree on it); which resources may pay it is `can_afford`'s where the game checks and `payment`'s where it pays.
  `Pay` chooses how it pays by the single resource's test, so it follows what `can_afford` answered there. Asked by
  the interface too (`CanProduce`, `CanBuy`, the buttons), so its handlers are never the simulation's, as
  `tech_cost`'s; asked while a save loads, as every question.
- **Consequences:** none without a handler (one test in each; the answer is the original's).
- **Off switch:** no running mod with a handler of the event.

### `can_convert`

- **Where:** `EEUCBasicPriest::CanConvert` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`), before its last return.
- **The original's behaviour:** whether a priest may convert a target now: past its first tests (an enemy's unit,
  a priest with a conversion rate, a target not disabled), the target's resistance, hit points and family, the
  priests' and buildings' rules and the priest's faith; then a target's shield (outFlag).
- **What we do:** a question: the running mods' handlers are given the priest, the target and that answer (a native
  handler the shield flag too, to set as the game does when it answers yes), and the last answer is returned. The
  first tests' early return is not asked. Asked by the interface too (the pointer over a target), so its handlers
  are never the simulation's, as `tech_cost`'s.
- **Consequences:** none without a handler (one test; the answer is the original's).
- **Off switch:** no running mod with a handler of the event.

### `unit_action_changing`

- **Where:** `EEComplexUnit::StartAction` (`src/Empire Earth/Units/EEComplexUnit.cpp`), after a dying unit's refusal
  and before the action is set; and `EEComplexUnit::AIStep`, where the evaluated action replaces the unit's command
  directly (no `StartAction`, no `unit_action_changed`).
- **The original's behaviour:** the unit's command is replaced by the new action.
- **What we do:** first, the running mods' handlers of the event are called with the unit, the number of the action
  it carries out now (0 for none) and the new action's. Not while a saved game loads.
- **Consequences:** none without a handler (one test at each place).
- **Off switch:** no running mod with a handler of the event.

### `editor_game_page_made`

- **Where:** `EESEGamePage::EESEGamePage` (`src/Empire Earth/Scenario Editor/EESERBUnitTypes.cpp`), at its end.
- **The original's behaviour:** the scenario editor's game page is built with its own controls.
- **What we do:** after them, the running mods' handlers of the event are called with the page, its form, the
  control index to go on from and the free place below the page's last check box: a native module adds a control of
  its own there and moves the place down past it, so the next mod's comes below (Art of Conquest: Use Carbon
  Resource, `src/Art of Conquest/Mod/EEAoCEditor.cpp`).
- **Consequences:** none without a handler (one test; the page is the original's).
- **Off switch:** no running mod with a handler of the event.

### `editor_game_page_loaded`

- **Where:** `EESEGamePage::Load` (same file), after the page's own check boxes are set.
- **The original's behaviour:** the page's controls are set from the scenario.
- **What we do:** then the handlers are called with the page: a module sets the control it made. Announced while a
  scenario loads too (the editor fills its pages then).
- **Consequences:** none without a handler.
- **Off switch:** no running mod with a handler of the event.

### `editor_game_page_saved`

- **Where:** `EESEGamePage::Save` (same file), after the page's own check boxes are written.
- **The original's behaviour:** the page's options are written into the scenario.
- **What we do:** then the handlers are called with the page: a module writes its own control's option (Art of
  Conquest: `gWorld.mUsingCarbon`).
- **Consequences:** none without a handler.
- **Off switch:** no running mod with a handler of the event.

### `editor_game_page_closed`

- **Where:** `EESEGamePage::~EESEGamePage` (same file), after the page's own check boxes are deleted.
- **The original's behaviour:** the page deletes its controls.
- **What we do:** then the handlers are called with the page: a module deletes the control it made.
- **Consequences:** none without a handler.
- **Off switch:** no running mod with a handler of the event.

### `game_started`

- **Where:** `EEDataPreLoading::LoadGame` (`src/Empire Earth/Data Pre-Loading Thread/EEDataPreLoading.cpp`), once
  the world is started and the loading flag is false again, for every load type but a saved game's; and the scenario
  editor's two tests, `EEUserInterface::TestScenario` and `EEUserInterface::SaveAndTestScenario`
  (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`), after the units are restarted and before the
  world's lock is let go. Art of Conquest's module carries its own texts of the two tests
  (`src/Art of Conquest/Empire Earth/User Interface Thread/EEUserInterface.cpp`): they call the announcement at the
  same place, after their own last step.
- **The original's behaviour:** the game state is made from the options (a random map and its players, or a
  scenario's or a campaign scenario's file), the world is started from it, and the machine reports that it has
  loaded; the editor's test plays the editor's world as it stands. Nothing else hears that a game begins.
- **What we do:** there, the running mods' handlers of the event are called, with nothing: a game that is not
  loaded from a save is about to run and no tick has run. `gLoadingSavedGame` is set while a scenario or a campaign
  loads too, which silences every other notification; this one is announced after the flag is false again and does
  not test it (`EEModAnnounceGameStarted`). Not for a world the scenario editor opens or loads to edit (the editor
  is open and the game screen is not up): no game runs there.
- **Consequences:** none without a handler (one test at each place). Exactly one of `game_started` and
  `game_loaded` is announced for every game that begins. The handlers run on the thread that made the game ready
  (the data pre-loader's; the interface's for a test), not the simulation's, which has not begun its ticks, and
  under the world's write lock, as a tick's events do: a test holds it at that place, and for `LoadGame`, which
  holds none there, the mod layer takes it while the handlers run (`EEModAnnounceGameStarted`'s `inLocked`). A test
  that saves its scenario first (`SaveAndTestScenario`) announces `game_saving` before it.
- **Off switch:** no running mod with a handler of the event.

### `game_loaded`

- **Where:** `EEDataPreLoading::LoadGame` (same file as `game_started`), at the same place, for a saved game's load
  type (2); and `LoadIntoGame` (`src/Empire Earth/Persistent/EESaveLoad.cpp`), after the loading flag is false
  again, when a file was loaded over the world (`ReloadSavedGame`) and the load worked.
- **The original's behaviour:** the saved game's file is read into the game state and the world is started from
  it; nothing else hears of it.
- **What we do:** there, the running mods' handlers of the event are called, with nothing: the save's own bytes are
  read, what the mods saved with it has been handed to its parts and kept (`EEModReadSavedState`,
  `EEModKeepSavedState`, which run inside the load), the loaded units are the world's (`EEModKeepLoadedUnits`) and
  `gLoadingSavedGame` is false again, so it is not tested. Not for a file the scenario editor loads back into its
  world (its quick load, its scenario after a test): no game runs there.
- **Consequences:** none without a handler (one test at each place). A mod whose state is a saved game's has it
  when it hears the event, and `players_created` and `game_started` are not announced for that game. The handlers
  run under the world's write lock, as `game_started`'s do: `LoadGame` holds none and the mod layer takes it, a
  reload's caller holds it (`ReloadSavedGame` starts the world as locked). The saved games' converter
  (`update_saved_games`) loads each file over the world and so announces the event for it, a scenario's file too,
  then `game_saving` as it writes the file again.
- **Off switch:** no running mod with a handler of the event.

### `game_saving`

- **Where:** `WriteSaveGame` (`src/Empire Earth/Persistent/EESaveLoad.cpp`), before the game's chunks are built:
  the one function every save passes through (`SaveGame` and `SaveGameToFile` for the Save screen, a quick save, an
  autosave and the scenario editor's saves of its scenario; `EEAQuickSaveLoad::Virtual4` for the editor's quick
  save).
- **The original's behaviour:** the save's header and the game's chunks are made from the world as it stands and
  written.
- **What we do:** first, the running mods' handlers of the event are called, with nothing, so that a mod brings
  what it keeps in the save up to date (the saved property store's values, its native module's own state) before
  any of it is written. `gLoadingSavedGame` is not tested: nothing is saved while a game loads.
- **Consequences:** none without a handler (one test; the file is the original's). A game's save runs on the
  simulation's thread between two ticks, on every player's machine; the scenario editor's saves run on the
  interface's thread and are announced too.
- **Off switch:** no running mod with a handler of the event.

### `tick_end`

- **Where:** `EEPhysics::Tick` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`), after the world's flush
  (`FlushWorld`) and before the timing averages. The base text is the one that runs with Art of Conquest on too:
  the function is not opened for override, and the module's `player_tick` handler does what Art of Conquest's text
  does more (the function's `NO MARK` line).
- **The original's behaviour:** a tick updates the units, the effects, the calamities, the AI and the scenario,
  tests the game's end, then places the queued and pending units, applies the unit swaps and removes the killed
  units.
- **What we do:** after that, the running mods' handlers of the event are called, with nothing. Not while a saved
  game loads, as `player_tick`; a tick of a game that is over returns before it. The tick is also counted, with or
  without a handler of the event, for the open forms' `tick` handlers (`ee.ui.on(form, "tick")`), which run on the
  interface's thread after a pass in which the count moved.
- **Consequences:** none without a handler (a test and an atomic count a tick).
- **Off switch:** no running mod with a handler of the event or a form's `tick` handler.

### `age_gate`

- **Where:** `EETechTreeNode::GetIsAvailable` and `EETechTreeNode::ResearchNode`
  (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`), through `EETechTreeNode::IsAgeGateLifted`, a new function.
- **The original's behaviour:** a node is available only once its epoch is researched: its epoch's flag among its
  prerequisites, and its epoch no later than the player's. `ResearchNode` researches only a node available so.
- **What we do:** when that is all that keeps a node from its player (its list's prerequisites met, not hidden nor
  obsolete, its epoch later than the player's, not an epoch itself), the running mods' handlers are asked whether
  its age still keeps it (true, the game's answer). False makes it available and lets `ResearchNode` research it;
  the player's epoch does not change. Nothing is kept: a node's availability is not saved, so the question is asked
  again each time.
- **Consequences:** none without a handler (one test). The interface asks it too (the buttons): its handlers are
  never the simulation's, as `tech_cost`'s. The computer players' tests ask it as well: a mod that leaves them as
  they are answers true for them (`p.computer`). Art of Conquest's text of `ResearchNode`, opened for override, does
  not ask it.
- **Off switch:** no running mod with a handler of the event.

### `editor_map_made`

- **Where:** `EEUIFScenarioEditor::EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its end, after its last control of its own.
- **The original's behaviour:** the scenario editor's form builds its controls, the seven tabs' among them, and is
  done.
- **What we do:** the running mods are walked in load order (`EEModAnnounceEditorMapMade`, `Mods/EEModEvents.cpp`):
  for each mod, the rows and controls its scripts declared for the map tab are made
  (`ee.ui.editor_row`, `editor_control`: `EEModUIMakeEditorTab`), then its handlers are called with the tab, the
  editor and the next control index. A mod gives rows of the tab's band, places in them or beside a control and its
  controls only in these made events (the editor refuses and logs them at another
  time). The mods' controls come after every control of the editor's own, whose indices, anchors and order stay the
  original's. A mod's control whose index is past the form's 1000 control slots is refused and logged.
- **Consequences:** none without a mod (no call: the test also asks `EEModUIHasEditorDeclarations`).
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_elevation_made`

- **Where:** `EEUIFScenarioEditor::EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its end, after `editor_map_made`.
- **The original's behaviour:** as `editor_map_made`'s.
- **What we do:** as `editor_map_made`, for the elevation tab (no map sizes).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_terrain_made`

- **Where:** `EEUIFScenarioEditor::EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its end, after `editor_elevation_made`.
- **The original's behaviour:** as `editor_map_made`'s.
- **What we do:** as `editor_map_made`, for the terrain tab (no map sizes).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_units_made`

- **Where:** `EEUIFScenarioEditor::EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its end, after `editor_terrain_made`.
- **The original's behaviour:** as `editor_map_made`'s.
- **What we do:** as `editor_map_made`, for the unit tab (no map sizes).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_made`

- **Where:** `EEUIFScenarioEditor::EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its end, after the four tabs' made events.
- **The original's behaviour:** the form's own hot keys and its controls' events are all it has.
- **What we do:** mod by mod in load order, the keys its scripts declared (`ee.ui.editor_key`) are bound and its
  scripts' `ee.ui.on` handlers on editor controls put on them (`EEModUIMakeEditorKeys`), then its handlers are called
  with the editor and the index. A mod binds keys (`EEUIFScenarioEditor::AddModHotKey`: one always-fired hot key of the
  form for each key, the mods' events in a list in the order bound, none while a control has the keyboard) and puts
  events on controls (`AddTriggerEvent`: the control's own event first, then the mod's) only here.
- **Consequences:** none without a mod. A mod's key that is also one of the game's runs before the game's.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_units_closed`

- **Where:** `EEUIFScenarioEditor::~EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its start, before anything of the editor's is let
  go: units first, then terrain, elevation and map.
- **The original's behaviour:** the form deletes its tabs and their controls.
- **What we do:** first, mod by mod in reverse load order, the controls its native module added to the tab are
  taken from the form and from the names, so that no later handler finds them; its handlers are called with the
  unit tab and the editor (the module deletes the controls it made); then the controls its scripts declared on the
  tab are taken from the form and deleted (`EEUIFScenarioEditor::RemoveModControls`).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_terrain_closed`

- **Where:** `EEUIFScenarioEditor::~EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its start, before anything of the editor's is let
  go: units first, then terrain, elevation and map.
- **The original's behaviour:** the form deletes its tabs and their controls.
- **What we do:** first, mod by mod in reverse load order, the controls its native module added to the tab are
  taken from the form and from the names, so that no later handler finds them; its handlers are called with the
  terrain tab and the editor (the module deletes the controls it made); then the controls its scripts declared on the
  tab are taken from the form and deleted (`EEUIFScenarioEditor::RemoveModControls`).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_elevation_closed`

- **Where:** `EEUIFScenarioEditor::~EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its start, before anything of the editor's is let
  go: units first, then terrain, elevation and map.
- **The original's behaviour:** the form deletes its tabs and their controls.
- **What we do:** first, mod by mod in reverse load order, the controls its native module added to the tab are
  taken from the form and from the names, so that no later handler finds them; its handlers are called with the
  elevation tab and the editor (the module deletes the controls it made); then the controls its scripts declared on the
  tab are taken from the form and deleted (`EEUIFScenarioEditor::RemoveModControls`).
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or a declaration for the editor.

### `editor_map_closed`

- **Where:** `EEUIFScenarioEditor::~EEUIFScenarioEditor` (`src/Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp`), at its start, before anything of the editor's is let
  go: units first, then terrain, elevation and map.
- **The original's behaviour:** the form deletes its tabs and their controls.
- **What we do:** first, mod by mod in reverse load order, the controls its native module added to the tab are
  taken from the form and from the names, so that no later handler finds them; its handlers are called with the
  map tab and the editor (the module deletes the controls it made); then the controls its scripts declared on the
  tab are taken from the form and deleted (`EEUIFScenarioEditor::RemoveModControls`). Last, a Create Map a mod
  holds back (`editor_create_map`) is let go, so that no later editor makes it.
- **Consequences:** none without a mod.
- **Off switch:** no running mod with a handler of the event or of `editor_create_map`, or a declaration for the
  editor.

### `editor_units_update`

- **Where:** `EESEUnit::Update` (`src/Empire Earth/Scenario Editor/EESEUnit.cpp`), after the pane is laid out.
- **The original's behaviour:** every frame the unit tab previews a placement under the pointer.
- **What we do:** first, the handlers are called with the tab and the editor (a script's: whether a unit type, a wall
  or a gate is being placed, `EESEUnit::mPlacing`).
- **Consequences:** none without a handler (one test a frame).
- **Off switch:** no running mod with a handler of the event.

### `editor_unit_listed`

- **Where:** `EESEUnit::RefreshUnitList` (`src/Empire Earth/Scenario Editor/EESEUnit.cpp`), before a class is added to
  the list.
- **The original's behaviour:** a unit class the scenario may hold and the owner (World or Players) may place is
  listed when it belongs to the palette chosen.
- **What we do:** the handlers are asked, in load order, given the class, the palette, the owner and the answer so
  far (the game's first); the last answer lists it or not. `EESEUnit::RefillUnitList` (ours; a script's
  `ee.ui.refill("units.unit_list")`) fills the list again though nothing the game knows changed; as the original's
  refresh it then cancels a wall or gate placement and selects the first line (refused from a handler of the event).
- **Consequences:** none without a handler. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `editor_create_map`

- **Where:** `EEUIFSEMap::CreateMap` (`src/Empire Earth/Scenario Editor/EEUIFSEMap.cpp`), at its start.
- **The original's behaviour:** Create Map makes the map at once: a blank map, or a random map of one of six sizes.
- **What we do:** the handlers are asked in load order given the kind (0 blank, 1 random, 2 random with the typed
  seed) and the size list's line; the first that answers false holds the map back, and nothing is made. That mod lets
  it go later (`EEModResumeEditorCreateMap`, a script's `ee.ui.create_map()`): the map tab's `CreateMap` runs again
  and the mods after it are asked, so the map is made once, when none holds it. A size past the game's six is a mod's
  (`ee/EEModMapSizes.h`), made by the game's own generator at the mod's sides (see "Map sizes past Gigantic: the
  mods' sizes in every list").
- **Consequences:** none without a handler.
- **Off switch:** no running mod with a handler of the event.

### `selection_card`

- **Where:** `EEUICUnitIconBar::Update` (`src/Empire Earth/User Interface Thread/EEUICUnitIconBar.cpp`), after the
  icons are filled from the selection (not from a lone transport's cargo): `EEUICUnitIconBar::FoldCards` (ours) asks
  for each unit entering the selection.
- **The original's behaviour:** each selected unit has an icon of its own.
- **What we do:** presentation, a question: the handlers are given the unit (as const), its class, family and category,
  and the answer so far (the game's -1), in load order. A unit's answer is kept while it stays selected. Units whose
  answers are the same number, 0 or more, from the same handler (the last whose answer differed from the one it was
  given) share one card, so two mods' equal numbers never meet; below 0 a unit has a card of its own. See "The icon
  bar's cards".
- **Consequences:** none without a handler. With one, the bar shows cards only when some card holds two units or
  more; the clicks on them send only the messages retail EE and AoC send. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `selection_card_number`

- **Where:** `EEUICUnitIconBar::Update` (`src/Empire Earth/User Interface Thread/EEUICUnitIconBar.cpp`), once for each
  card after the units were put on the mods' cards, only when some card holds two units or more.
- **The original's behaviour:** the bar shows no number.
- **What we do:** presentation, a question: the handlers are given the card's first unit (as const), the number of
  its units and the answer so far (the game's: that number when 2 or more, else -1), in load order; the last answer is
  drawn on the card when it is 0 or more. See "The icon bar's cards".
- **Consequences:** none without a handler of `selection_card` (nothing is folded, and the question is not asked). Not
  the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `production_number`

- **Where:** `EEUIFMGMainGroup::Update` (`src/Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp`), after the
  panel's unit's queue is counted, for each production button shown.
- **The original's behaviour:** a production button shows how many entries of its technology the panel's unit has
  queued, when not 0 (the unit being made is not in the queue the game counts).
- **What we do:** presentation, a question: the handlers are given the panel's unit (as const), the button's
  technology, the count, whether the unit makes the technology now (`mCurrentResearch`, by the game's own
  `EEIsSameResearch`: a citizen being made may be a female citizen) and the answer so far (the count when above 0,
  else -1), in load order; the button shows the last answer when it is 0 or more ("0" too). See "A production button
  shows its number".
- **Consequences:** none without a handler (the button shows the count as before). Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `command_marker`

- **Where:** `EESendGroupCommand` (`src/Empire Earth/Communications/EEClient.cpp`), the filter of the group's units
  at the top of its loop.
- **The original's behaviour:** a group order's markers (move, attack, target, unload) are made on the goals of some
  of its units only: those of the first 15 formation slots in no formation, of the first 20 in the five ranked
  formations, about 20 spread through the group in the two loose ones (every n-th); an unload shows 10 at most.
- **What we do:** a question: the filter's answer for each unit is given, with the unit and the order (0 move,
  1 attack, 2 target, 3 unload), to the running mods' handlers in load order, each the answer of the one before; a
  unit whose last answer is false shows none. The unload's 10 stay. The markers are effects every machine makes (the
  function runs from executed messages and the groups' plans; `mIsLocalOnly` only hides them from the other
  players), so the handlers are the simulation's: their answer is the same on every machine.
- **Consequences:** none without a handler (one test for each unit of the group).
- **Off switch:** no running mod with a handler of the event.

### `unit_limit_step`

- **Where:** `EENextUnitLimit` (ours, `src/Empire Earth/Empire Earth/EEGameOptionChoices.cpp`), from which the list
  of unit limits of the set-up screen, the lobby and the online lobby walks (`EEGetGameOptionChoiceCount`,
  `EEGetGameOptionChoiceValue`).
- **The original's behaviour:** the unit limits listed are world value #26's least to its most in steps of 50 (the
  list is ours: "The online lobby offers the game options' choices as the game's set-up screen does").
- **What we do:** the list walks from the least while not past the most, each step 50 or the running mods' handlers'
  answer (given the limit and the answer so far, in load order; an answer below 1 is refused, logged once for each mod;
  a step past the most ends the list). Without a handler the walk lists what the formula listed. A list's entry is found
  by walking it again, so a list asks the question many times (about the square of its length to find one value): the
  menus' cost, never the simulation's (`EEGameOptions::operator=` tests the limit against world value #26 alone). The
  handlers are not the simulation's; the players of a game list the same limits only when the answer comes from the
  mods' data or the Mods page's settings alike.
- **Consequences:** none without a handler. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `can_buy_civ_attribute`

- **Where:** `EECivilization::Buy` (`src/Empire Earth/Empire Earth/EECivilization.cpp`), at its start, when it buys (not
  when a saved game's list is applied again) and the scenario editor does not edit its world. Its buying callers: a new
  game's civilization (`AddUpgrades` from the message `EEMCivUpgradesPurchased`, and `EEApplyCivilizationFile` for a
  computer player's, a campaign's kept one, and the editor's players), and Art of Conquest's adaptation
  (`EEConvertUnit`, a town taken: a civilization power the other player has, else one of its upgrades at random).
- **The original's behaviour:** an upgrade bought for a player is paid from the civilization's points, recorded in
  its purchased list and applied; `AddUpgrades` stops at the first that cannot be paid.
- **What we do:** a question: the running mods' handlers are given the player, the upgrade (a script's: its category,
  its number among the civ_attribute table's rows with an index above 0; a native module's: the upgrade itself, which
  `SplitAttribute` parts into its category and level) and the answer so far (true), in load order. A last answer of false passes the upgrade over: it is
  not paid, recorded or applied, and `Buy` answers true so that the list goes on. A refused power is in no purchased
  list, so Art of Conquest's `HasPower` answers no for it, and a saved game applies again only what was bought.
  `EEApplyCivilizationFile` and adaptation raise the points' maximum by the cost before `Buy`; a refusal leaves it
  raised. Adaptation's caller does not see the refusal: it still shows its message, and a refused power, the first the
  other player has, is picked again at the next town (a handler refuses by category). While the scenario editor edits
  its world nothing is asked: no game runs there, and the scenario keeps its players' civilizations whole. A script
  tells the kind of game by `ee.game.kind` ("random_map", "scenario", "campaign": `EEModGetGameKind`, from the world's
  copy of the game options, set by `EEWorld::StartGame` before the players' civilizations are made, the same on every
  machine and saved with the game).
- **Consequences:** none without a handler.
- **Off switch:** no running mod with a handler of the event.

### `editor_can_place`

- **Where:** `EEPreviewPlacement` (`src/Empire Earth/Units/EEGhostUnit.cpp`, one text of both games), for each ghost
  on the map, after `LocationToTile` gives it the tile it is placed on and before the tile off the map is refused.
- **The original's behaviour:** each placing ghost under the pointer is marked placeable by its footprint
  (`FillSquare`; an airport's runways follow the ghosts before them) and refused off the map; the scenario editor's
  unit tab places (`EESEAPlaceUnit`) only where the first ghost is marked.
- **What we do:** while the scenario editor edits its world (`EEModIsEditingScenario`, now in `ee/EEModEvents.h`), the
  handlers are asked in load order, given the ghost's unit class, the owner it is placed for (`EEGhostUnit::mPlayer`),
  the tile and the answer so far (the game's mark); the last answer is the ghost's mark. An airport's answer reaches its
  runways as the game's does (they are asked after it and follow it), and a runway's refusal refuses the airport and the
  runways before it, as its footprint's does, so that the editor places all or none. The tile off the map is refused
  after the handlers, as before. The game's building and calamity ghosts in a game, and the editor's test, are not
  asked; gates and walls keep their own preview.
- **Consequences:** none without a handler. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `editor_paint_tile`

- **Where:** `EEMap::PaintTerrainRect` (`src/Empire Earth/Map/EEMap.cpp`, called only by the terrain brush,
  `EESEAPaintTerrain::Virtual4`), for each tile of the box on the map; and
  `EESEAPaintTerrain::PlantTerrainUnits` (`src/Empire Earth/Scenario Editor Actions/EESEAPaintTerrain.cpp`), for each
  tile that drew an object of the terrain, after its two random draws.
- **The original's behaviour:** the brush paints every tile of its box on the map with its terrain, then colours the
  box's cliffs (`SetCliffColorSets`); a terrain with objects (a forest's trees) plants one on a tile by its chance
  where it fits (`EECanPlaceOnTile`).
- **What we do:** the handlers are asked for each such tile, in load order, given the tile, its ground's height at
  its middle, its slope (its highest corner less its lowest, `GETerrainMesh::GetZ` of the four), whether its terrain
  type is a cliff's (`kTerrainCliff`) and the answer so far (true); a last answer of false leaves the tile unpainted,
  or plants nothing there. The plant's question comes after the tile's two draws, so the brush's draws keep their
  order. The cliff colours over the box are laid as before.
- **Consequences:** none without a handler. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `editor_right_drag`

- **Where:** `EESEUICCommandUnits::MouseMove` (`src/Empire Earth/Scenario Editor/EESEUICCommandUnits.cpp`), after the
  rotate action is posted.
- **The original's behaviour:** past the drag's threshold, the scenario editor's right drag posts its rotate action
  (`EESEARotateUnits`) with the facing: every selected unit that can turn is turned to it.
- **What we do:** the handlers are then told the press point on the map (`EEUICCommandUnits::mPosition`) and the
  facing, in load order. A mod lays the selected units out its own way (a formation): ours for it, from a handler of
  ee.ui (`include/ee/EEModUI.h`), `ee.ui.editor_selection` (the selected units' ids), `ee.ui.editor_unit` (a unit's
  point, facing, class, owner and its class's inner collision sphere), and `ee.ui.editor_place`, which posts one
  action of ours, `EESEAPlaceUnitsAt` (`include/ee/EESEAPlaceUnitsAt.h`, its functions in `EESEARotateUnits.cpp`):
  each unit that can turn set at its point on the ground (the water's surface at 0) facing its yaw, as the rotate
  action sets one, so that `editor_action` sees the layout as one change. The three answer nothing, and the action is
  refused, unless the editor edits its world.
- **Consequences:** none without a handler. Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `editor_action`

- **Where:** `EEUserInterface::ProcessActions` (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`), around
  each action's `Virtual4`.
- **The original's behaviour:** the interface thread runs each posted action under the world's write lock and the
  interface's copy lock, and lists the undoable ones for Undo and Redo; no action of the scenario editor is undoable
  (each passes false), so its Undo and Redo find nothing.
- **What we do:** while the scenario editor edits its world, the handlers are told of each action before it runs (the
  mods in load order) and after (in reverse, so that stacked mods nest), given its kind: a number the game works out
  from its class exactly (`typeid`; a script reads the names as `ee.editor_actions`: place_unit, place_wall,
  place_gate, delete_units, move_units, rotate_units, paint_area, paint_elevation, paint_mountains, paint_terrain,
  create_blank_map, create_random_map, undo, redo, quick_save_load, quick_save, save, test, exit, place_units_at,
  and other for any other class), and a native handler the action itself. A module does not tell the action by its
  own `dynamic_cast`: type information compared across the exe and a module depends on each target's linker. An
  action a handler posts runs after this one in the same loop. The editor's test of its scenario (a game) is not
  announced; the action that starts the test is, before and after.
- **Consequences:** none without a handler (one test for each action). Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `camera_follow_ends`

- **Where:** `EEModeNormal` and `EEModeCamera` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusButton.cpp`, one
  text of both games: Art of Conquest's main game form uses them), at a left press.
- **The original's behaviour:** a left press in the game's normal mouse mode drops the units the camera follows
  (`ClearUnitA`, `ClearUnitB`); in its camera mode it drops them through `EECameraControl::Follow(NULL, ...)`.
- **What we do:** presentation, a question: while the camera follows a unit (`mUnitA`), the handlers are given that
  unit (as const) and the answer so far (true), in load order; a last answer of false keeps the follow (the press
  still starts its selection). With no unit followed nothing is asked and the press does what it did. The camera's
  own moves (a scroll by the screen's edges or the arrow keys, a jump to a place, a path) and a unit's death or
  conversion still end a follow.
- **Consequences:** none without a handler (one test while a unit is followed). Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `camera_pitch`

- **Where:** `EECameraControl::GetViewPitch` (ours, `src/Empire Earth/Empire Earth/EECameraControl.cpp`), which the
  four callers of `GetPitch` call in its place (`GetUnitTurn`, `MoveTo` twice, `Scroll`), and `EEMiniMap::Refresh`
  with handlers (its own entry, "The minimap's outline takes a mod's camera pitch").
- **The original's behaviour:** the camera's pitch is a function of its zoom and its mode (`GetPitch`: -5 degrees near
  to -35 far, linear or curved; the world camera's own; the free camera's), read as the camera follows a unit, moves,
  zooms or scrolls; the mini map's outline of the view is tilted 30 degrees whatever the camera's pitch.
- **What we do:** presentation, a question: `GetViewPitch` gives `GetPitch`'s pitch, or with handlers asks them, in load
  order, given the zoom, the camera's mode and the answer so far (the game's), and gives the last answer. The answer is
  kept while the zoom, the mode and the game's pitch stay those it was asked for, until a handler comes or goes
  (`EEModAskCameraPitch`: the camera moves at every frame on the drawing's thread; two threads asking at once cost one
  ask more). With handlers the mini map's outline takes the camera's answer too (see "The minimap's outline takes a
  mod's camera pitch").
- **Consequences:** none without a handler (one test where the pitch is read). Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

### `frame_shown`

- **Where:** `EEGraphics::FrameStarting` (`src/Empire Earth/Graphics Thread/EEGraphics.cpp`), after the camera's
  scrolls and move of the frame, before `RTSGraphics::FrameStarting`.
- **The original's behaviour:** a frame starts: the interface is redrawn when needed and the frame's data copied under
  the world's lock.
- **What we do:** presentation, a notification at every frame (not while a saved game loads): the handlers are told
  the milliseconds the frame before took, as `FrameSeconds` (ours) measured them on its clock (`theGone`, handed out
  by an out argument), not the time the camera moves by (whole refresh periods, at most a tenth of a second), which
  would hide the hitches a frame log is for. On the drawing's thread.
- **Consequences:** none without a handler (one test each frame). Not the simulation's.
- **Off switch:** no running mod with a handler of the event.

## Art of Conquest as a mod

### A variable of the game a native mod uses is marked EE_DATA

- **Code:** `include/ee/EmpireEarth.h` (the declaration of `gResource`, and the include of `ee/EEModData.h`, a new
  header holding the mark).
- **The original's behaviour:** the variable is declared `extern` with nothing more.
- **What we do:** its declaration carries `EE_DATA`. In the game's own units the mark is nothing. In a mod's native
  module on Windows (`EE_MOD_NATIVE`, `ee/EEModNative.h`) it is `__declspec(dllimport)`: the module then reads and
  writes the exe's variable through its import table, where without the mark it would reach the import's code
  thunk. Only the variables a module of this tree uses are marked so far (the native probe's, `tests/native_probe`);
  marking every declaration of the game's headers is a later step. The mark carries no comment of its own on a
  declaration (it is nothing in the exe): this entry covers every one; the include is marked
  `// DEVIATION (AoC as a mod):`.
- **Consequences:** none in the exe: the generated code is the same.
- **Off switch:** none needed.

### The join check of a retail install

- **Where:** `EEInitializeNetwork` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`), which no longer sums;
  `EELobbyGame::HandleJoinGameRequestHook` and `EEServer::ProcessConnectionRequest`, which compare a joining player's
  values with the identities; `StagingLogic::JoinGame`, which asks a refusing retail host again. The identities are
  new code: `Communications/EEJoinIdentity.cpp` (`ee/EEJoinIdentity.h`).
- **The original's behaviour:** the join checksum (`gBinaryChecksum`, and the version text's `.NNNN` made from its low
  13 bits) is the byte sum of the engine, Dinkum and TCP Protocol DLLs beside the program, of the loose
  `Data\Db\*.dat`, `Data\Unit AI Scripts\*.tai` and `Data\Models\*.cem` (one name skipped), and of the Timestamp tag
  of every archive on the data path. A host refuses a joiner whose version text or checksum is not its own.
- **What we do:** the game presents a retail install's checksum and version text, constants, and sums nothing: our
  program has no DLLs and its data is one loose tree, so no sum of its own is a retail install's. Empire Earth's are
  a NeoEE install's, 336547494 ("v2.00.3750": its patched `Low-Level Engine.dll` and `TCP Protocol.dll` and NeoEE's
  four tables in `Data\Db`, which the NeoEE updater adds), then the Empire Earth Community's install without them
  (`EE_Setup.exe`, empireearth.eu), 244944266 ("v2.00.3466"), then the GOG and Steam releases', 244943774
  ("v2.00.2974"): `EE_Setup.exe` installs theirs with its `Low-Level Engine.dll` patched (+492 to the sum), its data
  archive byte for byte the same. A running simulation mod may state another game's (`JoinChecksums` in its
  `mod.ini`: Art of Conquest's, a NeoEE install's 504356262 ("v1.00.7590"), then 237718113 and 237717621). The sums
  are the original's over those installs (`data.ssa`'s timestamp counts twice: the original mounts this install's
  archive and the original game's, which for Empire Earth is the same one; Art of Conquest's are its own and Empire
  Earth's). A join presents the first; a
  retail host that refuses it for its version or checksum (nothing follows the refusal) is asked again with the next.
  A host takes a player presenting any of them, and the lobby's join request of one of our players carries its
  simulation mods after the original's fields, which a retail host does not read (`## Mods`).
- **Consequences:** every install of the game joins and is joined: retail players of the community's install and of
  GOG's and Steam's, and ours on every platform and build. Nothing checks the data: a player whose tables differ from
  the host's is taken and the game desyncs, as two retail installs with the same DLLs and edited tables do. The main
  menu shows the version text presented last (the first, until a join moved on to another). A retail host that is
  asked again sees two join requests from the player, the first refused.
- **Off switch:** none.

### Units and physics take Art of Conquest's members and slots

- **Code:** `EEUnitClassUpgrade` (`mRegeneration`, `mTerrainMask`) and `EEComplexUnit` (`mSight`,
  `mCamouflageTimer`, `mU32C`, `mIsPacked`, `mIsSpecialAttack`, `mU356`, `mDisabledReason`, `mPlanetID`, `mU35E`,
  `mRoll`) in `include/ee/EEUnit.h`, with their inline accessors; `EEPhysics::mResourceTimerPending`
  (`include/ee/EEPhysics.h`); the slots `EEUnitClass::UnitDamaged`, `EEUCLand::CallParatroopPlane`
  (`include/ee/EEUCLand.h`), `EEPhysicsModel::SteadyTurn` (`include/ee/EEPhysicsModel.h`), Art of Conquest's wider
  `EEUnitClass::CargoAdded(unit, cargo, bool)` beside the base game's, and the base game's
  `EEUCBasicPriest::CanConvert` (`include/ee/EEUCBasicPriest.h`), which Art of Conquest has not. The base game's
  bodies: `Units/EEComplexUnit.cpp` (the ctor and `ResetEEComplexUnit`), `Units/EEUnitClassUpgrade.cpp` (the
  ctors), `Physics Thread/EEPhysics.cpp` (`Init`), `Units/EEUnitClass.cpp`, `Units/EEUCLand.cpp`,
  `Physics Thread/EEPhysicsModel.cpp`; Art of Conquest's unit `Units/EEUCBasicPriest.cpp` has a body of
  `CanConvert`.
- **The original's behaviour:** the base game's classes have none of these; Art of Conquest's have them, at the
  places they are declared (its offsets are in the comments), and Art of Conquest's virtual tables have the slots.
  Art of Conquest's priests have no `CanConvert` slot (its rule is the plain function `EECanConvert`).
- **What we do:** the base game's classes have them too, in the same places, so that a dll built against these
  headers and the exe agree on what every object looks like. A member is given the value Art of Conquest gives it,
  where Art of Conquest gives it: in the base game's ctor where Art of Conquest's ctor sets it, in the base game's
  `ResetEEComplexUnit` where Art of Conquest's sets it (so a unit taken again from the memory pool starts with
  them cleared, as in Art of Conquest), in `Init` for `mResourceTimerPending` (true, as Art of Conquest's). The two
  that Art of Conquest never sets (`mU356`, `mU35E`) are 0 from the ctor. Nothing else of the base game reads or
  writes them, save for `mDisabledReason`, which `IsProtected` reads ("Four pairs take Art of Conquest's text:
  what they add only Art of Conquest's code writes"): no save, load, copy, checksum or sync dump of the base game
  has them. A new slot's base body does nothing, save for `SteadyTurn`, which has Art of Conquest's body and is
  called by `EEPMAirplane::TurnToward` ("Thirteen pairs take Art of Conquest's text, the same code written another
  way"); the wider `CargoAdded`'s calls the base game's own. No existing argument list and no caller changed. In
  Art of Conquest's build the base game's narrower `CargoAdded` is now a slot too (its empty body is shared text),
  and `CanConvert`'s body asks `EECanConvert`; nothing of Art of Conquest calls either: both games have one table.
  A class that overrides one slot of such a pair names the other (`using`), so that neither hides the other. The
  base game's callers call the narrower slot: a mod that overrides the wider one also overrides or replaces the
  narrower one, or the base game's calls do not reach it.
- **How it was checked:** each of these members was `EE_AOC_ONLY` before, so no text the base game compiles could
  name it; a search of each name outside `src/Art of Conquest` finds only its declaration, the new lines above and
  members of the same name in unrelated classes (none in a parent or child class, where it would hide another); no
  base code copies these classes by their size. `tools/game_switch.py layouts` compiles both games' views of every
  class of `include/ee` and `include/lle` and finds them the same but for what is left out (below, under the
  effects). The base game's replay gate and Art of Conquest's retail gate are identical for the members; the
  resets and the priest's slot are not yet through the gates.
- **Consequences:** none in play: the objects are a few bytes larger and the tables a few slots longer. `mU32C`,
  `mU356` and `mU35E` keep Art of Conquest's provisional raw-offset names: names still to give.
- **Off switch:** none.

### Players, the tech tree, scenario effects and area effects take Art of Conquest's members and slots

- **Code:** `EEActiveGroup::mIsSpecialAttack`, `EETechTreeNode::mResearchDelay`, `EEPlayer`'s `mLoadedMedia`,
  `mFreeUnitCounter`, `mFreeUnitInterval`, `mInsuranceRefunds`, `mNumTeleporters` (`include/ee/EEPlayer.h`); Art of
  Conquest's wider `EETechTreeNode::ResearchNode(unit)` beside the base game's; the slots
  `EESMEffect::ExpandTokens` (`include/ee/EESMEffect.h`) and `EECCAreaEffect::AffectsOwnUnits`
  (`include/ee/EECCAreaEffect.h`). The base game's bodies: `Units/EEActiveGroup.cpp`, `Tech Tree/EETechTreeNode.cpp`
  (the ctors), `Player/EEPlayer.cpp` (`Reset`), `Scenario Manager/EESMEffect.cpp`, `Calamities/EECCAreaEffect.cpp`;
  Art of Conquest's unit `Tech Tree/EETechTreeNode.cpp` has a body of the base game's narrower `ResearchNode`.
- **The original's behaviour:** the base game's classes have none of these; Art of Conquest's have them where they
  are declared, and its tables have the slots (`ResearchNode` takes the researching unit there).
- **What we do:** as for the units (above): the members are in both games' classes, given Art of Conquest's values
  where Art of Conquest gives them (the player's in the base game's `Reset`, which both ctors call and every new
  game runs, as Art of Conquest's `Reset` sets them) and named by no other base code; `ExpandTokens`' base body
  does nothing, `AffectsOwnUnits`' returns false (as Art of Conquest's own); the wider `ResearchNode`'s base body
  calls the base game's. In Art of Conquest's build the base game's `ResearchNode()` is a slot too, whose body
  researches for no unit (`ResearchNode(NULL)`, what its callers pass where there is none); nothing of Art of
  Conquest calls it. Both games have one table per class.
- **How it was checked:** as for the units: each member was `EE_AOC_ONLY`; a search of each name outside
  `src/Art of Conquest` finds only its declaration and the new lines (and unrelated classes' members of the same
  name); no base code copies these classes by their size (a tech node is copied whole in the base game's vector of
  an epoch's nodes, so the copy has the 0 it was given). Both gates identical for the members set in the ctors; the
  player's, now set in `Reset`, are not yet through the gates.
- **Consequences:** none in play.
- **Off switch:** none.

### The AI takes Art of Conquest's members, slots and continent

- **Code:** `EEAIContinentManager` (`mNextIDs`, `mNextID12C`, `mNextID130`), `EEAIPathArea` (`mSurfaceRegionID`,
  `mSpaceRegionID`), `EEAIRectangleArea::mNumSpaceTiles`, `EECPASGUnitCounts::mNumSpaceUnits`,
  `EECPBuildManager::mSpaceSites`, `EECPCivilizationManager::mNextSpaceDockSiteTime`, `EECPCombatStrategy`
  (`mSpaceShare`, `mNumSpace`), `EECPDefenseCommander` (`mNextSpaceTime`, `mNextSpecialTime`),
  `EECPIntelligencePlayerFile` (`mSpaceStrength`, `mNumSpaceUnits`), with their inline accessors; the slot
  `EECPASGLand::ChooseSpaceUnloadPoint`; Art of Conquest's wider `EEAIPathGoalModifierBase::GetCost` (the parent
  tile), `EECPASGLand`'s `GetTransportNeeds`, `ChooseShoreUnloadPoint`, `FindCrossingTile`,
  `ChooseNearestUnloadPoint`, `EECPAttackSubGroup::GroupUnitsByWaterArea`, `EECPCombatManager::Attack` and
  `EEAIContinent`'s `GetShoreInRegion` and `GetShoreInRegions` (the kind of region), each beside the base game's;
  the base game's `EECPASGAir::HasUnitOffMap` (`include/ee/EECPASGAir.h`), which Art of Conquest has not; and
  `EEAIContinent` (`include/ee/EEAIContinent.h`), whose header Art of Conquest had of its own (its second parent
  `AStarGraphableObjectBase`, and `mIDsDC`, `mIDsEC`, `mNeighbors`, `mCounts`): that header is now the one header of
  both games and `src/Art of Conquest/include/ee/EEAIContinent.h` is gone. The base game's bodies are in the AI
  units of the same names (`AI Thread/`); Art of Conquest's units of the same names have bodies of the base game's
  narrower slots and of `HasUnitOffMap`.
- **The original's behaviour:** the base game's continent is an `EEAIArea` alone, 0xdc bytes; Art of Conquest's is
  also an `AStarGraphableObjectBase` (at +0x68), 0x120 bytes, its own members before `mCategory` and `mID`. The
  other classes have none of these members; Art of Conquest's tables have its slots, the wider ones in place of
  the base game's, and its air sub groups have no `HasUnitOffMap`.
- **What we do:** both games' classes have Art of Conquest's members and parent where Art of Conquest has them, given
  Art of Conquest's values in the base game's ctors (where both games share the ctor, the base game's own `Clear` /
  `Reset` that sets the others: `EECPASGUnitCounts`, `EECPIntelligencePlayerFile`; the copy of a combat strategy copies
  them, as Art of Conquest's copy ctor does). No other base code names them. Both games declare the continent's
  `AddIDDC` and `AddIDEC`; Art of Conquest's unit defines them (the base game calls neither). Each wider slot is beside
  the base game's in both games: its base body calls the base game's; in Art of Conquest's build the base game's
  narrower slot calls the wider one with what the base game's means: the step cost with no parent tile (`GetCost` is the
  original's inline `return 1`, now in both games), no space transport's need, the sea transport's mode (false, not the
  water mode a space transport asks for) for the unload points and the crossing, water bodies (`kAIPathWaterBody`) for
  the grouping and the shores, no space groups for the attack. Nothing of Art of Conquest calls those, and the base
  game's own text calls none of the wider ones (the text both games take from Art of Conquest calls `Attack`'s: "Only
  Art of Conquest's members and slots differed: the computer player's managers, ...", below); as for the units, the base
  game's callers call the narrower slot, so a mod that overrides the wider one also overrides or replaces the narrower
  one, and a class that overrides one of a pair names the other (`using`). (Since the entry "Only Art of Conquest's
  members and slots differed: the AI's continents, sub groups and path costs, ..." below, one exception:
  `EEAIAStarBoundedPathGoal::GetCost` asks `EEAIPathGoalModifierBase`'s wider `GetCost` in both games. Since the entry
  "Pairs with more than one difference, each carried by a form: twenty-one pairs are one text" below, another:
  every caller of `EECPCombatManager::Attack` in the base game's text calls the wider slot, so a mod overrides the
  wider one to be reached, and the narrower one only forwards to it. Since the entry
  "The second pass over pairs that differed in more than one way" below, six more: `EECPASGLand`'s
  `GetTransportNeeds`, `FindCrossingTile`, `ChooseShoreUnloadPoint`, `ChooseNearestUnloadPoint` and `EEAIContinent`'s
  `GetShoreInRegion`, `GetShoreInRegions` have Art of Conquest's wider body in both games, the narrower one asks it,
  and the base game calls the wider shore slots too.)
  `ChooseSpaceUnloadPoint`'s base body returns false; `HasUnitOffMap`'s body in Art of Conquest's unit is the base
  game's (nothing calls it in either game).
- **How it was checked:** as for the units: each member was `EE_AOC_ONLY` (the continent's were only in Art of
  Conquest's header); a search of each name outside `src/Art of Conquest` finds only its declaration and the new
  lines, or unrelated classes' members of the same name; the base game's continents are reached through
  `EEAIArea*` and `EEAIContinent*` (the first parent stays at +0), and no base code copies these classes by their
  size; `tools/game_switch.py layouts` as for the units. Both gates identical for the members; the copy ctor's
  copying and the air sub group's slot are not yet through the gates.
- **Consequences:** none in play: a continent is 0x44 bytes larger (in the 32-bit layout) and the classes' tables
  longer. A slot added beside another moves the later slots, so the slot offsets in these headers' comments are
  each game's retail ones, not this build's. Some members keep Art of Conquest's provisional raw-offset names
  (`mNextIDs`, `mNextID12C`, `mNextID130`, the continent's `mIDsDC` and `mIDsEC`): names still to give before a
  modder sees them.
- **Off switch:** none.

### Effects, the interface, the random map and the terrain mesh take Art of Conquest's members

- **Code:** `EEE2DImpact::mTagIndex`, `EEE3DIcon` (`mOpacity`, `mScroll`, `mDrawScroll`), `EEE3DTracerBeam`
  (`mIsImpactCreated`, `mWeaponTagPoint`), `EEEDamagedEffect::mIsFinished`, `EEGraphicObject::mPoints`,
  `EEAScroll::mAccelerate`, `EEPWorldHelper::mUsingCarbon`, `EEUGAttackUnit::mIsConvert`,
  `EEMAttackUnit::mIsConvert`, `EEUIEHKUnitSelection::mSelectAll`, `EEUIFMGMainGroup::mPreviousID`,
  `EEUIFMGStatusBox` (`mCA8`, `mCAC`), the random map's data `EERandomMapData` (`mMoonRing`, `mNumMoons`,
  `mMoonSize`, `mMoonResources`, `mNumTerrainBands`, `mTerrainBandOffset`, `mIsSpaceMap`;
  `include/ee/EERandomMap.h`), and `GETerrainMesh` (`mWaterMaterialMap`, `mWaterMaterialList`,
  `mCliffRenderVertices`, `mCliffWorldPoints`, `mSpaceTileCount`, `mVisibleSpaceTilePercentage`,
  `mSpaceCliffTextures`, and `GETMRenderVertex::mLinkedVisibility`; `include/lle/GETerrainMesh.h`). The base game's
  ctors in the units of the same names.
- **The original's behaviour:** the base game's classes have none of these; Art of Conquest's have them where they
  are declared.
- **What we do:** as for the units (above). The base game's ctors give a member what Art of Conquest's ctor gives
  it: its constant, or the value it copies (the beam's `mWeaponTagPoint` from its unit's, the world chunk's
  `mUsingCarbon` from the world's; both are base game members, only read here). Where Art of Conquest leaves the
  member to a later function (the icon's `mOpacity` and `mDrawScroll`, the random map's script values), the base
  game's ctor sets 0 / false. The attack message's member is not sent: the message is written field by field, so
  its 10 bytes are unchanged; one read from the network gets false in the base game's `ImportMessage` (the import
  ctor's whole body). Where both games share the ctor (`EEE2DImpact`, `GETMRenderVertex`, which has none) the
  member is left as Art of Conquest leaves it, unset; containers start empty. No other base code names them.
- **How it was checked:** as for the units: each member was `EE_AOC_ONLY`; a search of each name outside
  `src/Art of Conquest` finds only its declaration, the new lines and members of the same name in unrelated
  classes; no base code copies these classes by their size. The random map's data is handed to the map generator
  (`Default.dll`), built from the same header. Both gates identical for the members set to constants (the base
  game's gate loads a saved game, so it does not generate a random map: that the generator's maps are unchanged
  rests on the generator not naming these members); the two copied values are not yet through the gates.
- **Left out:** what `tools/game_switch.py layouts` lets differ between the games' builds (its `LEFT_OUT`, the same
  list): the scenario editor's `EESEGamePage::mUseCarbonCheckBox` (the scenario editor's layout differences are out
  of this step); the on-disk records (`EEEventEffect`, `EETechTreeRecord`, `EEUnitClassRecord`, and
  `EEDbObject::mRecord`, a record's bytes) and a civilization's upgrade levels
  (`EECivilizationCategoryEntry::mLevels`, 37 / 60, a table's record), which belong to the file-layout step; the
  members whose type differs between the games (`EETechTreeEpoch::mNodes`, `EERMTerrainRegion`'s `mFrom` and `mTo`,
  `EEUnitClass::mPopLimitBonus` (Empire Earth's alone): the base game's code uses its own; `EEPlayer`'s
  `mConstructionSites` and `mWonders` were among them until both games took Art of Conquest's form, the entry "A
  player's construction sites and wonders are Art of Conquest's pointers"), a player's air traffic controls
  (`EEPlayer::mAirTraffic`, 2 / 4) and the main game's keyboard tests
  (`EEUIFMainGame::mKeyboardTests`, 20 / 22: Art of Conquest's two more are its own functions); Art of Conquest's
  own `EEUCAirplane.h`, its airplane a landable unit; and the global `gSpaceUnloadSoundID`, defined by Art of
  Conquest's unit. A class that holds one of these (as a base or a member) differs with it; the check names those
  apart and does not count them.
- **Consequences:** none in play: the objects are larger. In this 64-bit build a terrain mesh's render vertex grows
  from 36 to 48 bytes (the pointer is 8 bytes and 8-aligned), and the mesh holds two 257 x 257 arrays of them: about
  1.6 MB more per mesh, which the software renderer's vertex loops walk; that a frame takes no longer is not yet
  measured. The status box's `mCA8` and `mCAC` keep Art of Conquest's provisional raw-offset names: names still to
  give.
- **Off switch:** none.

What was changed in the original's code so that Art of Conquest can become a mod of the one exe: a test that only
one game's text had becomes a question both games' texts can share. This section is the worklist for the later
generalization; entries that change how data is held follow the form of "Data in memory".

### The unit classes have roles

- **Code:** `EEUnitClass::mRoles`, `HasRole` (`include/ee/EEUnit.h`); `EEUnitClass::RegisterUnitClass`
  (`Units/EEUnitClass.cpp`); new: `include/ee/EEUnitRoles.h` and `Units/EEUnitRoles.cpp` (`kUnitRoleNames`,
  `EEUnitRoleFind`, `EEUnitRoleRule`, `EEUnitRolesOf`, `EEModSetUnitRole`), Art of Conquest's `EEUnitRoleRule`
  (`src/Art of Conquest/Empire Earth/Units/EEUnitRoles.cpp`); the gate `tools/unit_roles.py` with the list of the
  converted tests, `tools/unit_roles.json`.
- **The original's behaviour:** where the code asks what kind of unit a class is, it tests a list of unit types or
  categories, at each place again. Art of Conquest's copies of those functions test longer lists.
- **What we do:** a test that a field of the unit or its class kind answers asks that (the entries below). Where
  nothing the unit has answers it, the unit class has a role: a named yes / no, one bit of `mRoles`, asked with
  `HasRole`. A class gets its roles when it is registered: by each role's rule (`EEUnitRoleRule`), which is the
  test the original had, written once, so no unit is named by hand; then as the running mods set them
  (`EEModSetUnitRole`, by unit type and the role's name: the call a mod's data makes with a unit's `roles` list,
  below). Roles are class data, made again at every start: never saved, not in the db
  files. `EEUnitClass` is 8 bytes larger.
- **What is kept exactly:** every converted test answers as the original did for every record of both retail unit
  tables that has a unit type (612 of Empire Earth, 738 of Art of Conquest, the disabled ones too):
  `tools/unit_roles.py check` evaluates the test as the code has it and the original test of each game, the
  methods it calls from their bodies in the code. A role's Art of Conquest rule gives Empire Earth's answer on
  every unit of Empire Earth's table. The check runs with every build (its data part where the retail tables are).
- **Consequences:** none without a mod that sets a role.
- **Off switch:** no running mod that sets a role.

### An air base is a building with air traffic

- **Code:** `EEUnitClass::IsAirBase` (Art of Conquest's function, now in both games: `Actions/EEAMouseClick.cpp`,
  declared for both in `include/ee/EEUnit.h`), `EEUnitClass::HasRallyPoint` (`include/ee/EEUnit.h`); the tests in
  `EEAMouseClick::Execute`, `EEMClearAirportCommands::Execute`, `EESMEffect::TaskUnitsToArea` (three),
  `EEComplexUnit::ClearGoalQueue`, `SetDisabled`, `Halt`, `EEUICUnitIconBar::MouseLButtonUp`,
  `EEGetAttackRangeKind`, `EEAddBuildingRegion`, `EEGraphicalGoalManager::Rebuild`, `EEUnitClass::GetNumGoalQueues`,
  `EEAIPathBlockerCollector::Add`, `EECPUGatheAircraftCarriersCount::CountRequest`, `CountUnit`, `CountUnits` and
  `EEAIFOCurrentlyBuildableUnitScreener::Screen`.
- **The original's behaviour:** Empire Earth tests unit types: the airport and the two aircraft carriers (0x7e,
  0x7f) for an air base, the two carriers alone for a carrier. Art of Conquest tests categories with air traffic:
  `IsAirBase` (building, naval building or space building), a carrier (naval or space building), and at the
  computer player's carrier counts and two path and build checks a naval building only.
- **What we do:** no role: what the unit has answers. An air base is `IsAirBase()`: air traffic and a building
  class (`IsBuilding`); a carrier is an air base that is not a land building; a naval air base is a naval building
  with air traffic (Art of Conquest's own text). 21 tests: 10 air base (`IsAirBase` itself among them), 6 carrier,
  5 naval air base; Art of Conquest's text took the same form where it named its categories (`Execute`'s rally
  test, `EEAddBuildingRegion`, `Rebuild`, `GetNumGoalQueues`).
- **What is kept exactly:** each test against each game's original over every unit of both tables (41
  comparisons, all equal). Six pairs became one text, their guards and Art of Conquest's copies gone:
  `EEAIPathBlockerCollector::Add` (Art of Conquest's unit `AI Thread/EEAIAStarPathfindingGoalBase.cpp` had nothing
  else and is gone), `CountRequest`, `CountUnit`, `CountUnits`, `EEComplexUnit::ClearGoalQueue`,
  `EEAddBuildingRegion`. Not converted, because the two games' tests are not one property of the unit:
  `EEUCBuilding::ReleaseUnit` (Empire Earth: the Enterprise alone is a carrier there), the computer player's space
  carrier exclusions (`EEAIFOUnitsToKillForMilitary::CanKill`, `GetKillScore`), `EEUCAirplane::EvaluateCondition`
  (the home base's air traffic 2), `EEComplexUnit::Kill` (another rule), the AI kinds of `EESendGroupCommand` and
  `EEActiveGroup::SpreadAroundUnit`.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; it is how the code asks.

### An airplane is a role

- **Code:** the role `airplane` (`kUnitRoleAirplane`, `include/ee/EEUnitRoles.h`; its rules in both games'
  `EEUnitRoleRule`); the tests in `EECCTimeWarp::Stop`, `EEMClearAirportCommands::Execute`,
  `EEMReturnToBase::Execute`, `EEMScrambleAircraft::Execute`, `EEMSetRallyGoal::Execute` (two),
  `EEMStopActiveGroup::Execute`, `EESMEffect::FreezeUnits`, `SetUnitsStance`, `TaskUnitsToObject`,
  `TaskUnitsToArea` (three), `EESelectedGroup::Validate`, `EEUGLocation::Start`, `EEAirTrafficControl::ReplaceUnits`
  (two), `EEComplexUnit::Halt`, `EEGraphicalGoalManager::Rebuild`, `IsSelectableAircraft` (`EEUIEHotKeyEvents.cpp`),
  `EEUnit::TakeHit` and `EEUnitClass::GetNumGoalQueues`.
- **The original's behaviour:** Empire Earth tests the category airplane; Art of Conquest the categories airplane
  and planet spaceship.
- **What we do:** the tests ask the role. No field answers it for every unit: the nearest, air traffic with a
  flight time, or air traffic on a class that is not a building, also take in Empire Earth's eagle (an air animal
  with air traffic). The rule is the original's test: Empire Earth's the category airplane, Art of Conquest's the
  two categories. Art of Conquest's text took the same form at each of these places.
- **What is kept exactly:** 22 tests against each game's original over every unit of both tables (44 comparisons,
  all equal); the role holds 35 of Empire Earth's units and 42 of Art of Conquest's, and Art of Conquest's rule gives
  Empire Earth's answer on all of Empire Earth's. Seven pairs became one text, their guards and Art of Conquest's
  copies gone: `EEMReturnToBase::Execute`, `EEMStopActiveGroup::Execute`, `EEAirTrafficControl::ReplaceUnits`,
  `EESMEffect::SetUnitsStance`, `EEComplexUnit::Halt`, `EESelectedGroup::Validate`, `EEUGLocation::Start` (Art of
  Conquest's unit `Units/EEUGLocation.cpp` had nothing else and is gone). Not converted: `EEComplexUnit::Kill` and
  `StartProduction`, where Art of Conquest asks other things (an air base, `IsAircraft`).
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A farm is a role

- **Code:** the role `farm` (`kUnitRoleFarm`, `include/ee/EEUnitRoles.h`; its rules in both games'
  `EEUnitRoleRule`); the tests in `EECPASGLand::ChooseAirUnloadPoint`, `EECPCivilizationManager::RepairBuildings`,
  `EECPUGatherBuildingUnitsCount::CountUnit`, `EEPreviewPlacement` (`EEGhostUnit.cpp`), `EEUCBasicCitizen::IsTileHeld`,
  `EEUGBuildRepair::IsAtBuildSite`, `EvaluateCondition`, `BeginRepair`, `EEFindPlaceOnTile`, `EEMakeBuilding`,
  `EEFindFreeFarm` (`EEFOFindNewTargetNearOldTarget.cpp`) and `EEModeBuild` (two, `EEUIFMGStatusButton.cpp`).
- **The original's behaviour:** Empire Earth tests the unit type farm; Art of Conquest the farm and the robotic
  farm.
- **What we do:** the tests ask the role. No field answers it for every unit (a land building whose resource is
  food also takes in three of Empire Earth's units, four of Art of Conquest's; one that does not hold its tile
  thirteen and sixteen). The rule is the original's test in each game.
- **What is kept exactly:** 13 tests against each game's original over every unit of both tables (26 comparisons,
  all equal); the role holds 1 unit of Empire Earth and 2 of Art of Conquest. Six pairs became one text:
  `EECPUGatherBuildingUnitsCount::CountUnit`, `EEUCBasicCitizen::IsTileHeld`, `EEUGBuildRepair::IsAtBuildSite`,
  `BeginRepair`, `EEMakeBuilding`, `EEModeBuild`. Not converted: the tests of a unit type number rather than a class
  (`EECPBuildManager::QueueBuilding`, `StartBuilding`, `CanBuildAt`, `EECPResearchManager::ResearchCheapest`), the
  places where Art of Conquest picks the player's farm type (`EEGetFarmType`) or tells the robotic farm from the
  farm (`EEFindFreeFarm`'s free farm, `EEUCBuilding::Update`, `EEUnitClass::ReplantFarm`), and
  `EEPlayer::ClearFootprint` (a unit set).
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A transport and a land building are their class kinds

- **Code:** `EEUnitClass::IsTransport` (`Actions/EEAMouseClick.cpp`), the target test of
  `EEUnitClass::GetElevationFactor` (`Units/EEUnitClass.cpp`).
- **The original's behaviour:** `IsTransport` names the categories land, helicopter and naval transport and
  fortress (Art of Conquest's also space transport); `GetElevationFactor`'s target on land names, among the land
  unit categories, the building categories building, building 19, mining building and gate (Art of Conquest's also
  building priest).
- **What we do:** no role: the class the category makes answers. A transport is a transport class
  (`dynamic_cast<EEUCTransport*>`): every one of those categories makes one, and no other does. A land building is
  a building class that is a land building (`IsBuilding() && IsLandBuilding()`): the naval and space buildings are
  not land buildings and the fortress, a land building, is a transport class.
- **What is kept exactly:** both tests against each game's original over every unit of both tables (4 comparisons,
  all equal; `tools/unit_roles.py` follows the class chain from the headers). Both pairs became one text, their
  guards and Art of Conquest's copies gone.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; it is how the code asks.

### A priest is a role

- **Code:** the role `priest` (`kUnitRolePriest`, `include/ee/EEUnitRoles.h`; its rules in both games'
  `EEUnitRoleRule`); `EEUnitClass::IsPriest` (`AI Thread/EECPASGUMechProphet.cpp`), which every priest test of the
  code calls.
- **The original's behaviour:** `IsPriest` names the categories land, naval and helicopter priest; Art of Conquest's
  also building priest.
- **What we do:** `IsPriest` asks the role. No field answers it (a conversion rate takes in 25 more of Empire
  Earth's units, 29 of Art of Conquest's) and no class kind (Art of Conquest's building priest is a building class,
  the others priest classes). The rule is the original's test in each game.
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal). The pair became one text; Art of Conquest's unit `AI Thread/EECPASGUMechProphet.cpp` had nothing else and
  is gone. The roles are set when a class is registered; no class constructor asks `IsPriest`.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A missile the player fires is a role

- **Code:** the role `player_missile` (`kUnitRolePlayerMissile`, `include/ee/EEUnitRoles.h`; its rules in both
  games' `EEUnitRoleRule`); `EEUnitPicker::PickUnitsOfType`, `PickUnitsInRectangle`, `AddUnit`
  (`Graphics Thread/EEUnitPicker.cpp`) and `EEUCMissile::UnitCreated` (`Units/EEUCMissile.cpp`).
- **The original's behaviour:** Empire Earth's picker never picks a missile or a projectile, and every missile
  starts its flight when it is made. Art of Conquest's picks its ICBM and leaves it waiting when it is made: it
  names the unit type at each of these places.
- **What we do:** the four places ask the role (Art of Conquest's text, with the role for its unit type: Empire Earth
  takes it, and Empire Earth's units have none of it). No field answers it (the scenario selectable missile also
  takes in another). The rule: Empire Earth has none (`false`); Art of Conquest's is its unit type.
- **What is kept exactly:** 4 tests against each game's original over every unit of both tables (8 comparisons,
  all equal); no unit of Empire Earth has the role. The four pairs became one text; Art of Conquest's unit
  `Graphics Thread/EEUnitPicker.cpp` had nothing else and is gone.
- **Consequences:** none without a mod that gives the role: no unit of Empire Earth has it.
- **Off switch:** no running mod that gives the role.

### A carrier's aircraft are its air traffic kinds

- **Code:** `EEPMAirplane::Step0`, `Step1`, `SpeedMode`, `Step2`, `IsDocked`, `Step4`
  (`Physics Thread/EEPMAirplane.cpp`), `EEUCAirplane::ActionChanged` (two), `HasArrived` and `EvaluateCondition`
  (two; `Units/EEUCAirplane.cpp`; Art of Conquest's are `EEUCLandable`'s).
- **The original's behaviour:** Empire Earth tests the air traffic kind 2 (a carrier's aircraft); Art of Conquest
  the kinds 2 and 4 (also its space carrier's).
- **What we do:** no role: the field answers. The tests take the kinds 2 and 4 in both games; no unit of Empire
  Earth's table has the kind 4, so its units answer as before.
- **What is kept exactly:** 11 tests against each game's original over every unit of both tables (22 comparisons,
  all equal). Two pairs became one text, their guards and Art of Conquest's copies gone: `EEPMAirplane::SpeedMode`,
  `IsDocked`. The shared tests of kind 2 that Art of Conquest also has as they are (`EEPMAirAnimal`,
  `EEAirTrafficControl`) are left: there Art of Conquest does not take its kind 4.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; it is how the code asks.

### A space carrier is its AI kind

- **Code:** `EEAIFOUnitsToKillForMilitary::CanKill`, `GetKillScore` (`AI Thread/EEAIFunctionObjects.cpp`),
  `EEUCBuilding::ActionChanged` (`Units/EEUCBuilding.cpp`), `EESendGroupCommand` (`Communications/EEClient.cpp`),
  `EEActiveGroup::SpreadAroundUnit` (`Units/EEActiveGroup.cpp`).
- **The original's behaviour:** Art of Conquest names its space carrier's unit type (or its AI kind, in
  `EESendGroupCommand` and `SpreadAroundUnit`) beside Empire Earth's tests.
- **What we do:** no role: the AI kind space carrier answers; no unit of Empire Earth's table has it, and in Art of
  Conquest's only the space carrier.
- **What is kept exactly:** 5 tests against each game's original over every unit of both tables, all equal. Four
  pairs became one text, their guards and Art of Conquest's copies gone (its unit `Communications/EEClient.cpp` had
  nothing else and is gone).
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; it is how the code asks.

### A launcher that stores its missiles, a transport that unloads anywhere, a shot aimed at the heal range, a shore site

- **Code:** the roles `stores_missiles`, `unloads_anywhere`, `acts_at_heal_range`, `shore_site` (`include/ee/EEUnitRoles.h`;
  their rules in both games' `EEUnitRoleRule`); `EEActiveGroup::SpreadAroundUnit`, `EEGetAttackRangeKind`
  (`User Interface Thread/EEUIFMainGame.cpp`); `EEUGUnloadTransport::IsInUnloadRange`, `EEUCFortress::FindUnloadTiles`,
  `CanUnloadAt`, `EEComplexUnit::UnloadCargoAtTile`; `EEUnitClassUpgrade::SetRange`; `EECPUnitManager::FindBuilder`.
  The farm test of `EEUGBuildRepair::Work` asks the role farm.
- **The original's behaviour:** Art of Conquest names its missile base (sent against a target, attacks while it holds
  its missiles), its teleporter (unloads at the destination, wherever its player sees, with the teleport effect), its
  Roman Legionnaire (its launch speed aims at its heal range) and, among the AI's site classes, its space dock, space
  turret and orbital space station beside Empire Earth's dock and navy yard; `Work` names the robotic farm beside the
  farm. Empire Earth has none of the first three.
- **What we do:** the tests ask the roles; each rule is the game's original test (false in Empire Earth for the
  first three). Art of Conquest's text is taken whole: on Empire Earth's units each test answers as Empire Earth's.
- **What is kept exactly:** 9 tests against each game's original over every unit of both tables, all equal. Seven
  pairs became one text, their guards and Art of Conquest's copies gone.
- **Consequences:** none without a mod that gives the roles: no unit of Empire Earth has the first three.
- **Off switch:** no running mod that gives the roles.

### The AI's military and explorer tests take Art of Conquest's categories

- **Code:** `EEAIFOCurrentlyBuildableUnitScreener::Screen`, `EEAIFOAcceptableComputerPlayerExplorerUnitScreener::Screen`
  (`AI Thread/EEAIFunctionObjects.cpp`), `EECPCombatManager::IsMilitaryClass`, `IsMilitaryType`
  (`AI Thread/EECPCombatManager.cpp`).
- **The original's behaviour:** Art of Conquest adds its categories space ship, space building, space transport and
  planet space ship (and building priest) to the switches, its AI kind space carrier to the explorer screener's
  exclusions, and names its space transport there.
- **What we do:** no role: the switches take Art of Conquest's cases and the space transport is its category (the
  same units in both tables); no unit of Empire Earth's table has one of those categories or that AI kind.
- **What is kept exactly:** the space transport test against each game's original over every unit of both tables,
  equal; the cases by reading: Empire Earth's table has no unit of them. Four pairs became one text.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; it is how the code asks.

### A food drop site is a role

- **Code:** the role `food_drop_site` (`kUnitRoleFoodDropSite`, `include/ee/EEUnitRoles.h`; its rules in both games'
  `EEUnitRoleRule`); `EEUGBuildRepair::FindNextWork` (`Units/EEUGBuildRepair.cpp`).
- **The original's behaviour:** a builder done with a granary (or an improved granary) drops its food there and
  tends the next farm; Art of Conquest names its robotic farm with them.
- **What we do:** the test asks the role (Art of Conquest's text). No field answers it: a drop site whose resource is
  food leaves out the robotic farm. The rule is the original's test: Empire Earth's the two granaries, Art of
  Conquest's also the robotic farm. The farm test before it stays the unit type farm in both games (it never took in
  the robotic farm).
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal); the role holds 2 of Empire Earth's units and 3 of Art of Conquest's. The pair became one text.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A unit that is never a favourite land unit is a role

- **Code:** the role `not_land_favorite` (`kUnitRoleNotLandFavorite`, `include/ee/EEUnitRoles.h`; its rules in both
  games' `EEUnitRoleRule`); `EESMEffect::SetFavoriteUnits` (`Scenario Manager/EESMEffect.cpp`).
- **The original's behaviour:** the scenario effect makes its land unit the computer player's favourite unless its
  category is one of a list (ambient, resource, buildings, airplane, naval, projectiles, transports by sea and
  air ...); Art of Conquest adds its four space categories. The switch on the category is the test.
- **What we do:** the test asks the role, `if` in place of the switch. No field answers it. The rule is the
  original's list in each game.
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal); the role holds 399 of Empire Earth's units and 484 of Art of Conquest's, and Art of Conquest's rule gives
  Empire Earth's answer on all of Empire Earth's (it has none of the space categories). The pair became one text.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A projectile that flies straight is a role

- **Code:** the role `flies_straight` (`kUnitRoleFliesStraight`, `include/ee/EEUnitRoles.h`; its rules in both
  games' `EEUnitRoleRule`); `EEPMProjectile::Step0` (`Physics Thread/EEPMProjectile.cpp`).
- **The original's behaviour:** Empire Earth's projectile flies its arc at its launch speed under its class's
  gravity. Art of Conquest's meteor flies at its top speed without gravity: it names the unit type.
- **What we do:** the test asks the role (Art of Conquest's text, with the role for its unit type). No field answers
  it (not affected by gravity takes in most units of both games). The rule:
  Empire Earth has none (`false`); Art of Conquest's is its unit type.
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal); no unit of Empire Earth has the role, and Empire Earth's text is the other branch word for word. The pair
  became one text; Art of Conquest's unit `Physics Thread/EEPMProjectile.cpp` had nothing else and is gone.
- **Consequences:** none without a mod that gives the role: no unit of Empire Earth has it.
- **Off switch:** no running mod that gives the role.

### A unit that is never pushed aside is a role

- **Code:** the role `not_pushed_aside` (`kUnitRoleNotPushedAside`, `include/ee/EEUnitRoles.h`; its rules in both
  games' `EEUnitRoleRule`); `EEIsUnitMovable` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`).
- **The original's behaviour:** a living unit can be pushed aside unless it is a resource that does not move or its
  category is one of a list (ambient, buildings, airplane, projectiles, submarine, gate, fortress ...); Art of
  Conquest adds the building priest and the planet spaceship.
- **What we do:** the list asks the role; the resource's test stays as it was, ahead of it (no resource category is
  in either list). No field answers it (a top speed of 0, or an airplane, differs on 115 of Empire Earth's units).
  The rule is the original's list in each game.
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal); the role holds 275 of Empire Earth's units and 337 of Art of Conquest's. The pair became one text.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes the role changes what its units do.

### A spaceship that flies between the planets is a role

- **Code:** the role `travels_between_planets` (`kUnitRoleTravelsBetweenPlanets`, `include/ee/EEUnitRoles.h`; its
  rules in both games' `EEUnitRoleRule`); `EECPAttackGroup::GetSubGroupKind` (`AI Thread/EECPAttackGroup.cpp`),
  `EECPAttackSubGroup::AddUnit` (`AI Thread/EECPAttackSubGroup.cpp`) and `EEComplexUnit::FindContacts`
  (`Units/EEComplexUnit.cpp`).
- **The original's behaviour:** Empire Earth has no space. Art of Conquest gives a unit in space its own sub-group
  kinds (space transport, planet spaceship, other spaceship), sends a planet spaceship like an aircraft when it joins
  a sub-group, and keeps contacts apart by the sea and the space domain, a planet spaceship in space touching no
  one: it names the category planet spaceship.
- **What we do:** the three places take Art of Conquest's text, with the role for its category. Its tests of the
  space domain stay: no unit of Empire Earth moves in space (the domain is set only for Art of Conquest's space
  categories), so Empire Earth's units take Empire Earth's branches. The rule: Empire Earth has none (`false`); Art
  of Conquest's is its category.
- **What is kept exactly:** 4 tests against each game's original over every unit of both tables (8 comparisons, all
  equal); no unit of Empire Earth has the role. The three pairs became one text.
- **Consequences:** none without a mod that gives the role or moves its units in space: no unit of Empire Earth does.
- **Off switch:** no running mod that gives the role.

### A tower kept apart from its own kind is a role

- **Code:** the role `spaced_from_own_kind` (`kUnitRoleSpacedFromOwnKind`, `include/ee/EEUnitRoles.h`; its rules in
  both games' `EEUnitRoleRule`); `EECPBuildManager::FindTowerSite` (`AI Thread/EECPBuildManager.cpp`), and
  `EECPBuildManager::HasUnitNear`, Art of Conquest's function, now in both games.
- **The original's behaviour:** the computer player keeps a new tower's site away from every tower it has. Art of
  Conquest keeps its priest tower away from priest towers only: it names the unit type at three places.
- **What we do:** the three places ask the role (Art of Conquest's text, with the role for its unit type and the
  class's own type for the one it named). No field answers it. The rule: Empire Earth has none (`false`); Art of
  Conquest's is its unit type.
- **What is kept exactly:** 3 tests against each game's original over every unit of both tables (6 comparisons, all
  equal); no unit of Empire Earth has the role, so Empire Earth's units take `HasTowerNear` as before. The pair became
  one text.
- **Consequences:** none without a mod that gives the role: no unit of Empire Earth has it.
- **Off switch:** no running mod that gives the role.

### Six more roles, and three tests that name Art of Conquest's families and categories

- **Code:** the roles `enters_navy_yards`, `starts_full_power`, `sinks_on_death`, `regrows`,
  `tints_target` and `counts_as_attacker` (`include/ee/EEUnitRoles.h`; their rules in both games'
  `EEUnitRoleRule`); `EEUnitClass::CanEnter` (`Units/EEUnitClass.cpp`), `EEUCLand::UnitCreated`
  (`Units/EEUCLand.cpp`), `EEUCBuilding::EvaluateCondition` (`Units/EEUCBuilding.cpp`), `EEUnit::RegrowForest`
  (`Units/EEUnit.cpp`), `EEUCBomb::Update` (`Units/EEUCBomb.cpp`), `EEActiveGroup::KeepAttackers`
  (`Units/EEActiveGroup.cpp`), `EECPIntelligencePlayerFile::AddUnitClass` (`AI Thread/EECPIntelligence.cpp`) and
  `EEUICCommandUnits::StartCommand` (`User Interface Thread/EEUICCommandUnits.cpp`).
- **The original's behaviour:** Art of Conquest's text of each names unit types where Empire Earth's has nothing:
  the Catalina boards a navy yard (its class ctor sets `mCanEnterNavyYards` for that one type) and the space fighter
  the space carrier; the radio man is made with full power; the space turret, the orbital station and the space dock
  end their fall at once; a carbon rock's forest never regrows (`EEUnit::IsCarbonRock`); the SAS explosive's bomb
  makes its target blink red; the missile base is kept in an attack group, as both games keep the storms and the
  balloons. Its intelligence counts the families space fighter, space corvette and space turret tower by unit type,
  and its space transports and spaceships may face on a right-drag.
- **What we do:** the places ask the roles; a role whose units Empire Earth has none of has the rule `false` there. `sinks_on_death` and `regrows`
  are the half that does the thing: every unit of Empire Earth has them (`true`), and Art of Conquest's rule
  leaves out the unit types its text named.
  The space fighter and the space carrier are the only planet spaceship and the only space building of Art of
  Conquest's table, so `CanEnter` asks those categories, and no role. The family list and the category list are
  Art of Conquest's in both games: no unit of Empire Earth's table is of those families or categories.
  `EEUnit::IsCarbonRock` has no caller left and is gone.
- **What is kept exactly:** 8 tests against each game's original over every unit of both tables (16 comparisons,
  all equal); the family and category lists add only values no unit of Empire Earth's table has. Six pairs became
  one text (`CanEnter`, `UnitCreated`, `RegrowForest`, `EEUCBomb::Update`, `KeepAttackers`, `AddUnitClass`); in
  `EvaluateCondition` (the capitol's calamity trigger) and `StartCommand` (the command point in whole pixels) the
  two texts still differ elsewhere and keep their copies.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod that gives or takes a role changes what its units do.

### A range ring asks a role, and the booby traps' flag is asked in both games

- **Code:** the role `shows_range_circle` (`kUnitRoleShowsRangeCircle`, `include/ee/EEUnitRoles.h`; its rules in
  both games' `EEUnitRoleRule`); `EERenderObject::FillUnit` and `EERenderObject::DrawGroundCircle`
  (`Graphics Thread/EERenderObject.cpp`); `EEDoppelgangerManager::TileHidden`
  (`Units/EEDoppelgangerManager.cpp`) and `EEUnitClass::CreateUnitClasses` (`Units/EEUnitClass.cpp`).
- **The original's behaviour:** Art of Conquest draws a ring of its range around a built priest tower while it is
  selected (it names the unit type; `DrawGroundCircle` is its function), and leaves no doppelganger of a booby
  trap (`mIsBoobyTrap`, set from its unit set 0x97). Empire Earth has neither: it has no such unit, no such
  function, no such unit set, and never writes the flag.
- **What we do:** `FillUnit` asks the role in both games' text (Empire Earth's rule is `false`; Art of Conquest's is
  its unit type) and `DrawGroundCircle` is in both games. The role is its own, not the one the computer player's
  tower sites ask (`spaced_from_own_kind`, above): the priest tower is the unit of both tests, but they are two
  behaviours (below). `TileHidden` asks the flag in both games; Empire
  Earth's `CreateUnitClasses` sets it `false` on every class.
- **What is kept exactly:** the role's test against each game's original over every unit of both tables (2
  comparisons, equal); no unit of Empire Earth has the role, and the flag is `false` on every class of it.
  `TileHidden` became one text; `FillUnit` still differs elsewhere (the line of sight, the foundations' heights)
  and keeps its two copies.
- **Consequences:** none without a mod that gives the role: no unit of Empire Earth has it.
- **Off switch:** no running mod that gives the role.

### The game announces the 24 hooks

- **Code:** one place in the game's code for each of the 24 hooks (`unit_placed` ... `command_buttons`), each marked
  `// DEVIATION (AoC as a mod):` and with its own entry under `## Hooks`, which names the function; the table, the
  handlers' lists and the announcing in `src/Empire Earth/Mods/EEModEvents.cpp` (`include/ee/EEModEvents.h`); a
  script's handlers in `Mods/EEModScript.cpp` (`ee.on`), a native module's through `EEModHost::mOn`
  (`include/ee/EEModNative.h`); `EEModManager::LeaveOut` and a failed script drop a mod's handlers and classes
  (`EEModDropRegistrations`), and those of the running mods that require it.
- **The original's behaviour:** nothing outside the game hears of these moments or answers its questions.
- **What we do:** at each place, when the hook's list of handlers is not empty (`gModHandlers`), the running mods'
  handlers are called in load order (a question's last answer is the one the game goes on with); no notification
  is announced while a saved game loads, but a question is asked then too. The places are in Empire Earth's text
  of each function; where Art of Conquest has its own copy of the function, that copy is not changed (it is not
  yet one text), so in the `EE_AOC` build only `civilization_applied` (one text for both games) is announced. Art
  of Conquest's own code does not use the hooks yet.
- **Why the base game does what it did (a pure rewrite, section 41 (c)):** with no handler every list is empty
  (NULL from the start; only `EEModAddHandler` fills one, called by `ee.on` and `mOn`, so only by a running mod), and
  each place only adds a test of it: no other statement, call, random draw or write is added before or after it.
  `unit_killed`'s own tests (a killed unit, its first part) stand after the list's test, inside one condition, and
  read nothing that changes (its added `UShutdownInProgress()` test, too, stands after the list's), and
  `unit_removed`'s `gWorldClearing` test is inside the announcing, behind the list's test. One statement of the
  original is rewritten: `UpdateConversion`'s roll keeps its product `(1 - resistance) * factor * chance` in a
  double local and compares it to the same draw. The product is held in a double, which is the precision the
  expression is evaluated at (the game's units are built with `-ffp-eval-method=double`, the original's 53-bit x87
  stack), so the comparison is unchanged; the draw is made once, as before.
- **Consequences:** none without a mod that listens. A replay would show it: the base gates with an empty Mods
  folder.
- **Off switch:** no running mod with a handler.

### The effects are registered classes

- **Code:** `EEEffectManager::CreateUnitEffect`, `CreateEffect`, `CreatePlacedEffect`, `CreateTransformationEffect`
  and `Load` (`Graphics Thread/EEEffectManager.cpp`); their registries `gUnitEffectClasses`, `gPointEffectClasses`,
  `gPlacedEffectClasses`, `gTransformationEffectClasses`, `gSavedEffectClasses` (`include/ee/EEEffectManager.h`);
  `EERegisterEffectClasses`.
- **The original's behaviour:** each function's switch on the graphic effect's kind makes the effect class of the
  kind (on a unit, from a unit to a point, at a point, at a transformation, or empty to be loaded); a kind that needs
  a unit with its complex unit returns 10 without one; a kind not in the switch returns 10 (`Load`: makes nothing).
  Art of Conquest's copies add its six effects (battlefield ambient, citizen beam, energy wall, damage vent, screen
  flash, energy wave).
- **What we do:** each case became a function of the same body (the same class, the same arguments, the same
  complex-unit test giving 10), registered for the case's kind in `EERegisterEffectClasses`, 106 in all (a registry
  of `include/ee/EEClassRegistry.h`; a mod's native module registers over the game's own); the switch
  asks the registry, and a kind with no function takes the switch's default path. Art of Conquest's six are
  registered by its unit (`src/Art of Conquest/Empire Earth/Graphics Thread/EEEffectManager.cpp`, which now holds
  only them). The five pairs became one text, their guards and Art of Conquest's copies gone.
- **Why the base game does the same (a pure rewrite, by reading):** the functions were made from the switches by a
  script, case by case; every base kind is registered before a game exists (`EEModDatabase::Start` runs from
  `EEShowSinglePlayerScreen`, before `EEInitializePart1`), and no other registration is made without a mod. Art of
  Conquest's copies have every one of Empire Earth's cases with the same body (compared by the same script) and add
  only kinds Empire Earth's switches did not have.
- **Consequences:** none without a mod: the effects are graphics, the same objects made in the same order.
- **Off switch:** no running mod that registers an effect.

### The AI's attack sub groups and their units' entries are registered classes

- **Code:** `EECPAttackGroup::MakeSubGroups`, `Load`, `SplitSubGroup`, `EECPCreateSubGroupUnitOfKind`
  (`AI Thread/EECPAttackGroup.cpp`); their registries `gAttackSubGroupClasses`, `gAttackSubGroupUnitClasses`
  (`include/ee/EECPAttackGroup.h`); `EERegisterAttackSubGroupClasses`.
- **The original's behaviour:** the three switches on a sub group's kind make its class with the kind (land 0, sea
  1 and 7, air 2, sea transport 3, air transport 4, helicopter 5 and 8, submarine 6); a kind not in them makes
  nothing (`MakeSubGroups` then keeps the sub group it had). `EECPCreateSubGroupUnitOfKind` makes a sub group's
  entry for a unit (or an empty one to be loaded) by its kind, the plain entry for kinds not in its switch. Art of
  Conquest's copies add its space ship, space transport and space fighter sub groups and its space and space carrier
  entries.
- **What we do:** each case is a function registered for its kind (`EERegisterAttackSubGroupClasses`); the switches
  ask the registries, and a kind with no function takes the switch's default path (nothing made; the plain entry).
  `SplitSubGroup` asks the sub group kind once, as its switch did. Art of Conquest's five are registered by its
  unit. The four pairs became one text. `EECPAttackGroup::AssignTask` (a `dynamic_cast` to Art of Conquest's space
  ship class, then its space task) is no creation by kind and stays Art of Conquest's.
- **Why the base game does the same (a pure rewrite, by reading):** the three sub group switches made the same class
  for the same kind, always with that kind (land's literal 0 is `kASGKindLand`), so one function per class serves all
  three; every case of `EECPCreateSubGroupUnitOfKind` (its kind 0 had its own block, the default's body) is one
  function, and all are registered before a game exists (as the effects). Art of Conquest's copies differ from
  Empire Earth's only by their added cases.
- **Consequences:** none without a mod: the same objects, made in the same order (the AI is simulation: the base
  replay gate proves it).
- **Off switch:** no running mod that registers a sub group or an entry.

### The unit AI scripts' triggers are registered by name

- **Code:** `EEUnitTrigger::RegisterAll` (`Units/EEUnitAction.cpp`); the registry `gUnitTriggerNames`
  (`include/ee/EEUnitTrigger.h`).
- **The original's behaviour:** `RegisterAll` (on the first name a script asks for) puts the name and id of every
  trigger in the two lookup tables. Art of Conquest's adds nine of its own (ammunition, undetectable enemies, space,
  calamity goals, the empty cargo, flying off the map).
- **What we do:** after the game's own names, `RegisterAll` adds the triggers registered by name (a kind, the
  trigger's id, with its name and no function). Art of Conquest's nine are registered by its unit. The pair became
  one text.
- **Why the base game does the same (a pure rewrite, by reading):** without a mod nothing is registered and the
  loop adds nothing. In Art of Conquest's build the tables are the same as its copy made: the nine names and ids are
  none of the base game's, and a map's contents do not depend on the order of its inserts.
- **Consequences:** none without a mod. A registered trigger with no name, or whose name or id the tables have
  already, is left out and logged: a mod adds triggers, it neither renames the game's nor gives one a second name.
- **Off switch:** no running mod that registers a trigger.

### The goal markers take Art of Conquest's paratrooper rally flag

- **Code:** `EEGraphicalGoal::EEGraphicalGoal` and `Update` (`Graphics Thread/EEGraphicalGoalManager.cpp`).
- **The original's behaviour:** a goal marker of type 0 is a marching line, 1 to 5 an icon (waypoint, rally flags);
  Art of Conquest's add the type 6, the paratrooper rally flag, made by its `Rebuild`.
- **What we do:** Art of Conquest's text (the case 6 in both), the base game's own. The two pairs became one text,
  their guards and Art of Conquest's copies gone.
- **Why the base game does the same (a member only Art of Conquest's code writes, by the search for its writes):**
  `mType` is set only by the ctor, from `AddGoal`, whose callers are the two games' `Rebuild`; Empire Earth's gives
  the types 0 to 5 (its loop: `t < 6`). No marker of type 6 exists in the base game.
- **Consequences:** none. Art of Conquest's rally flag (`kGraphicEffectRallyFlagParatrooper`, a record only its
  table has) is named in the base text, as the tree's other adopts name its kinds; registering the marker types
  instead, so that its module registers the type 6, is left to the owner.
- **Off switch:** none.

### A unit's terrain is its own: EEUnitClass::CanMoveOnTerrain

- **Code:** `EEUnitClass::CanMoveOnTerrain` (`include/ee/EEUnit.h`, `Units/EEUnitClass.cpp`: Art of Conquest's
  member, now in both games), the base game's `EEUnitClass` ctor (the terrain table cleared first) and
  `EEUnitClassUpgrade::Init` (`Units/EEUnitClassUpgrade.cpp`: the terrain mask made); the tests in
  `EEAIAStarBoundedPathGoal::GetDefaultCost`, `AcceptDefault`, `EEAIAStarPathfindingGoal::GetDefaultCost`,
  `AcceptDefault`, `EEAIBPGModifierEnemyIsAttackableByUnit::CanEnter`, `EEAIBPGModifierWallsDoNotBlock::CanEnter`,
  `EEAIGPGModifierComputerPlayerWallPather::CanEnter`, `EEHerd::CanStandOn`, `EEPathManager::SetPathRevs`,
  `EEPMLand::ClipStep`, `EEPMNaval::ClipStep`, `EEPMSubmergedNaval::ClipStep`, `EEUCMissile::CheckWaterImpact`,
  `EEUCProjectile::CheckWaterImpact`, `EEUnit::IsPassableBy`, `EEUnitClass::GetTerrainFlags`, `EECanStandOn` and
  `EEGetSelectionBounds` (`EEFOFindNewTargetNearOldTarget.cpp`).
- **The original's behaviour:** Empire Earth asks the class's terrain table (`mTerrainTypes`, the record's
  `mCanMoveOn*` fields) and `mCanCrossForest`. Art of Conquest asks the unit: its player's copy of the class carries
  a terrain mask (`EEUnitClassUpgrade::mTerrainMask`, made by `Init` from the table, bit 14 for forest), which its
  scenario effect 42 changes per player; a class asked with no unit answers from the table.
- **What we do:** the medium's `can_move_on` is the table, by terrain type, and the unit's mask: both games ask
  `CanMoveOnTerrain`, Art of Conquest's text. Empire Earth's `Init` makes the mask as Art of Conquest's does, and its
  ctor clears the table before it fills it, as Art of Conquest's does (slots 12 to 16 were left as the memory was).
- **Why Empire Earth's game is unchanged:** a member only Art of Conquest's code writes: the mask is written in the
  base game's text only by `Init` (a search for the writes: the rest are Art of Conquest's `EEEvent` effect 42 and
  `EEUnitSetFunctorModifyPathfindingBehavior`; the base game's effect 42 is no effect, it returns 9). So bit t of
  the mask is the table's slot t, and bit 14 is the cleared slot 14 or the class's forest crossing, that is
  `mCanCrossForest`. The slot asked through a tile is its terrain type, and no base tile has a type above 11 (a
  data fact, `tools/medium.py` over the base game's dbterrain; the water and cliff types the code gives are 1, 10
  and 9), so slot 14 is never asked for a terrain and the cleared slots are read only as 0. One value does change in
  a base game: `GetTerrainFlags`' space flag (flag 15 of the AI's flags) is now `CanMoveOnTerrain(inUnit, 0xc)`,
  stored after the air branch's fill of all 17 flags with 1, so an air unit's flag 15 goes from 1 to 0 (every other
  unit's was 0 and is 0: slot 12 and bit 12 are 0). Nothing reads the difference (a search of the flags' readers):
  - the readers that index the flags by a kind (`EEAIAStarPathGraphGoal`'s `mPathFlags`, which `GetTerrainFlags`
    fills, and the bounded goal's modifiers, `EEAIPathSubSector::AreLinksBlocked`, `EEPathManager`, `EECPASGSea`,
    `EECPASGHelicopter`, `EECPASGLand`'s link tests, `EEUGGather`) index by a tile's, sector's or sub-sector's kind,
    and kind 15 is a space continent's (`EEAIGetTileKind`: a space continent comes from terrain 12, which no base
    tile has, above);
  - the two that name flag 15, `EECPASGLand::AdvanceSubSector` and `CheckNextSubSector`, only clear the route weight
    slot 10 when it is set: Art of Conquest's test, which Empire Earth's text did not have, and which now never fires
    in a base game, so the weights are Empire Earth's;
  - the readers of the flags whole: `EEGroup::MakeClusters` compares the 17 flags (`memcmp`) only of units that are
    not air (an air unit goes to its continent's cluster before `GetTerrainFlags` is asked), whose flag 15 was and is
    0; `EEGroup::GetFlags` (the And of the units' flags) is read only for the forest flag (`EEAMouseClick`);
    `EECPAttackSubGroup::BuildMoveMask` and `EECPASGLand::BuildMoveMask` (each unit overwrites the mask and the And
    is with itself, so the last unit read decides) hand the mask to path requests, read by kind as above, and
    `UpdateCommonMoveFlags` reads only the cliff and forest flags. No save, load or checksum has the flags.
  18 pairs became one text.
- **Consequences:** none on Empire Earth's data. No unit asks without its player's copy (by reading; no replay was
  run): both `EEUnit::Init`s set `mStats` from `inPlayer->mUnitClassUpgrades` for every class that is not NULL,
  `EEPlayer`'s ctor makes an upgrade for every class of `gUnitClassTable` that is not NULL, and `ResetEEUnit`, the
  one write of NULL, clears the unit's class with it.
- **Off switch:** none; a scenario or mod that changes a player's mask changes where his units go.

### Space is a terrain type: the tile tests

- **Code:** `EEAIContinentManager::UpdateTileValues`, `AddTileValue`, `EECPASGLand::CanTransportLandAt`,
  `EECCHurricane::IsValidLocation`, `EERMArePlayersConnected`, `EEUCNavalTransport::CanUnloadAt`,
  `EEUCTransport::FindLandingTile`, `EETestUnloadTile`, `EEUpdateBestUnloadTile`, `EEUCTransport::CanUnloadAt`,
  `EEIsTileUnblocked`, `EEComplexUnit::UpdateWaterState`, `EEGhostUnit::FillRimSquare` and `EEIsLandTerrain`
  (Art of Conquest's function, now in both games at the end of `Units/EEDoppelgangerManager.cpp`).
- **The original's behaviour:** Art of Conquest's texts add the terrain type space (12, `kTerrainSpace`: dbterrain's
  'Space') to their water and cliff tests: a space tile is water-like for shores and landings, never unloaded on,
  never land.
- **What we do:** the medium's `terrain_type`: space is a value of the terrain record's type, and the code asks it.
  The texts are Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** a data fact, `tools/medium.py` (run with every build): no terrain record
  of Empire Earth's dbterrain has the type 12 (its types are 0, 2, 4, 5, 6, 8, 9 and 11), and a tile's type is a
  record's (`EEMap::Load`, `CreateMap`) or the water or cliff type the code gives (1, 10, 9), or space where
  `EEMap::Load` finds the terrain mesh's space bit, which no map of the base game has (the entry on the bit, below):
  every added test is false for every tile. `EECCHurricane::IsValidLocation` asks the tile's type before
  `IsAreaOnMap`, as Art of Conquest's text does: the tile is there, because its one caller,
  `EELocationCalamityClass::CanCastAt`, asks it only when `EECalamityClass::CanCastAt` gave 0, which it gives only for
  a tile it found (not NULL). 13 pairs became one text; Art of Conquest's units `Calamities/EECCHurricane.cpp` and
  `Units/EEUCNavalTransport.cpp` had nothing else and are gone.
- **Consequences:** none without a terrain of type 12.
- **Off switch:** no terrain record of type 12.

### The AI's space continents, tiles and regions

- **Code:** `kContinentCategorySpace` (`include/ee/EEAIKindIDs.h`: now in both games, 4, Art of Conquest's number;
  the map edge is 5 in both: the continents' categories' entry below); `EEAIAStarContinentGoal::AcceptTile`,
  `EEAIAStarPathAreaGoal::AcceptTile`, `AssignKindIDs` (with Art of Conquest's adders `EEAIContinent::AddIDDC` and
  `AddIDEC`, now in both games), `EEAIAStarPathSectorGoal::ClassifyTile`, `EEAIGetTileKind`,
  `EEAIContinentManager::CreateHills`, `GetContinent`, `EECPASGLand::CanReach`, `AdvanceSubSector`,
  `CheckNextSubSector`, `RequestPath`, `EECPASGAir::GetPathCosts`, `EECPWallManager::PlanWall`,
  `EECPExplorationManager::RequestExplorer`, `EEAIGPGModifierLandAttackSubGroupRoutePlanner::GetCost`, `CanEnter`
  and `EEAIGPGModifierStormRoutePlannerRain::GetCost`.
- **The original's behaviour:** Art of Conquest's AI grows a space continent from space tiles, gives its tiles the
  kind 15 (and shore kinds), weighs a route over them by route weight 10 (1 for the air routes, 0 where a land
  group may cross), grows space regions and surface regions (path kinds 3 and 4) beside the water bodies and land
  masses, and sends a space explorer to the largest space continent.
- **What we do:** the texts are Art of Conquest's in both games, with Art of Conquest's continent numbers (space 4,
  the map edge 5: the continents' categories' entry below).
- **Why Empire Earth's game is unchanged:** a space continent is made only from a tile of type 12, and the base game
  has none (the data fact above, `tools/medium.py`); tile kind 15 is given only on a space continent; route weight 10
  is read only for a tile of kind 15 (a search of the reads: the base game's readers take weights 0 to 6), and the
  flag `RequestPath` sets from it is read only for a tile or sector of that kind. So the air groups' new weight
  (`EECPASGAir::GetPathCosts` gives weight 10 the 1 Art of Conquest's text gives it) is never read, and the flag is
  set now for every land or helicopter group whose weight 10 is not 1 (the helicopter's weights are all 0) but is
  never read either: no sector of kind 15 exists. The base game's text grows only the water bodies and land masses
  (`CreatePathAreaKind`'s callers pass those two), so `AssignKindIDs` reaches its old branches only and every surface
  region id stays 0. The explorer of the kind space is asked for by Art of Conquest's code alone, and the land
  explorer's domain test adds the space bit, which no base class has (below). 17 pairs became one text; Art of
  Conquest's units `AI Thread/EEAIAStarContinentGoal.cpp`, `EEAIAStarPathSectorGoal.cpp` and `EECPWallManager.cpp` had
  nothing else and are gone.
- **Consequences:** none without space terrain.
- **Off switch:** no terrain record of type 12.

### The terrain mesh's space bit

- **Code:** `GETerrainMesh` (`include/lle/GETerrainMesh.h`): `GetIsWaterTile`, `SetIsWater` and `SetWaterInfo`
  (inline, Art of Conquest's bodies), `GetIsSpaceMap` (inline, now in both games), `SetIsSpace` and
  `GetIsSpaceTile` (Art of Conquest's, now in `Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`),
  `ComputeShorelines` and `Load`; `EETile::SetTerrainType`, `EEMap::Load`, `UpdateCliffs`,
  `EEE2DParticle::Update`, `EEE3DEarthquake::Queue`, `EEROTerrain::FrameStarting`, `EECCEarthquake::IsValidLocation`,
  `DX7Rasterizer::Draw` (`DX7Rasterizer DrawTerrain.cpp`) and `EEROGroundShadows::DrawUnitShadows` with Art of
  Conquest's `GetIsOverSpace` (now in the base game's unit).
- **The original's behaviour:** Art of Conquest marks a space tile in the mesh (water info bit 0x80, counted in
  `mSpaceTileCount`): a tile typed space sets it, the water tests leave it out, a map with any is a space map, whose
  shores, clouds, shadows, cracks, sparks and terrain drawing follow the space tiles.
- **What we do:** the texts are Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** a member only Art of Conquest's code sets, and a data fact: bit 0x80 is
  set only by `SetIsSpace(true)`, which only a tile of type 12 asks for (none in the base game: `tools/medium.py`),
  and by `GETerrainMesh::Load`, which takes the water info from the file (`EEMap::Load` then retypes the tile to
  space). The base game's other writers of the water info give it 0, 1 or a shoreline (bits 0 to 4), and
  `tools/medium.py` reads the terrain mesh of every map the base game loads from a file (its 37 campaign scenarios in
  `Data/Campaigns/*.ssa`, and `Data/Scenarios` and `Data/Saved Games`, empty in the install): no tile's water info has
  the bit (Art of Conquest's campaigns, read too, have 3 maps with space tiles). So no tile has it, `mSpaceTileCount`
  stays 0, every space branch is skipped and the water tests and setters give what they gave. 14 pairs became one
  text; Art of Conquest's units `Map/EETile.cpp`, `Graphics Thread/EEE2DParticle.cpp`, `EEE3DEarthquake.cpp` and
  `EEROGroundShadows.cpp` had nothing else and are gone.
- **Consequences:** none without space terrain.
- **Off switch:** no terrain record of type 12.

### The movement domain space

- **Code:** `EECPIntelligencePlayerFile::AddUnitType`, `EEActiveGroup::IsInFormationSlot`, `EEUnitClass::FindPath`,
  `EECanEnterUnit` (`EEFOFindNewTargetNearOldTarget.cpp`) and `EEUCTransport::FindMeetingTiles`; the space parts
  of `EECanStandOn`, `EEComplexUnit::UpdateWaterState` and `EECPExplorationManager::RequestExplorer`.
- **The original's behaviour:** Art of Conquest's texts ask the movement domain space (`kMovementSpace`, which the
  class ctor gives the space categories), the space transport's kind flags and its category.
- **What we do:** the medium's `movement_domain` is the class's `mDomains`, an existing field; the texts are Art of
  Conquest's in both games.
- **Why Empire Earth's game is unchanged:** by reading and a data fact: the base game's class ctor never sets
  `kMovementSpace`, `kUnitKindSpaceTransport` or `kUnitKindCanEnterSpaceTransports`, and no unit of its dbobjects
  has a space category (`tools/medium.py`), so every added test is false. Formation slot 5 answers false in both
  texts there. 5 pairs became one text.
- **Consequences:** none without units of the space categories.
- **Off switch:** none needed.

### A planets map and a space map

- **Code:** `EECPBuildManager::HasEnemyNear`, `EECPCivilizationManager::UnitsSwapped`, `EEComputerPlayer::FlagGroup`,
  `IsIslandExpansionDue`, `PlaceObjectAt` (`Default/Unit12.cpp`), `EERandomMap::SmoothHeights`, `PlaceTerrainUnit`,
  `EELandClumps::IsClaimed` and `IsFree`.
- **The original's behaviour:** Art of Conquest's AI treats a map of the characteristic PlanetsMap as an island map;
  its random map generator gives a space map (`mIsSpaceMap`) mineral fish, sea-level empty cells and ambients kept
  from the edge, plants a planets map's trees by its terrain bands, and marks a moon's land with bit 0x8000.
- **What we do:** the medium's `map_characteristic` is the map's `mMapCharacteristics` and the generator's flags,
  existing fields; the texts are Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** a data fact, `tools/medium.py`: no random map script of the base game
  names a characteristic but its generator's IslandMap and WaterlessMap, nor a define of Art of Conquest's generator
  (IsSpaceMap, the moons), and the base generator has no PlanetsMap; and the map characteristics of every map the base
  game loads from a file (`EEMap::Load` reads them: its 37 campaign scenarios, `Data/Scenarios` and `Data/Saved
  Games`) have no space bit (`tools/medium.py` reads each scenario's map chunk; all are 0). So the characteristic's
  bit is never set and `mIsSpaceMap` stays the false its ctor gives it (no draw of the random generator is added). Bit
  0x8000 of a land tile is set only by Art of Conquest's `EELandClumps::Claim` (the base game's claims give an index
  plus 1 or 0x400). 9 pairs became one text.
- **Consequences:** none on the base game's maps.
- **Off switch:** no script that names those characteristics or defines.

### The family bound is counted from the data; the attribute icons and the civilization levels from their tables

- **Code:** `EEUnitSet::AddFamily` (`Empire Earth/EEUnitSet.cpp`); `EEUIFMGStatusBox::LoadIcons` and `UnloadIcons`
  (`User Interface Thread/EEUIFMGStatusBox.cpp`, `kIconCount`); `EECivilizationManager::ForEachUpgradeOfCategory`
  (`Civilization Builder/EECivilizationManager.cpp`).
- **The original's behaviour:** a unit set takes the families below 0x39 (Empire Earth) or 0x3c (Art of Conquest);
  the status box loads and releases 48 (50) attribute icons, Art of Conquest's two more on the third texture; a
  civilization category's upgrades run over 0x25 (0x3c) levels.
- **What we do:** a unit set takes the families below the family table's row count (`gU4E8714`, the damage tables'
  rows: the table is loaded before the unit sets); the icons are the cells the cells table holds; the levels are
  the ones a category's record holds (`mLevels`). Only the family bound comes from loaded data. The icon and level
  counts are sizes the compiler takes from the cells table (`sIconCells`; `sIconBitmaps` is asserted to be as
  long) and the record layout (`EECivilizationCategoryEntry::mLevels`), and those two are still sized by the game
  (`EE_AOC_VALUE(48, 50)`, `EE_AOC_VALUE(37, 60)`): the two values moved there from the functions, and they are
  left for the step that reads those tables from data to remove.
- **What is kept exactly:** Art of Conquest's family table has 0x3c rows; Empire Earth's has 0x37, and no unit set
  of its table names family 0x37 or 0x38, so both games' sets take the families they took
  (`tools/data_facts.py check`, over both retail tables). The cells table and the record hold 48 and 37 entries in
  Empire Earth, 50 and 60 in Art of Conquest: a pure rewrite (the cells 48 and 49 are never reached in Empire
  Earth). `LoadIcons` and `ForEachUpgradeOfCategory` are one text and lose their Art of Conquest copies.
- **Consequences:** none for either game's tables; a mod's own family rows can be named by its unit sets.
- **Off switch:** none.

### The damage tables take as many families as the family table has

- **Code:** `EETerrainTypeTable::LoadDamageTables` (`Database/EETerrainTypeTable.cpp`, Empire Earth's text).
- **The original's behaviour:** the tables are made when the file's row count is at most 57 (Art of Conquest's: 60);
  a table with more leaves them empty (NULL, the family count 0) and the load says OK, so every unit set drops its
  families and the first damage lookup reads a NULL row.
- **What we do:** the tables take every row of the file up to a row's own 0x44 columns (one column per family, as
  every lookup reads `[family][kind]` or the other way round); a file with more rows is a verification failure
  (`ESVerify`), not empty tables. The bound is the record's, so the mod's 60 families load in the one exe.
- **What is kept exactly:** Empire Earth's family table has 55 rows, at most the original's 57
  (`tools/data_facts.py check`, damage_rows): the loader takes the same table and fills it the same; nothing else
  reads the bound (`EEUnitSet::AddFamily` counts from the loaded rows, above). A pure rewrite of a bound the
  retail data never reaches. Art of Conquest keeps its own text: its two twin tables are scaled by world constant
  0x59, Empire Earth's by 0.714 and 1.4, so the two texts are not one by the bound alone.
- **Consequences:** a mod's family table of 58 to 68 rows loads; one of more stops the game with the verification's
  message. Under the Art of Conquest mod the twin tables keep Empire Earth's scales.
- **Off switch:** none.

### Art of Conquest's text where Empire Earth's data never reaches what it adds

- **Code:** `EECPCivilizationManager::GetAntiAirClass`, `GetGateClass`, `GetTowerClass` and `GetWallClass`
  (`AI Thread/EECPCivilizationManager.cpp`); `EEMPayTribute::Execute` (`Communications/EEMessage.cpp`);
  `EEUIFMainGame::UpdateBackgroundMedia` (`User Interface Thread/EEUIFMainGame.cpp`); `EEUCBomb::LaunchProjectile`
  (`Units/EEUCBomb.cpp`); `EEUGBuildRepair::GatherNearBuilding`, `EEUGGather::HasGatherRoom`
  (`Units/EEUGBuildRepair.cpp`, `Units/EEUGGather.cpp`) and `EEPlayer::Reset` (`Player/EEPlayer.cpp`).
- **The original's behaviour:** Art of Conquest's computer player builds its space epoch's anti-air building, gate,
  tower and wall; a tribute names carbon and the interface takes the carbon background when carbon is used; a bomb
  is pitched down by its launcher's launch pitch (clamped at -90 degrees); a mine and a resource's gather room are
  limited by the player's mining limit, which Art of Conquest's `Reset` sets to the world's value 22 (and its
  civilization powers and scenario effects change). Empire Earth has none of these: no space epoch, no carbon, no
  pitch, the world's value read where it is used.
- **What we do:** Empire Earth takes Art of Conquest's text, and its `Reset` sets the mining limit as Art of
  Conquest's does. The anti-air class tests the space epoch by the original's epoch (`EEEpochAsOriginal`), as the
  gate, tower and wall do, and the four functions give a space epoch class only when the unit class table holds it
  (a class past the table's end or a row it has no class in is no class, 0, what they give an epoch without one).
- **What is kept exactly:** Empire Earth's tech tree has the original's 14 epochs, each at its place, and none is
  the space epoch (`tools/data_facts.py check`), so the space cases are never reached. Empire Earth's text sets
  `mUsingCarbon` only false (`EEWorld`'s constructor; `EEPWorldHelper` copies the world's): only Art of Conquest's
  code (its random map, its editor, its saves) sets it. No class of Empire Earth's table whose projectile is a bomb
  has a launch pitch (`tools/data_facts.py check`; a bomb's launcher is the class that fires it), so the tilt adds
  0 to the same float and the clamp is never reached (the arc cosine is not negative). Empire Earth's text writes
  `mMiningLimit` nowhere but `Reset` (the search for its writes); the world table is read once, before any player
  is made (`Reset` already reads its value 48), so the player's limit is the world's value wherever it is read; the
  comparisons stay unsigned. Nine pairs are one text and lose their Art of Conquest copies.
- **Consequences:** none with Empire Earth's tables. With Art of Conquest's, the space epoch classes are all held
  and its epochs are the original's (`tools/data_facts.py check`), so its computer player builds what it built. In
  Empire Earth, the first epoch a mod adds has the space epoch's stable id (14); with no epoch named as its source
  it is taken for the space epoch by all four functions. They then give 0 (as Empire Earth's original gave after
  the Nano epoch) unless the mod's unit classes fill the class ids Art of Conquest uses there for the gate, tower
  and wall (0x2fd to 0x2ff), in which case the computer player builds those; the anti-air class (0x300) is past
  the end of Empire Earth's unit class table and is always 0 there. A mod epoch made from the space epoch in Art of
  Conquest now gets its anti-air building too, as it got the gate, tower and wall.
- **Off switch:** none.

### A unit's roles in a mod's data

- **Code:** `EEUnitRoleRule` and `EEUnitRolesOf` (`include/ee/EEUnitRoles.h`, both games' `Units/EEUnitRoles.cpp`)
  take a unit's type and category in place of its class; `EEUnitClass::RegisterUnitClass` (`Units/EEUnitClass.cpp`)
  hands them over. `Mods/EEModScript.cpp`: a unit's `roles`. `EEModClearUnitRoles` (`Units/EEUnitRoles.cpp`), called
  by `EEModDatabase::Clear` (`Mods/EEModDatabase.cpp`).
- **The original's behaviour:** none: roles are not in the original.
- **What we do:** `unit "Granary" { roles = { "food_drop_site", "shore_site" } }` gives the unit's type those roles
  and no other (`EEModSetUnitRole` for every role); a name that is no role is an error, before any role is set; a
  block sets `roles` after its other fields, since roles go by the unit type. Because they go by the unit type, a
  unit with no unit type (-1) is an error, and so is one whose unit type another row of the table has (a copy made
  with `based_on` keeps its source's until the block gives it its own): its roles would be the other unit's too.
  What the mods set is dropped each time the scripts are run (`EEModDatabase::Clear`, at the top of each pass of
  `RunScripts`), so a mod whose script failed, and is left out, leaves no roles behind, as it leaves no table rows.
  `unit "Farm".roles` reads the unit's roles,
  a list of their names: the rules for the unit type and category of its row, then what the mods set. The rules
  read only those two fields, so they are the same test on a row of the table as on the class made from it.
- **What is kept exactly:** every rule is the same test (`tools/unit_roles.py` reads `inUnitType` and `inCategory`
  as the record's `mUnitType` and `mCategory`); a class is given the roles it was given before.
- **Consequences:** none without a mod that names a unit's roles.
- **Off switch:** no running mod that names a unit's roles.

### A tower kept apart from its own kind and a range ring are two roles

- **Code:** the role `shows_range_circle` (`kUnitRoleShowsRangeCircle`, at the end of `include/ee/EEUnitRoles.h`;
  its rules in both games' `EEUnitRoleRule`); `EERenderObject::FillUnit` (both games'
  `Graphics Thread/EERenderObject.cpp`).
- **The original's behaviour:** Art of Conquest keeps its priest tower's sites apart from other priest towers, and
  draws its range ring while it is selected: two places that name the one unit type.
- **What we do:** `FillUnit` asks `shows_range_circle`, `EECPBuildManager::FindTowerSite` still asks
  `spaced_from_own_kind`: two behaviours that only happen to select the same unit, so a mod can give one without the
  other. The rule of each: Empire Earth has none (`false`); Art of Conquest's is its unit type.
- **What is kept exactly:** `FillUnit`'s test against each game's original over every unit of both tables (2
  comparisons, equal); no unit of Empire Earth has either role.
- **Consequences:** none without a mod that gives the role: no unit of Empire Earth has it.
- **Off switch:** no running mod that gives the role.

### Two pairs that already asked their role

- **Code:** `EEActiveGroup::SpreadAroundUnit` (`Units/EEActiveGroup.cpp`) and `EEGetAttackRangeKind`
  (`User Interface Thread/EEUIFMainGame.cpp`).
- **The original's behaviour:** Art of Conquest's text names its missile base where Empire Earth's has nothing.
- **What we do:** the base text already asked the role `stores_missiles` (above) but was still guarded, with Art of
  Conquest's copy beside it: the guard and the copy are gone (a pure rewrite: the two texts differed only there).
- **What is kept exactly:** the role's tests, as before (`tools/unit_roles.json`).
- **Consequences:** none.
- **Off switch:** none.

### A space fighter's family and the paratrooper flag in both games

- **Code:** `EEAirTrafficControl::ClearAirportQueue` (`Physics Thread/EEAirTrafficControl.cpp`),
  `EEUICUnitIconBar::MouseLButtonUp` (`User Interface Thread/EEUICUnitIconBar.cpp`),
  `EEAmbientWorldAnalyzer::CountUnit` (`Empire Earth/EEAmbientSound.cpp`), `EEActiveGroup::SpreadForUnload`
  (`Units/EEActiveGroup.cpp`) and `EEUnitClass::CreateUnitClasses` (`Units/EEUnitClass.cpp`).
- **The original's behaviour:** Art of Conquest's text takes the family space fighter with the family aircraft
  (an airport's fighters), keeps a paratrooper plane (`mIsParatrooperBomber`, from its unit set 0x96) out of the
  bombers an air base scrambles and the ambient sounds' bombers, and keeps it with the transports of a group sent to
  unload. Empire Earth has neither the family's units nor the flag: its `CreateUnitClasses` never writes it.
- **What we do:** the four functions take Art of Conquest's text. `mIsParatrooperBomber` and `mIsBoobyTrap` are false
  on every class of a base game (Empire Earth's `CreateUnitClasses` sets them from the unit sets 0x96 and 0x97, which
  Empire Earth's table does not have: `tools/data_facts.py`, `no_flag_sets`).
- **What is kept exactly:** (a) a data fact: no unit of Empire Earth's table is of the family space fighter
  (`tools/unit_roles.py`: the icon bar's test and `ClearAirportQueue`'s, each against both games' originals); (b) a
  data fact: Empire Earth's table has no unit set 0x96 (`tools/data_facts.py`, `no_flag_sets`), so
  `mIsParatrooperBomber` is false on every class. The four pairs became one text; Art of Conquest's units `User
  Interface Thread/EEUICUnitIconBar.cpp` and `Empire Earth/EEAmbientSound.cpp` had nothing else and are gone.
- **Consequences:** none: no class of Empire Earth has the family or the flag.
- **Off switch:** none; a mod's unit of the family space fighter is an airport's fighter.

### A legionnaire's heal range, and three roles: a death without effects, a footprint kept, a crusader

- **Code:** the role `acts_at_heal_range` in `EEGetFiringPosition`
  (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`) and `EEComplexUnit::IsInReach`
  (`Units/EEComplexUnit.cpp`); the new roles, at the end of `include/ee/EEUnitRoles.h` (their rules in both games'
  `EEUnitRoleRule`): `dies_without_effects` (`EEUnitClass::UnitDied`, `Units/EEUnitClass.cpp`),
  `leaves_units_in_footprint` (`EEPlayer::ClearFootprint`, `Player/EEPlayer.cpp`) and `converts_by_attack`
  (`EEUnitClass::IsCrusader`, now in both games: `AI Thread/EECPAttackSubGroup.cpp`, `include/ee/EEUnit.h`).
- **The original's behaviour:** Art of Conquest names its Roman legionnaire, whose special attack stands and reaches
  at its heal range; its ICBM, which dies without the death effect and sound; its robotic farm, which leaves the
  units on its footprint where they stand (as the unit set 0x4c does in both games); and, in `IsCrusader`, its four
  crusader types. Empire Earth has none of these units.
- **What we do:** the places ask the roles (Art of Conquest's text, with the role for its unit type). The
  legionnaire's tests take the role that `EEUnitClassUpgrade::SetRange` asks (above): the same unit, and the same
  behaviour, its special attack at its heal range. A death without effects is not `player_missile`: the same unit,
  another behaviour. `IsCrusader` asks `converts_by_attack`; only Art of Conquest's text calls it. No field answers
  any of them (`tools/unit_roles.py eval`: a heal range with melee takes in 20 of Empire Earth's units, a missile the
  scenario may select one more of Art of Conquest's, a conversion rate the priests). The rule of each: Empire Earth
  has none (`false`); Art of Conquest's is its unit types.
- **What is kept exactly:** 5 tests against each game's original over every unit of both tables (9 comparisons, all
  equal); no unit of Empire Earth has any of the four roles. `EEGetFiringPosition`, `IsInReach`, `UnitDied` and
  `ClearFootprint` became one text.
- **Consequences:** none without a mod that gives the roles: no unit of Empire Earth has them.
- **Off switch:** no running mod that gives the roles.

### A farm, a priest's family, a farm with food and a fortress that regains power

- **Code:** `EECPBuildManager::QueueBuilding` (`AI Thread/EECPBuildManager.cpp`), `EECPASGStats::Add`
  (`AI Thread/EECPASGSpaceTransport.cpp`), `EEFindFreeFarm`
  (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`), `EEUCFortress::Update` (`Units/EEUCFortress.cpp`)
  and `EEUnitClass::RegeneratePower`, Art of Conquest's function, now in both games (`Units/EEUnitClass.cpp`,
  `include/ee/EEUnit.h`).
- **The original's behaviour:** the computer player queues a farm again while one is unfinished (Empire Earth names
  the farm, Art of Conquest also the robotic farm); its attack groups count the priest as a priest (Art of Conquest
  also the emissary); a built farm is free when nobody gathers from it (Art of Conquest: only the plain farm, not
  the robotic farm); Art of Conquest's teleporter, a fortress, regains its power.
- **What we do:** `QueueBuilding` asks the role `farm`, and a class that is not in the table (NULL) counts as no
  farm: it is asked `HasUnfinished` where the original, testing the number, skipped that for the farm's number (no
  retail table leaves the farm's class out, and a class that is not there has no units, so `HasUnfinished` finds
  none); `Add` the family priest (Empire Earth's table: the priest
  alone; Art of Conquest's: the priest and the emissary); `EEFindFreeFarm`, of the units with the role `farm`, a
  resource amount (the plain farm has one, the robotic farm none); `EEUCFortress::Update`, a power regeneration.
- **What is kept exactly:** (a) data facts, `tools/unit_roles.py` over both retail tables: 4 tests against each
  game's original (8 comparisons, all equal; `EEFindFreeFarm`'s on the units with the role `farm`,
  `EEUCFortress::Update`'s on the fortresses: no fortress of Empire Earth has a power regeneration). The four pairs
  became one text; Art of Conquest's copy of `RegeneratePower` is gone.
- **Consequences:** none: every unit of both games answers as before.
- **Off switch:** none; a mod's farm, priest-family unit or fortress with power regeneration takes these paths.

### A spaceship circles when it is converted, as an airplane does

- **Code:** `EEConvertUnit` (both games' `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`).
- **The original's behaviour:** a converted airplane starts circling (Art of Conquest: also its planet spaceship).
- **What we do:** both texts ask the role `airplane`, whose rule is each game's list. The pair keeps its two texts
  (Art of Conquest's civilization powers in the rest of it).
- **What is kept exactly:** the test against each game's original over every unit of both tables (2 comparisons,
  equal).
- **Consequences:** none.
- **Off switch:** none; a mod's unit with the role circles when converted.

### The base takes Art of Conquest's text where it does the same in a base game

- **Code:** `EETerrainTable::LoadTextures` and `EELoadTerrainPreviews` (`Database/EETerrainTable.cpp`),
  `UIBFull::LoadBackground` and `UIFullBackground::LoadBackground` (the low-level engine's `User Interface`),
  `EEE2DImpact::DrawPass6` (`Graphics Thread/EEE2DImpact.cpp`), `EEUIFMainGame::GetAttackStance` and
  `UpdateCursorKind` (`User Interface Thread/EEUIFMainGame.cpp`), `EETechTree::SetNodeAvailable`
  (`Tech Tree/EETechTree.cpp`), `EECPCombatManager::UnitAdded`, `EECPBuildManager::HasTownCenterNear`,
  `EECPAttackSubGroupUnit::ChooseTarget` and `EECPASGUProphet::MoveAwayFromCast` (`AI Thread`);
  `EEGetRandomPointAhead` (`Units/EEWheel.cpp`), Art of Conquest's function, now in both games. `UpdateCursorKind`
  asks `EEComplexUnit::IsProtected`, which the entry "Four pairs take Art of Conquest's text: what they add only Art
  of Conquest's code writes" brings to both games.
- **The original's behaviour:** Art of Conquest's texts of these functions differ from Empire Earth's: a dotted
  texture name takes its `_n` (`_row_column`) before the extension; an impact whose effect has `mIntParam1` is
  spun at random; a selection of armed buildings takes the building kind among the kind flags, not flags equal to
  it; a disabled unit that `IsProtected` (disabled reason 0x1a or 0x1c) does not show the disabled cursor; a tech
  node with a research delay keeps its availability; a new military unit in a unit swap of kind 5 or 7 goes to
  personnel; the town centre search appends a fourth, empty list; the choice of a target no longer asks whether the
  current player views or selects the unit; the prophet's point away from its cast is `EEGetRandomPointAhead`'s.
- **What we do:** each function is Art of Conquest's text in both games; its copy is gone, and the units of Art of
  Conquest that held nothing else (`Database/EETerrainTable.cpp`, `AI Thread/EECPASGUProphet.cpp`, the low-level
  engine's `UIBFull.cpp` and `UIFullBackground.cpp`) are gone.
- **What is kept exactly (why each does the same in a base game, checked before any game ran):**
  - data facts over Empire Earth's retail tables, each one a fact that `python -I tools/adopt_facts.py check`
    checks on every selected row (beside the fire and smoke plume facts of the entry below): no terrain of
    `dbterrain` (63 rows) and no background of `dbuiback` (167 rows) has a `.` in its texture file name (Art of
    Conquest's: 60 of 77 and 52 of 167 have one); the kinds 6 (`EEE2DImpact`) and 9 (`EEE2DMuzzleFlash`, whose
    `DrawPass6` forwards to `EEE2DImpact`'s) are the only kinds of `EEEffectManager` that draw with this text
    (`EEE2DImpactBlood`, kind 7, has its own body, by reading), and no graphic effect of `dbgfxeffects` of either
    kind has `mIntParam1` other than 0 (kind 6: 0 of 4 rows, kind 9: 0 of 4); no unit of `dbobjects` in a building
    category (the only categories that give `kUnitKindBuilding`) has a `mCanEnter*` flag, the only bits the class
    adds to its kind (0 of 105 rows; also `tools/unit_roles.py eval`, Empire Earth: 0 of 612 classes), so its kind
    flags are the building kind exactly;
  - members only Art of Conquest's code writes (the search for their writes): `EETechTreeNode::mResearchDelay` (0
    in the ctor), so no node has a delay; and `IsProtected` is false for every unit of a base game (the entry "Four
    pairs take Art of Conquest's text: what they add only Art of Conquest's code writes", below);
  - pure rewrites (by reading): Empire Earth's `EEPhysics::GetUnitSwapKind` answers 0 to 4 only, so the test of 5
    and 7 changes nothing (when that function takes Art of Conquest's text, `UnitAdded` must be looked at again);
    the fourth list of `HasTownCenterNear` is never filled; the removed question of `ChooseTarget` only read
    (`EEWorld::GetCurrentPlayer`, `EEGroup::Contains`, the one body of that virtual) and its answer was unused;
    `EEGetRandomPointAhead` is Empire Earth's search of `MoveAwayFromCast` statement for statement, the goal
    being `mGoalState` (`GetGoal`), the same random draws in the same order, and its point is used only when found;
    Empire Earth makes one `UIFullBackground`, the scenario editor's, from `textures\Scenfull`, a name without a dot.
  Twelve pairs became one text. `ESFilterDebugOutput` keeps its two texts: Empire Earth's takes a first line
  `OutputToDebugger` of Filter.txt as a filter, Art of Conquest's drops it, a difference in a base game that needs a
  ruling (a front-end or debug fix of FIXES.md) or the ledger.
- **Consequences:** none in a base game. A mod whose data has dotted texture names, an impact with `mIntParam1` or
  a building with an entry flag, or whose code sets a disabled reason or a research delay, gets Art of Conquest's
  behaviour for them. The dotted branches of the terrain textures and previews and of the two backgrounds copy the
  name into a `char[256]` with no length check, as Art of Conquest's text does: a dotted name of a mod longer than
  about 240 characters overruns it (left for a bounds fix of FIXES.md).
- **Off switch:** none.

### Four pairs take Art of Conquest's text by a fact of Empire Earth's tables

- **Code:** `EECCFire::Start`, `Initialize`, `LoadMedia` (`Calamities/EECCFire.cpp`); `EEE2DSmokePlume::Step`
  (`Graphics Thread/EEE2DSmokePlume.cpp`); the facts in `tools/adopt_facts.py`.
- **The original's behaviour:** Empire Earth's fire always has its ignition effect (it reads the record's first
  effect and references it); its smoke plume always drifts with the wind. Art of Conquest's fire takes no ignition
  effect when the record's id is 0 or less and asks for it before using it; its plume stays where it is when its
  graphic effect's flag 1 is set.
- **What we do:** the base game takes Art of Conquest's text; the four pairs are one text, their guards and Art of
  Conquest's copies gone (its units `Calamities/EECCFire.cpp` and `Graphics Thread/EEE2DSmokePlume.cpp` had nothing
  else and are gone).
- **Why a base game does the same (a data fact):** `python -I tools/adopt_facts.py check` (run with every build)
  over Empire Earth's retail tables: every calamity of the class fire (`kCalamityFire`) has a first graphic effect
  id above 0 that names a row of the graphic effects (1 of 1), so the new test is always true and the effect always
  set; no graphic effect of the kind smoke plume (`kEffect2DSmokePlume`) has flag 1 (0 of 4). Art of Conquest's
  table has a fire without the effect and a plume with the flag: there its text differs, as it should.
- **Consequences:** none on Empire Earth's tables; a mod's fire may leave out its ignition effect and its plume may
  stay put.
- **Off switch:** none; it is what the data says.

### Four pairs take Art of Conquest's text: what they add only Art of Conquest's code writes

- **Code:** `EEComplexUnit::IsProtected`, Art of Conquest's function, now in both games (`Units/EEComplexUnit.cpp`,
  `include/ee/EEUnit.h`); `EEComplexUnit::IsPassableBy` (`Units/EEComplexUnit.cpp`); `EEFindNewTarget`
  (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`); `IsAnyMaskedTileClear`, `IsTileOfType`
  (`Random Map/Random Map Generators/Default/Unit11.cpp`).
- **The original's behaviour:** Art of Conquest keeps a unit disabled by a time warp (`IsProtected`: disabled with
  the reason 0x1a or 0x1c) a target and lets it pass a gate by the gate's rules, where Empire Earth drops every
  disabled unit; and it reads a random map tile's land owner from its low 15 bits (its moons set bit 15).
- **What we do:** the base game takes Art of Conquest's text (`IsPassableBy`'s new test of the carrier against NULL
  included); the four pairs are one text, their guards and Art of Conquest's copies gone.
- **Why a base game does the same (a member only Art of Conquest's code writes):** the search for writes of
  `mDisabledReason` outside `src/Art of Conquest` finds only the ctor's 0 (Art of Conquest's are its `SetDisabled(bool,
  long)`, its doppelganger's load and its save), so `IsProtected` is false for every unit of a base game and both tests
  skip what Empire Earth's skipped, as does the cursor test of `EEUIFMainGame::UpdateCursorKind` (the entry "The base
  takes Art of Conquest's text where it does the same in a base game"). (This makes `mDisabledReason` a member the base
  game reads, beside what the entry on Art of Conquest's members says.) The writes of the random map's tile grid
  (`mTiles`) outside `src/Art of Conquest` are 0, 0x400 and a player's index plus 1 or 0x400 (`EELandClumps::Claim`,
  `EERandomMap`): the index counts the map's players and neutrals, so no tile reaches bit 15 and the low 15 bits are the
  tile; only Art of Conquest's `EELandClumps::Claim` sets bit 15. The carrier `IsPassableBy` walks to starts as the gate
  and follows only non-NULL links: never NULL.
- **Consequences:** none in a base game; a mod's unit disabled with those reasons, and a mod's map that sets bit
  15 behave as in Art of Conquest.
- **Off switch:** none.

### Thirteen pairs take Art of Conquest's text, the same code written another way

- **Code:** `EEClumps::Grow`, `Step` (`Random Map/Random Map Generators/Default/EEClumps.cpp`, `EEClumps.h`);
  `EEDepositLoad` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`); `EEUnitClass::LoadButtons`,
  `UnloadButtons` (`Units/EEUnitClass.cpp`); `EEGetFileChecksum` (`Empire Earth/Empire Earth.cpp`);
  `EEPMAirplane::TurnToward` (`Physics Thread/EEPMAirplane.cpp`) with `EEPhysicsModel::SteadyTurn`
  (`Physics Thread/EEPhysicsModel.cpp`, `include/ee/EEPhysicsModel.h`); `CivBuilderWriteCivilization`
  (`Civilization Builder/EECBCivilizationFiles.cpp`); `EEDoesWallGateFitOnUnit` with `EEDoesWallGateFit`, Art of
  Conquest's function, now in both games (`Units/EEUCGate.cpp`); `UIForm::RemoveHotKey(index, group)`
  (`Low-Level Engine/User Interface/UIForm.cpp`); `EEUGGather::FindGatherSpot` (`Units/EEUGGather.cpp`);
  `EEAIFOGatherAllDeathMatchDefenseBuildUpUnits::Screen` (`AI Thread/EECPDefenseCommander.cpp`).
- **The original's behaviour and why a base game does the same (a pure rewrite, by reading):**
  - `Grow` returns three outcomes (0 claimed, 1 frontier tile dropped, 2 frontier empty) where Empire Earth's
    returned false for both of the last; the same random draws and the same claim, after the loop rather than in
    its last turn. `Step` stops growing at once on an empty frontier, where Empire Earth's called `Grow` again up to
    its count: with an empty frontier `Grow` only reads a size and returns, so both end with the clump done.
  - `EEDepositLoad` first asks `CanTake` of the container and drops the answer: `CanTake` only compares two members.
  - `LoadButtons`, `UnloadButtons` count the class's research technologies by `GetNumResearchTechnologies`, which
    each game's class answers from its own member (Empire Earth's count, Art of Conquest's list's size, the count
    Art of Conquest's text read): the one text is Art of Conquest's with that call.
  - `EEGetFileChecksum` gathers the files, sorts them by name and sums them in blocks; Empire Earth summed them in
    directory order, byte by byte for a small file. A sum of bytes does not depend on their order, and every block
    of a file read whole is the same bytes; only a read that fails part way differs (Empire Earth's loop then went
    on with its last byte; Art of Conquest's stops), which a file of the data tree does not meet. The sums it
    makes (a campaign's file) are unchanged.
  - `TurnToward`'s steady turn is `SteadyTurn` (Art of Conquest's body; the base game's was empty and never called):
    the same lines, the same values, in a call no class of either game overrides.
  - `CivBuilderWriteCivilization` names a file name the file system refuses (`Create` returning `kErrorFailed`, 9):
    Empire Earth's `FSFileSpec::Create` never returns 9, so its message is the one it was.
  - `EEDoesWallGateFitOnUnit` passes the unit's tile to `EEDoesWallGateFit`, whose body is Empire Earth's at a tile
    (the unit type through `unsigned long` and back to `long`: the same value).
  - `RemoveHotKey(index, group)` walks the list with a signed index (Empire Earth's unsigned one never ended): no
    code of either game calls it.
  - `FindGatherSpot` asks the sub-sector at the resource (`GetPathSubSectorAt(EEUnit*)`), which is the one at its
    tile.
  - `Screen` (the computer player's death match defence) also leaves out priests and citizens. Its first test
    leaves only the category land: the two citizen categories are never it, and the role priest's rule in Empire
    Earth is the three priest categories (`EEUnitRoleRule`), none of them land; a mod's land unit given the role is
    left out, as in Art of Conquest.
- **What we do:** the base game takes Art of Conquest's text; the thirteen pairs are one text, their guards and Art of
  Conquest's copies gone (its unit `Civilization Builder/EECBCivilizationFiles.cpp` had nothing else and is gone).
  `EEPMAirplane.cpp`'s copy of the 20-degree constant moves with `SteadyTurn`.
- **Consequences:** none.
- **Off switch:** none.

### Only Art of Conquest's members and slots differed: the AI's continents, sub groups and path costs, the town, the damaged effect and the status box

- **Code:** `EEAIContinentManager`'s ctor, `Reset`, `DeleteContinents`, `CreateScenarioAreas` (`AI
  Thread/EEAIContinentManager.cpp`); `EEAIContinent`'s ctor (`AI Thread/EEAIContinent.cpp`); `EECPASGUnitCounts::Clear`,
  `EECPAttackSubGroup::TakeRequestedUnits` (`AI Thread/EECPAttackSubGroup.cpp`); `EECPASGAir::TakeRequestedUnits` (`AI
  Thread/EECPASGAir.cpp`), which ask `EEComplexUnit::GetLineOfSight` (its entry is "A unit's line of sight is Art of
  Conquest's: the stat with the sight bonus"); `EETown`'s ctor (`AI Thread/EETown.cpp`); `EEEDamagedEffect`'s two ctors
  (`Graphics Thread/EEEDamagedEffect.cpp`); `EEUIFMGStatusBox`'s ctor and `UpdateQueuedCounts` (`User Interface
  Thread/EEUIFMGStatusBox.cpp`); `EEAIAStarBoundedPathGoal::GetCost` (`AI Thread/EEAIAStarBoundedPathGoal.cpp`) and the
  `GetCost` of `EEAIBPGModifierEnemyIsAttackableByUnit`, `EEAIBPGModifierWallsDoNotBlock` and
  `EEAIGPGModifierComputerPlayerWallPather` (`AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`;
  `include/ee/EEAIPathGoalModifiers.h`, `include/ee/EEAIBoundedPathGoalModifierBase.h`).
- **The original's behaviour:** each game has its own text of these functions. Art of Conquest's sets or reads
  members that only Art of Conquest's code writes, where Empire Earth's has nothing: Art of Conquest's own (the
  continent manager's and the rectangle area's space tile counts and free ids, the status box's two more
  improvement buttons `mCA8` and `mCAC`) and members of the shared headers that Empire Earth's code leaves unset or
  only zeroes (the town's `mNearMapEdge`, which Empire Earth's ctor 0x4a67a5 leaves unset; the unit's sight bonus
  `mSight`, added to the line of sight its computer player's air and attack sub groups scan with); its bounded
  path goal hands its modifier the current node's parent tile, and its three modifiers take the wider `GetCost`.
  Five of the pairs differed only by a comment of the first shape step.
- **What we do:** Art of Conquest's text serves both games; the guards and Art of Conquest's copies are gone (no
  unit of `src/Art of Conquest` emptied). The changed lines carry the mark.
- **Why the base game does what it did, pair by pair** (searches outside `src/Art of Conquest`):
  - the continent manager's ctor, `Reset`, `DeleteContinents`, `CreateScenarioAreas`: they set 0 where Art of
    Conquest's do. `mNextIDs`, `mNextID12C`, `mNextID130` and the rectangle area's `mNumSpaceTiles` are Art of
    Conquest's members, written by nothing else of the base game than their ctors (0); the manager's
    `mNumSpaceTiles` is written by no base text at all (the manager is the global `gContinentManager`, zeroed
    before start; `gNumSpaceTiles`, its alias, is read only by Art of Conquest's units). Each stays 0.
  - the continent's ctor, `EECPASGUnitCounts::Clear`, the damaged effect's two ctors, the status box's ctor: the
    texts were the same but for the mark's comment.
  - `UpdateQueuedCounts`: the two more buttons are asked only when not `NULL`; `mCA8` and `mCAC` are written by
    nothing of the base game but the ctor (`NULL`), so neither branch is ever taken.
  - the sub groups' `TakeRequestedUnits`: `GetLineOfSight` is, in the base game, the upgraded stat exactly (the entry "A
    unit's line of sight is Art of Conquest's: the stat with the sight bonus" shows why), and `GetScanRange` takes it
    back as a float.
  - `EETown`'s ctor: `mNearMapEdge` is read and written by no other base text (Empire Earth's own ctor 0x4a67a5
    leaves it unset); the ctor now gives it its starting value, false, as Art of Conquest's, and nothing of the base
    game changes it.
  - `EEAIAStarBoundedPathGoal::GetCost` asks the modifier's wider slot. Its base body calls the narrower one, and in
    the base game's build no class but the three below overrides the wider one, so every other modifier answers as
    before; the reads of the current node are the A* machine's own (the goal's cost is asked only from the machine's
    step, `EEAIAStarMachineSteps.h`, while a search runs).
  - the three modifiers' `GetCost` now override the wider slot in both games; their bodies do not use the parent
    tile and are the base game's word for word. Each is made at one place of the base game
    (`EEFOFindNewTargetNearOldTarget.cpp` two, `EECPWallManager::PlanWall`) and handed to
    `EEPathManager::FindPath`'s bounded search, which sets it on the bounded machine's goal: the only caller that
    reaches them is the bounded goal's `GetCost` above, which asks the wider slot. Their narrower slot is now the
    base modifier's (1), which no base text asks of them. This changes the earlier line "the base game's callers call
    the narrower slot" for the bounded goal: a mod that overrides the narrower `GetCost` of a modifier the bounded
    goal uses also overrides the wider one, or its cost is not asked there.
- **Not made one text (each needs another step):** `EEPlayer`'s ctors, `DelayWonderTimers`, `AddConstructionSite`,
  `AddWonder`, `GetNearestConstructionSite`, `GetWonderTime`, `RemoveConstructionSite`, `RemoveWonder`
  (`mWonders` and `mConstructionSites` differed in type; made one text since: "A player's construction sites and
  wonders are Art of Conquest's pointers"); `EESEGamePage`'s dtor, `Load`, `Save` (the scenario editor's
  `mUseCarbonCheckBox`: left out); `EEEDamagedEffect`'s and `EEE2DImpact`'s `Load` and `Save`,
  `EECPUnitManager::Load`, `EECPResearchManager::Load` (Art of Conquest's save layout: the saves step);
  `EEPlayer::AddUnitToHerd` (`EEHerd::CanTake`), `EECCTeleport`'s `Start`, `Stop`, `Teleport`, `HoldCaster`
  (`SetDisabled` with the disabled reason), `EECPBuildManager`'s `FindAntiAirSiteAround`, `FindGranarySite`,
  `FindShoreSite`, `FindWonderSite` (`CanBuildAt` with the town centre), `EETechTreeEpoch::AddSOL` (`EEEvent::Trigger`
  with a unit), `EETechTreeEpoch::ResearchNode`, `ResearchSelf` (`EETechTreeNode::Research` with a unit; its epoch's
  slot is each game's), `EECPASGAir::AttackWith`, `EEUGGather::ArriveAtResource` (`EEUGAttackUnit`'s ctor with the
  convert flag), `EEAIContinentManager::InSameArea` (the kind of region) (each calls a function only Art of Conquest
  has in a wider form: that wider function in both games first); `EEAIContinent::GetShoreInRegion`,
  `EECPASGLand::ChooseNearestUnloadPoint`, `EEUCFortress::CargoAdded` (each game's text is that game's forwarder of a
  slot pair, or overrides the slot that game's callers ask: one text waits for the wider body and its callers);
  `EEUnitSet::Contains` (the included set is a base member set from the unit set table: a data fact over both tables);
  `EEPlayer::RecountPopulation` (Art of
  Conquest's text writes `mNumVitalBuildings` on every count, a member only Art of Conquest's code writes: in the base
  game it would no longer keep its starting value; one text needs the owner's ruling that a member no base text reads
  may be written); `EEAIPathGoalModifierBase`'s wider `GetCost` (the base game's body asks the narrower slot, Art of
  Conquest's returns 1, and the bounded goal above relies on the base body: one text needs the check that no modifier
  of Art of Conquest asked through the wider slot overrides only the narrower one).
- **Consequences:** none in play (the reasons above); not yet through the gates. The bounded goal reads two more
  pointers and makes one more virtual call per step: a base game BigMatch replay is still owed to show the ticks
  and the speed unchanged, and an Art of Conquest replay for the texts it now shares.
- **Off switch:** none.

### A unit's line of sight is Art of Conquest's: the stat with the sight bonus

- **Code:** `EEComplexUnit::GetLineOfSight` (Art of Conquest's function, now in both games:
  `Units/EEComplexUnit.cpp`, declared for both in `include/ee/EEUnit.h`); the tests in `EEUnitClass::Flee`,
  `FindTargetNear`, `FleeAttacker` (`Units/EEUnitClass.cpp`), `EEUUTargetSearch::EEUUTargetSearch`,
  `EEGetEscapePoint` (two), `EEGetEnemiesAround` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`) and
  `EEUCBasicCitizen::FindNextResource` (`Units/EEUCBasicCitizen.cpp`). This entry owns the function: its other
  callers, the sub groups' `TakeRequestedUnits` and `EEComplexUnit::SightOff` and `SightMoved`, are in the entries
  "Only Art of Conquest's members and slots differed: ..." (the first and the third), which point here.
- **The original's behaviour:** Empire Earth reads the unit's upgraded line of sight (`mStats`). Art of Conquest
  asks `GetLineOfSight`: the upgraded stat plus the unit's sight bonus `mSight` (its line-of-sight calamity adds to
  it; saved), as a double.
- **What we do:** the seven functions are Art of Conquest's text in both games: one text each, their guards and Art
  of Conquest's copies gone.
- **Why Empire Earth is unchanged:** `mSight` is a member only Art of Conquest's code writes. A search of `mSight`,
  `GetSight` and `SetSight` outside `src/Art of Conquest` finds the declaration, the two accessors (called by no
  base code) and the 0 of `ResetEEComplexUnit`, which both ctors and a pooled unit's reuse run; no base load, copy
  or calamity writes it. So in Empire Earth `GetLineOfSight` is the stat plus 0.0f, the stat itself, and the double
  holds that float exactly. Where a caller computes with it, the result is the float one: a double product of the
  float by a float constant (1.5f, 5.0f, 0.5f) is exact, and rounds once to a float in `UMFloatToLong` (it takes a
  float) or the float it is stored in, as the float product does; the others compare it, store it in a float, or
  pass it as a float. (`GetStats()` is `mStats`.) So the reason is a member only Art of Conquest's code writes (the
  search above) and, for the double, a pure rewrite (the rounding read from the code).
- **Left as two texts:** `EESMObject::IsNearUnit`, `IsNearTile` and `FindPlacement`, where Art of Conquest reads the
  line of sight of the unit's `mComplexUnit` (which may be NULL: `IsNearUnit` tests it) and Empire Earth the unit's
  own stat; that they agree on every unit there is not shown by reading.
- **Consequences:** none without a mod that gives a sight bonus: in Empire Earth every unit's bonus is 0.
- **Off switch:** none; it is how the code asks.

### Only Art of Conquest's members and slots differed: CargoAdded, the tracer beam, combat strategy, terrain mesh, 3D icon, intelligence file, active group, pathfinding cost and the world

- **Code:** `EEUnitClass::CargoAdded` (the wider slot, `Units/EEUnitClass.cpp`); `EEE3DTracerBeam`'s ctors to a
  point and for loading (`Graphics Thread/EEE3DTracerBeam.cpp`); `EECPCombatStrategy`'s two ctors, `Reset` and
  `Clone` (`AI Thread/EECPCombatStrategy.cpp`); `GETerrainMesh`'s ctor, dtor and `CreateFlatMesh`
  (`Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`); `EEE3DIcon`'s two ctors (`Graphics Thread/EEE3DIcon.cpp`);
  `EECPIntelligencePlayerFile::Update` and `Reset` (`AI Thread/EECPIntelligence.cpp`); `EEActiveGroup`'s ctor
  (`Units/EEActiveGroup.cpp`); `EEAIAStarPathfindingGoal::GetCost` (`AI Thread/EEAIAStarPathfindingGoal.cpp`);
  `EEWorld`'s ctor (`Empire Earth/EEWorld.cpp`).
- **The original's behaviour:** each game has its own text of these functions; they differ only where Art of
  Conquest's text names a member or slot of its own, which both games' classes now have (above: "take Art of
  Conquest's members and slots").
- **What we do:** each is one text, its guard and Art of Conquest's copy gone: Art of Conquest's text where it
  differs (its order of the stores, its lines for its members, each marked), Empire Earth's where the two differ
  only in the wrapping of the lines or in the comments (the combat strategy's ctors, the mesh's ctor, the active
  group's ctor) and for `CargoAdded`.
- **Why Empire Earth is unchanged, function by function** (a search outside `src/Art of Conquest` for each member
  named finds only its declaration, its accessors and the lines named here, unless said):
  - `CargoAdded` (wider): Empire Earth's text, which asks the narrower slot. Art of Conquest's own body is empty;
    the narrower slot's body is empty in both games and no class of Art of Conquest's build overrides it (the
    fortress's narrower one is Empire Earth's only), so Art of Conquest's build still does nothing there. Empire
    Earth never calls the wider slot.
  - The beam's ctor to a point: the same stores as before in Art of Conquest's order (no call between them). The
    ctor for loading: Art of Conquest's leaves `mWeaponTagPoint` unset (its `Load` sets it); no base code reads a
    beam's `mWeaponTagPoint` (the three ctors write it; `Aim` reads the unit's), and Empire Earth's save has none.
  - The combat strategy's ctors: the same tokens. `Reset` and `Clone` set and copy `mSpaceShare` and `mNumSpace`:
    in Empire Earth only the ctors write them (0, or a copy of another strategy's 0), so they stay 0.
  - The mesh's ctor: the same tokens. The dtor walks `mCliffRenderVertices` and `mWaterMaterialMap`, and
    `CreateFlatMesh` sets `mSpaceTileCount` to 0: no base code adds to either container (they stay empty) or
    writes the count but the ctor's 0.
  - The icon's ctors: Art of Conquest's leave `mOpacity` and `mDrawScroll` unset (its `Queue` sets them before its
    `DrawPass6` reads them); no base code reads either, and Empire Earth's icon saves neither.
  - The intelligence file's `Update` adds `mNumSpaceUnits` to the unit count of the strength, and `Reset` clears
    `mSpaceStrength` and `mNumSpaceUnits` a few stores later: only `Reset` writes them in Empire Earth (0; the
    ctor runs it), so the sum of the longs is the same.
  - The active group's ctor: the same tokens.
  - `GetCost` asks Art of Conquest's wider slot of the modifier, given the current node's parent. Its base body
    (`EEAIAStarBoundedPathGoalModifiers.cpp`) asks the narrower slot in Empire Earth's build, and no class of
    Empire Earth's build overrides the wider one (each override is `EE_AOC_ONLY`), so the cost is the narrower
    slot's as before; the parent tile is read from the storage's current node, as base text already reads it
    (`EEAIAStarBoundedPathGoal::SearchDone`, `EEAIAStarPathfindingGoal.cpp`).
  - The world's ctor sets `mShowCollisionSpheres` false: the one world is `gWorld`, of static storage, so the flag
    is 0 before its ctor runs, and no base code writes it.
- **Left as two texts (needing another form):** the pairs that call Art of Conquest's wider functions that only its
  build has (`EEUUGetIsUnitClassTargetable` with the attacker, `LoadCargo`, `EEUGAttackUnit`'s and `EEMAttackUnit`'s
  ctors with the convert flag, `EECPCMSameContinent`'s with its flags, `LaunchShot`, `RequestUnitPath`,
  `SetDisabled`), the saves (`EEE3DTracerBeam`'s and `EEUGAttackUnit`'s `Load` and `Save`),
  `EEUnitClass`'s dtor and media (its effects and classes the base ctor does not set), the multi-effect's third
  linked effect (data), `UpdateWaterAnimation` (a list Empire Earth does not fill), the storm shaper's slot and
  `EECPResourceManager::FindFish` (the player's mining limit, which only Art of Conquest's player code sets).
- **Consequences:** none in play.
- **Off switch:** none.

### Only Art of Conquest's members and slots differed: the computer player's managers, the herd, path areas, the complex unit and its upgrade, saved state, settings, physics, tech tree, calamity class, map players and main game UI

- **Code:** `EEComputerPlayer::ChooseFavoriteAirType`, `ChooseFavoriteLandType`, `FlareReceived` and
  `EEAIFOFavoriteUnitScreener`'s ctor (`AI Thread/EEComputerPlayer.cpp`, `AI Thread/EEAIFunctionObjects.h`; the base
  game's own `ChooseFavoriteSeaType` passes the ctor's new flag); `EECPCombatManager::NoteThreat`, `CoverLanding` (`AI
  Thread/EECPCombatManager.cpp`); `EECPDefenseCommander`'s ctor and `ComputeTownThreat` (`AI
  Thread/EECPDefenseCommander.cpp`); `EEHerd::AddUnit`, `CanTake` (`AI Thread/EEHerd.cpp`, `include/ee/EEHerd.h`; the
  base game's own `EEPlayer::AddUnitToHerd` passes the range flag); `EEAIRectangleArea`'s ctor; `EEAIPathArea`'s ctor
  (`include/ee/EEAIPathArea.h`, `AI Thread/EEAIAStarPathAreaGoal.cpp`); `EEComplexUnit`'s ctor, `SightOff` and
  `SightMoved` (`Units/EEComplexUnit.cpp`; the two ask `GetLineOfSight`, whose entry is "A unit's line of sight is Art
  of Conquest's: the stat with the sight bonus"); `EEUnitClassUpgrade`'s ctor; `EEPWorldHelper`'s two ctors and
  `Restore`; `EEGameState::Init`; `EEGameSettings`' ctor (`Empire Earth/EEPreferences.cpp`); `EEPhysics::Init`;
  `EETechTree::ApplySavedResearch`, `ResearchEventTechnology` (`Scenario Manager/EEEvent.cpp`);
  `EECalamityClass::Initialize`; `CMUGeneratePlayerPositions` (`Random Map Generators/Default/CMU Map Generator.cpp`);
  `EEUIFMGMainGroup`'s ctor; `EECreateMainGameEvent` (`User Interface Thread/EEUIManager.cpp`) and
  `EEUIEHKUnitSelection`'s wider ctor, Art of Conquest's, now in both games (`include/ee/EEUIEHotKeyEvents.h`).
- **The original's behaviour:** each of these is a function of both games whose two texts differ only where Art of
  Conquest names its own members (now in both games' classes: the entries above) or its wider slots and arguments.
- **What we do:** the base game takes Art of Conquest's text; its guard and Art of Conquest's copy are gone (Art of
  Conquest's unit `Calamities/EECalamityClass.cpp` had nothing else and is gone). Two non-virtual functions take Art
  of Conquest's wider argument list in both games, the screener's ctor (the space flag) and `EEHerd::CanTake` (the
  range check), and their base game callers pass what the base game's text meant (no space; the check).
  The unit selection's four-argument ctor is added to the base game beside what it had (`GetLineOfSight`, by its own
  entry). The ctor of `EEUnitClassUpgrade` still sets `mRegeneration` to 0 as the base game's did, now in both games
  (Art of Conquest's `EEUnitClassUpgrade::Init`, which the ctor calls next, sets it). The ctor of `EEComplexUnit`
  stays two texts: the base game's sets `mU356` and `mU35E` to 0 and Art of Conquest's leaves them unset, and
  although no code reads them, the stored recording of the original Art of Conquest holds them as its ctor leaves
  them, so one text would differ from it in every unit from the first tick. They become one text when Art of
  Conquest's recordings are made again. Each adopted function's
  `DEVIATION` line names its Empire Earth.exe address (Empire Earth's Default.dll for `CMUGeneratePlayerPositions`).
- **Why each is the same in the base game** (the plan's adopt rule; each search is outside `src/Art of Conquest`):
  - a pure rewrite, by reading: `EEPhysics::Init`, `EEAIRectangleArea`'s, `EEAIPathArea`'s and `EEUIFMGMainGroup`'s
    ctors (the same statements; the path area's now out of line); `EEComplexUnit`'s and `EEUnitClassUpgrade`'s (the
    base game's stores, unchanged); `EEPWorldHelper`'s two ctors and `EECPDefenseCommander`'s (the same stores in
    another order, or in the init list); `NoteThreat`, `CoverLanding`, `FlareReceived` (the wider `Attack`'s base body
    calls the narrower one with the same arguments; no class overrides either); `ApplySavedResearch`,
    `ResearchEventTechnology` (the wider `ResearchNode`'s base body calls the narrower one; in the base game
    `EETechTreeEpoch` overrides only the narrower one, which that virtual call reaches); `AddUnit`, `CanTake` (with
    the range check asked for, Art of Conquest's text is the base game's, and every caller of the base game asks for
    it); `EECreateMainGameEvent` (the wider ctor with false sets what the base game's sets); the stores Art of
    Conquest's text adds to a member that no base game code reads, which change nothing the base game does (the search
    for the member's reads outside `src/Art of Conquest` finds none): `EEAIFOFavoriteUnitScreener::mAllowSpace` (the
    base game's `Screen` does not read it); `EEGameState::mUsingCarbon` (`Restore`, `Init`: the world's own flag,
    `EEWorld::mUsingCarbon`, is another member); `EEGameSettings::mDisplayBattlefieldAmbients` (its alias
    `gAmbientEffectsEnabled` has no reader); `EECalamityClass::mIsCastByAllSelected` (the record's field is in both
    games' layout); `EERMPlayer::mIsMoon`. `EEGameSettings`' `mInstalledFromDirectory` and `mInstalledFromVolume` are
    read (the post-game summary reads the directory), but the ctor's store of the empty text into them leaves them as
    they were: a new `UString` is already empty, and storing "" into it keeps its length 0 and its buffer
    (`UString::operator=`); and `EEGamePreferences::Load` sets both before anything reads them, as before.
  - a member only Art of Conquest's code writes, so in the base game it keeps its starting value (the search for its
    writes): `EECPIntelligencePlayerFile::mSpaceStrength`, 0 from `Reset`, which the ctor calls, so
    `ComputeTownThreat`'s total adds 0; `EEComplexUnit::mSight`, so `GetLineOfSight` is the stat's float line of sight
    (the entry "A unit's line of sight is Art of Conquest's: the stat with the sight bonus"): `SightOff` and
    `SightMoved` test and pass the same value.
- **Not made one text, with what they need:** `EEComputerPlayer::Init` (a number in data: Art of Conquest's text
  writes Art of Conquest's default favourite space type, 730, and reads Art of Conquest's space dock behaviour record,
  117: both go to data before the exe's own text may name them); the save and load pairs (`EEComputerPlayer`,
  `EECPDefenseCommander`, `EEPWorldHelper`, `EEPhysics`, `EEComplexUnit::Save`: Art of Conquest's save layout in its
  mod, not version tests in the base game's text); `EEGamePreferences::Load` and `Save` (they would add a key to the
  base game's settings file: a mod's setting); `GetGraphicsQuality`, `SetGraphicsQuality` and `ApplySettings` of the
  game settings events (a control the base game's form has not: UI data); `EEUIFMGMainGroup::Open` (controls 50 and 51
  of the main game form, which Empire Earth's table has not: a data fact for a tool over the UI tables);
  `RemoveResearch` (the research_cancelled announcement Art of Conquest's text has not) and
  `EEPlayer::GetNumWonderUnits` (`mWonders`, a member of another type; one out-of-line text since: "A player's
  construction sites and wonders are Art of Conquest's pointers");
  `EEGraphicsShutdown` (Art of Conquest's global of space-cliff textures, not in the exe); and the pairs that call a
  function whose wider form is still Art of Conquest's alone: `EEComplexUnit::LoadCargo` (its callers in other
  functions), `EEHerd::Attack` and `UpdateAttacking` (`EEUGAttackUnit`'s ctor), `EETechTree::Research` and
  `ResearchToEpoch` (the epoch's `Research`, `ResearchAll`, `ResearchKind`), `EEEvent::Trigger` and
  `EETechTreeNode::SetObsolete` (`EEEvent::RunEffect`), `EEUIManager::CreateUserDefinedControl` (`EEUIFMGStatusBar`'s
  ctor), `EEUCBuilding::FindNearestTargetBuilding` (`EEUUGetIsUnitClassTargetable`).
- **Consequences:** none in play, by the reasons above; that is still to be proven by the wave's replay gate (the main
  session's), which also covers `GetLineOfSight`'s float to double to float and the extra virtual call of the wider
  `Attack` and `ResearchNode`. A mod that overrides only the narrower `ResearchNode` is still reached from these
  callers (the wider one's base body calls it); one that overrides only the wider one is now reached from them too.
  For `Attack` that held until the entry "Pairs with more than one difference, each carried by a form: twenty-one
  pairs are one text" below: the wider slot now holds the body and the narrower one forwards to it, so every caller
  of the base game reaches the wider one alone, and a mod that overrides only the narrower `Attack` is reached from
  none of them.
- **Off switch:** none.

### Pairs with more than one difference, each carried by a form: twenty-one pairs are one text

- **Code:** `EEUnitClass::Regenerate`, `Attacked`, `FacesPoint`, `CreateUnitAt`, `CreateUnit` (`Units/EEUnitClass.cpp`);
  `EEUnitClassUpgrade::Init` (`Units/EEUnitClassUpgrade.cpp`); `EEUGAttackUnit`'s ctor (`Units/EEUGAttackUnit.cpp`,
  `include/ee/EEUGAttackUnit.h`); `EECPCMSubGroupFilter` and its `operator()`, `EECPCMKindFilter` and its
  `operator()`, `EECPCombatManager::ChooseTask`, both `Attack`s, `AttackUnit` and `DefendUnit` (`AI
  Thread/EECPCombatManager.cpp`, `include/ee/EECPCombatManager.h`) with the sub group kinds 9 to 11
  (`include/ee/EECPAttackSubGroup.h`); `EECPResourceManager::UpdateWantedGatherers` (`AI
  Thread/EECPResourceManager.cpp`); `EECPASGUnitCounts::Add` (`AI Thread/EECPAttackSubGroup.cpp`);
  `EECPCreateSubGroupUnit` and `EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID::Test` (`AI
  Thread/EECPAttackGroup.cpp`); `EEAIFOFavoriteUnitScreener::Screen` with `EECPUSFavoriteUnitsScreen::IsFavoriteSpace`,
  Art of Conquest's function, now in both games (`AI Thread/EEAIFunctionObjects.cpp`, `include/ee/EECPUnitSelector.h`);
  `EEUCBuilding::SelectUnitToRelease` (`Units/EEUCBuilding.cpp`); `EEAMouseClick::CreateLoadTransportMessage`
  (`Actions/EEAMouseClick.cpp`); `EESEUnit::RefreshUnitList` (`Scenario Editor/EESEUnit.cpp`); `EEGetLandContinentOf`,
  Art of Conquest's function, now in both games (`Units/EEWheel.cpp`, `include/ee/EEUnit.h`); the roles
  `special_attack_main_gun` and `orbits_planet` at the end of `include/ee/EEUnitRoles.h` (their rules in both games'
  `EEUnitRoleRule`, their tests in `tools/unit_roles.json`); one fact in `tools/adopt_facts.py`.
- **The original's behaviour:** each pair's two texts differ in more than one way: Art of Conquest's members and slots,
  space (its terrain, its movement domain, its maps), its unit types, numbers, and code written another way.
- **What we do:** the base game takes Art of Conquest's text, each difference carried by a form that exists; the
  guards and Art of Conquest's copies are gone (its units `Units/EEUnitClassUpgrade.cpp` and `Scenario
  Editor/EESEUnit.cpp` had nothing else and are gone). Where Art of Conquest's text named its unit types, it asks a
  role: the new `special_attack_main_gun` (its two capital ships: the special attack is one shot of the last weapon
  point, aimed within 30 degrees; runner-up name `aims_hull_for_special`) and `orbits_planet` (its space dock, space
  turret and orbital space station, given their planet when made, as air units are; runner-up name
  `keeps_its_planet`), and `enables_space_travel` for `Attack` (below); `EECPCreateSubGroupUnit`'s priest entry
  asks the family priest (Art of Conquest named its priest and its emissary). Two-valued numbers take the switch's
  constant shape, `EE_AOC_VALUE`: the category count (0x1e, 0x23; now the one name `kUnitCategoryCount`,
  `include/ee/EEUnitClassIDs.h`) and the unit class table's size (0x300, 0x367).
  Wider argument lists: the attack goal's ctor takes Art of Conquest's convert flag, which a caller may leave out
  (false, what Empire Earth's ctor set: a default argument of the header, so the ctor of three arguments is gone from
  the exe's exported surface and a dll built against it is built again); `ChooseTask` takes Art of Conquest's space
  flag, and Empire Earth's argument list stays beside it for its callers, asking it with no space areas; of the two
  `Attack` slots, the narrower one (Empire Earth's) is Art of Conquest's text, calling the wider one with no space
  groups, and the wider one holds the body (every caller of the base game calls it). `EEGetLandContinentOf` stands
  at the end of Empire Earth's `Units/EEWheel.cpp`, the unit before Art of Conquest's `EECloakingUtilities.cpp`,
  which Empire Earth has not (a difference of structure only). The ocean screen's `Test` names the continent
  categories (`kContinentCategorySpace`, Art of Conquest's 4, and `kContinentCategoryWater`) where Art of Conquest's
  text had the numbers.
- **Why a base game does the same** (the plan's adopt rule; each search is outside `src/Art of Conquest`):
  - a member only Art of Conquest's code writes: the upgrade's `mRegeneration` is the class's in a base game (`Init`
    copies it; the only other write is Art of Conquest's event effect 43; the class's is written only by its ctor; a
    unit's `mStats` is its player's copy of its own class), so `Regenerate` adds the same points, and `Init`'s new
    store is read by `Regenerate` alone; `mIsSpecialAttack` is false (the ctor), so `FacesPoint`'s new test is never
    true; `mNumSpaceTiles` is 0 (`ChooseTask`'s space areas); `mIsParatrooperBomber` is false (Empire Earth's table
    has no unit set 0x96: `no_flag_sets`), so `SelectUnitToRelease` takes the bombers' queue; `mNearMapEdge` is false
    (the town's ctor), and the kind filter reads it only for a spaceship group; `mMiningLimit` is the world's value 22
    (the entry "Art of Conquest's text where Empire Earth's data never reaches what it adds"), read as the world table
    was;
  - a store nothing of the base game reads: `CreateUnitAt` and `CreateUnit` set an air unit's `mPlanetID` (no base
    text reads it; `EEGetLandContinentOf` gives 1 off a space map and writes nothing);
  - the medium's facts (`tools/medium.py`): no unit of Empire Earth's table is of a space category, so none has the
    movement domain space (`EECPASGUnitCounts::Add`, `EECPCreateSubGroupUnit`, `Screen`, `RefreshUnitList`), no sub
    group gets the kinds 9 to 11 (`GetSubGroupKind` gives them to such units alone: the filters' new cases), no
    terrain is of the space type and no map a base game loads is a space map (`Attack`'s space tests);
  - data facts: Empire Earth's tech tree has the original's epochs, none after Nano (`tools/data_facts.py`), so
    `UpdateWantedGatherers`' space epoch test is never true (its resource 2 skipped the count before, as now); no
    unit of Empire Earth's table is of the family space fighter (`tools/adopt_facts.py`, a fact that the family
    selects no row: Empire Earth 0 rows, Art of Conquest's 3), for `SelectUnitToRelease`; the roles' tests and the
    priest family's agree with each game's original over both retail unit tables (`tools/unit_roles.py`), and no
    unit of Empire Earth has any of the three new roles;
  - a pure rewrite, by reading: Empire Earth's attack goal ctor called `EEUUGetIsUnitClassTargetable`, which only
    reads, and dropped its answer; `Attacked`'s `EEIsSeenByOwnerOf` is `EEIsSeenBy` with the unit's player and
    explored true, what Empire Earth's text asked; the only caller of `CreateLoadTransportMessage` passes the kinds
    0x80, 0x100, 0x200 and 0x4000, so the new case 0x10000 and the default category are never used; the only maker
    of the ocean screen in a base game passes no space flag, so its category is 2 as before; Empire Earth's callers
    of `ChooseTask` reach Art of Conquest's text with the space flag false; no caller of the base game calls the
    narrower `Attack`: each (`EEComputerPlayer.cpp`'s `FlareReceived`, `NoteThreat`, `CoverLanding`) calls the wider
    one with the space flag true, as wave 2 left them, and the wider one's body is now Art of Conquest's. The space
    flags change nothing there in a base game: the filter reads `mUseSpace` and `mInSpace` only for a sub group of the
    kinds 9 and 11, which no unit of Empire Earth's table gets, and `Attack`'s map and terrain tests for space never
    hold (the medium's facts above). Its space transport's technology is asked of the class of the new role
    `enables_space_travel` (runner-up name `ships_to_other_planets`; Art of Conquest's rule is its space dock, the unit
    type its text named, and no unit of Empire Earth has it), found by a walk of the class table, and no such class or
    no node of its technology means no transport, where Art of Conquest's text read its table's row unchecked; that
    code is reached only on a space map. `DefendUnit` clears the kind filter's spaceship flag, which Art of Conquest's
    original left uninitialised when the player has no nearest town (marked; Art of Conquest's copy had it unmarked):
    the filter reads it only for a spaceship group (kind 11).
- **Not made one text, with what they need:** `LevelGround`, `EERenderObject::FillGhostRecords` and `FillUnit` (a
  height above the ground per unit, a field the design has not); `ReplantFarm` (the robotic farm upgrade's technology
  and wall pieces); `FindImpactUnit`, `SetTarget`, `EEUCProjectile::EvaluateCondition`, `GetCommandOnUnit` and
  `GetTransportCommand` (the wider `EEUUGetIsUnitClassTargetable`, Art of Conquest's alone: its ammunition test is
  the ledger's); `LaunchShot` and `EEPhysics::Tick` (civilization powers, in the dll); `CreateUnitClasses` (the unit
  classes of the categories Art of Conquest adds: a registry of unit classes, `gUnitCategoryClasses`, built; Art of
  Conquest's module registers nothing in it yet, as its airplane classes do not link: the entry at the end of the
  section) and `LoadCalamityClasses` (a registry of calamity classes, not built); `UpdateCloakDetection` and
  `EEUGAttackUnit::EvaluateCondition` (a unit cloaked by an area effect may have a class whose cloak radius is 0:
  their new tests can change a base game in play); the six `EEUCAirplane` pairs (Art of Conquest's text is its
  `EEUCLandable`'s, a parent the exe's airplane has
  not: section 34's airplane chain, the dll's own classes); `AssignSeaTask` and `GroupUnitsByWaterArea` (they wait for
  `EECPIntelligencePlayerFile::GetUnits` and `EEComplexUnit::GetFootprintContinent`, another stream's pairs);
  `FindLandTransport` (it makes Art of Conquest's space transport sub group by its class); `FindFarm` and
  `FindResourceTarget` (`AreConnected` and `GetCitizenPassability`, Art of Conquest's alone); `DumpOutOfSynch` (the
  out-of-synch dump's text would change); `CreateSkyModel`, `ReleaseSkyModels` and `UpdateSkyColors` (Art of
  Conquest's star models, its own globals); `GetOutOfSynchChecksum` (the air traffic controls are a two-valued size, 2
  and 4); `EEUCProjectile::Update` (a projectile's orbitals come from its model files, not checked);
  `EEUCBuilding::EvaluateCondition` (it answers a trigger Empire Earth has, `CalamityTargetStillValid`, for buildings,
  by the Capitol); `EEInitializeDatabase` (another load order and the civilization powers' table); `FindBuildSite`
  (`CanBuildAt`'s wider argument list); `EETreeClumps`' ctor (`EEClumps`' other argument list); `BalanceProduction`
  (one text since: "The build queue's entry, in both games"); `EEUCMissile::CheckGroundImpact` (the class's
  shell hole effect is set by Art of Conquest's class ctor alone, and seven of Empire Earth's missile classes name
  one). `CanEnter` and `GetSubGroupKind` were already one text.
- **Consequences:** none in a base game, by the reasons above; that is still to be proven by the wave's replay gate
  (the main session's). A mod's unit given a role, a space unit or a space fighter takes Art of Conquest's paths.
- **Off switch:** none.

### The saved property store: its values in the sync checksum and its dump, the save's mods block, the world's clearing

- **Code:** `EEPhysics::GetOutOfSynchChecksum` (`Physics Thread/EEPhysics.cpp`, both games' texts: Empire Earth.exe
  0x545ebf and Art of Conquest's 0x5520cf), after the calamities' share and, in its dump, after the units';
  `EEGameStateLoader::Load` (`Persistent/EEGameStateLoader.cpp`, 0x54a3eb, one text), around its `LoadGame`;
  `EEWorld::Clear` (`Empire Earth/EEWorld.cpp`, 0x538551, one text), at its end. The store itself is the mod layer's
  (`include/ee/EEModProperties.h`, `Mods/EEModProperties.cpp`), as is its section of the mods block
  (`Mods/EEModSaveBlock.cpp`, written by `EEModWriteSaveBlock`, which `SaveGameToFile` already calls).
- **The original's behaviour:** the out-of-sync checksum is the units', the players' selections and air traffic,
  the tick, the random seed and the input count, the map, the continents and the calamities, and its dump (the "OOS"
  log) writes those. The loader reads a saved game's length and bytes and closes the file. The world's clearing
  tears the game down.
- **What we do:** a mod declares typed fields on the game, a player and a unit (its script while it first runs:
  `ee.properties`; its native module from its `EEModMain`: `EEModHost::mDeclareProperty`; at no other time) and its
  handlers read and write their values. When a running mod has declared a field, and only then: the checksum adds
  the store's (`EEModGetPropertyChecksum`: the declared fields and their values) and the dump writes them
  (`EEModDumpProperties`); the loader, right after the save's own bytes, reads the store's section of the mods block
  that follows them from where the file stands (`EEModReadSavedProperties`), and once `LoadGame` worked the save's
  values are the game's and only those (`EEModKeepSavedProperties`); the world's clearing empties the values, but
  while a saved game loads (`mLoadingSavedGame`: the load, in `EEGameState::Create` and in `ReloadSavedGame`, comes
  before the clearing for it and has just put the save's values in). The save carries the values after the mods of
  the mods block, as a section of its own kind (`ee/EEModSaveBlock.h`).
- **Why a base game does the same:** every one of the lines (the checksum's and the dump's in each game's text, the
  loader's two, the clearing's) asks `EEModHasProperties()` first, which is true only once a field is declared, and
  a field is declared only by `EEModDeclareProperty`, whose callers are `ee.properties` (a mod's script,
  `Mods/EEModScript.cpp`) and `EEModHost::mDeclareProperty` (a mod's native module, `Mods/EEModNative.cpp`), the
  search for its calls; a cosmetic mod's declaration is refused. With no simulation mod running, or none that
  declares a field, each line is a test that is false: the checksum's value, the dump, what the loader reads from
  the file and the clearing are the original's, and `EEModWriteSaveBlock` writes no section of the store (with a
  simulation mod that declares nothing the block is the same bytes as before the store). In the Art of Conquest
  build the store adds no member to a class, so the stored recording's members are untouched.
- **Consequences:** with a field declared, the checksum differs from the original's (it is compared only between
  our own games of the same mods: the mods' checksum holds their ids and versions, which stand for the declarations); a save carries the
  values and a loaded game goes on with them. A save's field whose mod does not run now, or that is declared with
  another type, is dropped (logged in `Mods\mods.log`). A block written before the store ends after its mods and is
  read as before; an older game reading a block with the store's section ignores it (it reads the mods it counts).
  Unproven until a replay with a mod that declares fields: that the checksum stays equal between two machines, and
  that a saved and loaded game gives the values back (the main session's gates; tests/props_probe checks the
  script's side at start-up).
- **Off switch:** no running mod declares a field.

### The saved property store lets go of a unit's values once it has left the game

- **Code:** `EEPlayer::UnitTaken` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth's text), right after the hook
  `unit_removed`; `EEDataPreLoading::LoadGame` (`src/Empire Earth/Data Pre-Loading Thread/EEDataPreLoading.cpp`,
  0x4d439f) and `ReloadSavedGame` (`src/Empire Earth/Persistent/EESaveLoad.cpp`, 0x54d521), each right after its
  `EEWorld::StartGame` (one text each, both games'). The store's side is the mod layer's (`EEModDropUnitProperties`,
  `EEModKeepLoadedUnits`, `Mods/EEModProperties.cpp`).
- **The original's behaviour:** a unit leaving its player (it dies, is converted, a resource runs out) is taken out
  of its player's counts; nothing else is told. A loaded game is put in the world and the load goes on.
- **What we do:** when a running mod has declared a field, and not while a save loads or the world is cleared, the
  store is told the unit's id and the game's time (`gPhysics->GetGameTime()`). Its values are dropped when a unit
  leaves at another time: by then every handler that names it in the step it left in has run (`unit_killed` and
  `unit_converted` come after `UnitTaken`, in `EEComplexUnit::Kill` and the conversion), and a unit's id is not given
  again in a game (`RTSPlayer::AddUnit` numbers a player's units in turn, and its 24-bit count comes round only
  after 16777216 units of one player). The units waiting are not saved: once a loaded game is in the world (its
  players and units are the world's only after `EEWorld::StartGame` of it; while the loader runs the world holds the
  game before it, or none), each unit that has values and is not in it is put back on that wait, at the save's time
  (`EEModKeepLoadedUnits`), so that it drops them where the game that went on unsaved would. Without it every value
  ever set for a unit stayed in the store, each save and each sync checksum for the rest of the game.
- **Why a base game does the same:** each line asks `EEModHasProperties()` first, false with no field declared (the
  entry above); the unit's counts that follow and the load are untouched either way.
- **Consequences:** with a field on units, the store, the checksum and the save hold the units still in the game
  and those that left at the latest time a unit left; a loaded game keeps the latter's values (the list of the units
  that left is not saved), the same on every machine that loads it. Unproven until a replay with a mod that keeps a
  unit's value: that the checksum stays equal between two machines while units die.
- **Off switch:** no running mod declares a field.

### The save version is a value, and a mod's native module registers its save layout

- **Code:** `gSaveGameMinorVersion` (`Empire Earth/Empire Earth.cpp`, declared in `include/ee/EESaveGameFiles.h`) and
  its readers: `FillSaveGameHeader`, `WriteSaveGameChunks` and `WriteSaveGame` (`Persistent/EESaveLoad.cpp`),
  `EEPlayer::ReloadTechTree` (`Player/EEPlayer.cpp`); `EEValidateSaveGameFile` and `CheckSaveGameHeader`
  (`Persistent/EESaveLoad.cpp`); the load screen's order (`EEUIESPLELoadFile::ProcessEvent`, `UI
  Events/EEUIESinglePlayerLoadEvents.cpp`). New: the layout's registration and the check of a save above the game's
  own (`include/ee/EEModSaveLayout.h`, `Mods/EEModSaveLayout.cpp`), `EEModHost::mRegisterSaveLayout`
  (`include/ee/EEModNative.h`, `Mods/EEModNative.cpp`), its drop in `EEModDropRegistrations`
  (`Mods/EEModManager.cpp`), the mods block read where a file stands (`EEModReadSaveBlockHere`,
  `Mods/EEModSaveBlock.cpp`).
- **The original's behaviour:** the version a save is written with is the constant `kSaveGameMinorVersion` (.rdata
  0x4420b0: Empire Earth's 231, Art of Conquest's 250), stamped in the header and in each chunk and given to each
  `Save`; `CheckSaveGameHeader` (EXE 0x54da7c) takes a save up to it, else gives the "incompatible" message. The
  Empire Earth build took saves up to 250 (its own earlier saves, "The epochs are a chain").
- **What we do:** the version is `gSaveGameMinorVersion`, which starts as `kSaveGameMinorVersion`. A running
  simulation mod's native module may register its save layout from its `EEModMain`, a version above the game's own,
  naming its mod (`EEModHost::mRegisterSaveLayout`): while the mod runs the game writes that version, and the save's
  mods block names the mod. The layout is only the number: it reaches the mod's code through the classes the mod
  registered (its own kinds, and its class for a kind of the game's own whose record it adds to); records a mod adds
  to the game's classes that are made by no kind need marked overrides of their `Load` and `Save`, not marked yet.
  Refused: a call outside the module's `EEModMain` (it would change the version of a game in play), a
  cosmetic mod's (it puts nothing in a save), a version not above the game's own, a second mod's while one stands.
  A mod left out of the start takes its layout with it. `EEValidateSaveGameFile` gives the header check the file too,
  which stands after the save's own bytes, where the mods block is. `CheckSaveGameHeader` takes a save up to the
  game's own version as the original; one above it only when its mods block names the mod whose layout stands and
  the version is not above that layout's, so a save is read by the code of the mod that wrote it and by no other mod
  that took the same number; and, while no layout stands, a save up to 250 with no mods block, as the Empire Earth
  build took its own earlier saves. Any other is refused: by the original's message when the save has no block, else
  by a text naming the mods its block lists (those not on now, or all of them when all are on). Every load path that
  checks a save (the load screen; the lobby, the scenario load screen and `EEUserInterface::LoadSavedGame` through
  `EEGameState::Create` and `LoadSavedGameFile` / `EELoadSavedGameFile`) gets that text where it got the original's
  message, and shows it where it showed that. The load screen asks about a save's mods (its mods block) before the
  file's check, so that such a save is asked about by the mods it names first; Yes then meets the refusal. The sites
  that store the version into a header before `LoadFromFile` (the lobby, the client, the server, the scenario load
  screen, `EEUserInterface::LoadSavedGame`), the header loads (`EEGameStateLoader`, `EEValidateSaveGameFile`) and the
  scenario editor's trigger file (which stores no version, so it keeps one number whatever mods run) keep
  `kSaveGameMinorVersion`: the header reads its version from the file over it, and `EEPSaveGameHeader::Load` and
  `Save` do not read their version arguments. Nothing in the exe names a layout or a mod.
- **Why a game with no mod's layout writes the same bytes** (a pure rewrite, and the search for the variable's
  writes): the variable holds `kSaveGameMinorVersion` unless `EEModRegisterSaveLayout` writes it, and only
  `EEModHost::mRegisterSaveLayout` reaches that, from a mod's native module; `EEModDropSaveLayout` writes the constant
  back. So every site gets the number it got before, in both games: the header's version, each chunk's version and
  every `Save`'s argument are the same, so a save is the same file byte for byte, and the original Empire Earth loads
  it as it loads the build's save today. The tech tree's round trip in `ReloadTechTree` is written and read with one
  number, as before.
- **Why a game with no mod takes the same saves** (a pure rewrite): a save up to `kSaveGameMinorVersion` is taken
  before anything else is read, as before (Art of Conquest's build: up to 250, as before). Above it, with no layout
  standing, a save with no mods block is taken up to 250, as the Empire Earth build took it. What changes: a save of
  232 to 250 that carries a mods block is refused in the Empire Earth build (it took it before), since it may be a
  mod's layout that the game's code would misread; and a save above the game's own with a block is refused naming
  its mods instead of with the original's message.
- **Not made one text:** none of Art of Conquest's 55 `Load`, `Save` and `RepairPointers` functions (and
  `EEE3DEnergyWall::LoadOldVersion`). Each base class's `Load` differs by reads under Art of Conquest's version
  tests (0xdc..0xfa), which the base text may not carry (the design, section 31: file formats live in the mod); each
  `Save` by writes of Art of Conquest's members, which would change the base game's bytes; the four `RepairPointers`
  and some loads by behaviour or a member of another type (the build queue's second word, four air traffic lists,
  the construction sites and wonders as pointers); eight are not saved-game functions (preferences, the editor's game
  page, the tech tree's table readers, the civilization table, textures); the classes only Art of Conquest has go
  with their kinds into its dll.
- **Consequences:** none in play: the simulation reads the same numbers. Not run: a game, a save, the original
  Empire Earth loading a save (the bytes are shown the same by reading), a save refused by its mods block.
- **Off switch:** none needed; with no mod's layout the version is the original's.

### The scenario editor's quick save writes the mods block

- **Code:** `EEAQuickSaveLoad::SaveToFile` (`Scenario Editor Actions/EEAQuickSaveLoad.cpp`, EXE 0x59554b), and its
  include of `ee/EEModSaveBlock.h`.
- **The original's behaviour:** the quick save writes the saved game into a memory file (`WriteSaveGame`) and, when
  asked, writes that file to `EEQuickSave<name>` in the startup directory; its result is not looked at. The quick
  load reads it back through `LoadSavedGameFile`.
- **What we do:** once the memory file is written to disk, the running simulation mods follow its bytes
  (`EEModWriteSaveBlock`), as `SaveGameToFile` writes them after a game's save. So a quick save made while a mod's
  save layout stands passes the header check of its own quick load, and one made with the saved property store
  carries the store's values, which the quick load's `EEGameStateLoader::Load` reads back.
- **Why a base game does the same (a pure addition, by reading):** `EEModWriteSaveBlock` writes nothing and returns
  `kErrorOK` when no simulation mod runs, the condition the game's save already uses, so the quick save's file is
  the original's byte for byte. The memory file's `Save` result now decides whether the block follows; the file is
  closed either way, as before.
- **Consequences:** none with no simulation mod. Not run: a quick save and quick load in the editor with a mod's
  layout or a declared field.
- **Off switch:** no simulation mod runs.

### A native module's own saved state in the save's mods block (Age of AI, 2026-12-05)

- **Code:** no line of the original's: the calls it already has (`EEModWriteSaveBlock` in `SaveGameToFile` and
  in `EEAQuickSaveLoad::SaveToFile`; `EEModHasSavedState`, `EEModReadSavedState` and `EEModKeepSavedState` in
  `EEGameStateLoader::Load`) do more. The mod layer's new unit `include/ee/EEModSavedState.h`,
  `Mods/EEModSavedState.cpp`; `EEModHost::mKeepSavedState`, the last member of the struct (`ee/EEModNative.h`,
  `Mods/EEModNative.cpp`); `Mods/EEModSaveBlock.cpp`; `EEModDropRegistrations` (`Mods/EEModManager.cpp`). TEST
  ONLY: the module `tests/state_probe`, and the native probe's line (h) (`tests/native_probe`).
- **The original's behaviour:** none; the original has no mods. Before this the block gave every simulation mod's
  entry room for the mod's own bytes, a length that was always 0, and nothing read it.
- **What we do:** a simulation mod's native module registers, from its `EEModMain`, a writer and a reader of its own
  saved state. When a game is saved, each running mod's writer is called as the mods block is written (after the
  save's own bytes, so after `game_saving`), and what it gave is the state of its mod's entry. When the game loads a
  file (a saved game, a scenario or a campaign's scenario a game begins from, and a file the scenario editor loads
  into its world), the block's entries are kept as the loader reads it, and once `LoadGame` worked, after the saved
  property store's values are the file's, each registered reader is called once, in the load order of the mods, with
  the bytes of the entry that has its mod's id, or with `NULL` and 0 when the file has no block, no entry of the mod
  or an empty one: before the world is started from the file, so before `game_loaded` (a saved game) or `game_started`
  (a scenario). A load that failed calls no reader. The game never looks into the bytes. Built for Age of AI, which
  keeps its computer players' memory in a saved game; any mod's module can register its two.
- **Why a base game does the same:** `EEModHasSavedState()` is true for this only once `EEModRegisterOwnState` took
  a registration, whose one caller is `EEModHost::mKeepSavedState` (refused outside `EEModMain`, for a cosmetic
  mod, for a mod left out, for a `NULL` function and a second time). With none registered `EEModWriteOwnState`
  gives no byte and the entry's length is 0, the bytes the block had before: a save made with no simulation mod is
  the original's file, and one made with mods that keep no state is the file it was. The load reads the block only
  when a part asks (`EEModHasSavedState`), as before.
- **Consequences:** a save made with a module that keeps a state is longer by its bytes; a game without the mod, or
  the original game, reads it as it reads any save with a block (it stops at the save's own length). The bytes are not
  in the sync checksum: what the players of a game must agree on belongs in the saved property store. The block is
  read only up to 64 MB (`kLongestBlock`), so a state that would take the mods' entries past that is not written
  (logged in `Mods\mods.log`) and the save holds none for the mod; the sections that follow the entries are not held
  to it, as before. A file whose start fails after `Load` worked (a campaign's archive that cannot be opened) has had
  its readers called, as the store has its values. Art of Conquest's text of `EEAQuickSaveLoad::SaveToFile`, which its
  mod's module runs, writes no mods block, so under that mod the editor's quick save calls no writer and its quick
  load gives every reader `NULL` and 0 (as it loses the store's values there).
- **Off switch:** no running mod's module registers a saved state.

### A mod's native module reads a table of its own with the game's tables

- **Code:** `EEInitializeDatabase` (`Empire Earth/Empire Earth.cpp`, and its include of `ee/EEModTables.h`), in both
  games (Art of Conquest's text in `src/Art of Conquest/Empire Earth/Empire Earth/Empire Earth.cpp`);
  `EEDbLoadModTables` and its registry `gModTableReaders` (`include/ee/EEModTables.h`, `Database/EEDataTextFile.cpp`).
- **The original's behaviour:** Empire Earth's start reads its tables in a fixed order, each with its loader. Art of
  Conquest's start reads one more between the cliff terrain table and the civilizations: its civilization powers,
  `db\dbcivpowers.dat` (`EECivPowersManager::Load`).
- **What we do:** before the civilizations both games' texts read the running mods' own tables: Empire Earth's after
  the cliff terrain table, Art of Conquest's after its powers table. A native module registers the reader of a table
  of its own under the table's file name (a registry of `ee/EEClassRegistry.h`, asked by name; the kind is 0); each
  file is found on the data path as the game's tables are (`EEDbFindFile`: a mod's Data folder ahead of the game's)
  and handed to its reader, once, in the order of the files' first registrations: a later mod's reader of a file
  already registered takes the earlier one's place. A table that is not found or not read stops the start as one of
  the game's own does (`ESVerify`). Art of Conquest's mod registers its powers table there (the entry below).
- **Why the base game does the same (a pure addition, by reading):** the game registers no table of its own, so with
  no native module the list is empty and the call reads nothing, in either game.
- **Consequences:** none without a mod. A mod's table is the db file's own bytes: the text forms (`.csv`, `.yaml`),
  the data layer (`Mods/EEModDatabase.h`) and `data.lua` know only the layouts of the game's tables, so a mod's data
  has to give such a table as its `.dat`, and a script cannot reach its rows. Open: the design's syntax B wants every
  table a mod names to have a definition; a registered table would have to carry its record layout for that.
- **Off switch:** no running mod that registers a table.

### Art of Conquest's civilization powers table is its mod's native module's

- **Code:** `src/Art of Conquest/Mod`, the Art of Conquest mod's native module (`mod.ini`, `EEAoCMod.cpp`,
  `EEAoCCivPowers.cpp`; `EECivPowersManager.cpp`, `ee/EECivPowersManager.h` and `ee/EECivPowerIDs.h`, moved there
  from `Empire Earth/Civilization Builder/` and `include/ee/`); `src/Art of Conquest/Empire Earth/Civilization
  Builder/EECivPowersManager.cpp`; `link/exe/units.txt`; `tools/ee.py` (`AOC_MOD_SRC`), `tools/verify.py` and
  `tools/xbuild.py` (Art of Conquest's include path), `tools/build.py` (the module built with Empire Earth's exe),
  `tools/eedata/overlay.py` and `specs.aoc.json` (the record's source), `tools/eedata/census.py` (a struct's source
  by `specgen.source_path`, Art of Conquest's own where it has one); the `EE_DATA` marks of `gUnitSetManager`,
  `gPhysics`, `gCivilizationManager` and `USingleton`'s `sInstance`, with the include of `ee/EEModData.h` in their
  headers (the entry "A variable of the game a native mod uses is marked EE_DATA"), and `USingleton`'s definition
  of `sInstance` left out of a module (`include/lle/USingleton.h`).
- **The original's behaviour:** Art of Conquest's unit EECivPowersManager.cpp (0x2830d0..0x283b2e) holds the powers
  table (its records, `Load`, `GetName`, `GetPower`, `GetPowerRecord`, `HasPower`, the vector code) and `ApplyPower`.
  The game's instance, `gCivPowersManager`, is Art of Conquest's Empire Earth.cpp's, read by its
  `EEInitializeDatabase`, and the powers' effects are in Art of Conquest's versions of the game's functions.
- **What we do:** the unit is two, in the original's place in the unit list: the table in the module's folder
  (0x2830d0..0x2832a3 and the vector code, COMDATs 0x683609..0x683b18, which the unit list notes on the line), which
  Art of Conquest's build and the module compile from that one text, and `ApplyPower` in its old place, for Art of
  Conquest's build alone (it uses members of the player and the tech tree that only that build has). Art of
  Conquest's build finds the moved headers in the module's folder, after its own headers; it compiles nothing else
  of the folder (`tools/ee.py`). The module, built with Empire Earth's exe into `<the build>/mods/Art of Conquest`
  (`aoc.dll`), has its own instance of the manager, which the exe does not know; it reads the table through the door
  above and handles two powers at the game's hooks, each with Art of Conquest's text at that place: Adaptation at
  `conversion_chance`, Flaming Arrows at `projectile_hit`. The calamity manager the last one asks for is the exe's:
  `USingleton`'s `sInstance` is marked `EE_DATA` as any variable of the game a module reads, and a module defines
  none of its own (the template's definition is the program's alone), where its own would make a second manager.
- **Why the base game does the same (by reading):** nothing of this is in Empire Earth's build: the units are Art of
  Conquest's, the marks are nothing in the exe, `USingleton`'s definition is compiled in every unit of the game as
  before (only `EE_MOD_NATIVE` leaves it out), and Empire Earth's build compiles none of the module. Art of
  Conquest's build compiles the same text of every function with the same flags, its units in the same order: only
  the table and `ApplyPower` are two objects (`ApplyPower` may call `GetPower` where one unit could inline it: the
  same copy of the record either way). The census tool's change reads Art of Conquest's own struct where it has one,
  as the spec generator does; it changes no build.
- **Why each handler gives what Art of Conquest's text gives, where Empire Earth's text announces its hook (by
  reading):**
  - `conversion_chance`: Art of Conquest's `EEUCBasicPriest::UpdateConversion` (0x60d59f) makes a full resistance
    0.99 under its conditions before the chance's product; Empire Earth's text asks the hook with the product of the
    unchanged resistance, as a double. The handler makes the product again with 0.99 under the same conditions and
    leaves any other chance as it was given.
  - `projectile_hit`: Empire Earth's text announces it in the hit's case after `FireShot`; Art of Conquest's has the
    flaming arrow's lines after the projectile's `SetHitPoints(0)` (and its sight lines, which Empire Earth's text has
    not). `SetHitPoints` changes the projectile's hit points, may activate an inactive projectile's unit and posts the
    interface's message; the lines read none of that (the projectile's class and goal, its target, the power's
    chance, a draw of the game's generator).
- **Not done:** Just In Time Manufacturing at `tech_cost`. Its test is the player's `mJITManufacturing`, which only
  Art of Conquest's code writes (its `EEPlayer::Reset` and the toggle message `EEMJITManufacturing`): Empire Earth's
  build never sets it, so a handler would read a member left as the heap had it, and the players' costs could
  differ. It needs that state in a form Empire Earth's build sets (a module's per-player flag in the saved property
  store, the design's section 34.4, or the member set by Empire Earth's `Reset`) and the toggle with it.
- **Consequences:** none without the mod. With it:
  - the powers are on offer and given since the entry "Civilization powers on offer and given under the mod";
  - Adaptation's chance is for a target of full resistance, which Empire Earth's `EEUCBasicPriest::CanConvert`
    (0x600381) refuses before any conversion starts: Art of Conquest's text of it is the module's (marked, the same
    entry);
  - only Art of Conquest's `EEUnitClass::LaunchShot` launches a flaming arrow (its class substitution by the power's
    record), which the module does not have.

  Both functions whose hooks the handlers hear are in the design's ledger, to be overridden with Art of Conquest's
  text (`EEUCBasicPriest::UpdateConversion`, `EEUCProjectile::ActionChanged`); an overridden function announces no
  hook. Each power line is then in one place: the override's text leaves the power's lines out and the handler
  stays, or the handler goes. Not run: the module is compiled with every build of Empire Earth and linked with its
  exe, and no game has loaded it yet. The generated mod folder holds `Data\Db\dbcivpowers.dat`, which the build
  takes from the player's Art of Conquest install (the design's section 32.3; tools/data_mod.py): without it the mod
  is left out of the start, with its reason in Mods\mods.log.
- **Off switch:** the mod off.

### The second pass over pairs that differed in more than one way: 25 pairs, each difference carried by a form

- **Code:** `EEUGGather`'s `GatherNextTree`, `BuildFarms`, `FindUnfinishedFarm`, `SearchNavalResource`
  (`Units/EEUGGather.cpp`); `EEPMAirplane`'s `Step0`, `Step1`, `Step4` (`Physics Thread/EEPMAirplane.cpp`) and
  `EEPhysicsModel::AfterStep` (`Physics Thread/EEPhysicsModel.cpp`); `EEUCTransport`'s `CanCarry`, `FindShoreTile`,
  `FindBestShoreTile` (`Units/EEUCTransport.cpp`); `EECPASGLand`'s `ChooseUnloadPoint`, `GetTransportNeeds` (both),
  `FindCrossingTile` (both), `GetUnitsNotCarriable`, `ChooseAirUnloadPoint`, `ChooseShoreUnloadPoint` (both) and
  its forwarder pair `ChooseNearestUnloadPoint` (both) (`AI
  Thread/EECPASGLand.cpp`, `include/ee/EECPASGLand.h`); `EEAIContinent`'s `GetShoreInRegions` (both) and its
  forwarder pair `GetShoreInRegion` (both) (`AI Thread/EEAIContinent.cpp`, `include/ee/EEAIContinent.h`);
  `EEAIRectangleArea::UpdateContinents`; `EECPDefenseCommander::AssignSubGroups` (the kind
  `kASGKindSpaceship`); `EECPCombatStrategy::Calculate`; `EEUGAttackGround::EvaluateCondition`;
  `CanPlaceResource` (`Default/Unit12.cpp`) and `HMUFractal::GenerateFractalValue` with Art of Conquest's
  `IsTileClear` (`Default/HMUFractal.cpp`); `DX7Rasterizer::TransformToCamera` (`DX7Rasterizer DrawTerrain.cpp`) with
  Art of Conquest's `GETerrainMesh::GetCliffRenderVertices` and `GetCliffWorldPoints` (now in the base game's unit;
  `include/lle/GETerrainMesh.h`); in both games now: `kASGKindSpaceTransport` (`include/ee/EECPAttackSubGroup.h`) and
  `kTriggerFlyOffMapAfterAttack` (`include/ee/EEUnitAction.h`); the base game's `EEUnitClass` ctor
  (`mCanEnterSpaceTransports`, `Units/EEUnitClass.cpp`); a fact in `tools/adopt_facts.py`.
- **The original's behaviour:** each game has its own text. Art of Conquest's differs from Empire Earth's in more
  than one way at once: the sight bonus, the unit's roll, space transports, space regions, space continents, space
  maps and moons, the town near the map edge, the space share of a combat strategy, the paratrooper bomber's fly-off,
  a cliff's vertices, and the wider slots of the land sub groups and the continent.
- **What we do:** Art of Conquest's text serves both games; the guards and Art of Conquest's copies are gone (its
  units `AI Thread/EEAIRectangleArea.cpp`, `AI Thread/EECPCombatStrategy.cpp`, `AI Thread/EEAIContinent.cpp` and
  `Random Map Generators/Default/HMUFractal.cpp` had nothing else and are gone). Each pair's DEVIATION line keeps
  Empire Earth's address, and the changed lines carry the mark. Where a pair is a narrower slot and a wider one
  (`GetTransportNeeds`, `FindCrossingTile`, `ChooseShoreUnloadPoint`, `ChooseNearestUnloadPoint`, `GetShoreInRegion`,
  `GetShoreInRegions`), the
  wider one has Art of Conquest's body in both games and the narrower one asks it, as Art of Conquest's does, with
  what the narrower one means (no space need, out of water mode, water bodies): Empire Earth's body (its address) is
  the wider one's. This changes, for these six, the line of the entry "The AI takes Art of Conquest's members, slots
  and continent" that the base game's callers call the narrower slot and the wider one's base body calls the narrower
  one (that entry now names them as exceptions): a mod that overrides the wider one is reached by the callers of both;
  one that overrides only the narrower one is not reached by the wider one's callers. It is the opposite of the line
  of the entry just above on `Attack` and `ResearchNode`, whose wider slot's base body still calls the narrower one;
  that line holds for those two alone. The base game now calls the wider shore slots with a region kind
  (`EEUCTransport`'s `FindShoreTile` and `FindBestShoreTile`, `FindCrossingTile`), and both wider slots read the kind,
  so a mod transport of the movement domain space gets the shores of its space region; and the wider
  `ChooseShoreUnloadPoint` calls the wider `ChooseNearestUnloadPoint`, which passes the water mode on to
  `FindCrossingTile`.
- **Why the base game does what it did, each difference by its form** (searches outside `src/Art of Conquest`):
  - the sight bonus (shape; the entry "A unit's line of sight is Art of Conquest's: the stat with the sight bonus"):
    the four gather functions ask `GetLineOfSight`, in Empire Earth the stat exactly; the products by 2 and 5.0f are
    exact in the double and round once to the float that `EEGetUnitsInRadius` and `UMFloatToLong` take, as before.
  - the unit's roll `mRoll` (shape; a member only Art of Conquest's code writes, and a data fact): outside Art of
    Conquest's units it is written by `ResetEEComplexUnit` (0.0f), which both ctors run, and by `AfterStep`, now
    shared, only when it is not 0. So it stays +0.0f: `AfterStep`'s added branch is never taken, and the
    orientations `Step0` and `Step4` build with it take the 0.0f they took. `Step0`, `Step1` and `Step4` add it to
    `ComputeRoll`'s bank: +0.0 plus x is x for every x but -0.0. `ComputeRoll` (the airplane's, which the air
    animal's forwards to; no other model derives from the airplane's, and only the airplane and air animal
    categories make the classes of those models) gives its ratio (+0.0 when clamped, else not 0) times the class's
    `mMaxRoll`, so it is -0.0 only when `mMaxRoll` is not above 0: `tools/adopt_facts.py` checks that every row of
    those two categories in Empire Earth's dbobjects has `mMaxRoll` above 0 (36 of 36), and nothing but the class
    ctor writes the class's value. The sum is in double, exact, and `SetOrientationYPR` takes a float, as before.
  - space transports (medium: `tools/medium.py`, no unit record of the space categories): `CanCarry` asks the
    category first, so its added clause is false. `kASGKindSpaceTransport` is a sub group kind that only a mod
    registers (`EERegisterAttackSubGroupClasses` registers Empire Earth's kinds, and `GetSubGroupKind` gives 10 only
    to a class of the movement domain space, which no base class has), so the added cases of `ChooseUnloadPoint` and
    `GetUnitsNotCarriable` are never reached. `GetTransportNeeds`
    counts a unit that can board a space transport: Empire Earth's class ctor left `mCanEnterSpaceTransports` unset
    (read by `EEUnitClass::CanEnter` only beside a category test that no base class passes), and now sets it to the
    sea transports' flag, as Art of Conquest's ctor does. So the count of units that can board some transport is the
    count it was (sea or space is sea), and the space need is dropped by the narrower slot, the one the base game
    calls. The base game's readers of the member are the texts named here and `CanEnter`, each behind a space
    category or kind but `GetTransportNeeds`' count.
  - space regions and water mode (medium): the region kind of `FindShoreTile` and `FindBestShoreTile` is
    `((mDomains & kMovementSpace) | 4) >> 2`, 1 (`kAIPathWaterBody`, the original's) for every class without the
    movement domain space, which no base class has (the entry "The movement domain space"). The water mode is true
    only from a caller that passes it (Art of Conquest's space transport code); the narrower slots pass false. Out of
    water mode `FindCrossingTile` asks for water bodies and the first id list, as Empire Earth's text did (in water
    mode an index past the space region list `mIDsDC` reads as id 0, where the original read past the vector: a port
    mark); the wider shore slots of the continent, asked with the kind 1, give what the narrower ones gave
    (`GetShoreInRegion`'s wider body makes the one-element id list Empire Earth's narrower one made and asks the wider
    `GetShoreInRegions` with the kind; that body reads the water body id unless the kind is the space region: a pure
    rewrite with extra virtual calls); out of water mode the wider `ChooseNearestUnloadPoint` asks the wider
    `FindCrossingTile` with false, which Empire Earth's narrower one asked (Art of Conquest's body is Empire Earth's
    but for that argument: a pure rewrite);
    `ChooseShoreUnloadPoint` asks for the target continent of the kind 3 and the nearest point out of water mode, as
    Empire Earth's did.
  - space continents (medium: the entry "The AI's space continents, tiles and regions"): no continent of the
    category `kContinentCategorySpace` exists without a terrain of type 12, so `ChooseAirUnloadPoint`'s added test
    is true where the old one was, and `UpdateContinents` counts no space tile (`mNumSpaceTiles`, Art of Conquest's
    member, 0 from the ctor, is set to 0 again).
  - space maps and moons (medium: the entries "The terrain mesh's space bit" and "A planets map and a space map"):
    `GetIsSpaceMap` and the generator's `mIsSpaceMap` are false, no map has the characteristic PlanetsMap, and a land
    tile's value in the generator is an index plus 1 or 0x400 (bit 0x8000 is set only by Art of Conquest's
    `EELandClumps::Claim`), so `IsTileClear` is the original's test for 0, `CanPlaceResource`'s added tests pass for
    every tile the old ones passed.
  - the town near the map edge (shape; a member only Art of Conquest's code writes): `mNearMapEdge` is false from
    `EETown`'s ctor (Art of Conquest's text, in both games since the entry "Only Art of Conquest's members and slots
    differed: the AI's continents, ..., the town, ...") and written by no other base text, so `AssignSubGroups` adds
    no kind 9.
  - the space share (shape; a member only Art of Conquest's code writes): `mSpaceShare` is written only 0 (the ctor,
    `Reset`) or copied by the base game's text, so `Calculate` skips the added block, its fourth share is 0, the space
    count it writes is 0 (what `mNumSpace` held), and the units left are what they were.
  - the paratrooper bomber's fly-off (registered class: the unit triggers are registered by name): the trigger 1009
    is registered only by Art of Conquest's unit, so no unit AI script of the base game names it and the added case
    is never asked.
  - a cliff's vertices (shape): `mCliffWorldPoints` is filled only by Art of Conquest's code, so the two added loops
    of `TransformToCamera` run over nothing.
- **Not made one text, with what they need:** `EEComputerPlayer::ChooseCivilization` (Art of Conquest's text names
  its civilizations Japan and Korea for a space map and bounds the modern ones by its space epoch: content of a mod
  in the exe's text, which a mod with a space map or an epoch after the nano epoch would also meet; the computer
  player's choice of civilization must come from data, each premade civilization's epoch range and map conditions);
  `EEPlayer`'s dtor (`UnloadAllMedia` and `UnloadPlayerEffects`, Art of Conquest's alone; four air traffic controls
  against two; the class count 0x300 / 0x367), `UnitsSwapped` (four air traffic controls against two: a number;
  `mWonders` and `mConstructionSites` no longer differ since the entry "A player's construction sites and wonders are
  Art of Conquest's pointers"), `Reset` (the player effects of
  `LoadPlayerEffects`, the unit class table's size, starting values Empire Earth's `Reset` never gave), `CanProduce`,
  `UnitPlaced`, `RecountHeroesAndTeleporters` (the teleporter limit is a role whose count lives in `UnitPlaced`, a
  civilization power's site), `UnitCompleted`
  (civilization powers mid-function, `mNumVitalBuildings`), `CanAffordSingleResource`, `CanAffordScaled`
  (Metallurgy: its hooks since the entry "Three hooks more", which says why the two texts stay), `Load`, `Save`
  and `EEComplexUnit::Load` (save layouts: the saves step); `EECPASGLand::GetPathCosts` (Art of Conquest rounds the
  air route's readiness to a float where Empire Earth subtracts the unrounded quotient: a difference in a base game); `EETechTreeEpoch`'s
  `MakeObsolete`, `UpdateAvailability`, `ResearchAll`, `ResearchKind`, `Research` and `EEComputerPlayer::EnterEpoch`
  (an epoch's nodes are a vector in Empire Earth, a map by id in Art of Conquest); `EESMEffect::SetPlayerAttribute`
  (attribute 61, the mining limit: it needs a fact over the scenario files' effects that no base scenario names an
  attribute above 60, which no tool reads yet), `Execute` (the wider `EETechTree::Research`, `ExpandTokens`' base
  body, the calamity count), `FreezeUnits`, `TaskUnitsToObject`, `TaskUnitsToArea` (the wider `SetDisabled`, and
  `EEUGAttackUnit`'s wider ctor, in both games first); `EEUGGather::FindStorage` (`ReleaseFireEffect`, Art of
  Conquest's alone); `EEInitPhysicsModels` (a registry of physics models and the models' count);
  `EECPDefenseCommander::AssignSubGroupTask` (the wider `ChooseTask`); `DX7Rasterizer::DrawTerrainMaterial` (a
  renderer change: batches and skipped triangles); `EEUGBuildRepair::FinishBuilding` (the wider
  `EETechTree::Research`, a hook for the space wall), `IsFootprintClear` (Art of Conquest stops at the first blocked
  tile where Empire Earth's last tile decides: a rule changed in a base game); `EETechTree::OnResearched` (its hook
  and the wider slot); `EEAScroll`'s ctor (the scroll feel, which the owner did not take); `EEUIFSEUpgradePanel`'s
  ctor (the scenario editor's layout); `CreatePlayerClumps` (the clumps' ctors differ); `EEUIFMGStatusBar`'s ctor (a
  widened ctor and its assertion lines).
- **Consequences:** none in play, by the reasons above; not yet through the gates. The base game's replay gate
  covers the AI's, the physics' and the generator's texts; the airplane's roll and the shore slots' extra virtual
  calls are where a replay would show a reason above to be wrong. Art of Conquest's build compiles the same texts it
  had, but for the narrower slots it never calls and the cliff accessors, now in another unit.
- **Off switch:** none.

### Ten pairs of the second pass: the sight bonus, a continent's kind, water sites and units, carbon, the space share, every goal queue, an area effect's own units, the water grouping and the facing quarter

- **Code:** `EEComplexUnit::SightOn` and `GetFootprintContinent` (`Units/EEComplexUnit.cpp`, `include/ee/EEUnit.h`),
  the latter's callers `EEAIContinentManager::CanGetTo`, `EECPAttackSubGroup::GroupUnitsByWaterArea` and
  `EEGetDockShipFacing` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`);
  `EECPBuildManager::CollectSiteTiles` (`AI Thread/EECPBuildManager.cpp`, `include/ee/EECPBuildManager.h`) with its
  callers `Restore` and `Update`;
  `EEMScrambleAircraft::Execute` (`Communications/EEMessage.cpp`) with its fact in `tools/adopt_facts.py`;
  `EETechTreeNode::GetCostString` (`Tech Tree/EETechTreeNode.cpp`); `GETerrainMesh::UpdateFogOfWar`
  (`Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`); `EECCAreaEffect::ApplyEffect` and `AffectsOwnUnits`
  (`Calamities/EECCAreaEffect.cpp`); `EECPIntelligencePlayerFile::GetUnits` (`AI Thread/EECPIntelligence.cpp`,
  `include/ee/EECPIntelligence.h`) with its two callers in `AI Thread/EECPAttackGroup.cpp`;
  `EECPASGSubmarine::PickSplitUnits` (`AI Thread/EECPASGSubmarine.cpp`); `EEPreviewPlacement`
  (`Units/EEGhostUnit.cpp`) with `EEGetFacingQuarter`, Art of Conquest's function, now in both games
  (`Units/EEUCBuilding.cpp`, `include/ee/EEUCBuilding.h`).
- **The original's behaviour:** Art of Conquest's texts of these functions differ from Empire Earth's in more than one
  way: the sight is the stat with the unit's sight bonus, as a double (`GetLineOfSight`); the footprint's continent,
  the build manager's sites and the intelligence file's units are of a kind the caller gives (water or space;
  Empire Earth's texts know only water), and `GetUnits` asks the unit's terrain, not the class's table; a tech's
  cost text names wood carbon when carbon is used; the fog of war also counts the visible space tiles; a scrambled
  airplane has every goal queue cleared (Empire Earth's text clears queues 0 and 1); an area effect also takes the
  caster's own units when its class says so (a slot Empire Earth has not); the submarine sub group groups its
  units by water body through the wider grouping slot; the airport ghost faces `EEGetFacingQuarter`'s quarter (from
  its continent's middle on a space map), where Empire Earth's asks the building class's own `GetFacingQuarter`.
- **What we do:** each function is Art of Conquest's text in both games: its guard and Art of Conquest's copy are
  gone, and Art of Conquest's units `Calamities/EECCAreaEffect.cpp`, `AI Thread/EECPASGSubmarine.cpp` and
  `AI Thread/EECPIntelligence.cpp` had nothing else (the last two sort functors no function of it used any more) and
  are gone. `GetFootprintContinent`, `CollectSiteTiles` and `GetUnits` take Art of Conquest's argument lists in both
  games, and the base game's callers (all in its own texts) pass what its text meant: the water body
  (`kAIPathWaterBody`, 1), the water sites (2), the water units (true). `AffectsOwnUnits`, the slot both games
  already shared, is one text too (both bodies were `return false`). `EEGetFacingQuarter` is added to the base
  game's unit beside `EEUCBuilding::GetFacingQuarter`, which stays for its own callers (another pair).
- **Why the base game does what it did (checked before any game ran):**
  - members only Art of Conquest's code writes (the search for their writes outside `src/Art of Conquest`):
    `SightOn` reads the sight bonus `mSight` through `GetLineOfSight`, 0 in the base game (the entry "A unit's line
    of sight is Art of Conquest's: the stat with the sight bonus"): the double holds the float stat exactly, so the
    test `> 0.0f` is the same and `EEAddSightCircle` (a float) gets the same float. `GetCostString` names carbon only
    when `gWorld.mUsingCarbon`, which Empire Earth's text sets only false (the entry "Art of Conquest's text where
    Empire Earth's data never reaches what it adds"). `GetUnits` asks `CanMoveOnTerrain(unit, 1)`, the unit's
    terrain mask, which in the base game only `EEUnitClassUpgrade::Init` writes, from the class's table, so its bit 1
    is the class's `mTerrainTypes[kTerrainDeepWater]` the base text read (the entry "A unit's terrain is its own:
    EEUnitClass::CanMoveOnTerrain"; every unit there has its player's copy, `mStats`).
  - a data fact (`python -I tools/adopt_facts.py check`, run with every build, over Empire Earth's retail tables):
    every unit of the airplane category (the base game's rule for the role airplane, which `Execute` asks) is of
    another unit type than the airport (35 of 35). A unit has as many goal queues as its class's `GetNumGoalQueues`
    gives when the class makes it (every `EEUnitClass` maker of a complex unit passes its `GetNumGoalQueues`, also for
    a loaded unit, made by its class before its `Load`; no unit changes its class), and that is 2 for an airplane
    that is not the airport (4). So
    `ClearAllGoalQueues` clears queues 0 and 1, in that order, as the base text did.
  - the medium: no tile of a base game has the terrain mesh's space bit (the entry "The terrain mesh's space bit";
    `tools/medium.py`), so `GetIsSpaceTile` is false everywhere, `UpdateFogOfWar`'s space total stays 0.0f and the
    share it stores is 0.0f (in `mVisibleSpaceTilePercentage`, which no base code reads: the ctor's 0.0f again), and
    `GetIsSpaceMap` (a space tile count above 0) is false, so `EEGetFacingQuarter` takes the middle of the map: then
    its statements are `EEUCBuilding::GetFacingQuarter`'s, the same floats in the same order, and
    `EEPreviewPlacement` turns the airport ghost as before.
  - pure rewrites (by reading): with the base game's arguments `GetFootprintContinent(1)` is Empire Earth's text, and
    `CollectSiteTiles(2)` takes `mWaterSites`, the largest continent of kind 2 and the water tiles, as Empire Earth's
    does; `ApplyEffect`'s added `|| AffectsOwnUnits()` is `|| false` in the base game (no class of its build
    overrides the slot; Art of Conquest's mind control does), a call with nothing else to it; `PickSplitUnits` asks
    the wider `GroupUnitsByWaterArea` with the water body, whose body in Empire Earth's build is the narrower one it
    asked, and no class of that build overrides either.
- **Not made one text (51 pairs of the list), with what each needs:** a hook (`UnloadCargoAtTile`, and the tracer
  beam's `Step` with its hit sub-effect and its damage call); the ledger: the out-of-sync dump's lines
  (`OutOfSynchDump`: a base game's dump would change) and assert line numbers (`BuildEEMessage`, the attack
  message's `ExportMessage` and `ImportMessage`, `EEUIFMGMainGroup::ShowCommandButton`); a message's kinds and wire
  layout (`BuildEEMessage`'s four kinds, the attack message's convert flag: the AoC mod's messages); a unit type of
  Art of Conquest's alone, a role still to make (the space fighter in `UnloadCargoAt` and in `MoveToLocation`, which
  `SetLocationXY`, `SetLocation` and `SetTransformation` ask; the paratrooper plane sent off the map by
  `EECPASGAir::GoIdle`, with its action; the CP market's cloak in `TakeOffMap` and `EEUIFMGMainGroup::SetUnit`; the
  improved granary and the planetary and space fighters of `EEUIEHKUnitSelection::ProcessEvent` and
  `IsSelectableAircraft`; the space, priest and missile buildings of `EECPBuildManager::StartBuilding` and `FindSite`
  and of `EECPCivilizationManager`'s ctor); `UnloadCargoAt` also sets an air cargo's planet and flight height, which
  a base game's carriers may reach, and drops the base game's cargo_unloaded announcement; the swim animation
  (`EEPMLand::Step0`, `Step1`, `Step4` and `MoveToLocation` ask `IsSwimming`: Empire Earth's table has land units
  with deep water among their terrains, and their models' frames are not in the tables); the build queue's users
  (`StartProduction`: the flag's two-tick production and `IsAircraft`; `ReplaceResearch`: the hero count); the
  formation slots counted to 5 or 6
  (`EEMAttackUnit::Execute`, `EEMLoadTransport::Execute`, `EEMUnloadTransport::Execute`: a two-valued number; also
  the convert flag and the living units' test); the space path modifiers (`EEPathManager`'s `NewPathMachine`,
  `FindPath`, `FindBoundedPath`, `TryShortPath`, `FinishFailedPath`: Art of Conquest's classes, in both games or
  registered); a connected test by passability (`FindAirportSite`, `EECPCMSameContinent`'s operator and
  `RepairBuildings`: a base game's answer may differ, and the functor's members are Art of Conquest's alone); the
  space map's transport choice (`ChooseTransportClass`: a wider `GetTransportClass` and the space dock's class); the
  tech node's ctor (the space epoch's number before the tables are read) and `Load` (the record's
  `mResearchedWithEpoch`, Art of Conquest's field); `EEUGUnloadTransport`'s `FindUnloadTiles`, `EvaluateCondition`
  and `Unload` (Art of Conquest's airplane class, which its dll brings); the random map's clumps (`EEClumps`' and
  `EELandClumps`' ctors move the grower's player into `EEClumps` and drop the total size: the layout of four growers;
  `IsValidLocation` reads a neutral's `mIsMoon`, which Empire Earth's own `CMUGenerateNeutralPositions` left unset;
  since the entry "The random map's space maps and moons in both games" that function is Art of Conquest's text in
  both games and sets it false);
  the water material list (`AddWaterPolys`: Art of Conquest's list, empty in a base game); a wider `LoadCargo`
  (`EESEAMoveUnit::Virtual4`); a condition's value kind past the statistics (`EESMCondition::GetPlayerValue`: it
  comes from the scenario files, not checked by a tool); the civilization powers
  (`EECivilizationManager::ApplyUpgradeLevel`: the AoC mod's dll); the selection outline by continent
  (`RTSMap::BuildAreaOutlines`: `AddOutlineEdge` and its caller).
- **Consequences:** none in a base game, by the reasons above; not yet through the gates. `ApplyEffect`,
  `PickSplitUnits` and `UpdateFogOfWar` make one more call each (a virtual call; a test per visible tile): the wave's
  base replay should show the ticks unchanged, and an Art of Conquest replay the texts it now shares. A mod whose area
  effect class affects own units, whose unit has a sight bonus or whose map has space tiles gets Art of Conquest's
  behaviour for them; a mod's airplane class of the airport's unit type has four goal queues, all cleared when it is
  scrambled.
- **Off switch:** none.

### The computer player's unit selection, the town, the continents, the transports and the sea walkers know space

- **Code:** `EECPUnitSelector::AllocateHeldUnits`, `AllocateFavoriteUnits`, `AllocateCounterUnits`,
  `RedistributeDomainCounts` and `SplitByDomain` (`AI Thread/EECPUnitSelector.cpp`; `SplitByDomain` takes Art of
  Conquest's argument list, the space kind's list too, in `ee/EECPUnitSelector.h`),
  `EECPUSFavoriteUnitsScreen::IsFavoriteSpace` (Art of Conquest's function, now in both games:
  `AI Thread/EEAIFunctionObjects.cpp`) and `EEAIGetUnitTypeWeight` (the same: `AI Thread/EEArtificialIntelligence.cpp`;
  only the space block asks it; the role `chosen_in_threes`, `kUnitRoleChosenInThrees` in `include/ee/EEUnitRoles.h`,
  its rules in both games' `EEUnitRoleRule`, `tools/unit_roles.json`), `EETown::UpdateNearWater`,
  `EEAIContinentManager::CreateContinents` and `GetAdjacentAreaID`, `EECPPersonnel::UnloadTransport`,
  `EECPASGSea::TakeRequestedUnits` and `PickSplitUnits`, `EEAIPathGoalModifierSea::CanEnter` and
  `EEAIBPGModifierSea::CanEnter` with `EEAIPathGoalModifierBase::IsPassable` (Art of Conquest's function, now in both
  games: `AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`).
- **The original's behaviour:** Art of Conquest's computer player sorts its candidate classes into a fourth, space,
  list, fills the strategy's space count from it and treats a planets map as an island map when it weighs its
  counters; its town knows whether a space continent is near (`mNearMapEdge`); its continents count the space tiles;
  its area lookup knows the space and surface regions; a transport of the sea or of space unloads at the shore of
  its water body or space region; its sea sub groups split by the wider `GroupUnitsByWaterArea`; its sea walkers ask
  the shared tile test, which reads the unit's own terrain. Empire Earth's texts know none of that.
- **What we do:** the texts are Art of Conquest's in both games. `EEAIGetUnitTypeWeight`'s unit type, the space
  fighter that goes in three times, is the role `chosen_in_threes` (no field answers it; runner-up name
  `weighs_three_in_selection`), asked of the class of that unit type.
- **Why Empire Earth's game is unchanged:** by reading and the medium's data facts (`tools/medium.py`): no unit of
  Empire Earth's dbobjects has a space category, and the class ctor sets the movement domain space only for those,
  so the space list is always empty and every space branch is false; the strategy's `mNumSpace` is made more than 0
  only by Art of Conquest's code (its `EECPCombatStrategy`'s share of the units; in these texts only their space
  branches write it, as 0 or one less, never below 0), so the space count is 0 and nothing of the space blocks runs
  (no draw of the random generator is added: `AllocateCounterUnits`' draws are inside `mNumSpace > 0`, and the lists
  it clears there are cleared again before the land block, as they were); no map of the base game has the
  characteristic PlanetsMap (the entry "A planets map and a space map"); no tile of the base game is of the space
  terrain, so no continent is of the space category (`mNumSpaceTiles` stays 0; `mNearMapEdge` stays false, and no
  base text reads it); `GetAdjacentAreaID` answers as before for the water body and the land mass, the only kinds the
  base game's texts ask (it tests the tile before the kind, a read only); the wider `GetShoreInRegion` (asked for
  the water body it is the narrower one: the entry "The second pass over pairs that differed in more than one way")
  and `GroupUnitsByWaterArea` (whose base body is the narrower one) are reached through these calls in the base game
  as the narrower ones were; `GetContinent(inUnit, ...)` is the continent of the unit's tile, which Empire Earth's
  text named; and `IsPassable` is Empire Earth's `CanEnter` with `EEUnitClass::CanMoveOnTerrain` (the unit's terrain
  mask) in place of the class's table: the mask is the table's bits with bit 14 the forest crossing
  (`EEUnitClassUpgrade::Init`, which alone writes it in Empire Earth's text, and the event attribute 42, which no
  effect of the base game's dbeffects sets: `tools/adopt_facts.py`), and no tile of the base game is of
  terrain type 12 or above (`tools/medium.py`), so for every tile it answers as the table; no unit of Empire Earth
  has the role `chosen_in_threes` (`tools/unit_roles.py`: 0 classes; Art of Conquest's 1), and the space block that
  asks it does not run. 13 pairs became one text;
  Art of Conquest's `AI Thread/EETown.cpp` had nothing else and is gone.
- **Consequences:** none without units of the space categories and maps with space tiles; a sea walker's tile test
  is one call more. A mod's space units are selected, counted and moved as Art of Conquest's are.
- **Off switch:** none needed.

### The random map's space maps and moons in both games

- **Code:** `EERandomMap::Fn284149`, `CreateGrids` and `Fn288426` (`Random Map/EERandomMap.cpp`); `SetDefaults`
  (`Default/Unit10.cpp`) and `CMUGenerateNeutralPositions` (`Default/CMU Map Generator.cpp`).
- **The original's behaviour:** Art of Conquest's generator fills the empty cells of a space map (a disc on Earth and
  Mars maps, else the cells with five land neighbours), sets up a moon ring beside the player and neutral rings, adds
  its moons as neutrals, never paints a resource's terrain on a space tile and takes its own 0x367 unit classes; its
  script defaults are no moons, a moon size and moon resources of 5 and no space map. Empire Earth's texts have none
  of it and take 0x300 unit classes.
- **What we do:** the texts are Art of Conquest's in both games. `Fn288426` bounds the class by the unit class
  table's size (`sizeof(gUnitClassTable)`: 0x300 in Empire Earth's build, 0x367 in Art of Conquest's), as the number
  entries do.
- **Why Empire Earth's game is unchanged:** by reading and the medium's data facts (`tools/medium.py`): no script of
  the base game names IsSpaceMap or NumMoons (Art of Conquest's script defines), so `mIsSpaceMap` stays false and
  `mNumMoons` 0, the values the map's ctor gives and `SetDefaults` gives again, and neither the space fill nor the
  moon loop runs (the moons' draws of the generator are inside it); no base text reads `mHalfMapSize`, the moon
  ring, `mMoonSize` or `mMoonResources`; `CMUGeneratePlayerPositions` and `CMUGenerateNeutralPositions` set a map
  player's `mIsMoon` false for every base map player (true only in the NumMoons loop, which never runs in the base
  game), and `PlaceObjectsNearPlayer` reads it (the entry "The third pass over the pairs, rest2"); the neutral ring's
  center is the same point, now copied; a cell whose low 15 bits are set is the cell that is not free
  (`EERMIsTileFree`); no tile of the base game is of the space terrain; and the table's size is the bound Empire Earth's text named. 5 pairs became one text.
- **Consequences:** none on the base game's maps; a mod's script that names the space words gets Art of Conquest's
  maps.
- **Off switch:** no script that names those words.

### A 3D icon fades in and scrolls by its effect's data; a role hides an unbuilt unit's icon

- **Code:** `EEE3DIcon::Queue`, `DrawPass6` and `Step` (`Graphics Thread/EEE3DIcon.cpp`); the role
  `hides_icon_until_built` (`kUnitRoleHidesIconUntilBuilt`, `include/ee/EEUnitRoles.h`; its rules in both games'
  `EEUnitRoleRule`; `tools/unit_roles.json`); two facts of `tools/adopt_facts.py`.
- **The original's behaviour:** Art of Conquest's icon fades in over its effect's tenth parameter, scrolls its
  texture when the effect's second integer is above 0, draws at the opacity it queued, and is not drawn on its
  market (a unit type) while that is being built. Empire Earth's icon draws at the effect's opacity, unscrolled.
- **What we do:** the texts are Art of Conquest's in both games; the market's unit type is the role
  `hides_icon_until_built` (no field answers it; runner-up name `no_icon_while_unbuilt`).
- **Why Empire Earth's game is unchanged:** data facts, `tools/adopt_facts.py` over Empire Earth's dbgfxeffects: no
  effect of the icon and goal icon kinds (`kEffect3DIcon`, `kEffect3DGoal`: `EEE3DGoal` inherits the three) has
  `mParam10` or `mIntParam2` above 0 (9 of 9), so the opacity `Queue` sets is the effect's `mParam8`, the one Empire
  Earth's `DrawPass6` read, and nothing scrolls; no unit of Empire Earth has the role (`tools/unit_roles.py`: 0 of
  612). Presentation only. 3 pairs became one text; Art of Conquest's `Graphics Thread/EEE3DIcon.cpp` had nothing
  else and is gone.
- **Consequences:** none without a mod's icon effects or the role.
- **Off switch:** no running mod that gives the role or such effects.

### An explorer of any continent is a role

- **Code:** `EEUGExplore::FindNextTile` (`Units/EEUGExplore.cpp`); the role `explores_any_continent`
  (`kUnitRoleExploresAnyContinent`, `include/ee/EEUnitRoles.h`; its rules in both games' `EEUnitRoleRule`;
  `tools/unit_roles.json`).
- **The original's behaviour:** Art of Conquest's explorer looks for unexplored land on a random continent when it
  flies (on a space map: and can move in space) or is its space fighter (a unit type), else on its own continent; its
  search radius is its line of sight with the sight bonus. Empire Earth's asks only whether it flies, and its radius
  is the stat.
- **What we do:** the text is Art of Conquest's in both games; the space fighter's unit type is the role
  `explores_any_continent` (no field answers it: the family space fighter takes in one more unit of Art of
  Conquest's; runner-up name `explores_like_a_flier`).
- **Why Empire Earth's game is unchanged:** the base game has no space map (the entry "A planets map and a space
  map"), no unit of Empire Earth has the role (`tools/unit_roles.py`: 0 of 612), and `mSight` is 0 in the base game
  (only Art of Conquest's code writes it: the entry "A unit's line of sight is Art of Conquest's: the stat with the
  sight bonus"). 1 pair became one text; Art of Conquest's `Units/EEUGExplore.cpp` had nothing else and is gone.
- **Consequences:** none without a mod that gives the role.
- **Off switch:** no running mod that gives the role.

### An event's attributes 42 to 45 in both games

- **Code:** `ApplyEventAttribute` and `EEUnitSetFunctorModifyPathfindingBehavior` (Art of Conquest's class and its
  `Execute`, now in both games: `Scenario Manager/EEEvent.cpp`); a fact of `tools/adopt_facts.py`.
- **The original's behaviour:** Art of Conquest's attribute effects also allow or forbid a terrain type (42: in the
  player's upgrade and through a unit set) and set the regeneration (43), the power (44) and the name (45). Empire
  Earth's answer 9 for them.
- **What we do:** the text is Art of Conquest's in both games; the class's walk bounds the unit type by the unit
  class table's size (Art of Conquest's text: 0x367, its size).
- **Why Empire Earth's game is unchanged:** a data fact, `tools/adopt_facts.py` over Empire Earth's dbeffects: no
  effect of kind 2 (an attribute, `EEEvent::RunEffect`) sets the attribute 42 to 45 (2000 of 2000 rows), so the added
  cases never run. 1 pair became one text.
- **Consequences:** none without a mod's effects of those attributes.
- **Off switch:** no running mod with such effects.

### A marked function of the game: a mod's native module may override it

- **Code:** the mark `EE_OVERRIDABLE(simulation|ai|presentation)` and the tables (`include/ee/EEModOverride.h`, a
  new header); the build step `tools/override_entry.py`, run by `tools/clang_build.py` (`compile_to`) and
  `tools/xbuild.py` for a unit that holds a mark, by `tools/build.py` and `tools/xbuild.py` at the link (the exe's
  table of its slots, `<exe dir>/lib/overridable.json`, every `F$base` exported: `tools/game_exports.py`) and by
  `tools/build.py --native-mod` (the module's table); the loader in `Mods/EEModNative.cpp` (the slots set after a
  module's `EEModMain`, given back by `EEModDropRegistrations`, the overridden simulation and ai names in
  `EEModManager::GetModsChecksum`). TEST ONLY: four marked probe functions and `EETestFixtureOverrideProbe` in
  `Empire Earth/EETestFixture.cpp`, the module `tests/override_probe`. No function of the game is marked by this
  entry: the functions of the residue ledger are marked one by one, each with its own entry.
- **The original's behaviour:** a function is called directly, and the optimiser may put its body into a caller of
  its unit.
- **What we do:** a unit that holds a mark compiles in two steps: the front end to unoptimised textual IR, the tool
  over that IR, then the compiler again on the IR with the unit's own switches (the same driver and switches give the
  same code as the one-step compile: phase 4's stage 0, five units, and this unit's 56 unmarked functions of 61 below).
  The tool renames each marked function F to F$base and adds a new F of the same calling convention and attributes
  whose one instruction is a musttail call through F$slot, a writable variable that starts as F$base's address; every
  reference to F (a call, a virtual table's entry, an address taken) is the new F's. The mark is the only list:
  nothing names a marked function anywhere else, and nothing knows a mod. A module overrides F by defining a function
  of F's decorated name and signature; its build finds such definitions in its units' IR and writes its table;
  the loader checks it before the module's `EEModMain` runs (a table that counts overrides and holds none, a name
  that is not marked, a name the table holds twice, an override without its `F$next`, a cosmetic mod's function
  that is not presentation: the mod is left out, logged; the module's static initialisers and `DllMain` have run
  at its load) and sets the slots once `EEModMain` succeeded.
- **Several mods, one function (2026-12-05, for Age of AI, which adds to functions Art of Conquest's module
  overrides):** the overrides of one function lie over one another in load order. A module's build gives each of
  its overrides a variable `F$next`, which the loader fills in with what was underneath: the override of the mod
  before it, else `F$base`. The slot holds the last running mod's override; an override that calls `F$next` adds
  to whatever the mods before it made of the function, one that calls neither replaces it. A mod left out has its
  overrides taken out and the ones above them linked to what was underneath. Before this a second mod's override of
  a function was refused and the mod left out. TEST ONLY: the module `tests/override_probe_over`, laid over
  `tests/override_probe` (`tools/harness/gates/modprobe.sh`, the session `override_over`).
- **Why Empire Earth's game is unchanged (a pure addition, by reading and by comparing objects):** a unit without a
  mark compiles with the same command as before: the objects of seven unmarked units (`EEACalamity`, `EETechTree`,
  `EEUnitClass`, `EEModManager`, `EECPBuildManager`, `EEPhysics`, `Empire Earth`) are byte for byte those of the
  one-step compile but for the COFF header's time stamp, which differs between any two compiles. With no mod running
  every slot holds its base, so a marked function computes what it computed; it costs one indirect jump and its body
  is no longer inlined into its callers. The only unit marked here is the TEST ONLY fixture: of its 61 functions 56
  have the same code as before; the others are the four marked probes and `EETestFixtureOverrideProbe`, which called
  them. A marked function's override counts in the mods' checksum only when a module sets it.
- **Consequences:** a native module is not tied to an exe build: no stamp, and nothing checks that the build that loads it
  still has the signatures and class layouts the module was compiled for (a change of one it uses breaks it silently). An
  override of a presentation function must not write saved or simulation state; the game cannot check that. A module
  calls the game's text by its decorated name (`__asm__` labels): Microsoft's names on Windows, Itanium's on Linux and
  macOS (with Mach-O's underscore); a module's build is Windows only so far (`tools/build.py --native-mod`; the POSIX
  build makes the exe's table and exports, untried here: no POSIX sysroot was compiled against). The POSIX module
  build still to come links a module's override definitions `-Wl,-Bsymbolic` (or gives them protected visibility):
  the exe is linked `-rdynamic` and exports F, so without it the module's own references to F bind to the exe's F
  and its table points back at the slot. The four TEST ONLY probes are in every build's table and exports
  (`EETestFixture.cpp` is a unit of every build). A mark counts only in the unit's own `.cpp`: one in an included
  file is not seen and the function gets no slot (the header says so).
- **Off switch:** no running mod whose module defines a marked function.

### Functions opened for override: the residue ledger, marked EE_OVERRIDABLE

A difference of behaviour in C++ is carried by data the same code reads (roles, the medium, numbers), by code the mod
brings (hooks, registered classes, overrides), or by both codes in the exe behind a setting, which is the switch the
game may not have. For each function below no role, medium, number, shape, adopt with a checked reason, registered
class or hook carries Art of Conquest's difference: there Art of Conquest is a later version of the rule, plainly
different code, so the function is opened for a mod's native module to define (the entry above).

Each keeps its base text and its Art of Conquest guard; above its definition stand the line `// DEVIATION (AoC as a
mod): opened for override: ...` and the mark `EE_OVERRIDABLE(kind)`, and its unit includes `ee/EEModOverride.h`. With
no mod running every slot holds the game's own text, so the base game computes what it computed; the Art of Conquest
build compiles its own text, where the mark is not. Each line: the function, its file, its address, its kind, what
Art of Conquest does differently and why no other form carries it. The two marked functions this tree added
(`EETechTreeNode::IsResearchedAtStart` and the wider `EETechTreeNode::ResearchNode`) are not original code and have
no line here.

- `DX7Rasterizer::DrawTerrainMaterial` (`src/Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer
  DrawTerrain.cpp`, EEDX7HR 0x10006789; marked presentation): Art of Conquest draws a material in batches of at most
  0x960 vertices and skips the triangles fully visible with no alpha, reading the visibilities and alphas its terrain
  mesh writes; Empire Earth's locks one buffer for the whole list. Carried with the mesh in Together.terrain (wave 7:
  the mesh's writers carried with Empire Earth's reader crashed the drawing). No general form carries it: the drawing
  is code. (Its guard's earlier NO MARK line said the unit was not built: it is, in the dx7hrtnl module.)
- `EEAIPathGoalModifierSea::GetCost` (`src/Empire Earth/AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, Empire
  Earth.exe 0x412fe7; marked simulation): AoC's GetStepCost (the wider slot, with the parent tile): +6 for a turn; the
  wider margin from Atomic WW1, not WW2, and only when the search is not bounded; a bounded search skips the x2/x3
  blocker and the formation-rank rules; a blocker in the walker's own group counts when it is a naval building with
  air traffic (base: the two carrier unit types). No general form carries it: the cost formula itself changes (a turn
  penalty, tests of the bounded goal and the blocker); the turn penalty alone is a number, the rest is code; the
  parent tile is in AoC's wider slot only.
- `EEAIBPGModifierSea::GetCost` (`src/Empire Earth/AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, Empire Earth.exe
  0x4136b9; marked simulation): Art of Conquest's bounded sea walker prices its step with the space walker's rules
  (`GetStepCost` with its sea argument false, the wider slot with the parent tile): space units, not ships, make a tile
  dear, every turn costs 6 more, the wider margin from Atomic WW1, not WW2, and a formation's narrow-passage test asks
  for space tiles, so every water tile is narrow. No form carries it: the cost formula itself changes (the turn penalty
  alone is a number), path modifiers are not made by a registry, and the parent tile is in Art of Conquest's wider slot
  only.
- `EEAIAStarPathAreaGoal::ClassifyTile` (`src/Empire Earth/AI Thread/EEAIAStarPathAreaGoal.cpp`, Empire Earth.exe
  0x41b627; marked simulation): Art of Conquest classifies a cliff as 3 (base 9), the map edge as 5, space as 4, water
  as land in its non-space mode, and lets space stations stand in space areas by unit type; not carried: new tile
  kinds and their numbering are a rule, and adopt would change base cliffs and edges.
- `EEAIContinentManager::CanGetTo` (`src/Empire Earth/AI Thread/EEAIContinentManager.cpp`, Empire Earth.exe 0x4256be;
  marked simulation): An air unit that cannot move on terrain 0xc does not take the same-continent answer (on a map
  without space it still reaches every tile); a unit of the airport type reaches every tile (base: false off its
  continent); a sea unit's water body as before; AoC adds the planet spaceship, space and planet-ID cases. No general
  form carries it: the reachability rule is rewritten around AoC's domains; no field names the airport's or the space
  case.
- `EECPASeaTargetFilter::Accept` (`src/Empire Earth/AI Thread/EECPASGAirTransport.cpp`, Empire Earth.exe 0x446124;
  marked ai): Art of Conquest's computer player refuses land building foundations as sea targets; not carried: a
  decision of the AI that base makes the other way, no data names it.
- `EECPASGLand::PrunePath` (`src/Empire Earth/AI Thread/EECPASGLand.cpp`, Empire Earth.exe 0x44bdbf; marked ai): Art
  of Conquest's land sub group takes a landing tile only on a land continent that is the path's last one (its
  space-continent skip is the medium's); no form carries it: a changed test of the base's own path pruning, no role,
  number or hook names it, and `EECPASGHelicopter` derives from the class, so a registered class does not either.
- `EECPAttackGroup::PlaceInSubGroup` (`src/Empire Earth/AI Thread/EECPAttackGroup.cpp`, Empire Earth.exe 0x453e10;
  marked ai): Naval buildings, space buildings and the anti-missile battery type are kept out of attack sub groups;
  AoC's switch also makes its spaceship and space-fighter sub groups. No general form carries it: which units join a
  sub group is a test in code; the space sub groups alone would be registered classes.
- `EECPAttackSubGroup::AttackWith` (`src/Empire Earth/AI Thread/EECPAttackSubGroup.cpp`, Empire Earth.exe 0x459ca3;
  marked ai): Art of Conquest's computer player has crusaders convert (35%), flaming archers and capital ships spend
  power on special attacks and Fanaticism units go fanatic as it orders an attack; not carried: civ-power and
  special-attack decisions at the AI's call site; the class is the base of the registered sub groups, not a leaf.
- `EECPAttackSubGroupUnit::ScoreTarget` (`src/Empire Earth/AI Thread/EECPAttackSubGroupUnit.cpp`, Empire Earth.exe
  0x461854; marked ai): when the sub group's task and the target are both of a kind-4 technology, Art of Conquest stores
  the tripled score in the float score before the alliance factor weighs it, where the base keeps it unrounded (the x87
  stack): the two retail compiles round differently. No form carries it: no data holds a rounding, adopt would change
  the base's scores in their last bits, and the entry class has derived classes (no registered class).
- `EECPBuildManager::Load` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x467d18; marked ai):
  The saved town centre tile is read into mTownCenterTile (base reads it and throws it away), and a save older than
  0xea has no fifteenth epoch's queue; base saves load into a different AI state. No general form carries it: what a
  load restores is code; the member is in both games (shape) but base discards the value.
- `EECPBuildManager::Update` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x468540; marked
  ai): A queued build whose technology is obsolete is dropped (base cycles it back to the end); the site tiles are
  collected for space (category 4) as well as water. No general form carries it: a rule of the computer player's build
  queue; no data field asks for it.
- `EECPBuildManager::CanBuildAt` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x4686e0; marked
  ai): Under the Pathfinding civilization power, with the asker's tile given (two more arguments), the continent test
  becomes connectivity; space docks and turrets are site classes; the AA15 missile tower, the robotic farm and planet
  maps join the base tests. No general form carries it: civilization powers are AoC's own code (its dll); the
  signature is wider in AoC (inX, inY).
- `EECPBuildManager::StartBuilding` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x46580a;
  marked ai): with no free builder Art of Conquest also counts as done a queued airport while the player has one
  (`GetCount(0x42)`), a dock or navy yard on a waterless map, a space dock while it has one, the robotic farm and the
  priest tower, and finds a farm's foundation by the request's own type. No form carries it: which requests the computer
  player drops is its own rule, and the airport and waterless-map cases reach base units on base maps (the farm part
  alone would be a role).
- `EECPCivilizationManager::CheckBuildingCounts` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire
  Earth.exe 0x46cd18; marked ai): Art of Conquest skips a building whose tech node is not available and counts the
  units of the building's own type where the base always counts type 0x2a (the farm key, the space dock and turret by
  the map, are the medium's and a role's); no form carries it: the computer player's own counting rule, which no data
  holds.
- `EECPCivilizationManager::GetTransportClass` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire
  Earth.exe 0x46d327; marked ai): in the Atomic Modern epoch Art of Conquest takes sea (0x71) before air (0x178),
  where the base falls through to the Digital case (air first); in the Digital and Nano epochs its air transport is
  class 3, not 0x178 (the Space epoch is the medium's); no form carries it: the class numbers are written in the code
  by epoch, no table holds them. Its `inSpace` parameter is Art of Conquest's slot only: the base's two-parameter
  signature is the one marked.
- `EECPCivilizationManager::FillGarrison` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire Earth.exe
  0x46ca7e; marked ai): on a planets map Art of Conquest's computer player fills a town centre's garrison as on an
  island map (it hires citizens), and it takes idle citizens whose continent is connected for citizens (`AreConnected`)
  where the base asks the same continent. No form carries it: the planets bit is a map characteristic a script may set
  (the adopt the wave 4 review refused), and `AreConnected` has a body in Art of Conquest's tree only (the connectivity
  half alone would be adopt (b): only Art of Conquest's `NumberContinentChains` writes the chains).
- `EECPDefenseCommander::Retaliate` (`src/Empire Earth/AI Thread/EECPDefenseCommander.cpp`, Empire Earth.exe 0x47562c;
  marked ai): with Bundeswehr the computer player's citizens stop and queue the power's technology before retaliating;
  not carried: research_queued is a notification, the decision is the AI's.
- `EECPDefenseCommander::Update` (`src/Empire Earth/AI Thread/EECPDefenseCommander.cpp`, Empire Earth.exe 0x476428;
  marked ai): the defence update also runs Art of Conquest's CheckSpace and CheckSpecials; not carried: player_tick is
  not the defence commander's moment, no hook sits in this update.
- `EECPDefenseCommander::CheckNaval` (`src/Empire Earth/AI Thread/EECPDefenseCommander.cpp`, Empire Earth.exe
  0x4779fa; marked ai): from Atomic WW2 the computer player keeps carrier fighters to the behaviour's count,
  requesting a fighter type by epoch; not carried: a numbers table would give the types, not the added routine.
- `EECPPersonnel::AddNewUnit` (`src/Empire Earth/AI Thread/EECPPersonnel.cpp`, Empire Earth.exe 0x483c59; marked ai): a
  new unit that is not drafted is sent, when it is a naval or space building, to a spot near a dock, and when it is the
  anti-missile battery, to a spot near a town centre (`FindSpotNearDock`, `FindSpotNearTownCenter`: members only Art of
  Conquest has). Not carried: by the owner's ruling (plan section 51) the exe holds no do-nothing callee, so the caller
  is opened.
- `EECPResearchManager::ResearchCheapest` (`src/Empire Earth/AI Thread/EECPResearchManager.cpp`, Empire Earth.exe
  0x4860d6; marked ai): Art of Conquest queues a research only when the build manager finds a site for its unit class,
  skips docks and navy yards on a waterless map and the Robotic Farm; no form carries it: new tests in the computer
  player's choice, which no data holds.
- `EECPResourceManager::AssignGatherers` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48a554; marked ai): A gatherer is stranded only when its continent connects to the town's but not to the far site
  (base: on another continent than the town's, or always when that is 0); planet maps count as island maps. The limit
  read from the player's mMiningLimit is the world table's value 22 in the base game (EEPlayer::Reset), so that part
  is no change. No general form carries it: the stranded test is code (connectivity by the citizens' passability).
- `EECPUnitManager::RequestUnits` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x48fb70; marked
  ai): Art of Conquest requests a missing producer that is not a land building as a unit (the base queues it as a
  building), and takes an existing naval or space producer with air traffic only when an upgradable one is found
  (planets maps are the medium's); no form carries it: the computer player's own rule for base docks too.
- `EECPUnitManager::StartProduction` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x49014f;
  marked ai): Art of Conquest keeps only producers with cargo room when they are not land buildings, base docks
  included; no form carries it: a new filter of the computer player's, which no data holds.
- `EECPUnitSelector::AllocateSpecialUnits` (`src/Empire Earth/AI Thread/EECPUnitSelector.cpp`, Empire Earth.exe
  0x49400d; marked ai): With at least four land units, an air unit, not a planets map, the Paratroopers power and its
  plane available, the computer player picks a paratrooper plane half the time (the generator is drawn only once the
  power is held, so a base game is unchanged). No general form carries it: civilization powers are AoC's own code.
- `EECPUnitSelector::ComputeDomainShares` (`src/Empire Earth/AI Thread/EECPUnitSelector.cpp`, Empire Earth.exe
  0x495033; marked ai): AoC adds a space share first (space epoch, space maps); the air share is not computed on a
  planets map's attack away from home and is capped to what remains; the sea share comes from GetDomainShare, whose
  ratio with no target sea strength is the own sea-unit count (base: that +2) and whose ratio test is >= 1 (base: >
  1). No general form carries it: the share formula itself changes.
- `EEComputerPlayer::ChooseFavoriteSeaType` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe
  0x4305bd; marked ai): Art of Conquest records the new sea favourite in the favourites' history where the base
  records the land favourite; no form carries it: one member for another in the computer player's saved history.
- `EEComputerPlayer::GetObjectsToGroup` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x4312e3;
  marked ai): on an island (or planets) map Art of Conquest takes every resource, not only those on another continent,
  and elsewhere also those on a continent connected for citizens; no form carries it: the computer player's own region
  rule.
- `EEComputerPlayer::RepairPointers` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43d8ed;
  marked ai): retail Art of Conquest's bug kept: when no space favourite is found after a load it writes 730 into the
  sea favourite, which in a base game (no space unit) overwrites every computer player's sea favourite (its cliff test
  asking `CanMoveOnTerrain` is the unit's own terrain, already carried); no form carries it: a retail bug kept for
  tick identity, which no data holds.
- `EEPathManager::RequestUnitPath` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a1aff; marked
  simulation): a unit of terrain 0xc paths as type 0x10, the land test asks CanMoveOnTerrain, and a new last argument
  skips the short search with 7 or more waypoints (Art of Conquest's callers pass it for base units); not carried:
  shape could add the argument, not the rule.
- `EEACalamity::Cast` (`src/Empire Earth/Actions/EEACalamity.cpp`, Empire Earth.exe 0x401b59; marked simulation): for
  `kTechConquistadorsSpell` Art of Conquest casts at the caster's tile with no cursor pick and no cursor order; no
  form carries it: a tech id written in the code changes the cast message's target, no data says a calamity is cast on
  oneself.
- `EEAMiniMap::SendGroup` (`src/Empire Earth/Actions/EEAMiniMap.cpp`, Empire Earth.exe 0x403542; marked simulation): A
  group all of whose units are buildings gets the mini map's rally goal when its kind flags have the building bit
  (base: equal to the building kind), so groups with towers (military bits too) get it. No general form carries it: a
  test in code on the kind bits; it sends a rally message, so it is simulation.
- `EEAMouseClick::Execute` (`src/Empire Earth/Actions/EEAMouseClick.cpp`, Empire Earth.exe 0x403cf1; marked
  simulation, it sends the order): a right click tests the building flag, keeps towers and the missile base from
  gathering enemy resources, accepts protected disabled targets, limits drop-off at docks and navy yards and loads
  space transports; not carried: rules of the order, the air base test is already a role.
- `EEAScroll::Virtual4` (`src/Empire Earth/Actions/EEAScroll.cpp`, Empire Earth.exe 0x4050fc; marked presentation):
  edge scrolling accelerates to the setting's speed in static velocities; not carried: the scroll feel is not on the
  front-end fix list (an unmodded player would notice), no data holds it.
- `EEAScroll::Update` (`src/Empire Earth/Actions/EEAScroll.cpp`, Empire Earth.exe 0x4051a0; marked presentation): the
  posted step is the real elapsed time and the velocities reset on a stop; not carried: as Virtual4.
- `EEScrollEdges` (`src/Empire Earth/Actions/EEAScroll.cpp`, ours: the edges' scroll at each frame; marked
  presentation): Art of Conquest's is its accelerating scroll (`Virtual4`'s step) for the frame's seconds, counted in
  its 10 ms poll's periods as `Virtual4`'s step was, by the edges its `Update` found, and resets the velocities on a
  stop. Without it the mod's edges scrolled from the
  interface's thread once a 10 ms poll, between the frames, and the view moved in steps while the arrow keys' did
  not; not carried: as Virtual4.
- `EEAScroll::EEAScroll` (`src/Empire Earth/Actions/EEAScroll.cpp`, Empire Earth.exe 0x40509d; marked presentation): Art
  of Conquest's edge-scroll action polls every 10 ms (base 25 ms), the step its accelerating scroll (`Virtual4`,
  `Update`, above) is made for; presentation: the text writes the action alone. Not carried: the scroll feel is not on
  the front-end fix list, and no table holds the poll.
- `EEFireFunctor::Infect` (`src/Empire Earth/Calamities/EEFireFunctor.cpp`, Empire Earth.exe 0x4af994; marked
  simulation): Art of Conquest creates the burning effect only when the unit has none and keeps its handle in the
  unit's `mFireEffect` (it reads the complex unit without the base's null test); the damage is as before; no form
  carries it: a changed rule of the fire calamity, which no data holds (simulation: the text deals damage and writes
  the unit).
- `EEFireFunctor::Cure` (`src/Empire Earth/Calamities/EEFireFunctor.cpp`, Empire Earth.exe 0x4afa3a; marked
  simulation): Art of Conquest ends the unit's stored fire effect (a damaged effect finished, another destroyed) and
  clears `mFireEffect`; the base leaves the effect running; no form carries it: a new step of the cure, which no data
  holds (simulation: the text writes the unit's deletable flag and member).
- `EECampaignProgress::RestoreCivilization` (`src/Empire Earth/Campaign/EECampaignProgress.cpp`, Empire Earth.exe
  0x675f8a; marked simulation): Art of Conquest returns before loading the progress for a built-in campaign, the base
  game's own campaigns included; no form carries it: a changed rule of the campaign's civilization, which no data
  holds.
- `EEAECloaking::Covers` (`src/Empire Earth/Civilization Builder/EEAECloaking.cpp`, Empire Earth.exe 0x6648a8; marked
  simulation): Covers no longer asks that the unit is built, leaves out units whose technology is a kind-4 node,
  covers everything at radius 0 and asks IsWithin with the unit (one continent). No general form carries it: which
  units an area effect covers is code; the radius-0 rule was a proposed data pattern, never built.
- `EEAECloaking::RemovedFrom` (`src/Empire Earth/Civilization Builder/EEAECloaking.cpp`, Empire Earth.exe 0x663565;
  marked simulation): Under the Camouflage power an idle, uncamouflaged unit of the power's set (or one with mU32C
  running) stays cloaked; the cloakability is restored on every part of the unit (SetCloakableChain; base: the unit
  alone). No general form carries it: civilization powers are AoC's own code.
- `EEAreaEffectTemplate::IsWithin` (`src/Empire Earth/Civilization Builder/EEAreaEffectTemplate.cpp`, Empire Earth.exe
  0x664be9; marked simulation): Radius 0 is always within; an effect whose unit set is not 4 stops at the continent's
  edge (a space dock or turret carried by a unit passes on its owner's planet); AoC's signature takes the unit. No
  general form carries it: the area test is code; the signature is wider in AoC.
- `EEMBuildUnit::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b3d85; marked
  simulation): while a capitol stands Art of Conquest refuses only the capitol type, base every type the Citizen node
  holds; not carried: adopt (a) would need a data fact that the node holds the capitol alone, not evaluated.
- `EEMCastCalamity::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b455d; marked
  simulation): calamity class 0x12 gives each split caster a copy of one goal, all-cast powers go to every able
  caster, teleport passes its target, the capitol and the Conquistadors' spell pre-cast; not carried: rules of the
  cast, partly keyed on a class and a technology.
- `EEMClearAirportCommands::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b5518;
  marked simulation): airports clear queue 4, naval and space buildings with air traffic reopen and clear their queue
  by category, navy yards clear queues 0 and 2; not carried: a category rule in place of the base's air base role, and
  a navy yard branch that changes base navy yards.
- `EEMImmediateCargoUnload::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b77fa;
  marked simulation): an immediate unload from a disabled transport is refused; not carried: adopt (b) fails, base
  code disables units (teleport, time warp, scenario effects).
- `EEMResearchTechnology::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4bbe02; marked
  simulation): the Bundeswehr power's technology interrupts unit production and is queued first; not carried: a civ
  power's rule inside the message, research_queued only notifies.
- `EEMSetAirportCommand::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4bd8c9; marked
  simulation): command 15 clears every queue and fills queue 4 too, command 20 moves queue 4; not carried: a base
  airport's queues change.
- `EEMSetRallyGoal::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4be00d; marked
  simulation): an airport's rally clears every queue and fills queue 4, a navy yard's clears and fills queues 1, 0, 2;
  not carried: base airports and navy yards change.
- `EEAmbientSoundManager::UpdateAnimals` (`src/Empire Earth/Empire Earth/EEAmbientSoundManager.cpp`, Empire Earth.exe
  0x51af47; marked presentation): the day/night animal call is no longer played here; not carried: the order of the
  ambient manager's own draws, no data holds it.
- `EEAmbientSoundManager::UpdateTerrain` (`src/Empire Earth/Empire Earth/EEAmbientSoundManager.cpp`, Empire Earth.exe
  0x51b856; marked presentation): the space sounds are added by the visible space share and the animal call plays here
  without them; not carried: new ambient logic.
- `EEGameState::Create` (`src/Empire Earth/Empire Earth/EEGameState.cpp`, Empire Earth.exe 0x52599b; marked
  simulation): Civilization points are set from world table 0x4c only for load type 0 (base: every type but 3, so also
  1, 2 and 4); load type 5 becomes 3 (AoC's own type). No general form carries it: a rule of the game's set-up per
  load type; no data carries it.
- `EEUnitSet::Contains` (`src/Empire Earth/Empire Earth/EEUnitSet.cpp`, Empire Earth.exe 0x52bfa4; marked simulation):
  Art of Conquest's empty set (every unit type) must also have no included set, so a set with no family, no unit type
  and an included set holds only the included set's types (base: every type). No form carries it: Empire Earth's unit
  set table has such a set, so the base answer would change (adopt (a) fails), and the rule is the code's, not a row's.
- `EELoadNetworkSettings` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`, Empire Earth.exe 0x534a18; marked
  presentation): The three campaign checksums of string resources 0x32..0x34 go into AoC's own campaign globals
  (Roman, Pacific, Asian); 0x35 (the base game's Future) is not read. No general form carries it: the built-in
  campaign list is per game; no data form names a game's built-in campaigns. WinMain now calls it after
  EEShowSinglePlayerScreen (was before), where the mods start (EEModAddDataDirectories), so that the slot holds a mod's
  override when it runs; the checksums are read only later, by EECampaignFormManager::GetBuiltInCampaign from the
  campaign menus, and nothing EEShowSinglePlayerScreen does reads them, so the order changes nothing else. One thing
  the order does change: it now reads the strings 0x32..0x37 after the mods' Strings files are loaded, so a mod (a
  cosmetic one too) that gives those ids a new text changes the campaign checksums, which before no mod could; with
  no mod the strings are the install's, as before. Only EECampaignFormManager reads the checksums.
- `EEE2DImpact::SetUp` (`src/Empire Earth/Graphics Thread/EEE2DImpact.cpp`, Empire Earth.exe 0x4da522; marked
  simulation, writes the impact's saved state): the tag point is picked after the media load and places the impact;
  not carried: EEE2DImpactBlood and EEE2DMuzzleFlash derive from the class, so no registered class replaces it.
- `EEE2DImpact::PickTagPoint` (`src/Empire Earth/Graphics Thread/EEE2DImpact.cpp`, Empire Earth.exe 0x4da7b2; marked
  simulation, mTagIndex and mStart are saved): the tag point is the game time modulo the count and is kept; not
  carried: as SetUp.
- `EEE2DImpact::Step` (`src/Empire Earth/Graphics Thread/EEE2DImpact.cpp`, Empire Earth.exe 0x4da894; marked
  simulation, writes saved frame and time): a looping impact restarts on its kept tag point; not carried: as SetUp.
- `EEE3DFarm::BuildGroundModel` (`src/Empire Earth/Graphics Thread/EEE3DFarm.cpp`, Empire Earth.exe 0x4e4f4a; marked
  simulation): Art of Conquest writes the crop variant of the farm's first drop site's tile into the unit's saved
  `mCloaked` and takes the ground texture by it, for every farm; no form carries it: a variant chosen by the tile in
  code; simulation, as the graphics side writes a saved member the cloak timers read (the effect class is registered,
  but the function is not virtual).
- `EEE3DFarm::BuildCrops` (`src/Empire Earth/Graphics Thread/EEE3DFarm.cpp`, Empire Earth.exe 0x4e5ce1; marked
  presentation): Art of Conquest textures the crops with the variant's crop frame instead of texture 13, for every
  farm; no form carries it: the frame is chosen by the tile in code (the effect class is registered, but the function
  is not virtual).
- `EEE3DTracerBeam::Aim` (`src/Empire Earth/Graphics Thread/EEE3DTracerBeam.cpp`, Empire Earth.exe 0x4f295f; marked
  presentation): Art of Conquest aims from the weapon tag point the beam took at its making and at its own target
  point, not the shooter's current tag point and the target's default point, and grows and shrinks the beam over its
  age by the effect's parameters 5 and 6; no form carries it: a non-virtual member of the beam, its own drawing rule.
- `EEE3DTracerBeam::Step` (`src/Empire Earth/Graphics Thread/EEE3DTracerBeam.cpp`, Empire Earth.exe 0x4f347d; marked
  simulation): Art of Conquest scrolls a beam shorter than 1 as if it were 1 long, and a timed beam places its linked
  impact effect once its age passes the effect's parameter 7 and calls its target class's `UnitDamaged` as its age
  passes parameter 5. Marked simulation, not presentation: `UnitDamaged` rocks a moving space unit by draws of the
  game's generator (`gPhysics->mRandom`) and writes its `mRoll`. No form carries it: Step is a virtual of a leaf class,
  but a beam between two units is made by `CreateEffectBetweenUnits`' switch, not a registry, so a registered class
  would not reach it.
- `EEE3DTracers::EEE3DTracers` (`src/Empire Earth/Graphics Thread/EEE3DTracers.cpp`, Empire Earth.exe 0x4f35a8; marked
  presentation): the ledger's `EEE3DTracers::EEE3DTracers` (plan section 29; the first census read its name as
  `EEE3DTracers`): Art of Conquest's tracer is made on its target unit (`EEEffect3D(inTo, ...)`; base: on no unit) and
  ends at a point of the target's attack points picked by the game time (`PickPoint`; base: the default point);
  presentation: the text writes the effect alone (the reference it takes on the target is every unit effect's) and draws
  no generator. No form carries it: a constructor, and `EEE3DShells` derives from the class (no registered class).
- `GetEffectRandomLong` (`src/Empire Earth/Graphics Thread/EEEffect.cpp`, Empire Earth.exe 0x4f8c62; marked
  presentation): the effects' random range is max - min, clamped (one draw, as base); not carried: a free function of
  the effect generator.
- `EEGraphicalGoalManager::Rebuild` (`src/Empire Earth/Graphics Thread/EEGraphicalGoalManager.cpp`, Empire Earth.exe
  0x4fcdf9; marked presentation): Art of Conquest shows a special building's rally queue 4 as a goal flag before the
  late epochs and adds a seventh flag kind for it after; no form carries it: the marker rules are code, no data holds
  them.
- `EEROTerrain::RenderScene` (`src/Empire Earth/Graphics Thread/EEROTerrain.cpp`, Empire Earth.exe 0x508390; marked
  presentation): The terrain mesh is drawn after the sky with its render state set again (base: before the sky); on a
  space map the sky is the outer and inner star models. No general form carries it: the order of the drawing is code.
- `UpdateCloudLayer` (`src/Empire Earth/Graphics Thread/EEROTerrain.cpp`, Empire Earth.exe 0x508a49; marked
  presentation): Art of Conquest divides the cloud texture's size by the repeat (4000) where the base multiplies by its
  reciprocal, which differs in the last bit, and no longer sets the cloud polygons' indices again each frame (the
  indices it set at creation). No form carries it: a float formula of the drawing, and adopt is no pure rewrite (the
  coordinates differ in their last bit).
- `EEROUnits::DrawUnitModel` (`src/Empire Earth/Graphics Thread/EEROUnits.cpp`, Empire Earth.exe 0x50b4ac; marked
  presentation): sub-model materials take the frame textures, the model opacity is set each draw (full for a gone or
  1-hit-point robotic farm); not carried: drawing code, the farm alone could be a role.
- `EERenderObject::GetUnitOpacity` (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`, Empire Earth.exe 0x5044d7;
  marked presentation): Art of Conquest computes a cloakable, cloaked unit's opacity even when a see-through mode made
  it translucent (`Fn23CEE2`: the rotting or cloak fade), where the base keeps the see-through opacity; its text has no
  unit_opacity announcement; presentation: the text writes only the opacity it returns. Not carried: unit_opacity
  answers after the buildings' near-plane fade, which works on the opacity Art of Conquest's rule sets, so a handler
  would have to repeat the game's fade.
- `EEMap::CreateMap` (`src/Empire Earth/Map/EEMap.cpp`, Empire Earth.exe 0x5119db; marked simulation): Art of Conquest
  gives every tile of a new map the base terrain's terrain type from the terrain table, where the base sets only its
  texture; no form carries it: a new step of the map's making for base maps too.
- `EEAirTrafficControl::IsLandingDone` (`src/Empire Earth/Physics Thread/EEAirTrafficControl.cpp`, Empire Earth.exe
  0x54352e; marked simulation): a landing is done when the plane has a container; not carried: base planes land
  differently.
- `EEPMAirplane::Step2` (`src/Empire Earth/Physics Thread/EEPMAirplane.cpp`, Empire Earth.exe 0x54b540; marked
  simulation): a crashing plane whose class has a shell hole effect also places an impact decal where it hits the
  ground, base planes included (the space landing and tiles are the medium's); no form carries it: a new step of the
  crash; simulation, as the text moves the plane and sets its speed.
- `EEPhysicsModel::TurnTowardAngle` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x548266;
  marked simulation): Art of Conquest's braking case keeps at least one step's change while turning toward the delta
  and snaps to zero within `kPMEdgeOffset`; no form carries it: a formula of the physics, for every unit.
- `EEPhysicsModel::YawMode` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x54880e; marked
  simulation): Art of Conquest picks the yaw mode by another formula, with early answers (4 for a rate against the
  angle, 2 at rest); no form carries it: a formula of the physics, for every unit.
- `EEPlayer::AddUnit` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x5549d1; marked simulation):
  availability is read before the research, and the first capitol allows the Town Center or the Settlement by
  obsolescence; not carried: a town-technology rule that base never had.
- `EEPlayer::RepairPointers` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55a091; marked simulation):
  on a load the Town Center or the Settlement follow the capitol count by obsolescence (the four air traffic controls
  and the pointer lists are shape); not carried: the town rule.
- `EEPlayer::SelectUnit` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55b2e2; marked simulation, the
  text sets the selection the messages act on): the selection sound plays for own units only; not carried: not on the
  front-end fix list, and the function is the selection's rule.
- `EEPlayer::UnitTaken` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55c397; marked simulation): the
  population limit bonus stays, the last vital building disables camouflage, teleporters are counted, the Town Center
  is disallowed by obsolescence; not carried: rules of leaving; Art of Conquest's text has no unit_removed
  announcement or property drop.
- `EEPlayer::Reset` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x557182; marked simulation): Art of
  Conquest's Reset ends by loading its player effects (`LoadPlayerEffects`, a member only Art of Conquest has a body
  for), makes four air traffic controls (base two), sets `mHackUnitClass` to 0x367 (base 0x300), and starts
  `mJITManufacturing`, `mResourceTrade` and `mNumVitalBuildings`. Not carried: the air traffic count is a layout the two
  builds still differ by, and by the owner's ruling (plan section 51) the exe holds no do-nothing callee, so the caller
  is opened.
- `EERandomMap::PaintTiles` (`src/Empire Earth/Random Map/EERandomMap.cpp`, Empire Earth.exe 0x66eb76; marked
  simulation): The fractal value is an integer 0..99 (base: a float 0..1, so the terrain regions are compared in other
  units); a cliff tile adds a band of 1000..1300, a Mars map 100, a planets map its own band; space tiles are skipped.
  No general form carries it: the painting rule and the unit of the region bounds are code.
- `EERandomMap::Generate` (`src/Empire Earth/Random Map/EERandomMap.cpp`, Empire Earth.exe 0x66b434; marked simulation):
  Art of Conquest moves the loading bar on only after a step succeeds (base: before the step's error test), numbers a
  planets map's terrain bands and draws their offset from the map's generator, and sets `gUsingCarbon` on a Mars map.
  Marked simulation: the text writes `gUsingCarbon` and the map's data and draws the map's random integers. Not carried:
  the planets and Mars bits are map characteristics a script may set (the adopt the wave 4 review refused for the
  planets bit), and the loading bar's order is no pure rewrite (on a failed step the bar does not move).
- `Unit11_1581c` (`src/Empire Earth/Random Map/Random Map Generators/Default/Unit11.cpp`, EEDEFAULT.dll 0x100136a3;
  marked simulation, retail-AoC bug kept): Art of Conquest's generator tests the centre tile again, so the border test
  is always false; not carried: kept for identity with retail Art of Conquest's maps.
- `EESEADeleteUnit::Virtual4` (`src/Empire Earth/Scenario Editor Actions/EESEADeleteUnit.cpp`, Empire Earth.exe
  0x596990; marked simulation): Art of Conquest's editor skips selected units at the tile -10000 (carried in another);
  no form carries it: a new test of the editor's delete (simulation: it deletes the scenario's units).
- `ConvertEventUnits` (`src/Empire Earth/Scenario Manager/EEEvent.cpp`, Empire Earth.exe 0x5ba59d; marked simulation):
  a unit argument lets a kind-3 technology replace only that unit of the effect's set (with a research delay on the
  target node), and technologies 0x413 and 0x138d reset the new unit's behaviour; not carried: a scenario rule keyed
  on named technologies.
- `EESMEffect::BuildObject` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Art of Conquest's text 0x5bb82f, its
  tree; marked simulation): the trigger objects' family numbers are Art of Conquest's (15 epochs, its families to
  0x4b, its AI kinds to 0x74; Empire Earth's 14, 0x47, 0x70), which its scenarios hold. No general form carries it: no
  count of the data gives Empire Earth's numbering (57 family slots for its 55 family rows). Comes with the other
  three of its numbering (module.build's Together.families).
- `EESMEffect::CreateAIMilitaryGroup` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Art of Conquest's text
  0x5bbba1, its tree; marked simulation): the trigger objects' family numbers are Art of Conquest's (15 epochs, its
  families to 0x4b, its AI kinds to 0x74; Empire Earth's 14, 0x47, 0x70), which its scenarios hold. No general form
  carries it: no count of the data gives Empire Earth's numbering (57 family slots for its 55 family rows). Comes with
  the other three of its numbering (module.build's Together.families).
- `EESMEffect::ChangeAttribute` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Empire Earth.exe 0x5b1b4c; marked
  simulation): for a class attribute Art of Conquest passes the effect's percent flag where the base passes false, so
  a base scenario with the flag set changes by a percentage; no form carries it: one argument of the effect's own
  rule.
- `EESMEffect::Execute` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Empire Earth.exe 0x5ad29b; marked
  simulation): an effect at an object's location takes the object's first living unit (base: its first unit), dialogue
  and chat effects expand their message's tokens (`ExpandTokens`, in both games, called only by Art of Conquest's text),
  a random calamity is drawn from 1 to 0x21 (base 1 to 0x16), and a researched technology goes through the wider
  `Research`. No form carries it: rules of the scenario effects that reach base scenarios (the calamity draw's range
  alone would be a number).
- `EEModifyUnitAttribute` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Empire Earth.exe 0x5b80ff; marked
  simulation): The scenario effect record keeps the amount as given and the real percent flag (base: the computed
  amount and false). No general form carries it: what the record keeps is code.
- `EEScenarioManager::MoveObjectDown` (`src/Empire Earth/Scenario Manager/EEScenarioManager.cpp`, Empire Earth.exe
  0x5a0b2e; marked simulation, retail-AoC bug kept): the last condition is not renumbered; not carried: kept for
  identity with retail Art of Conquest.
- `EETechTreeNode::ResearchNode()` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, Empire Earth.exe 0x5bf335; marked
  simulation): AoC's narrower ResearchNode only calls its wider one for no unit; the rule (kind 3 researchable again
  and again, the research delay) is in the wider one. No general form carries it: the research rule is code; the base
  callers of the narrower slot (EETechTreeEpoch) reach only this one.
- `EEUIECSSESelectDifficultyLevel::ProcessEvent` (`src/Empire Earth/UI Events/EEUIECampaignSelectScreenEvents.cpp`,
  Empire Earth.exe 0x5c1e9b; marked simulation): Art of Conquest no longer keeps the game options as the last ones
  used when the campaign difficulty is picked; no form carries it: a step removed from the screen's handler;
  simulation, as the text sets the game's difficulty, which the simulation reads.
- `ShowGraphics` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`, Empire Earth.exe 0x5c84cc; marked
  presentation): The graphics settings form's battlefield ambients check box is set from the settings (the base form
  has no such control). No general form carries it: the form's controls are AoC's form data, but the code that fills
  them is code.
- `GetGraphicsQuality` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`, Empire Earth.exe 0x5c7338; marked
  presentation): Art of Conquest's graphics quality presets include the battlefield ambients check box (control 110,
  `kQualityCheck110`), which the base form has not (`ShowGraphics`, above); presentation: the text reads controls alone.
  No form carries it: the form's controls are the mod's form data, the code that matches them is code.
- `ApplySettings` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`, Empire Earth.exe 0x5c76a2; marked
  presentation): Art of Conquest keeps the battlefield ambients check box in the preferences
  (`mDisplayBattlefieldAmbients`); presentation: it writes the preferences, nothing a game saves or the simulation
  reads. Not carried: the preferences are read before any mod starts (plan section 30), and the code that stores the
  controls is code.
- `IsSelectableAircraft` (`src/Empire Earth/UI Events/EEUIEHotKeyEvents.cpp`, Empire Earth.exe 0x5d9298; marked
  presentation): the aircraft hot keys skip a plane that is neither on the map nor in a container (`mTileX != -10000 ||
  mContainer`), base planes included, and kinds 4 and 5 select Art of Conquest's space and planetary fighters;
  presentation: the test writes nothing (the hot key's selection goes as the player's input). Not carried: the map test
  is a rule on base aircraft; the two kinds alone would be roles.
- `EEActiveGroup::LayOutFormation` (`src/Empire Earth/Units/EEActiveGroup.cpp`, Empire Earth.exe 0x5db641; marked
  simulation): Airport goals go through SetSquadronGoals / QueueSquadronGoals; navy yards get a branch of their own
  (goal queues 0 and 2, the airport-open action); paratrooper bombers unload; space carriers and planet spaceships
  join the air cases. The non-queued carrier branch is the base game's own, reordered. No general form carries it: how
  a group hands out goals is code.
- `EEActiveGroup::Plan` (`src/Empire Earth/Units/EEActiveGroup.cpp`, Empire Earth.exe 0x5dd463; marked simulation):
  Airport squadrons through SetSquadronGoals; healing starts with kActionTurnToFaceHealee (base: kActionHealUnit);
  conversion asks EECanConvert and leaves crusaders to attack unless the goal converts; the group's special-attack
  flag goes to its units; space categories join. No general form carries it: how a group plans orders is code.
- `EEComplexUnit::RepairPointers` (`src/Empire Earth/Units/EEComplexDoppelganger.cpp`, Empire Earth.exe 0x5e6024;
  marked simulation): on a load, research of an invalid unit class is kept and dying units are not set idle
  (production entries are shape); not carried: load rules.
- `EEComplexUnit::CopyFrom` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5e979b; marked
  simulation): Art of Conquest copies the position and orientation only between classes of one tile size, guards the
  power fraction against a zero maximum, copies the cloakable flag under the camouflage power and runs
  `UpdateCamouflage` on every copy (its own members are shape's); no form carries it: changed rules of a unit's
  replacement, for base units.
- `EEComplexUnit::KillCargo` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5eb000; marked
  simulation): Art of Conquest reads the swap kind of the container, not of each cargo unit, and records no statistics
  for swap kinds 5 to 8; no form carries it: a changed rule of the base's own cargo deaths.
- `EEComplexUnit::CanReachUnit` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ecad0; marked
  simulation): Art of Conquest asks `CanGetToUnit` for the target and, when the continent flags say no,
  `AreConnectedForUnit` with the target's own passability; no form carries it: a changed reach rule, for base units.
- `EEComplexUnit::ResetEEComplexUnit` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ecd26; marked
  simulation): Art of Conquest starts every unit at animation 7 where the base starts it at 0 (its own members are
  reset in both); no form carries it: a number written in the code, which no data holds.
- `EEComplexUnit::Kill` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ed43f; marked simulation):
  Art of Conquest's death removes an air base's airport and every other air-traffic unit's cargo weight (the base:
  airplanes and the Airport only), records statistics for swap kinds 5 to 8 also when not killed, updates the enemies'
  free unit power for unit set 0x92, pays the insurance power, makes the remains unit and clears the tint and fire
  effect; its text has no `unit_killed` announcement; no form carries it: changed death rules for base units (the
  civilization powers are the native module's, the rest is the base's own rule).
- `EEComplexUnit::FleeAfterCalamity` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5edf00; marked
  simulation): a unit without a flee target walks to a random point ahead instead of going idle; no form carries it: a
  new rule for base calamity victims, drawing the simulation's random generator.
- `EEComplexUnit::StartAction` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5efcf0; marked
  simulation): Art of Conquest updates the camouflage timers before the action changes, also while a saved game, a
  scenario or a campaign populates the world, where the game announces no hook; carried by the module's own text
  (`src/Art of Conquest/Mod/EEAoCCivPowers.cpp`: Art of Conquest's text while a game loads, else the game's, whose
  hook unit_action_changing the Camouflage handler answers).
- `EEComplexUnit::SetDisabled` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f01cf; marked
  simulation): Art of Conquest keeps the reason in `mDisabledReason`, tints a unit disabled for reasons 0x1a and 0x1c
  in the time-warp colour, and clears the tint of a re-enabled unit that is not cloaked; no form carries it: a rule of
  the disabling; simulation, as the text writes the unit's saved members. Its reason parameter is Art of Conquest's
  slot only: the base's one-parameter signature is the one marked.
- `EEComplexUnit::UnloadCargoAt` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5eed30; marked
  simulation): a flying unit let out of a holder that is not an air base is lifted to its cruise altitude and given its
  planet (`mPlanetID`, `EEGetLandContinentOf`), and a computer player's space fighter is not set idle; its text has no
  cargo_unloaded announcement. Not carried: cargo_unloaded is announced after the unit is placed, activated and set
  idle, so a handler cannot lift it before those; Empire Earth's table has flying units that ride in transports and
  fortresses.
- `EEComplexUnit::SetLocationXY` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f0252; marked
  simulation): Art of Conquest moves the unit (`MoveToLocation`, a member only Art of Conquest has: contacts, the flight
  height, the swim animation) before its model is set, so an aircraft's height toward its next waypoint is worked out
  from its old position (`EEUCAirplane::GetHeightAt` reads the model's location), and a unit with a swim animation
  switches it on deep water. Not carried: an order of statements that reaches base aircraft.
- `EEComplexUnit::SetTransformation` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f043b; marked
  simulation): as `SetLocationXY` (above): Art of Conquest's `MoveToLocation` runs before the model takes the
  transformation, so an aircraft's flight height comes from its old position. Not carried: an order of statements that
  reaches base aircraft.
- `EEDoppelgangerManager::IsOutOfSight` (`src/Empire Earth/Units/EEDoppelgangerManager.cpp`, Empire Earth.exe
  0x40e5f4; marked simulation): a cloakable unit that is cloaked is never out of sight, so it leaves no doppelganger;
  no form carries it: a changed test for the base's cloaking too.
- `EEUCBasicCitizen::ActionChanged` (`src/Empire Earth/Units/EEUCBasicCitizen.cpp`, Empire Earth.exe 0x5fec13; marked
  simulation): Resources rotting place the class's blood-stain decal (effect generator, ambient settings) before the
  load is emptied. No general form carries it: the difference is a picture, but the function is the simulation's
  answer to an action: a presentation override would run its writes.
- `EEUCBasicCitizen::FindStorage` (`src/Empire Earth/Units/EEUCBasicCitizen.cpp`, Empire Earth.exe 0x5ff597; marked
  simulation): A disabled drop site is never chosen (the base game disables units by time warp and scenario effects).
  No general form carries it: a test in code.
- `EEUCBasicCitizen::UpdateCitizen` (`src/Empire Earth/Units/EEUCBasicCitizen.cpp`, Empire Earth.exe 0x5ffd95; marked
  simulation): A citizen runs a research countdown of its own and researches (the Bundeswehr power's tech plays a unit
  effect instead); the fanaticism colour pulse runs each tick. No general form carries it: civilization powers and
  citizen research are AoC's code.
- `EEUCBasicPriest::UpdateConversion` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x5fff1b; marked
  simulation): Adaptation lowers a Town Center's full resistance, protected disabled targets convert, the cost is
  EEGetConversionCost, the warning is added here and the effects shown; not carried: conversion_chance gives the
  chance, not the target rule or effects (Art of Conquest's text has no conversion_chance call).
- `EEUCBasicPriest::CanConvert` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x600381; marked
  simulation): Art of Conquest's text (its `EECanConvert`) lets a disabled but protected target be converted, a priest
  building convert within its range and not convert land priests, and Adaptation's priests a town center or a
  settlement; the `can_convert` hook is asked past the first tests, where the protected target is refused already,
  so the function is opened whole rather than the hook asked earlier.
- `EEUCBasicPriest::ActionChanged` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x600267; marked
  simulation): the conversion warning is not added at the start and the effects are hidden first; not carried:
  unit_action_changed notifies only.
- `EEUCBasicPriest::Update` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x600664; marked
  simulation): hit points and power regenerate by the upgraded stats (RegeneratePower); not carried: a regeneration
  rule for base priests.
- `EEUCBuilding::UnitCreated` (`src/Empire Earth/Units/EEUCBuilding.cpp`, Empire Earth.exe 0x60135e; marked
  simulation): a new Navy Yard gets a facing computed from its tile, saved and read by the releases (the space dock's
  yaw is the medium's); no form carries it: a unit type named in the code.
- `EEUCBuilding::ReleaseUnit` (`src/Empire Earth/Units/EEUCBuilding.cpp`, Empire Earth.exe 0x60147b; marked
  simulation): Art of Conquest's carrier test is a naval or space building with air traffic (not the Enterprise's
  type), a Navy Yard's releases take goal queue 2, a paratrooper bomber takes rally queue 4 as unload or move goals,
  and a computer player's paratrooper plane copies its goal (water exits and the planet are the medium's); no form
  carries it: changed release rules for base buildings.
- `EEUCBuilding::Update` (`src/Empire Earth/Units/EEUCBuilding.cpp`, Empire Earth.exe 0x601c1f; marked simulation):
  living walls and houses only tick their camouflage under calamity 0x17 and skip the building update, priest
  buildings go to the armed update and the missile base to the unarmed one, the Capitol regenerates power, the Robotic
  Farm makes food; no form carries it: the base's walls and houses change, by a family and types named in the code.
- `EEUCBuilding::UpdateArmed` (`src/Empire Earth/Units/EEUCBuilding.cpp`, Empire Earth.exe 0x601c74; marked
  simulation): a living armed building that is disabled stops its tick, and the camouflage timer runs for armed
  buildings; no form carries it: changed tick rules for base buildings.
- `EEBuildGate` (`src/Empire Earth/Units/EEUCGate.cpp`, Empire Earth.exe 0x6022e3; marked simulation): a gate order is
  not carried out when no wall stands or the wall no longer fits a gate when the order arrives (`EEDoesWallGateFit`, a
  base function), and with the space gate technology the middle piece gets an energy wall
  (`EECreateSpaceGateEnergyWall`, Art of Conquest's alone; not for palisade gates). Not carried: the fit test is a new
  rule on base walls (the energy wall alone would be a callee only Art of Conquest has, plan section 51).
- `EEUCHelicopter::ActionChanged` (`src/Empire Earth/Units/EEUCHelicopter.cpp`, Empire Earth.exe 0x60462a; marked
  simulation): A move target is moved to a landing point the helicopter can reach (EEFindLandingPoint) for every
  helicopter; kActionStop no longer sets physics action 4. No general form carries it: a movement rule in code.
- `EEUCHelicopterPriest::ActionChanged` (`src/Empire Earth/Units/EEUCHelicopterPriest.cpp`, Empire Earth.exe 0x604bbe;
  marked simulation): the move target is snapped to a landing point and the stop case is gone; not carried: a movement
  rule for every priest helicopter.
- `EEUCHelicopterTransport::ActionChanged` (`src/Empire Earth/Units/EEUCHelicopterTransport.cpp`, Empire Earth.exe
  0x60510f; marked simulation): a transport helicopter's move target is snapped to a landing point, and the stop
  action goes to the default handling; no form carries it: changed action rules for base helicopters.
- `EEUCLand::Update` (`src/Empire Earth/Units/EEUCLand.cpp`, Empire Earth.exe 0x605347; marked simulation): Every land
  unit regenerates power from its stats and runs the fanaticism colour, which ends mCloaked (set by the cloaking
  calamity in the base game too); hit-point regeneration asks the unit's stats, equal to its class's in the base game.
  No general form carries it: the tick of a land unit is code.
- `EEUCMissile::ActionChanged` (`src/Empire Earth/Units/EEUCMissile.cpp`, Empire Earth.exe 0x605e9b; marked
  simulation): the hit is on HitTarget, fires only alive, the ICBM's ground strike dies, population and minimap
  updated, a switch to attacking ground; not carried: missile rules.
- `EEUCMissile::CheckGroundImpact` (`src/Empire Earth/Units/EEUCMissile.cpp`, Empire Earth.exe 0x605c01; marked
  simulation): Art of Conquest's missile base's missiles land only on an attack-ground goal and hit lower over their own
  tile, and a missile whose class has a shell hole effect places an impact decal (`EEPlaceImpactDecal`, Art of
  Conquest's alone; only Art of Conquest's class constructor writes `mShellHoleEffect`); for a base missile without a
  goal the early return gives the false the base gives, with no write before it. Not carried: the missile base's tests
  would be the role stores_missiles, but the decal is a function only Art of Conquest has, so by the owner's ruling
  (plan section 51) the caller is opened; `EEUCTorpedo` derives from the class (no registered class).
- `EEUCProjectile::ActionChanged` (`src/Empire Earth/Units/EEUCProjectile.cpp`, Empire Earth.exe 0x607b11; marked
  simulation): Art of Conquest hits on `kActionHitTarget` (the base on dying), turns the sight off and on around the
  death, always goes on to the dead or dying action, makes the remains unit, and names the parachute bomb, the SAS
  bomb and the flaming arrows' power in the code; its text has no `projectile_hit` announcement; no form carries it:
  changed hit rules for base projectiles.
- `EEUCProjectile::CheckGroundImpact` (`src/Empire Earth/Units/EEUCProjectile.cpp`, Empire Earth.exe 0x6078f9; marked
  simulation): a projectile that lands at or above the ground places an impact decal when its class has a shell hole
  effect (`EEPlaceImpactDecal`, Art of Conquest's alone; only Art of Conquest's class constructor writes
  `mShellHoleEffect`). Not carried: the one difference is the call of a function only Art of Conquest has, so by the
  owner's ruling (plan section 51) the caller is opened; `EEUCBomb` derives from the class (no registered class).
- `EEUGAttackUnit::Step` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60b26f; marked simulation):
  the attack animation's set comes from `EEGetAttackFrameSet` (the special attack 0xb), and a unit waiting between shots
  takes a reload time varied at random (`StartReloadTimer`: a draw of the game's generator by world value 87) where the
  base sets the stats' reload time. Not carried: the draw is code, which every base unit between shots would make (plan
  section 28 had called it a number).
- `EEUGBuildRepair::Start` (`src/Empire Earth/Units/EEUGBuildRepair.cpp`, Empire Earth.exe 0x60cd3b; marked
  simulation): a builder with no building starts TaskSmartCitizen; not carried: the target is NULL in base too.
- `EEUGBuildRepair::EvaluateCondition` (`src/Empire Earth/Units/EEUGBuildRepair.cpp`, Empire Earth.exe 0x60d4fd;
  marked simulation): the site range is a float from the unit's line of sight; not carried: the rounding differs for
  base builders.
- `EEUGBuildRepair::FinishBuilding` (`src/Empire Earth/Units/EEUGBuildRepair.cpp`, Empire Earth.exe 0x60bd19; marked
  simulation): a finished space wall makes its energy wall when the space wall technology is available
  (`EECreateSpaceWallEnergyWall`, Art of Conquest's alone; no Empire Earth unit has the space wall's type), and the
  technology is researched through the wider `Research` (shape). Not carried: the call of a function only Art of
  Conquest has, so by the owner's ruling (plan section 51) the caller is opened.
- `EEUGCastCalamity::EvaluateCondition` (`src/Empire Earth/Units/EEUGCastCalamity.cpp`, Empire Earth.exe 0x60ea58;
  marked simulation): below range 1 a contact-range test, calamity 0x17 at the unit's range, a trigger for an
  undetectable target; not carried: rules for every calamity.
- `EEUGGather::BeginGathering` (`src/Empire Earth/Units/EEUGGather.cpp`, Empire Earth.exe 0x61029e; marked
  simulation): from the Nano epoch wood and iron gatherers release their fire effect and iron gatherers get the space
  mining beam, by the epoch alone, base citizens included; no form carries it: an epoch rule in the code; simulation,
  as the text writes the unit's animation, timer and `mFireEffect`.
- `EEUGGather::EvaluateCondition` (`src/Empire Earth/Units/EEUGGather.cpp`, Empire Earth.exe 0x611420; marked
  simulation): a disabled storage counts as destroyed; no form carries it: a changed trigger test for base gatherers.
- `EEUGGather::FindStorage` (`src/Empire Earth/Units/EEUGGather.cpp`, Empire Earth.exe 0x60fdca; marked simulation): Art
  of Conquest first releases the gatherer's fire effect (`ReleaseFireEffect`, a member only Art of Conquest has). Not
  carried: the call of a function only Art of Conquest has, so by the owner's ruling (plan section 51) the caller is
  opened.
- `EEUGLoadContainer::EvaluateCondition` (`src/Empire Earth/Units/EEUGLoadContainer.cpp`, Empire Earth.exe 0x613b1a;
  marked simulation): a disabled container counts as dead; no form carries it: a changed trigger test for base loading
  goals.
- `EEUnit::TakeHit` (`src/Empire Earth/Units/EEUnit.cpp`, Empire Earth.exe 0x6172bc; marked simulation): Impact sparks
  fall back to blood when the attacker's shot effect is 3D tracers; a disabled unit that is protected takes the hit;
  targetability asks the victim too (wider callee); an ICBM dying shows the aircraft explosion; AoC's text has no
  unit_damaged announcement. No general form carries it: the hit is simulation and the effect choice is code.
- `EEUnitClass::AttackNearby` (`src/Empire Earth/Units/EEUnitAI.cpp`, Empire Earth.exe 0x61ac11; marked simulation): a
  unit attacking already does not switch to an unarmed land building, and a priest building gives no attack goal to a
  unit it cannot convert; no form carries it: changed target rules for base units.
- `EEUnitClass::ActionChanged` (`src/Empire Earth/Units/EEUnitAI.cpp`, Empire Earth.exe 0x61ad41; marked simulation):
  the reload wait resets a unit whose animation is not its attack frame set (`EEGetAttackFrameSet`), swimming units
  take animation 2, the stop case is gone (with Art of Conquest's own actions, and the space domain the medium's); no
  form carries it: changed default action rules for base units.
- `EEUnitClass::EvaluateCondition` (`src/Empire Earth/Units/EEUnitAI.cpp`, Empire Earth.exe 0x61b677; marked
  simulation): an armed land building counts as defenceless when the damage table gives the unit's family nothing
  against it, the contact range is the unit's own sight, and Art of Conquest's seven new triggers are answered; no
  form carries it: changed trigger tests for base units (the registered triggers carry the scripts' names, not these
  answers).
- `EEUnitAction::RegisterAll` (`src/Empire Earth/Units/EEUnitAction.cpp`, Empire Earth.exe 0x619030; marked
  simulation): six action names are added and "Stop" is dropped; not carried today: both lists in one would need data
  facts over both games' AI scripts (not evaluated).
- `EEUnitClass::FireShot` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x61e11c; marked simulation):
  The reload is set through StartReloadTimer (the world table's variation: a number); a missile base launches its stored
  missile; legionnaires and capital ships hit directly or by special attack; land citizens before the Nano epoch lose
  the shot effect; AoC's text has no shot_fired announcement. No general form carries it: the reload variation alone
  is a number; the rest is code.
- `EEUnitClass::LaunchShot` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x62028b; marked
  simulation): a special attack launches the Flaming Arrows power's projectile class (the powers' manager, in the
  mod's module), capital ships launch from their last tag point, a paratrooper bomber's passengers go with its
  shot, and Art of Conquest's text takes a cargo (a wider form); the owner's ruling of 2026-11-23 (the design's
  section 53). Not carried: a question for the class of a special attack's shot was weighed and not taken; the rest
  is code of the launch.
- `EEUnitClass::PathToGoal` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x6222a8; marked simulation):
  On the path branch the base game reaches, RequestUnitPath gets a new flag (not the graph); space units update their
  water state as ships. No general form carries it: a path request's argument; AoC's RequestUnitPath is wider.
- `EEUnitClass::FireOnAttackFrame` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x62405b; marked
  simulation): The shot also fires on the sound-2 frame; the frame set is EEGetAttackFrameSet's (base: 8 when firing
  high over walls, else 0). No general form carries it: when an attack fires is code.
- `EEUnitClass::UpdateBuilding` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x624df8; marked
  simulation): A disabled building with hit points does nothing in its tick; units are produced through ProduceUnit
  (its sameness with the base's inline production not checked); the camouflage timer replaces the carrier's cloak;
  research passes the building. No general form carries it: a building's tick is code.
- `EEUnitClass::UpdateCamouflageTimer` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x625842; marked
  simulation): Runs the camouflage timer and mU32C's: a running cloak counts down, then cloaks every part
  (SetCloakableChain, SetCloakedChain); a player with no vital buildings loses it; the cloak opacity goes on every
  part (SetOpacityChain); a Capitol with power pulses its opacity. No general form carries it: the timers write the
  unit's saved cloak state.
- `EEPlanWall` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x629ddb; marked simulation): a finished space wall piece gets its energy wall (`EECreateSpaceWallEnergyWall`, Art
  of Conquest's alone) when the space wall's technology is available; the owner's ruling of 2026-11-23 (the design's
  section 53): the function exists for the expansion's energy walls. Not carried: `unit_completed` fires inside
  `EEPlayer::UnitCompleted`, before the town and walls are told, so its order against this loop is not shown to be
  the same, and an empty callee in the exe is ruled out (the design's section 51).
- `EEReplaceUnit` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62f192; marked simulation): a space wall piece or gate that replaces another unit (pack, unpack) gets its energy
  wall (`EECreateSpaceWallEnergyWall`, `EECreateSpaceGateEnergyWall`, Art of Conquest's alone) when the technologies
  are available; the owner's ruling of 2026-11-23 (the design's section 53). Not carried: the gate's test names a
  base category (`kUnitCategoryGate`), so it reaches base gates, and an empty callee in the exe is ruled out (the
  design's section 51).
- `EEFindResourceSpot` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x63286b; marked simulation): With continent 0 every tile is kept; tiles on another continent connected for the unit
  are kept aside and used when none on its own continent is left. No general form carries it: a gatherer's spot rule
  in code.
- `EEUpdateUnitTile` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x63854f; marked simulation): After a tile move, an air unit with waypoints takes the height its class gives toward
  the next waypoint. No general form carries it: a movement rule in code.
- `EEConvertUnit` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x638670; marked simulation): Converting a built town centre or settlement under Adaptation grants an upgrade or
  power; a town centre becomes a settlement (its garrison cleared); flaming archers, crusaders and emissaries fall
  back without their power; AoC's text has no unit_converted announcement. No general form carries it: the new class
  is chosen before the copy, where no event reaches.
- `EEFindPlaceOnTile` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62bfca; marked simulation): a tree takes no room for a unit or class that can cross forest (terrain 0xe:
  `CanMoveOnTerrain`, or the class's table); Empire Earth's table has forest-crossing units (`mCanCrossForest`). Not
  carried: a rule of the free-spot search on base units (the forest test itself is the medium's).
- `EEFindPlacement` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62e201; marked simulation): a ring's tile is asked with the unit's own terrain (`CanMoveOnTerrain`) and another
  continent is accepted when connected by the class's passable terrain (`AreConnected`, `GetPassableFlags`). In a base
  game neither changes the answer: the unit's own terrain is the class's table (the medium), and no chain is numbered
  (`mCounts` is written only by Art of Conquest's `NumberContinentChains`), so two continents are never connected. Not
  carried: the text calls two functions only Art of Conquest has a body for, so by the owner's ruling (plan section 51)
  the caller is opened.
- `EEUICSelectUnits::CopyData` (`src/Empire Earth/User Interface Thread/EEUICSelectUnits.cpp`, Empire Earth.exe
  0x643114; marked presentation): the box is the control's rectangle drawn through a dirty rectangle; not carried: not
  on the front-end fix list (pair 833).
- `EEUIFMGMainGroup::ShowCommands` (`src/Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp`, Empire Earth.exe
  0x651a19; marked presentation): Mode 4 shows a page of eight buttons; the Fanaticism and Just In Time power buttons;
  kind-3 research goes into free command slots; the airport's special buttons after the research; AoC's text has no
  command_buttons announcement. No general form carries it: the button layout is code; command_buttons adds buttons
  after the game's but does not move the game's own.
- `EEUIFMGStatusBox::Fill` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusBox.cpp`, Empire Earth.exe 0x6549c1;
  marked presentation): The power bar comes before garrison, on a bar chosen by the flaming archer and royal
  cuirassier types when AoC's two bars exist (mCA8, mCAC; NULL in the base game, so mC88); garrison then writes mC88;
  the power test reads the stats (base: the class). No general form carries it: the status box layout is code.
- `EEUIFMGStatusBox::Refresh` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusBox.cpp`, Empire Earth.exe
  0x655e96; marked presentation): Power is refreshed before garrison and apart from it, on the bar chosen as in Fill;
  with carbon on, wood shows icon 48. No general form carries it: the status box layout is code.
- `EEUIFMGStatusBox::LoadIcons` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusBox.cpp`, Empire Earth.exe
  0x655830; marked presentation): Art of Conquest loads two attribute icons more (its cells 48 and 49 of the unit
  upgrades texture), which its Fill and Refresh show. No general form carries it: the icons' cells are a table in
  code; the module defines it as the game's text and its two icons (src/Art of Conquest/Mod/EEAoCStatusBox.cpp).
- `EEUIFMGStatusBox::UnloadIcons` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusBox.cpp`, EXE 0x66c8f4, the
  source's address, one text of both games; marked presentation): releases the two icons more Art of Conquest's
  LoadIcons loaded (the module's text).
- `EEUIFMGStatusButton::Command` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusButton.cpp`, Empire Earth.exe
  0x658176; marked simulation, it sends messages): Art of Conquest's unload rule (teleporters) and its buttons: flare,
  convert, pack, fanatic, JIT manufacturing, market trades; not carried: command_buttons chooses the buttons, not
  their actions, and the status buttons are not a front-end fix.
- `EEUIFMGStatusButton::CopyData` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusButton.cpp`, Empire Earth.exe
  0x657893; marked presentation): command buttons grey out by Art of Conquest's tests: 0x28 (an uncloaked unit of set
  0x2f selected), 2 (a teleporter with the power to unload), the market trades 0x5dc to 0x5e3 (`EECanAffordTrade`, Art
  of Conquest's alone), 0x29 and 0x2a (locked early under game resources 4); a calamity of cost 0 asks `CanProduce`;
  presentation: the text writes the button's own members alone. Not carried: command_buttons chooses which buttons show,
  not whether each is available, and the trade test is a function only Art of Conquest has.
- `EEUIFMainGame::BuildUnit` (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`, Empire Earth.exe 0x64f72a;
  marked presentation): the chat log's failure text is the reason `CanProduce` gives, not the fixed
  not-enough-resources string; no form carries it: the text's choice is code, and an unmodded player would see other
  messages.
- `EEUIFMainGame::GetCommandOnUnit` (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`, Empire Earth.exe
  0x64ec5f; marked presentation): the targetable test takes its wider form (the repair cursor's test is one for both,
  "The repair cursor over every land building"); presentation: the text returns a cursor kind and writes nothing.
- `EEUserInterface::TestScenario` (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`, Empire Earth.exe
  0x65f4c6; marked simulation): after the units restart Art of Conquest gives air units and space buildings their planet
  (`EEUpdateLandContinents`, Art of Conquest's alone, which writes `mPlanetID`); simulation, as the callee writes the
  units. Not carried: the call of a function only Art of Conquest has, so by the owner's ruling (plan section 51) the
  caller is opened.
- `GETerrainMesh::UpdateVisibleTerrain` (`src/Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`, EELLE.dll
  0x1003cd4d; marked presentation): Away from space tiles the texture blend is AoC's: the best layer at each of the
  four corners; space tiles and shores are AoC's. No general form carries it: the terrain drawing is code.
- `GETerrainMesh::UpdateWaterAnimation` (`src/Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`, EELLE.dll 0x1003cca1;
  marked presentation): Art of Conquest also points `mWaterMaterialList`'s frames at the new texture, the list its
  `UpdateVisibleTerrain` (above) fills each frame; presentation: drawing alone. Not carried: it goes with the ledger's
  `UpdateVisibleTerrain` (in a base game the list is empty and the loop would write past it).
- `GETerrainMesh::GetWaterMaterialList` and `GETerrainMesh::GetWaterMaterialCount` (`src/Low-Level Engine/Graphics
  Engine/GETerrainMesh.cpp`, inline in Empire Earth, DX7HRDisplay.dll 0x1000a23c and 0x1000651c; marked
  presentation; moved out of line in `include/lle/GETerrainMesh.h` so that they can be marked): Art of Conquest returns
  `mWaterMaterialList`, the copy its `UpdateVisibleTerrain` fills and sizes each frame; Empire Earth returns
  `mWaterAnimationMaterialList`. The exe's `DX7Rasterizer::DrawWater` and `TransformToCamera` (one text in both games)
  read the water list through these; with the inline Empire Earth's, Art of Conquest's mesh under the mod left that
  list unsized and `TransformToCamera` wrote through a null list (wave 7, the sixteenth join's crash, EXE+0x2352b0).
  Carried in Together.terrain. No general form carries it: which member is the drawn list is code.
- `UITextLabel::CheckScrollBar` (`src/Low-Level Engine/User Interface/UITextLabel.cpp`, EELLE.dll 0x1007bdb8; marked
  presentation): with a scroll bar the background spans the label's rectangle up to the bar, not the text's rectangle;
  no form carries it: a layout rule in the code, not among the front-end fixes the exe takes.
- `EECPAttackGroup::AssignTask` (`src/Empire Earth/AI Thread/EECPAttackGroup.cpp`, Empire Earth.exe 0x4564fb; marked
  ai): A sub group of a fourth kind, a spaceship sub group (Art of Conquest's class), gets a space task
  (`AssignSpaceTask`, Art of Conquest's alone). No general form carries it: the dispatch tests the module's class, and a
  do-nothing `AssignSpaceTask` in the exe is the form the owner refused (section 51 of the plan).
- `EECPAttackSubGroupUnit::Retarget` (`src/Empire Earth/AI Thread/EECPAttackSubGroupUnit.cpp`, Empire Earth.exe
  0x46286f; marked ai): First tries to cast a calamity (`TryCastCalamity`, Art of Conquest's alone) and keeps the unit's
  order when it cast one. No general form carries it: an AI decision in code, its callee only Art of Conquest's.
- `EECPCivilizationManager::ChooseGarrison` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire Earth.exe
  0x46e51e; marked ai): A planets map counts as an island map (the medium's map characteristic); a candidate settlement
  is one on a continent connected to the town centre's for the player's citizens (`AreConnected` with
  `GetCitizenPassability`, Art of Conquest's alone), not on the same continent. No general form carries it: the reach
  test is a function only Art of Conquest has.
- `EECPCombatManager::Update` (`src/Empire Earth/AI Thread/EECPCombatManager.cpp`, Empire Earth.exe 0x46f4ff; marked
  ai): The ledger's `EECombatManager::Update`, by its class's name. Sends the ICBM cannon at the wonder target, and on
  every new attack group draws the game's generator against `kCMCannonChance` (with or without a cannon) and sends it at
  the strongest seen unit of 1500 or more hit points. No general form carries it: the draw shifts the random sequence of
  every game.
- `EEComputerPlayer::EnterEpoch` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43d330; marked
  ai): Researches the epoch's kind-7 technologies by the wider `ResearchKind(7, true)` and picks a favourite space type
  (`ChooseFavoriteSpaceType`, Art of Conquest's alone). No general form carries it: an AI decision in code, its callee
  only Art of Conquest's.
- `EEMLoadTransport::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b9446; marked
  simulation): A selected unit or passenger with no hit points left does not board, and the rejected units' groups run
  formation slots 1 to 5 (base 1 to 4; slot 5 is the medium's and answers false in a base game). No general form carries
  it: a dying unit can still be in the selection (it leaves it when it starts to rot), so the hit point test changes a
  base game's boarding.
- `EEWorld::CreatePlayers` (`src/Empire Earth/Empire Earth/EEWorld.cpp`, Empire Earth.exe 0x52f327; marked simulation):
  Each player's map restrictions (`EEPlayer::ApplyMapRestrictions`, Art of Conquest's alone: no docks on a waterless
  map, no space buildings off a space map, the Ctrl+D hot key) are applied before its saved tech state; the upgrade loop
  is the table's size; Art of Conquest's text has no players_created announcement. No general form carries it:
  players_created comes after the saved tech state is applied (which updates each epoch's availability and the interface
  from it), so a handler there would not leave what Art of Conquest's text leaves.
- `EEE3DTracerBeam::EEE3DTracerBeam` (`src/Empire Earth/Graphics Thread/EEE3DTracerBeam.cpp`, Empire Earth.exe 0x4f27e3;
  marked presentation): The ledger's ctor, which the census did not match. The beam's end is a point picked from the
  target model's attack points (`EEGraphicObject::PickPoint`, by the game time, Art of Conquest's alone), not its
  default point. No general form carries it: what is drawn, in code.
- `EEROTerrain::CreateSkyModel` (`src/Empire Earth/Graphics Thread/EEROTerrain.cpp`, Empire Earth.exe 0x50750a; marked
  presentation): Makes Art of Conquest's star models (its unit's `CreateStarModels`) before the clouds; its two
  assertions name Art of Conquest's lines. No general form carries it: the sky's models are code.
- `UpdateSkyColors` (`src/Empire Earth/Graphics Thread/EEROTerrain.cpp`, Empire Earth.exe 0x509219; marked
  presentation): Also stretches the outer and inner star models over the map square. No general form carries it: the
  sky's drawing is code, and the star models are Art of Conquest's.
- `EEPhysics::GetUnitSwapKind` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`, Empire Earth.exe 0x546478; marked
  simulation): A swap within one player of a citizen for a non-citizen answers 5 or 7, of a non-citizen for a citizen 6
  or 8 (base 1 or 3), so its callers no longer treat it as a plain swap. No general form carries it: a technology's
  convert-units effect or a scenario's can make such a swap in a base game.
- `EEPlayer::~EEPlayer` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x554101; marked simulation): Also
  unloads the player's media and its effects (`UnloadAllMedia`, `UnloadPlayerEffects`, Art of Conquest's alone) and
  destroys four air traffic controls (base two). No general form carries it: no event is announced there, and the
  callees are only Art of Conquest's; simulation, as the text writes the player's members.
- `CMUAdjustPositions` (`src/Empire Earth/Random Map/Random Map Generators/Default/CMU Map Generator.cpp`, EEDEFAULT.dll
  0x10003ae0; marked simulation): On an earth or mars map the water border is not added to the start positions' distance
  from the edge; a moon steps by 1 with radius 0. No general form carries it: the border is gated by the map
  characteristics' bits, which a player's own map script can set in a base game (the entry "The third pass, rest5",
  where the pair went back to two texts).
- `EETechTreeNode::SetPrerequisite` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, Empire Earth.exe 0x5bf283; marked
  simulation): An obsolete technology does not become available, nor announce it, when its last prerequisite is met. No
  general form carries it: a base game reaches an obsolete technology that is not yet available (a scenario's, the
  epochs' walks), and no data says which rule holds.
- `SetGraphicsQuality` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`, Empire Earth.exe 0x5c74f4; marked
  presentation): The preset also sets the battlefield ambients check box (a control of Art of Conquest's form). No
  general form carries it: as `ShowGraphics`, the settings form is code.
- `EEUIEHKUnitSelection::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEHotKeyEvents.cpp`, Empire Earth.exe 0x5d8bf0;
  marked simulation): The granary hot key also cycles improved granaries (base units); in the select-all mode of Art of
  Conquest's wider ctor every unit is selected and the camera stays. No general form carries it: which units a hot key
  selects is code; simulation, as the text sends the selection messages.
- `EEComplexUnit::OutOfSynchDump` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5eb579; marked
  presentation): The dump names the unit's action and adds its cloak and planet. No general form carries it: the dump's
  text is code (Save, Load and sync dumps stay overrides, section 24 of the plan); it writes the dump file only.
- `EEComplexUnit::TakeOffMap` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ef8a8; marked
  simulation): Also clears the unit's tint and releases its fire effect (`ClearTint`, `ReleaseFireEffect`, Art of
  Conquest's alone). No general form carries it: no event is announced there, and a do-nothing callee in the exe is the
  form the owner refused.
- `EEComplexUnit::SetLocation` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f033a; marked
  simulation): Moves through `MoveToLocation` (Art of Conquest's alone): the flight height is taken before the model
  moves (base after), a space fighter takes it too, and a swimming unit's animation follows. No general form carries it:
  the order changes a base aircraft's height.
- `EEUCBasicPriest::ConvertTarget` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x6000c6; marked
  simulation): Hides the conversion's effects (`HideConversionEffects`), tests a converted transport's cargo by
  `EECanConvert` and pays `EEGetConversionCost` (Art of Conquest's alone). No general form carries it: the can_convert
  question is asked inside the test, not here, and the effects are Art of Conquest's; marked so that the module carries
  it with its caller `UpdateConversion` (refused as differing-callee without it).
- `EEUCProjectile::Update` (`src/Empire Earth/Units/EEUCProjectile.cpp`, Empire Earth.exe 0x60811b; marked simulation):
  Updates the projectile's orbitals and, while it fades out in space, sets its opacity by its depth (`SetOpacityChain`,
  Art of Conquest's alone). No general form carries it: a projectile's tick is code.
- `EEUGAttackUnit::DumpOutOfSynch` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60af9a; marked
  presentation): The dump adds the target's class name and the convert flag. No general form carries it: the dump's text
  is code; it writes the dump file only.
- `EEUGAttackUnit::EvaluateCondition` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60b5cb; marked
  simulation): A living target falls through to a new test: an enemy cloaked with a class cloak radius of 0 is lost; a
  crusader's convert goal is in range by `EEIsInRangeToHit`; range and sight tests take the unit's line of sight with
  its bonuses (base: its stats'). No general form carries it: base units cloak and have sight bonuses, so the triggers
  change in a base game.
- `EEUGBuildRepair::IsFootprintClear` (`src/Empire Earth/Units/EEUGBuildRepair.cpp`, Empire Earth.exe 0x60ced6; marked
  simulation): The first blocked footprint tile blocks the site (base: the last tile decides); a robotic farm passes as
  a farm does. No general form carries it: the loop's rule changes base buildings' sites; marked so that the module
  carries it with its caller `EEUGBuildRepair::EvaluateCondition`.
- `EEUnitClass::ApplyHit` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x61de61; marked simulation): A
  cloaked attacker's (or its owner's) damage is scaled by world value 0x58 before the armour; a capital ship's special
  attack takes the special weapon's class; a class without the player's upgrade takes its own values; every hit tells
  the target's class (`UnitDamaged`). No general form carries it: damage_dealt is asked of the final amount, after the
  armour and the height, and base units cloak; marked so that the module carries it with its caller `FireShot`.
- `EEComplexUnit::StartProduction` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ef9ff; marked
  simulation): Art of Conquest reads the build queue entry's flag (set by its Just In Time Manufacturing power: a unit
  then takes 2 ms) and asks its own `IsAircraft` for the air traffic room. No form carries it: the flag's effect is a
  rule of the power in the middle of the function, where no hook stands, and `IsAircraft` is a function of Art of
  Conquest's alone (section 51: the caller is marked).
- `EEComplexUnit::CanReachTile` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f0e42; marked
  simulation): Art of Conquest refuses a tile on another continent than the unit's (`IsOnOtherContinent`), for a
  ballistic shot and for a ranged one. No form carries it: `IsOnOtherContinent` is Art of Conquest's alone (section
  51: the caller is marked), and its air case rests on `EEAIContinentManager::CanGetTo`, itself a marked function
  whose two texts differ.
- `EEComplexUnit::ReplaceResearch` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f16fd; marked
  simulation): when the research under way is replaced by a hero's technology Art of Conquest counts a hero in
  production. No form carries it: `mNumHeroesInProduction` is read by the base game (`EEPlayer::GetNumHeroes`), so the
  count is a base rule changed, and that no base replacement is a hero's is not shown by a tool.
- `EEGhostUnit::Reset` (`src/Empire Earth/Units/EEGhostUnit.cpp`, Art of Conquest's text 0x604208, its tree; marked
  presentation): a new unit's model starts in Art of Conquest's first animation, 7 (Empire Earth's 0). No general form
  carries it: a number of the models' rules.
- `EESETSObject::EESETSObject` (`src/Empire Earth/Scenario Editor/EESETSObject.cpp`, Art of Conquest's text 0x58efb7,
  its tree; marked presentation): the editor's object panel writes the trigger objects' family numbers; its Art of
  Conquest text is marked and in its tree but stays out (module.build's Together.familypanel, out whole) while its
  ctor asks for the family names by number in a block Art of Conquest renumbered (IDS_UNIT_FAMILY_FIRST 31951, Empire
  Earth's 32001: phase4/handoff/wave7/two_valued.md). Until it comes, a scenario BUILT in the editor with the mod on
  writes Empire Earth's family numbers on the editor's object page, which the mod's scenario code reads as Art of
  Conquest's.
- `EESETSObject::Store` (`src/Empire Earth/Scenario Editor/EESETSObject.cpp`, Art of Conquest's text 0x5920f1, its tree;
  marked simulation): the editor's object panel writes the trigger objects' family numbers; its Art of Conquest text
  is marked and in its tree but stays out (module.build's Together.familypanel, out whole) while its ctor asks for the
  family names by number in a block Art of Conquest renumbered (IDS_UNIT_FAMILY_FIRST 31951, Empire Earth's 32001:
  phase4/handoff/wave7/two_valued.md). Until it comes, a scenario BUILT in the editor with the mod on writes Empire
  Earth's family numbers on the editor's object page, which the mod's scenario code reads as Art of Conquest's.
- `EESETSObject::Load` (`src/Empire Earth/Scenario Editor/EESETSObject.cpp`, Art of Conquest's text 0x5925a2, its tree;
  marked presentation): the editor's object panel writes the trigger objects' family numbers; its Art of Conquest text
  is marked and in its tree but stays out (module.build's Together.familypanel, out whole) while its ctor asks for the
  family names by number in a block Art of Conquest renumbered (IDS_UNIT_FAMILY_FIRST 31951, Empire Earth's 32001:
  phase4/handoff/wave7/two_valued.md). Until it comes, a scenario BUILT in the editor with the mod on writes Empire
  Earth's family numbers on the editor's object page, which the mod's scenario code reads as Art of Conquest's.
- `EESMObject::AcceptsClass` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Art of Conquest's text 0x5c6051, its
  tree; marked simulation): the trigger objects' family numbers are Art of Conquest's (15 epochs, its families to
  0x4b, its AI kinds to 0x74; Empire Earth's 14, 0x47, 0x70), which its scenarios hold. No general form carries it: no
  count of the data gives Empire Earth's numbering (57 family slots for its 55 family rows). Comes with the other
  three of its numbering (module.build's Together.families).
- `EESMObject::PickUnitType` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Art of Conquest's text 0x5c6b14, its
  tree; marked simulation): the trigger objects' family numbers are Art of Conquest's (15 epochs, its families to
  0x4b, its AI kinds to 0x74; Empire Earth's 14, 0x47, 0x70), which its scenarios hold. No general form carries it: no
  count of the data gives Empire Earth's numbering (57 family slots for its 55 family rows). Comes with the other
  three of its numbering (module.build's Together.families).
- `EESEAPlacedUnit::EESEAPlacedUnit` (`src/Empire Earth/Scenario Editor Actions/EESEAPlaceUnit.cpp`, Art of Conquest's
  text 0x5a984e, its tree; marked presentation): a new unit's model starts in Art of Conquest's first animation, 7
  (Empire Earth's 0). No general form carries it: a number of the models' rules.
- `EEGhostUnit::FillSquare` (`src/Empire Earth/Units/EEGhostUnit.cpp`, Empire Earth.exe 0x5f4189; marked
  presentation): Art of Conquest's space dock, space turret and orbital space station ghosts are filled by its
  `FillDockSquare` (with `EEIsSpaceDockSiteOpen`). No form carries it: the units are the role orbits_planet's, but the
  fill is a function of Art of Conquest's alone (section 51: the caller is marked).
- `EEGhostUnit::Create` (`src/Empire Earth/Units/EEGhostUnit.cpp`, Empire Earth.exe 0x5f4608; marked presentation):
  the farm ghosts around a granary are of the player's farm type (`EEGetFarmType`: the robotic farm once its upgrade
  is researched) and a robotic farm's pieces are turned as wall pieces. No form carries it: `EEGetFarmType` is Art of
  Conquest's alone and names its technology and unit (section 51: the caller is marked); no table says which farm a
  granary lays.
- `EESelectedGroup::ShowSelectionAreas` (`src/Empire Earth/Units/EESelectedGroup.cpp`, Empire Earth.exe 0x5f969d;
  marked presentation): Art of Conquest passes each area's surface region (0 for a space dock) to its wider
  `RTSMap::BuildAreaOutlines`. No form carries it: the wider `BuildAreaOutlines` is Art of Conquest's alone (section
  51: the caller is marked), and that every region is 0 on a base map is not shown.
- `EEUCBasicPriest::EvaluateCondition` (`src/Empire Earth/Units/EEUCBasicPriest.cpp`, Empire Earth.exe 0x6004f4;
  marked simulation): Art of Conquest keeps a conversion goal on a disabled target that is protected, answers its own
  trigger "goal is not a conversion", counts a crusader's attack goal as a conversion only with the goal's convert
  flag, and asks its free `EECanConvert` and `EEGetConversionCost`. No form carries it: `IsProtected` and the two free
  functions are Art of Conquest's alone (section 51), and the new trigger's case would need a fact over the unit
  behaviours no tool states.
- `EEUCBuilding::EvaluateCondition` (`src/Empire Earth/Units/EEUCBuilding.cpp`, Empire Earth.exe 0x601a4b; marked
  simulation): Art of Conquest answers "the calamity's target is still valid" for a building itself: true only for the
  Capitol, where the base passes the trigger on. No form carries it: the Capitol is a base unit, so the case is a base
  rule changed unless no base building's behaviour asks the trigger, which no tool states.
- `EEUCProjectile::EvaluateCondition` (`src/Empire Earth/Units/EEUCProjectile.cpp`, Empire Earth.exe 0x607f80; marked
  simulation): Art of Conquest asks whether the impact unit may be targeted with the projectile as the attacker (its
  wider `EEUUGetIsUnitClassTargetable`, the ammunition test) and answers the flight time alarm for a projectile. No
  form carries it: the wider test is Art of Conquest's alone (the ruling of 2026-11-22: no wider form whose base body
  ignores the attacker), and the alarm is a trigger the base game registers too, so its case is a base rule changed.
- `EEUCTransport::Update` (`src/Empire Earth/Units/EEUCTransport.cpp`, Empire Earth.exe 0x60a322; marked simulation):
  Art of Conquest's transport regenerates each update when its stats have a regeneration. No form carries it: a base
  rule changed (a base transport's regeneration comes from its upgrades, so no fact of the tables holds), and no hook
  stands in a class's update.
- `EEUGAttackUnit::SetTarget` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60b544; marked
  simulation): Art of Conquest's assertion asks its wider `EEUUGetIsUnitClassTargetable` with the goal's attacker (an
  attacker of the ammunition that shoots projectiles down may target one), and its assertion lines are others. No form
  carries it: under the base test such an attacker's goal would stop the game at the assertion, and the wider test is
  Art of Conquest's alone (the ruling of 2026-11-22).
- `EEUGCastCalamity::GetTargetLocation` (`src/Empire Earth/Units/EEUGCastCalamity.cpp`, Empire Earth.exe 0x60e605;
  marked simulation): Art of Conquest's calamity 0x1b6c lands on its caster, as 0x77c does in both games. No form
  carries it yet: "lands on its caster" is a yes / no of the calamity's record that no table holds (a number for the
  data layer: with the field read here the two texts are one).
- `EEUGUnloadTransport::CanUnloadAtDestination` (`src/Empire Earth/Units/EEUGUnloadTransport.cpp`, Empire Earth.exe
  0x615cbc; marked simulation): a transport that is not of the transport class (Art of Conquest's airplane that
  carries units) may unload where the tile is free (`EEIsTileFree`). No form carries it: `EEIsTileFree` is Art of
  Conquest's alone (section 51), and the airplane that carries is its module's class.
- `EEUGUnloadTransport::FindUnloadTiles` (`src/Empire Earth/Units/EEUGUnloadTransport.cpp`, Empire Earth.exe 0x615cf5;
  marked simulation): for a transport that is not of the transport class Art of Conquest asks its airplane class's own
  `FindUnloadTiles`. No form carries it: the method is a slot of Art of Conquest's airplane class alone, the module's
  registered class (section 34 item 2).
- `EEUGUnloadTransport::Unload` (`src/Empire Earth/Units/EEUGUnloadTransport.cpp`, Empire Earth.exe 0x6160b2; marked
  simulation): Art of Conquest's airplane drops its cargo by `FireShot`, and its Teleporter plays the space unload
  sound. No form carries it: the test is a cast to Art of Conquest's airplane class, the module's registered class (in
  the exe's text the cast would name the exe's airplane, which carries nothing), and the sound is a global of Art of
  Conquest's alone.
- `EEUnitClass::EEUnitClass` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x61c35b; marked simulation):
  Art of Conquest's constructor reads its record's own fields (space terrain, special attack, the shell hole and blood
  stain effects), gives its categories their domains and kinds, names its towers and missile base by unit type, lets
  the Catalina enter navy yards, drops the base's population bonus line and does not cap the research list at 200. No
  form carries the whole: record fields Empire Earth's table has not, and tests by unit type and category through the
  function; the single lines are roles and numbers, the function is its layout's reader.
- `EEUnitClass::ApplyAreaDamage` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x61dae6; marked
  simulation): Art of Conquest asks its wider `EEUUGetIsUnitClassTargetable` with the attacker for each unit in the
  radius. No form carries it: the wider test is Art of Conquest's alone (the ruling of 2026-11-22: no wider form whose
  base body ignores the attacker; section 51: the caller is marked).
- `EEUnitClass::ReplantFarm` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x61efd9; marked simulation):
  Art of Conquest replants the player's farm type (`EEGetFarmType`: the robotic farm once its upgrade is researched)
  and turns a robotic farm's pieces as wall pieces. No form carries it: `EEGetFarmType` is Art of Conquest's alone and
  names its technology and unit (section 51); no table says which farm a player's granary plants.
- `EEUnitClass::SharesResearch` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x620ff4; marked
  simulation): Art of Conquest lets the male and the female citizen share their research, as the town centre and the
  capitol do in both games. No form carries it: both citizens are base units, so it is a base rule changed, and no
  role holds a sharing group (one role per group would be the form).
- `EEUnitClass::LoadMedia` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x621605; marked simulation):
  Art of Conquest loads the paratrooper rally flag's effect at an airport, the remains class's media and three effects
  more (shell hole, blood stain and one unused). No form carries it: the rally flag's effect is a record Empire
  Earth's table has not, asked with no NULL test, so the line cannot stand in a base game; the rest alone would be
  members in both games. Marked simulation, not presentation: the models it loads hold the tag points the simulation
  reads.
- `EEUnitClass::UnloadMedia` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x623dff; marked simulation):
  the unloading side of `LoadMedia` above, the same list and the same reason.
- `EEUnitClass::UpdateCloakDetection` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x6240d8; marked
  simulation): Art of Conquest cloaks and uncovers every part of a unit (`SetCloakedChain`), takes a camouflaged
  unit's radius from a world constant and its range, and skips the search at radius 0 (the base searches 0.5 tile). No
  form carries it: `SetCloakedChain` is Art of Conquest's alone (section 51), and the skipped search is a base rule
  changed.
- `EEUCMissile::LaunchProjectile` (`src/Empire Earth/Units/EEUCMissile.cpp`, Empire Earth.exe 0x606109; marked
  simulation): Art of Conquest starts a missile's lifetime of 300 s (kept in `mCloaked`). No form carries it yet: the
  lifetime is a number of the missile's record that no table holds (Empire Earth: none); with the field read here, and
  0 for none, the two texts are one (a number for the data layer, with `EvaluateCondition` and `Update` below).
- `EEUCMissile::EvaluateCondition` (`src/Empire Earth/Units/EEUCMissile.cpp`, Empire Earth.exe 0x60619b; marked
  simulation): Art of Conquest answers "hit a unit" also for a missile whose lifetime ran out with no target. No form
  carries it yet: the same lifetime, a number no table holds; with none (0) a base missile would have to be told from
  one that ran out, which is the field's work.
- `EEUCMissile::Update` (`src/Empire Earth/Units/EEUCMissile.cpp`, Empire Earth.exe 0x606302; marked simulation): Art
  of Conquest counts the missile's lifetime down each update. No form carries it yet: the same lifetime, a number no
  table holds.
- `EEUGAttackGround::Step` (`src/Empire Earth/Units/EEUGAttackGround.cpp`, Empire Earth.exe 0x60ab08; marked
  simulation): Art of Conquest sets the reload timer through its `StartReloadTimer`, a random draw between two world
  constants times the reload time. No form carries it yet: the function was Art of Conquest's alone (section 51; since
  2026-12-10 Empire Earth has its own text of it, and the step is left carried so that an override of it is reached
  alike: "The reload's start is a function in both games"), the two constants are an entry Empire Earth's world table
  has not, and with no variation the game's random generator must not be drawn (a number for the data layer).
- `EECCEarthquake::Update` (`src/Empire Earth/Calamities/EECCEarthquake.cpp`, Empire Earth.exe 0x4aa638; marked
  simulation): Art of Conquest's earthquake damages only the buildings on the caster's surface region. No form carries
  it: its text reads the caster's tile, and a scenario's earthquake has no caster (the base text does not ask it), so
  the one text would need a test neither original has; that every tile of a base map is one surface region is not
  shown by a tool.
- `EEPMBuilding::Step2` (`src/Empire Earth/Physics Thread/EEPMBuilding.cpp`, Empire Earth.exe 0x54bf34; marked
  simulation): Art of Conquest's collapsing building pitches by -0.03 a step where the base's pitches by +0.07. No
  form carries it yet: one game-wide number no table holds (a number for the data layer).
- `EEPMLand::Step0` (`src/Empire Earth/Physics Thread/EEPMLand.cpp`, Empire Earth.exe 0x54d7ae; marked simulation):
  Art of Conquest puts a swimming unit's ground point at its class's cruise altitude. No form carries it: `IsSwimming`
  and `HasSwimAnimation` are Art of Conquest's alone (section 51: the caller is marked), and they read a model's frame
  counts, which no table holds and no tool reads.
- `EEPMLand::Step1` (`src/Empire Earth/Physics Thread/EEPMLand.cpp`, Empire Earth.exe 0x54da82; marked simulation): as
  `EEPMLand::Step0` above: the same line and the same reason.
- `EEPMLand::Step4` (`src/Empire Earth/Physics Thread/EEPMLand.cpp`, Empire Earth.exe 0x54de35; marked simulation): as
  `EEPMLand::Step0` above: the same line and the same reason.
- `EEPhysicsModel::Move` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x549a08; marked
  simulation): after a collision push Art of Conquest does not put a swimming unit back on the ground. No form carries
  it: `IsSwimming` is Art of Conquest's alone (section 51), and base fliers can move on deep water with a cruise
  altitude, so that it is false for every base unit that reaches the push is not shown.
- `EEPickTileNear` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62c697; marked simulation): A tile on another continent is also taken when the unit's own terrains connect the two
  (`AreConnectedForUnit`, Art of Conquest's alone). No general form carries it: base units that move on deep water or
  cliffs reach it.
- `EECanPlaceUnitOnTile` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x638d96; marked simulation): A unit's continent test is `AreConnectedForUnit` (false for continent 0, where the
  base's 0 == 0 is true), a space unit is tested like a water unit, and a player's placement takes the continents its
  citizens connect (`AreConnectedByID`). No general form carries it: the reach rule changes for base units.
- `EEUIFMGStatusButton::GetHelpString` (`src/Empire Earth/User Interface Thread/EEUIFMGStatusButton.cpp`, Empire
  Earth.exe 0x657ba4; marked presentation): The market's trade buttons show their prices (`EEDecodeTradeButton`,
  `EEGetTradePrice`, Art of Conquest's alone); the priest test is `IsPriest`, the cost `EEGetConversionCost`; a calamity
  of cost 0 shows its technology's cost. No general form carries it: the help text is code; the text reads the game and
  writes nothing.
- `EEUIFMainGame::EEUIFMainGame` (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`, Empire Earth.exe 0x64c8b0;
  marked presentation): The ledger's ctor, which the census did not match. The hot keys change (S and W for aircraft,
  Ctrl+Comma, Ctrl+Tab, Ctrl keys for the university, hospital, market, missile base and priest tower, no Ctrl+D dock),
  with mouse and keyboard tests 20 and 21 and the hot keys' wider ctor. No general form carries it until hot keys are
  data (section 34 item 6 of the plan).
- `EEUserInterface::SaveAndTestScenario` (`src/Empire Earth/User Interface Thread/EEUserInterface.cpp`, Empire Earth.exe
  0x65f6cd; marked simulation): Updates the land continents (`EEUpdateLandContinents`, Art of Conquest's alone) after
  the units restart. No general form carries it: no event is announced there, and the callee is only Art of Conquest's.
- `GETerrainMesh::AddWaterPolys` (`src/Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`, EELLE.dll 0x1003eed1, in
  place in UpdateVisibleTerrain; marked presentation): The water's triangles go to `mWaterMaterialList` (Art of
  Conquest's member), not to the animation list. No general form carries it: the terrain drawing is code; marked so that
  the module carries it with its caller `UpdateVisibleTerrain`.
- `EECPDefenseCommander::Load` (`src/Empire Earth/AI Thread/EECPDefenseCommander.cpp`, Empire Earth.exe 0x47648f;
  marked ai): save layout. Art of Conquest's record of the defense commander is longer: the next space time (from
  0.237) and the next special time (from 0.240) are read after the naval time. No general form carries it: the
  commander is a member object of the computer player, made by no kind, and what a saved record holds is code.
- `EECPDefenseCommander::Save` (`src/Empire Earth/AI Thread/EECPDefenseCommander.cpp`, Empire Earth.exe 0x477656;
  marked ai): save layout. Art of Conquest writes the next space time and the next special time after the naval time.
  No general form carries it: base text writing them would change the base game's saved bytes.
- `EECPResearchManager::Load` (`src/Empire Earth/AI Thread/EECPResearchManager.cpp`, Empire Earth.exe 0x485d95; marked
  ai): save layout. A save older than 0.234 holds no fifteenth epoch's queue: Art of Conquest's text passes over it.
  No general form carries it: with no mod the version is 231, so the same test in base text would drop the fifteenth
  epoch of a base game to which a data mod added one.
- `EECPUnitManager::Load` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x48f8d6; marked ai):
  save layout. A save older than 0.234 holds no fifteenth epoch's requests: Art of Conquest's text passes over it. No
  general form carries it: the same reason as `EECPResearchManager::Load`.
- `EEComputerPlayer::Load` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x4321de; marked ai):
  save layout. Art of Conquest's text has one more block of saved versions (from 0.232) that reads its record: its
  four values, the units per space dock, the space dock maximum and the favorite space type. No general form carries
  it: the computer player is made by no kind (the world makes the players), and what a saved record holds is code.
- `EEComputerPlayer::Save` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43ded9; marked ai):
  save layout. Art of Conquest writes seven more values after the hard expansion timer (its four values, the units per
  space dock, the space dock maximum, the favorite space type). No general form carries it: base text writing them
  would change the base game's saved bytes.
- `EEPWorldHelper::Load` (`src/Empire Earth/Persistent/EEPWorldHelper.cpp`, Empire Earth.exe 0x53fd52; marked
  simulation): save layout. Art of Conquest reads the Carbon flag after the herd id counter (from 0.239; false
  before). No general form carries it: the world helper is one object the save makes by its class key, and what a
  saved record holds is code.
- `EEPWorldHelper::Save` (`src/Empire Earth/Persistent/EEPWorldHelper.cpp`, Empire Earth.exe 0x53feb8; marked
  simulation): save layout. Art of Conquest writes the Carbon flag after the herd id counter. No general form carries
  it: base text writing it would change the base game's saved bytes.
- `EEPhysics::Load` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`, Empire Earth.exe 0x54664b; marked simulation):
  save layout. Art of Conquest reads the pending resource timer at the end (from 0.250). No general form carries it:
  the physics is one object, made by no kind, and what a saved record holds is code.
- `EEPhysics::Save` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`, Empire Earth.exe 0x54744b; marked simulation):
  save layout. Art of Conquest writes the pending resource timer after the game-over flag. No general form carries it:
  base text writing it would change the base game's saved bytes.
- `EEPlayer::Load` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x5575f3; marked simulation): save
  layout. Art of Conquest's text has one more reader of saved versions (from 0.232): as many air traffic controls as
  the save holds, then the free unit counter, the resource trade, the insurance refunds, the vital buildings and the
  free unit interval, each from its version. No general form carries it: the players are made by the world, by no
  kind, and what a saved record holds is code.
- `EEPlayer::Save` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55aaa8; marked simulation): save
  layout. Art of Conquest writes four air traffic controls (base two) and, at the end, the free unit counter, the
  resource trade, the insurance refunds, the vital buildings and the free unit interval. No general form carries it:
  base text writing them would change the base game's saved bytes.
- `EETechTree::Load` (`src/Empire Earth/Tech Tree/EETechTree.cpp`, Empire Earth.exe 0x5bc1f2; marked simulation): save
  layout (the saved game's `Load`, not the tech tree file's). A save older than 0.234 holds fourteen epochs' state:
  Art of Conquest's text reads so many. No general form carries it: the same reason as `EECPResearchManager::Load`.
- `EEComplexUnit::Load` (`src/Empire Earth/Units/EEComplexDoppelganger.cpp`, Empire Earth.exe 0x5e191d; marked
  simulation): save layout. Art of Conquest's record of a unit is longer: each build queue entry's flag, and at the
  end the camouflage timer, the special attack flag, the disabled reason, the planet, the sight and one more value,
  each read from its version on. No general form carries it: `Load` is the base class's, called by every unit's
  whatever its unit class, so no registered class reaches it.
- `EEComplexUnit::Save` (`src/Empire Earth/Units/EEComplexDoppelganger.cpp`, Empire Earth.exe 0x5e6c29; marked
  simulation): save layout. Art of Conquest writes each build queue entry's flag and, after the cloaked flag, the
  camouflage timer, the special attack flag, the disabled reason, the planet, the sight and one more value. No general
  form carries it: base text writing them would change the base game's saved bytes.
- `EEUGAttackUnit::Load` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60b38a; marked simulation):
  save layout. Art of Conquest reads the convert flag after the last target tile (from 0.238; false before). No
  general form carries it: goals are made by their own kinds' switch, which has no registry, and what a saved record
  holds is code.
- `EEUGAttackUnit::Save` (`src/Empire Earth/Units/EEUGAttackUnit.cpp`, Empire Earth.exe 0x60b4b6; marked simulation):
  save layout. Art of Conquest writes the convert flag after the last target tile. No general form carries it: base
  text writing it would change the base game's saved bytes.
- `EEAIPathGoalModifierBase::GetCost` (the wider slot)
  (`src/Empire Earth/AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, not in the original; marked simulation): An
  expansion's path modifiers price a step with its parent tile their own way (Art of Conquest: 1 for every step, its sea
  modifiers' texts in the wider slot).
- `EEAIContinentManager::RepairPathArea` (`src/Empire Earth/AI Thread/EEAIContinentManager.cpp`, Empire Earth.exe
  0x426abd; marked simulation): An expansion gives a re-filed tile its own region ids (Art of Conquest: a space or
  surface region id, which base texts read).
- `EEAIContinentManager::BuildRegions` (`src/Empire Earth/AI Thread/EEAIContinentManager.cpp`, Empire Earth.exe
  0x427d42; marked simulation): An expansion numbers its own regions as the AI's map is built (Art of Conquest: the
  continent chains and every land tile's surface region).
- `EECPUGatherMilitaryUnitsCount::CountRequest` (`src/Empire Earth/AI Thread/EEAIFunctionObjects.cpp`, Empire Earth.exe
  0x42dd83; marked ai): An expansion's computer player counts its army its own way (Art of Conquest: naval and space
  buildings left out, which would drop Empire Earth's carriers).
- `EECPUGatherMilitaryUnitsCount::CountUnit` (`src/Empire Earth/AI Thread/EEAIFunctionObjects.cpp`, Empire Earth.exe
  0x42ddd2; marked ai): An expansion's computer player counts its army its own way (Art of Conquest: naval and space
  buildings left out, which would drop Empire Earth's carriers).
- `EECPUGatherMilitaryUnitsCount::CountUnits` (`src/Empire Earth/AI Thread/EEAIFunctionObjects.cpp`, Empire Earth.exe
  0x42de19; marked ai): An expansion's computer player counts its army its own way (Art of Conquest: naval and space
  buildings left out, which would drop Empire Earth's carriers).
- `EECPASGLand::GetPathCosts` (`src/Empire Earth/AI Thread/EECPASGLand.cpp`, Empire Earth.exe 0x447342; marked ai): An
  expansion's land sub group weighs its routes its own way (Art of Conquest: the stored float quotient, the forest
  crossing by the unit's terrain mask).
- `EECPAttackGroup::FindLandTransport` (`src/Empire Earth/AI Thread/EECPAttackGroup.cpp`, Empire Earth.exe 0x45656e;
  marked ai): An expansion's computer player chooses its land groups' transports its own way (Art of Conquest: a space
  transport sub group first on a space map).
- `EECPBuildManager::FindAirportSite` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x466235;
  marked ai): An expansion's computer player tests a site's reach its own way (Art of Conquest: connected continents,
  where a tile may have none).
- `EECPBuildManager::FindSite` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x467b1e; marked
  ai): An expansion's computer player finds its own kinds of building site (Art of Conquest: space sites, four site
  kinds by unit type, the farm by the class asked).
- `EECPCivilizationManager::EECPCivilizationManager` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire
  Earth.exe 0x46bffc; marked ai): An expansion's computer player counts its own buildings (Art of Conquest: three more
  building keys, past Empire Earth's class table).
- `EECPCivilizationManager::AdjustUnitCount` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire Earth.exe
  0x46c777; marked ai): An expansion's computer player counts its own buildings (Art of Conquest: the space turret and
  priest tower, two more types not counted).
- `EECPCivilizationManager::RepairBuildings` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire Earth.exe
  0x46d77d; marked ai): An expansion's computer player chooses its repairers by its own reach test (Art of Conquest:
  connected continents, with its own worker test).
- `EECPCivilizationManager::SetNextEpochAdvanceTime` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire
  Earth.exe 0x46de8c; marked ai): An expansion's computer player paces its epochs its own way (Art of Conquest: a
  quarter of the delay from 3 epochs behind).
- `EECPExplorationManager::Update` (`src/Empire Earth/AI Thread/EECPExplorationManager.cpp`, Empire Earth.exe 0x47b395;
  marked ai): An expansion's computer player sends its own explorers (Art of Conquest: airplanes and planet spaceships
  circle when retired, space explorers).
- `EECPMayDraft` (`src/Empire Earth/AI Thread/EECPPersonnel.cpp`, Empire Earth.exe 0x482a7a; marked ai): An expansion's
  computer player drafts by its own test (Art of Conquest: naval and space buildings left out, which would drop Empire
  Earth's carriers).
- `EECPPersonnel::KillUnitsForMilitary` (`src/Empire Earth/AI Thread/EECPPersonnel.cpp`, Empire Earth.exe 0x482e8a;
  marked ai): An expansion's computer player frees population by its own test (Art of Conquest: one place short of the
  limit counts as at it).
- `EECPResourceManager::BuildSettlementFor` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48b367; marked ai): An expansion's computer player tests a gatherer's reach its own way (Art of Conquest: connected
  continents by its citizens' passability).
- `EECPResourceManager::FindMines` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe 0x48ba3b;
  marked ai): An expansion's computer player tests a hunt's reach its own way (Art of Conquest: connected continents,
  where a tile may have none).
- `EECPResourceManager::FindFarm` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe 0x48bba8;
  marked ai): An expansion's computer player tests a forage bush's reach its own way (Art of Conquest: connected
  continents by its citizens' passability).
- `EECPResourceManager::GetUnfinishedFarms` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48bf4f; marked ai): An expansion's computer player knows its own farms (Art of Conquest: the farm type by the
  robotic farm upgrade).
- `EECPResourceManager::FindForestTarget` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48c060; marked ai): An expansion's computer player tests a forest's reach its own way (Art of Conquest: connected
  continents, where a tile may have none).
- `EECPResourceManager::FindResourceTarget` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48c204; marked ai): An expansion's computer player tests a resource's reach its own way (Art of Conquest: connected
  continents, the player's mining limit).
- `EECPResourceManager::SendToGather` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe 0x48c81c;
  marked ai): An expansion's computer player tests a gatherer's reach its own way (Art of Conquest: connected continents
  by its citizens' passability).
- `EEComputerPlayer::Regroup` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x4307a7; marked ai):
  An expansion's computer player tests a resource centre's reach its own way (Art of Conquest: connected continents,
  where a tile may have none).
- `EEComputerPlayer::Init` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x431697; marked ai): An
  expansion's computer player starts with its own tuning (Art of Conquest: the favourite space type and the space dock's
  behaviour record).
- `EEComputerPlayer::ChooseCivilization` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43d3ab;
  marked ai): An expansion's computer player chooses among its own civilizations (Art of Conquest: Japan and Korea on a
  space map, the modern ones bounded by its space epoch).
- `EEPathManager::NewPathMachine` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a13ee; marked
  simulation): An expansion's path types make their own machines (Art of Conquest: its space modifier for the space
  path).
- `EEPathManager::FindPath` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a189c; marked
  simulation): An expansion's bounded searches take their own modifiers (Art of Conquest: its space walker's modifier).
- `EEPathManager::FindBoundedPath` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a1e11; marked
  simulation): An expansion's bounded searches take their own modifiers (Art of Conquest: its space walker's modifier).
- `EEPathManager::TryShortPath` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a24e1; marked
  simulation): An expansion's bounded searches take their own modifiers (Art of Conquest: its space walker's modifier).
- `EEPathManager::FinishFailedPath` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a2b29; marked
  simulation): An expansion's bounded searches take their own modifiers (Art of Conquest: its space walker's modifier).
- `EEPathManager::RequestPendingPaths` (`src/Empire Earth/AI Thread/EEPathManager.cpp`, Empire Earth.exe 0x4a3136;
  marked simulation): An expansion requests a unit's path its own way (Art of Conquest: the path type by the unit's
  terrain).
- `EETechTreeNode::EETechTreeNode` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, Empire Earth.exe 0x5be782; marked
  simulation): An expansion's tech nodes start their own way (Art of Conquest: no default obsolete epoch, its research
  delay).
- `EECanPriestConvert` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62d65d; marked simulation): Art of Conquest asks its free `EECanConvert` where the base asks the priest class's
  `CanConvert` through a cast to the basic priest class. No form carries it: Art of Conquest's priest building counts
  as a priest (the role) and is not of the basic priest class, so the base text's cast would call through another
  class's table; the free function is Art of Conquest's alone (section 51: the caller is marked).
- `EETechTreeNode::operator=` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, Empire Earth.exe 0x5bf6b3; marked
  simulation): An expansion copies a tech its own way (Art of Conquest: its own members and cost tables).
- `EEPlayer::CanProduce` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55574d; marked simulation): An
  expansion limits its own units (Art of Conquest: the teleporter's limit of one, a max_per_player for session 6).
- `EEPlayer::UnitCompleted` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x555ce7; marked simulation): An
  expansion's civilization powers act as a unit is completed (Art of Conquest: Exploration's and Camouflage's, no
  population bonus, its vital buildings).
- `EEPlayer::UnitPlaced` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55c315; marked simulation): An
  expansion's civilization powers act as a unit is placed (Art of Conquest: Exploration's sight pulse, the teleporter's
  limit).
- `EETechTreeEpoch::~EETechTreeEpoch` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bd5b0;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::Load` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bd6a8; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::Unload` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bd8fa; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::IndexPlacedNodes` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, not in the original; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::GetNodeIDs` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bd94c; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::LoadMedia` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdae1; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::LoadMediaOfKind` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdb5a;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::MakeObsolete` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdbac; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ObsoleteOutdatedNodes` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdc1d;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::SetPrerequisite` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdc72;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::Unlock` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdcaa; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::UpdateAvailability` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdcfe;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ResearchNode` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdd7e; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ResearchNode` (the wider slot) (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, not in the
  original; marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where
  Empire Earth keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ResearchAll` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdd8a; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ResearchKind` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bddbd; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::ResearchSelf` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bddf9; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::Research` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bde0f; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::UnloadMediaOfKind` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdf6f;
  marked simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth
  keeps a vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::Get` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdfc1; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EETechTreeEpoch::operator=` (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, Empire Earth.exe 0x5bdff7; marked
  simulation): An expansion keeps an epoch's techs its own way (Art of Conquest: a map by id, where Empire Earth keeps a
  vector with placeholder rows); the class is opened whole.
- `EERandomMap::EERandomMap` (`src/Empire Earth/Random Map/EERandomMap.cpp`, Empire Earth.exe 0x66ae3b; marked
  simulation): An expansion's map generator starts its map data its own way (Art of Conquest: its moons, bands and space
  flag left to the map's script).
- `EERandomMap::InitializeValues` (`src/Empire Earth/Random Map/EERandomMap.cpp`, Empire Earth.exe 0x66dc35; marked
  simulation): An expansion's map generator sets its own starting values (Art of Conquest: its class table's size, the
  space terrain by name).
- `EESMCondition::GetPlayerValue` (`src/Empire Earth/Scenario Manager/EESMCondition.cpp`, Empire Earth.exe 0x5aacc4;
  marked simulation): An expansion's scenario conditions read their own player values (Art of Conquest: the mining limit
  past the statistics).
- `EESMEffect::SetPlayerAttribute` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Empire Earth.exe 0x5ac7f5;
  marked simulation): An expansion's scenario effects set their own player attributes (Art of Conquest: attributes from
  61).
- `EESMEffect::SetAIVariable` (`src/Empire Earth/Scenario Manager/EESMEffect.cpp`, Empire Earth.exe 0x5b0581; marked
  simulation): An expansion's scenario effects set their own computer player variables (Art of Conquest: the space
  dock's units and maximum).
- `EESMObject::IsNearUnit` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Empire Earth.exe 0x5b599a; marked
  simulation): An expansion's scenario objects measure nearness by their own sight (Art of Conquest: the line of sight
  through the unit's complex part, which may be NULL).
- `EESMObject::IsNearTile` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Empire Earth.exe 0x5b5af3; marked
  simulation): An expansion's scenario objects measure nearness by their own sight (Art of Conquest: the line of sight
  through the unit's complex part, which may be NULL).
- `EESMObject::FindPlacement` (`src/Empire Earth/Scenario Manager/EESMObject.cpp`, Empire Earth.exe 0x5b65a5; marked
  simulation): An expansion's scenario objects measure nearness by their own sight (Art of Conquest: the line of sight
  through the unit's complex part, which may be NULL).
- `EEAQuickSaveLoad::Virtual4` (`src/Empire Earth/Scenario Editor Actions/EEAQuickSaveLoad.cpp`, Empire Earth.exe
  0x5952d3; marked presentation): An expansion keeps its quick saves in its own folder (Art of Conquest:
  data\Scenarios).
- `EEAQuickSaveLoad::SaveToFile` (`src/Empire Earth/Scenario Editor Actions/EEAQuickSaveLoad.cpp`, Empire Earth.exe
  0x59554b; marked presentation): An expansion keeps its quick saves in its own folder (Art of Conquest:
  data\Scenarios).
- `EESEAPlaceUnit::Virtual4` (`src/Empire Earth/Scenario Editor Actions/EESEAPlaceUnit.cpp`, Empire Earth.exe 0x5994ef;
  marked simulation): An expansion's editor places its own units (Art of Conquest: cloaked chains, the wider cargo
  load).
- `EECampaignFormManager::GetBuiltInCampaign` (`src/Empire Earth/Campaign/EECampaignFormManager.cpp`, Empire Earth.exe
  0x675bfd; marked presentation): An expansion names its own built-in campaigns (Art of Conquest: its three campaigns
  and their checksums).
- `EEAECloaking::AppliedTo` (`src/Empire Earth/Civilization Builder/EEAECloaking.cpp`, Empire Earth.exe 0x66353e; marked
  simulation): A cloaking area effect cloaks every piece of a wall or gate, not only the first. No general form carries
  it: SetCloakableChain is a rule of the code, and no fact shows that Empire Earth's cloaking never reaches a unit of
  several parts.
- `EEAEManager::HasEffect` (`src/Empire Earth/Civilization Builder/EEAEManager.cpp`, Empire Earth.exe 0x663bc8; marked
  simulation): An area effect no longer counts on a protected unit, and its reach is measured the expansion's way. No
  general form carries it: the protected-unit skip and the wider range test are code, through FindEffect, Art of
  Conquest's alone.
- `EECBUIListBox::DrawCategoryLine` (`src/Empire Earth/Civilization Builder/EECBUIListBox.cpp`, Empire Earth.exe
  0x665f0a; marked presentation): The civilization builder shows the special powers' category in bold. No general form
  carries it: a draw of the builder's list, code; it writes nothing the game reads.
- `EECBUIListBox::SortLines` (`src/Empire Earth/Civilization Builder/EECBUIListBox.cpp`, Empire Earth.exe 0x666bc1;
  marked presentation): The civilization builder lists the special powers first. No general form carries it: the order
  is a comparator in code.
- `EEMAttackUnit::ExportMessage` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b3b08; marked
  simulation): An attack order also says whether it is a conversion (the network message is a byte longer). No general
  form carries it: a message's wire layout; the message kinds' registry registers new kinds, and this is a base kind.
- `EEMAttackUnit::ImportMessage` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b3b9d; marked
  simulation): An attack order received reads whether it is a conversion. No general form carries it: as ExportMessage:
  the wire layout.
- `EEMAddPatrolPoint::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4bae4b; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMAttackGround::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4bb4be; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMExplore::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4be5b6; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMHealUnit::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4bf9df; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMLoadGarrison::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4c1722; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMPathTo::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4c281c; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEMPatrol::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Art of Conquest 0x4c2cf2; marked
  simulation): An expansion splits a selection into more kinds of group (Art of Conquest: its space units, a
  sixth). No general form carries it: the loop's end; a base game's extra pass is not shown neutral.
- `EEGraphicObject::CollectTagPoints` (`src/Empire Earth/Data Pre-Loading Thread/EEGraphicObject.cpp`, Empire Earth.exe
  0x4d2f81; marked simulation): Models have two more kinds of tag point, and every attack point is kept for weapons to
  aim at. No general form carries it: the kinds' count is the size of a name table in code, and the tag points feed
  where shots start.
- `EEWorld::StartGame` (`src/Empire Earth/Empire Earth/EEWorld.cpp`, Empire Earth.exe 0x52e7c8; marked simulation): A
  game starts with the carbon setting, finds your player whatever the case of its name, and numbers the land continents.
  No general form carries it: EEUpdateLandContinents is Art of Conquest's alone (section 51), and no event fires at that
  place.
- `EEE2DImpact::Load` (`src/Empire Earth/Graphics Thread/EEE2DImpact.cpp`, Empire Earth.exe 0x4da6fa; marked
  simulation): Saved impact effects keep the point of the unit they sit on. No general form carries it: a save layout (a
  read gated on the save's version).
- `EEE2DImpact::Save` (`src/Empire Earth/Graphics Thread/EEE2DImpact.cpp`, Empire Earth.exe 0x4da75d; marked
  simulation): As Load. No general form carries it: a save layout.
- `EEE3DTracerBeam::Load` (`src/Empire Earth/Graphics Thread/EEE3DTracerBeam.cpp`, Empire Earth.exe 0x4f32a4; marked
  simulation): Saved beams keep the weapon point they fire from. No general form carries it: a save layout.
- `EEE3DTracerBeam::Save` (`src/Empire Earth/Graphics Thread/EEE3DTracerBeam.cpp`, Empire Earth.exe 0x4f33a0; marked
  simulation): As Load. No general form carries it: a save layout.
- `EEEDamagedEffect::Load` (`src/Empire Earth/Graphics Thread/EEEDamagedEffect.cpp`, Empire Earth.exe 0x4f7f03; marked
  simulation): Saved smoke and fire of a damaged unit remember that they are finished. No general form carries it: a
  save layout.
- `EEEDamagedEffect::Save` (`src/Empire Earth/Graphics Thread/EEEDamagedEffect.cpp`, Empire Earth.exe 0x4f7f9d; marked
  simulation): As Load. No general form carries it: a save layout.
- `EEEDamagedEffect::Step` (`src/Empire Earth/Graphics Thread/EEEDamagedEffect.cpp`, Empire Earth.exe 0x4f8048; marked
  presentation): Smoke and fire of a damaged unit end when finished, and are hidden on a cloaked enemy. No general form
  carries it: the effect's step is code; unit_opacity answers for a unit, not for its effects.
- `EEE3DFarm::DrawPass2` (`src/Empire Earth/Graphics Thread/EEE3DFarm.cpp`, Empire Earth.exe 0x4e7399; marked
  presentation): Farms fade as they rot or cloak. No general form carries it: the fade is Fn23CEE2, Art of Conquest's
  alone; unit_opacity is asked for units, not for a farm's crop copies.
- `EEE3DFarm::Step` (`src/Empire Earth/Graphics Thread/EEE3DFarm.cpp`, Empire Earth.exe 0x4e76be; marked presentation):
  Crops stop swaying on frames of the model that loop. No general form carries it: code over the graphic object's loop
  flags.
- `EERenderObject::Fn10E8D1` (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`, Empire Earth.exe 0x503a7f; marked
  presentation): Space maps draw their own cliff textures. No general form carries it: code at the draw (no fact was
  checked here that no base map has space tiles).
- `EEROTerrain::ReleaseSkyModels` (`src/Empire Earth/Graphics Thread/EEROTerrain.cpp`, Empire Earth.exe 0x5089ee; marked
  presentation): The star field is released with the sky. No general form carries it: the star models are statics of Art
  of Conquest's unit only.
- `EEInitializeDatabase` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`, Empire Earth.exe 0x536364; marked
  simulation): The game's tables load in the expansion's order, with its civilization powers. No general form carries
  it: the load order is code (the powers' table comes with the mod's own tables, the order does not).
- `EEUIEPCECampaign1::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe
  0x5d1a8d; marked presentation): The first campaign button starts the expansion's first campaign. No general form
  carries it: no table lists the campaigns (a campaign list in data would retire the campaign screen's events).
- `EEUIEPCECampaign2::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe
  0x5d1bc2; marked presentation): The second campaign button starts the expansion's second campaign. No general form
  carries it: as Campaign1.
- `EEUIEPCECampaign3::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe
  0x5d1be0; marked presentation): The third campaign button starts the expansion's third campaign. No general form
  carries it: as Campaign1.
- `EEUIEPCECampaign4::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe
  0x5d1bfe; marked presentation): The fourth campaign button is the base game's alone. No general form carries it: as
  Campaign1.
- `EEUIEPCEMouseOver::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe
  0x5d1c1c; marked presentation): The campaign screen describes the expansion's campaigns. No general form carries it:
  as Campaign1.
- `EEUIEPCEFormOpen::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEPlayCampaignEvents.cpp`, Empire Earth.exe 0x5d1ca0;
  marked presentation): The campaign screen shows three campaigns. No general form carries it: as Campaign1.
- `EEUIESPECampaign::ProcessEvent` (`src/Empire Earth/UI Events/EEUIESinglePlayerEvents.cpp`, Empire Earth.exe 0x5d80d5;
  marked presentation): The name typed on the single player screen is kept when you go to the campaigns. No general form
  carries it: SPESavePlayerName is Art of Conquest's alone.
- `EEUIESPECivCampaign::ProcessEvent` (`src/Empire Earth/UI Events/EEUIESinglePlayerEvents.cpp`, Empire Earth.exe
  0x5d812b; marked presentation): As the campaign button, for the scenario button. No general form carries it: as
  EEUIESPECampaign.
- `EEUIESPEMainMenu::ProcessEvent` (`src/Empire Earth/UI Events/EEUIESinglePlayerEvents.cpp`, Empire Earth.exe 0x5d88c0;
  marked presentation): As the campaign button, for the main menu button. No general form carries it: as
  EEUIESPECampaign.
- `EEGetPlayerClassGraphic` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire
  Earth.exe 0x62c5c3; marked presentation): A robotic farm's foundation shows the space fallow farm. No general form
  carries it: the class whose model a foundation shows is a field no table holds (a number for data later).
- `EEIsAttackReachable` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62d696; marked simulation): Units no longer try to attack across planets; a legionnaire's special attack uses its
  heal range. No general form carries it: IsOnOtherContinentThan is Art of Conquest's alone, and the sight with bonuses
  changes base units.
- `EEFindNearbyTarget` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62ebd2; marked simulation): The anti-missile battery looks for missiles along the whole unit list. No general form
  carries it: EESearchTargetAlongList is Art of Conquest's alone (a role was proposed: a unit that hunts along the
  list).
- `EEFindTargetNear` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62ebee; marked simulation): Units look for targets with their sight bonuses; priest buildings look for converts. No
  general form carries it: the sight with bonuses reaches base units; the two unit kinds have no role.
- `EEIsEnemyWithinRange` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62f730; marked simulation): Units notice enemies with their sight bonuses and by the expansion's targetable test. No
  general form carries it: the wider targetable test has no body in the base game, and the sight with bonuses reaches
  base units.
- `EEIsInRangeToHit` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x631444; marked simulation): A crusader converts from its heal range; nothing is in range across planets. No general
  form carries it: IsOnOtherContinentThan is Art of Conquest's alone.
- `EEIsInWorkReach` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x631537; marked simulation): Art of Conquest's text gives its robotic farm (its unit type) a work radius of 2. Not
  one text: the line names a unit type of Art of Conquest's, which the exe's code does not; a mod's data gives the
  same as the unit's `work_radius` (the entry "A unit's own numbers"), which the module's data does, so the module
  need not carry it; the mark stands for the Art of Conquest build's pair until the switch goes (the review of wave
  7, part 8).
- `EECanBallisticHit` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x63189c; marked simulation): Artillery cannot fire across planets. No general form carries it: IsOnOtherContinentThan
  is Art of Conquest's alone.
- `EECanTargetClass` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x6319bc; marked simulation): What a unit may target depends on the attacker too. No general form carries it: the
  wider targetable test has no body in the base game.
- `EEMovePassengers` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x638b72; marked simulation): Passengers of a converted transport are loaded as converted. No general form carries it:
  LoadCargo's third argument feeds the cargo slot, and Empire Earth's passes false.
- `EEUICCommandUnits::StartCommand` (`src/Empire Earth/User Interface Thread/EEUICCommandUnits.cpp`, Empire Earth.exe
  0x641c7f; marked presentation): The command rectangle snaps to whole pixels and redraws cleanly. No general form
  carries it: interface code.
- `EEUICSelectUnits::MouseMove` (`src/Empire Earth/User Interface Thread/EEUICSelectUnits.cpp`, Empire Earth.exe
  0x64378e; marked presentation): The selection rectangle snaps to whole pixels and redraws cleanly. No general form
  carries it: interface code.
- `EEUICSelectUnits::StartSelection` (`src/Empire Earth/User Interface Thread/EEUICSelectUnits.cpp`, Empire Earth.exe
  0x643852; marked presentation): As MouseMove. No general form carries it: interface code.
- `EEUIFMainGame::GetTransportCommand` (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`, Empire Earth.exe
  0x64f232; marked presentation): The cursor over a transport shows conversion by the expansion's rules. No general form
  carries it: EECanConvert is Art of Conquest's alone, and the crusader skip is code.
- `EEUIFMGMainGroup::SetUnit` (`src/Empire Earth/User Interface Thread/EEUIFMGMainGroup.cpp`, Empire Earth.exe 0x651818;
  marked presentation): Selecting a cp market shows its own panel and a cloak effect. No general form carries it:
  EEAddCloakEffect and EERemoveCloakEffect are Art of Conquest's alone.
- `EECreatePlayCampaignEvent` (`src/Empire Earth/User Interface Thread/EEUIManager.cpp`, Empire Earth.exe 0x65b684;
  marked presentation): The campaign screen has no fourth campaign button. No general form carries it: as the campaign
  events.
- `EEUIManager::CreateUserDefinedControl` (`src/Empire Earth/User Interface Thread/EEUIManager.cpp`, Empire Earth.exe
  0x65bf72; marked presentation): The status bar's movie loops when the control table says so. No general form carries
  it: the status bar has no ctor with the flag in the base game.
- `UIManager::SetMusicVolume` (`src/Low-Level Engine/User Interface/UIManager.cpp`; marked presentation): Music stops
  when its volume is 0 and starts again when it is raised. No general form carries it: interface code.
- `UIManager::StartMusic` (`src/Low-Level Engine/User Interface/UIManager.cpp`; marked presentation): A track starts
  playing at once when none is playing. No general form carries it: interface code.
- `UITextLabel::ComputeTextLabelRect` (`src/Low-Level Engine/User Interface/UITextLabel.cpp`; marked presentation): Text
  labels sit on whole pixels. No general form carries it: interface code.
- `EEPlayIntroMovies` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`, Empire Earth.exe 0x538867; marked
  presentation): The intro plays the expansion's own movies (Art of Conquest: its developer's). No general form carries
  it: the movie list is code; both games take Art of Conquest's argument list (no movies when the command line hosts or
  joins a game).
- `EEInitializePart1` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`, Empire Earth.exe 0x5360ca; marked
  presentation): The game refuses to start without sound and says so (Art of Conquest's text, with its own string),
  where Empire Earth stops at an assertion. No general form carries it: start-up code, after the mods have started.
- `EEInitializeSounds` (`src/Empire Earth/Empire Earth/Empire Earth.cpp`, Empire Earth.exe 0x538360; marked
  presentation): The sound engine's failure to start is returned as false, not an assertion; both games take Art of
  Conquest's result (bool; Empire Earth's text returns true and its caller ignores it). No general form carries it:
  start-up code.
- `EEPlayer::Pay` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55be2c; marked simulation): Art of
  Conquest takes nothing of a resource the player has too little of, where the base takes every cost (a resource may
  go below zero), and under Metallurgy lets gold and iron pay each other's cost. No form carries the whole: the
  payment hook carries Metallurgy, and the short resource is a base rule changed, which no hook or number holds.
- `CMUCreateFlatMap` (`src/Empire Earth/Random Map/Random Map Generators/Default/CMU Map Generator.cpp`, Empire
  Earth's Default.dll 0x1000115e; marked simulation): Art of Conquest's generator gives each moon one flat clump of
  the moon's size, leaves the moons out of the players' share, and makes its flat clumps with its own argument list
  (no total size). No form carries it: three unrelated differences in one text (the owner's rule: never forced into
  one), and the clump classes' constructors differ between the games.
- `CMUCreateTrees` (`src/Empire Earth/Random Map/Random Map Generators/Default/CMU Map Generator.cpp`, Empire Earth's
  Default.dll 0x10001b86; marked simulation): Art of Conquest plants no forest for a moon, leaves the moons out of the
  players' share and makes its tree clumps with its own argument list. No form carries it: the moons are its
  generator's own, and the clump classes' constructors differ between the games.
- `CreatePlayerClumps` (`src/Empire Earth/Random Map/Random Map Generators/Default/Default.cpp`, Empire Earth's
  Default.dll 0x10006fd5; marked simulation): Art of Conquest makes land clumps for a moon also on a map with rivers,
  and its clumps take no total size and no team growth. No form carries it: the moon is its generator's own, and the
  clump classes' constructors differ between the games.
- `EETreeClumps::Claim` (`src/Empire Earth/Random Map/Random Map Generators/Default/EETreeClumps.cpp`, Empire Earth's
  Default.dll 0x10009bf7; marked simulation): a tree clump with no tree type takes the tree of the tile's terrain
  band. No form carries it: the base generator never makes such a clump (not shown by a tool), and the band's tree
  table is a member the base text does not fill.
- `InitializeDefines` (`src/Empire Earth/Random Map/Random Map Generators/Default/Unit10.cpp`, Empire Earth's
  Default.dll 0x1000c6d0; marked simulation): Art of Conquest's map scripts know four words more. No form carries it:
  the script's words are made in code and no registry holds them (a registry of script words would be the form, with
  `InitializeMapTypes` and `ParseLine` below).
- `InitializeMapTypes` (`src/Empire Earth/Random Map/Random Map Generators/Default/Unit10.cpp`, Empire Earth's
  Default.dll 0x1000d40c; marked simulation): Art of Conquest's map scripts know three map types and one epoch more.
  No form carries it: as `InitializeDefines` above.
- `ParseLine` (`src/Empire Earth/Random Map/Random Map Generators/Default/Unit10.cpp`, Empire Earth's Default.dll
  0x1000dfb6; marked simulation): Art of Conquest reads its four words and keeps a terrain region's bounds as whole
  numbers, where the base scales them by 0.01 (the members are of another type in each game). No form carries it: the
  words as `InitializeDefines` above, and the bounds are a base rule changed.
- `EETechTreeNode::IsResearchedAtStart` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, new, the start of a game;
  marked simulation): A game starts with the expansion's technologies by its own rule (Art of Conquest: kind 3 too, none
  still delayed). No general form carries it: the start's test is code.
- `EETechTreeNode::ResearchNode` (the wider slot, with the unit) (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`, not
  in the original; marked simulation): A technology is researched by the expansion's rule (Art of Conquest: kind 3 again
  and again, a research delay, the researching unit). No general form carries it: the research is code; the slot gives
  both games' nodes one table.
- `EEUCLand::ActionChanged` (`src/Empire Earth/Units/EEUCLand.cpp`, not in the original; marked simulation): Land units
  handle a new action the expansion's way (Art of Conquest: the radio man's order calls the paratroop plane, a rotting
  body leaves its blood stain). No general form carries it: the class's slot, code.
- `EEUCLand::CallParatroopPlane` (`src/Empire Earth/Units/EEUCLand.cpp`, not in the original; marked simulation): A land
  unit calls for its own transport (Art of Conquest: the paratroop plane flies in for the radio man). No general form
  carries it: Art of Conquest's slot (section 22's approved new virtual slot), which the base game never calls.

### Functions opened for override for Age of AI (2026-12-05)

Age of AI (Grille's mod: its own computer player, and rules of its own for movement, combat, walls, sight and map
generation) adds to functions of the game: its code runs, and calls the function underneath (`F$next`,
`include/ee/EEModOverride.h`), so it lies over Art of Conquest's override where both mods run. Each function below is
one Age of AI adds to and was not marked before; the mark, the `DEVIATION` line above it and, where the unit lacked it,
the include of `ee/EEModOverride.h` are the only changes to its unit (the function's text is as it was, and with no mod
running its slot holds that text: one indirect jump, and the body no longer put into its callers). The kinds are chosen
by what the game's own text writes: a function that writes anything the simulation reads is marked simulation, also
where Age of AI's own use of it only shows something. Where Age of AI acts at one call of a function that has others, it
tells the call by its override of the caller, which is marked too (here or in the ledger above). 82 functions
(`EEGameOptions::GetMapDimensions`, opened for Age of AI's three map sizes, is no longer: the mods' sizes are a
registry since 2026-12-10, "Map sizes past Gigantic: the mods' sizes in every list"; nor is
`EECivilizationManager::ApplyUpgrade`, opened for its civilization powers off: a mod answers `can_buy_civ_attribute`
since then):

- `EEAIGPGModifierLandAttackSubGroupRoutePlanner::GetCost` (`src/Empire Earth/AI
  Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, Empire Earth.exe 0x4141e8; marked ai): Age of AI takes the game's
  step cost and, for a player it runs, adds a weight times the summed attack of the known enemy defences whose range
  covers the step's tile, so that land attack routes go round towers. No general form carries it: the cost is this
  class's own formula (walls, gates, influence, terrain weights), the land sub-group makes the planner itself and not
  through a registry, and no weight slot or table names a defence's reach.
- `EECPASGAir::GiveGoal` (`src/Empire Earth/AI Thread/EECPASGAir.cpp`, Empire Earth.exe 0x442ad8; marked ai): Age of
  AI refuses an air sub-group's order to a unit while one of its landings leads the sub-group, or when the unit is a
  bomber its own air force has taken; otherwise it calls the function underneath and counts the order. No general form
  carries it: the function is the one place this class hands a unit its goal, it asks nothing but the unit's own
  state, and a registered sub-group class would replace the base game's air sub-group, which `EECPASGAirTransport`
  derives from.
- `EECPASGAir::Update` (`src/Empire Earth/AI Thread/EECPASGAir.cpp`, Empire Earth.exe 0x442dba; marked ai): Age of AI
  skips an air sub-group's update while one of its landings leads the sub-group (aircraft escorting the landing), for
  the players it runs, and otherwise calls the function underneath. No general form carries it: the update is the
  sub-group's state machine with no question asked before it runs, and a registered sub-group class would replace the
  base game's air sub-group, which `EECPASGAirTransport` derives from.
- `EECPASGLand::BuildMoveMask` (`src/Empire Earth/AI Thread/EECPASGLand.cpp`, Empire Earth.exe 0x4472a9; marked ai):
  Age of AI takes the member records whose unit is NULL out of the sub group's `mUnits` before the game's text runs,
  which reads `mUnits[i]->mUnit->GetUnitClass()` for every member unchecked and faulted in its games after an attack
  was called off. No general form carries it: the members must be changed before this text's own loop reads them, and
  no event is raised ahead of it; a NULL test in the loop itself would retire the override.
- `EECPASGLand::RequestPath` (`src/Empire Earth/AI Thread/EECPASGLand.cpp`, Empire Earth.exe 0x44bc57; marked ai):
  Before the game's route request runs, for a player it leads, Age of AI calls off an attack that is half citizens or
  whose target is no longer an enemy and rewrites the destination tile (and the sub group's target location) to an
  undefended building or a wall segment to breach; then the game's text runs with that destination. No general form
  carries it: the goal is the caller's argument, changed between `RequestPathToTask` and the path manager's request,
  where no event is raised, and the sub group is one the game itself made, not a registered class's.
- `EECPASGLand::Update` (`src/Empire Earth/AI Thread/EECPASGLand.cpp`, Empire Earth.exe 0x4491dd; marked ai): Age of
  AI returns without the game's text while its own landing leads the sub group (its soldiers are being boarded and
  landed by the mod), for the players it runs; otherwise the game's text runs. No general form carries it: the whole
  step of the state machine is left out per sub group and per tick, which no event or table decides, and the sub group
  is one the game itself made, not a registered class's.
- `EECPASGSea::Update` (`src/Empire Earth/AI Thread/EECPASGSea.cpp`, Empire Earth.exe 0x44ed11; marked ai): Age of AI
  returns without the game's text while its landing, its fleet or its outpost ferry leads the sea sub group, for the
  players it runs; otherwise the game's text runs. `EECPASGSubmarine` inherits this Update, so its sub groups pass
  through the override too. No general form carries it: the whole step of the state machine is left out per sub group
  and per tick, which no event or table decides, and the sub group is one the game itself made, not a registered
  class's.
- `EECPASGSeaTransport::Update` (`src/Empire Earth/AI Thread/EECPASGSeaTransport.cpp`, Empire Earth.exe 0x44fb92;
  marked ai): Age of AI returns without the game's text while its landing or its outpost ferry leads the transport sub
  group, or always when the mod runs the player's transports itself, for the players it runs; otherwise the game's
  text runs. No general form carries it: the whole step of the state machine is left out per sub group and per tick,
  which no event or table decides, and the sub group is one the game itself made, not a registered class's.
- `EECPASGStats::Add` (`src/Empire Earth/AI Thread/EECPASGSpaceTransport.cpp`, Empire Earth.exe 0x450554; marked ai):
  Age of AI returns for a NULL unit and otherwise calls the game's text; `EECPASGStats::Compute`, the only caller,
  hands it every member record's unit unchecked and the text reads `inUnit->mStats` first. No general form carries it:
  the test stands between Compute's loop and Add's first read, where nothing is raised or looked up; a NULL test in
  the text itself would retire the override.
- `EECPAttackCommander::TakeUnit` (`src/Empire Earth/AI Thread/EECPAttackCommander.cpp`, Empire Earth.exe 0x450e07;
  marked ai): Age of AI answers not taken, without the game's text, while it calls its groups off and for a unit its own
  land army, fleet or transports hold; otherwise the game's text runs and a unit taken is counted in its census. No
  general form carries it: the refusal must come before the game's text places the unit in a group or makes a new one,
  and both callers (`EECPPersonnel::DraftUnit`, `EECPAttackSubGroup::Disband`) call the member directly.
- `EECPAttackSubGroup::BuildMoveMask` (`src/Empire Earth/AI Thread/EECPAttackSubGroup.cpp`, Empire Earth.exe 0x45ad2f;
  marked ai): Age of AI takes the member records without a unit out of the sub-group's member vector, then runs the
  game's text, which reads `mUnits[i]->GetUnit()->mUnitClass` unchecked for every member. No general form carries it:
  the guard must run directly before the loop inside the virtual method, which is called only as `this->BuildMoveMask()`
  from `RefreshUnits`; `EECPASGLand` has a text of its own, which this mark does not reach.
- `EECPAttackSubGroup::GiveGoal` (`src/Empire Earth/AI Thread/EECPAttackSubGroup.cpp`, Empire Earth.exe 0x45cbea;
  marked ai): Age of AI returns false (the callers delete the goal) while its landing leads the sub-group or its
  fleet, massing, expansion, cover or transport code holds the unit; otherwise it may redirect a march, runs the
  game's text and counts the order. No general form carries it: the function is the one place the orders of the land
  and sea sub-groups to their units pass (`EECPASGAir` has a text of its own), every call of it is virtual, and its
  answer decides whether the goal is set.
- `EECPBuildManager::BuildingAbandoned` (`src/Empire Earth/AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x468218;
  marked ai): Age of AI checks first that the building's type's technology has a node in the player's tech tree and,
  without one, skips the game's text and raises a notice; the game's text takes `GetTechTree()->Get(theID)` and calls
  `theNode->GetCost` on it unchecked for the refund. No general form carries it: the test must stand before the body of
  this one member, which `EEUGBuildRepair::Abandon` calls directly.
- `EECPCivilizationManager::GetFishingBoatClass` (`src/Empire Earth/AI Thread/EECPCivilizationManager.cpp`, Empire
  Earth.exe 0x46d209; marked ai): Age of AI runs the game's text, then for its own players returns the newest fishing
  boat type the player's tech tree has available, keeping the game's answer when there is none. No general form carries
  it: the choice is three unit types written in the code by epoch (0x6c, 0x6d, 0xd3), read by the two callers
  (`EECPUnitManager::GetNumWorkers` and `RequestFishingBoats`), not a table a mod could fill.
- `EECPCombatManager::RespondToUnit` (`src/Empire Earth/AI Thread/EECPCombatManager.cpp`, Empire Earth.exe 0x472bc1;
  marked ai): When a wonder is started the game's computer player defends an own or allied one or sends its groups at
  an enemy's; Age of AI leaves that answer out for the players it runs unless its `wonder_reactions` setting is on
  (the default is off) and logs it, and calls the game's function for the other players. No general form carries it:
  the function's one caller is `EEComputerPlayer::WonderStarted`, and whether to defend or attack is its own test of
  the unit's owner, which reads no setting, table or registered class.
- `EECPPersonnel::UnloadTransport` (`src/Empire Earth/AI Thread/EECPPersonnel.cpp`, Empire Earth.exe 0x483d97; marked
  ai): Age of AI returns at once for a transport that belongs to one of its landings in progress or to an outpost
  ferry, so the idle-transport routine does not send it to unload; for any other transport it calls the function
  underneath. No general form carries it: the routine asks nothing before it picks a shore (its tests are of the
  unit's own state), there is no event to refuse it, and personnel is not a registered class.
- `EECPPlayerInteractionManager::SendChat` (`src/Empire Earth/AI Thread/EECPPlayerInteractionManager.cpp`, Empire
  Earth.exe 0x484eb3; marked ai): The two-argument overload, which picks one of a stock message's ten variants and
  posts it. Where the game's computer player would say a stock line (ids 12000 to 12500) an Age of AI player that has
  a personality line for the situation says its own and the game's is dropped (12500 dropped silently); otherwise the
  game's line is said. No general form carries it: the line is picked inside the function from the game's string
  resource by id and game time, and the eight calls in `EECPCombatManager` pass only a message id and a constant, so
  no table or event names the speaker's line.
- `EECPResourceManager::FerryGatherers` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48cc10; marked ai): Age of AI returns true without the function underneath for an outpost ferry, a transport it
  commands itself or a landing's transport, so the resource manager's gatherer ferry orders that transport nothing;
  for any other transport it runs the function underneath. No general form carries it: the function makes the unload
  goal first and orders the transport from it, with no event before, and which transports are left alone is the mod's
  own state, not a table; an override of the goal's constructor cannot refuse (the result of `new` is the caller's).
- `EECPResourceManager::GetIdleFarms` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48bfd0; marked ai): After the game lists the built farms nobody works, Age of AI takes the ones it holds dangerous
  out of the vector for the players it runs, before `AssignGatherers` sends idle citizens to them. No general form
  carries it: the list is a local vector of `AssignGatherers`, filled by a test in code (built, no users) and used at
  once; no event stands between and no data marks a farm as unsafe.
- `EECPResourceManager::TransportIdle` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48ce8f; marked ai): for an outpost ferry or a landing's transport whose finished goal was an unload, Age of AI
  runs the game's text (which queues the unload again at the goal's own destination for a detached transport still
  carrying cargo) only when the mod itself is unloading within 3 tiles of that transport's point, and otherwise
  returns without it. No general form carries it: the retry is a branch of this body that ends in
  `EEComplexUnit::QueueGoal`, which every goal of the game passes through, and no event stands before the retry.
- `EECPResourceManager::Update` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe 0x48d263;
  marked ai): Age of AI's turn for a computer player: it assigns the personality and settings on the first turn, calls
  the game's resource manager update, then runs every part of its own AI for that player (and its autotest tick). No
  general form carries it: the one caller is `EECPCivilizationManager`'s update, which calls the unit, resource and
  build managers' updates in a row with no event at this place; the `player_tick` event runs every physics tick for
  every player, not once per AI turn here.
- `EECPResourceManager::UpdateWantedGatherers` (`src/Empire Earth/AI Thread/EECPResourceManager.cpp`, Empire Earth.exe
  0x48d0a2; marked ai): After the game splits the gatherers over the resources by their needs (every 5 s, from
  `Update`), Age of AI writes its own wanted counts over the result for the players it runs and logs the state before
  and after. No general form carries it: the split is a formula in code over the needs and the resource units found,
  written straight into the manager's wanted counts, with no table or setting to carry another split.
- `EECPUnitManager::FindBuilder` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x48f463; marked
  ai): For a player it runs (not for a Dock or Navy Yard) Age of AI picks the free or gathering citizen on the place's
  land with the lowest distance plus the cost of the work it leaves, respecting its own claims; the game's pick is
  used for the other players, for docks and when it finds none. No general form carries it: the pick is the nearest
  idle citizen of a sorted list with the tests in code (path area, shore, farming), and its three callers
  (`FindBuilderForTile`, `FindBuilderForTarget`, `EECPWallManager`) take the result as it is.
- `EECPUnitManager::GetWantedCitizens` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x48eddb;
  marked ai): Age of AI orders citizens itself, so for the unit manager's request (`EECPUnitManager::Update`) it
  answers with the count the player has and no citizens are requested; the civilization manager's opening demand keeps
  the game's number. No general form carries it: the target is the population limit times the player's citizen
  percentage, computed here, and the same function serves both callers, so a number in data would change the opening
  demand too.
- `EECPUnitManager::Update` (`src/Empire Earth/AI Thread/EECPUnitManager.cpp`, Empire Earth.exe 0x490ad6; marked ai):
  Age of AI's override only notes that the unit manager's update is running and calls the function underneath, so that
  its override of `GetWantedCitizens` can tell this caller's citizen request from the civilization manager's opening
  demand. No general form carries it: `GetWantedCitizens` takes no argument that names its caller, and the citizen
  request is a block inside this function, not a function or an event of its own.
- `EECPWallManager::Update` (`src/Empire Earth/AI Thread/EECPWallManager.cpp`, Empire Earth.exe 0x499e20; marked
  ai): Age of AI returns without the game's wall update for a computer player it leads while its game_walls setting is
  off (the default), so that player plans and starts no wall of the game's; every other player gets the game's update.
  No general form carries it: the wall planning is one body run from `EECPCivilizationManager::Update` with no switch
  per player, and no event stands before it.
- `EEComputerPlayer::AddResource` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x42f783;
  marked ai): after the game's text Age of AI books the amount as the computer player's income: its income counters,
  the military account's share, the epoch account and the navy account. No general form carries it: no event tells
  of a resource added to a player, and the function is the computer player's own virtual text over
  `EEPlayer::AddResource`.
- `EEComputerPlayer::CatchUpEpoch` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x431533;
  marked ai): Age of AI returns without the game's text for a player it leads whose epoch pacing is its timer, so a
  human's new epoch does not pull that player's next advance forward; it also calls the function itself to give the
  computer players the same catch-up after another computer player's epoch. No general form carries it: the catch-up
  times are members read by one body, which draws from the game's random generator and has no switch to leave it out.
- `EEComputerPlayer::ChooseUnitsToKill` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe
  0x430d40; marked ai): while its fleet leads a player's warships Age of AI returns 0 without the game's text for the
  call the naval maintenance makes, so no unit of the player is queued to be killed to make room for ships; the other
  callers get the game's choice. No general form carries it: the scorer classes are made on the callers' stacks, not
  by a registry, and no event stands before a unit is queued to be killed.
- `EEComputerPlayer::Pay` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43f53d; marked ai):
  Age of AI copies the player's stock, runs the payment, then counts it (to learn how many units a training queued),
  sums what was spent per resource, logs an overdraft and books what the gold and iron bought. No general form
  carries it: the payment question of `EEPlayer::Pay` is asked before the money is taken and never for an epoch,
  which this function makes free without calling `EEPlayer::Pay`, so no event gives the stock before and after every
  call.
- `EEComputerPlayer::Update` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe 0x43f91a; marked
  ai): for a player it leads Age of AI plays the whole turn with its own computer player and does not run the game's;
  otherwise it clears the game options' scenario flag for the duration of the game's turn and restores it after, so
  the computer player plans in a scenario as in a skirmish. No general form carries it: the turn is one body called
  from the round robin of `gArtificialIntelligence`, the computer player is not made by a registry, and no event
  stands around the turn.
- `EEComputerPlayer::WorkOutPopulation` (`src/Empire Earth/AI Thread/EEComputerPlayer.cpp`, Empire Earth.exe
  0x42f7a5; marked ai): after the game has set the cap from the largest human population, Age of AI sets
  `mPopulationCap` of a player it leads to the game's unit limit when that player's difficulty has pop_follow_human
  off. No general form carries it: the weights are the `gCPBehaviors` numbers shared by all computer players, with no
  value per player, and the body has no switch that leaves the humans' count out for one player.
- `EESendGroupCommand` (`src/Empire Earth/Communications/EEClient.cpp`, Empire Earth.exe 0x4b12a2; marked simulation):
  Age of AI spreads the transports of an unload order to their own tiles, then lets the game show the order's command
  markers. No general form carries it: the event list has one for the markers (`command_marker`, since 2026-12-10)
  but none for the group order, and the function is a free function the group's and the messages' texts call
  directly (the unload command 0xbb at `EEActiveGroup.cpp`:634), so no registered class stands there.
- `EEMGameSpeed::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b6bd4; marked
  simulation): Age of AI turns a requested speed above 2.5 into 2.5 and a step multiplier of its own (it rewrites the
  message's `mSpeed`), runs the function underneath and shows the speed in a chat line. No general form carries it:
  the function is the one call `gWorld.SetGameSpeed(mSpeed)`, no table holds a speed limit there and the event list
  has none for a speed change.
- `EEMHaltSelectedGroup::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b73c9; marked
  simulation): before the game's halt clears the goals of the sender's selected units, Age of AI takes them out of
  their formation marches. No general form carries it: the event list has none for a halt order
  (`unit_action_changing` comes per unit and does not name the order).
- `EEMInGameChat::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4b78c7; marked
  simulation): Age of AI finds the human sender; a local line that starts with '>' goes to its test console, the words
  "sieg" or "victory" claim the victory over the sender's vassals on every machine, the local player's other lines go
  to its language model, and a refused claim adds a line naming who still holds out; the game's text runs on every
  path. No general form carries it: the event list has none for a chat line, and the line is shown and stored as the
  scenario's last chat text inside this one function.
- `EEMPayTribute::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4ba6be; marked
  simulation): Age of AI reads the message's five amounts, receiver and sender, lets the game pay the tribute, then
  records it in its history and raises its receiving computer player's opinion of the giver, with a line of thanks and
  a peace offer asked again. No general form carries it: the event list has none for a tribute, and the payment
  (AddResource, AddTribute) is this one function's text.
- `EEMResign::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4bb906; marked
  simulation): when a human resigns while every other player still in the game has submitted to him, Age of AI gives
  him the victory (their vassals resign) and does not run the game's resignation; otherwise the function underneath
  runs. No general form carries it: the event list has none for a resignation, and an event could not keep the game's
  text from removing the player.
- `EEMStopActiveGroup::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4bf2d7; marked
  simulation): before the game's stop runs, Age of AI takes every unit of the sender's selection out of its formation
  march and drops its queued marches, so that the march does not walk the unit back to its spot. No general form
  carries it: the event list has none for a stop order (`unit_action_changing` comes per unit and does not name the
  order).
- `EEMUnloadTransport::Execute` (`src/Empire Earth/Communications/EEMessage.cpp`, Empire Earth.exe 0x4bf756; marked
  simulation): Age of AI remembers the message while the game's unload order runs, so that its work at the command
  markers knows the order, and if no marker call came during it spreads the selected loaded transports to their own
  unload tiles afterwards. No general form carries it: the event list has none for an unload order (`cargo_unloaded`
  comes when cargo leaves), and the order's steps are this one function's text.
- `EEToHitTable::GetAttackFactor` (`src/Empire Earth/Database/EETerrainTypeTable.cpp`, Empire Earth.exe 0x4d5f2c;
  marked simulation): Age of AI answers the factor itself: the game's early outs (a class that cannot be attacked, a
  missing player), then the plain table's entry (`gU4E8708`) times a factor from its settings per difficulty, in
  place of the game's choice among its three tables by difficulty and by which side is human. No general form
  carries it: the choice of table is code inside the function, read by every caller (hits, the computer player's
  estimates, the target searches), and an event on damage dealt sees direct hits only.
- `EEFormation::Arrange` (`src/Empire Earth/Formations/EEFormation.cpp`, Empire Earth.exe 0x4d7e0b; marked
  simulation): after the game has filled the group's slots, Age of AI lays the whole formation out again from each
  unit's own size and rank and rewrites every slot's position and heading, and keeps the slots and the group for its
  march in formation. No general form carries it: the formation kinds are created by a switch in
  `EEFormation::Create` and give only `Place`, which does not receive the group; the layout over the whole group is
  this one function.
- `EEEffectManager::CreateEffect` (`src/Empire Earth/Graphics Thread/EEEffectManager.cpp`, Empire Earth.exe
  0x4fb6d4; marked simulation): Age of AI lets the game make the effect and remembers the command confirmation effect
  of a right click (its handle, which the manager gives the effect as it adds it), so that it can put its own circles
  per transport in its place. No general form carries it: the registered effect classes (`gPointEffectClasses`) make
  an effect of a kind but are not told which call asked for it, and the handle is given only after they return.
- `EERenderObject::FillUnit` (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`, Empire Earth.exe 0x502622;
  marked presentation): after the game fills a unit's render record, Age of AI shears a farm's transformation onto
  the ground's slope and notes the models of ambient objects, resource sites and wall pieces to bend or cut where
  they are drawn. No general form carries it: the record is filled and filed in the render lists inside this
  function, once per drawn unit on the graphics thread, with no table or class between the fill and the lists.
- `EEMiniMap::TellTileVisibility` (`src/Empire Earth/Map/EEMiniMap.cpp`, Empire Earth.exe 0x514a8a; marked
  presentation): after the game counts a tile's sight into its mini map cell (the low byte of the tile's count, less
  one), Age of AI adds the rest of the 16-bit count with the game's own cell count, so the cell's count matches the
  tile's. No general form carries it: the loop's bound is the byte `EETile::GetVisibility` returns, read inside the
  function, and the cell counts are the mini map's own array.
- `SaveGame` (`src/Empire Earth/Persistent/EESaveLoad.cpp`, Empire Earth.exe 0x540aca; marked simulation): Age of AI
  copies the file and folder names, switches the local player back from its god mode to the computer's own player for
  the time of the save, calls the game's save and, when it returned 0, writes its own state file (the save's name with
  .ageofai) beside it and tells the editor's test play. No general form carries it: no event of kModEvents announces a
  save's start or end, and the callers (`EEMLoadOrSaveGame::LoadOrSave`, `EEConvertGameFile`,
  `EEUserInterface::SaveAndTestScenario`) call the function directly.
- `EEPMNaval::Step1` (`src/Empire Earth/Physics Thread/EEPMNaval.cpp`, Empire Earth.exe 0x54ee13; marked simulation):
  Age of AI leaves a ship that has no goal standing for that step and logs it, and calls the game's step for every
  other ship: the game's text reads the goal location through `mGoalState` with no test when the ship neither attacks
  nor heals. No general form carries it: the read is inside the step's own text, no event stands before a model's
  step, and a class registered in `gPhysicsModelClasses` takes the ships' slot whole, the game's model deleted, for
  one test.
- `EEPhysics::UpdateWeather` (`src/Empire Earth/Physics Thread/EEPhysics.cpp`, Empire Earth.exe 0x547b6b; marked
  simulation): at the first step of a new random map game Age of AI sets the start hour and switches the day/night
  clock on from its settings, then calls the game's day and wind step; set before the game starts, the hour is put
  back by the game's start. No general form carries it: no event announces a game's first step; `player_tick` is
  announced just before the call in `EEPhysics::Tick`, but once for every player.
- `EEPhysicsModel::Accelerate` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x54858e;
  marked simulation): Age of AI takes the game's new speed and gives a land unit or hovercraft of a formation march
  the march's speed with catch-up instead; for a ship it first lengthens the distance by the way beyond a leg's end
  that passes on to a queued move, so the ship does not brake there, and gives a ship sliding to its spot its bow-ward
  speed. No general form carries it: the land, hovercraft, ship and submarine models have no `Accelerate` of their
  own, the speed rule is code with no number or event in it, and a registered model class takes a slot whole.
- `EEPhysicsModel::AfterStep` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x549e61; marked
  simulation): for a moving ship, submarine or land unit Age of AI replaces the game's contact step by its own
  hull-against-hull separation (friendly units slip past, ships drift) and applies the push through the model's
  `Move`; a unit at rest and every other model get the game's text. No general form carries it: the land, ship,
  submarine and helicopter models' own `AfterStep` only call this one function (the sea animal's calls the
  submarine's), so a class registered in `gPhysicsModelClasses` would be needed for each slot and each would take its
  slot whole; contact resolution has no event.
- `EEPhysicsModel::SpeedMode` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x548645; marked
  simulation): Age of AI takes the game's decision (2 hold, 3 accelerate, 4 brake) and, for a ship or submarine whose
  waypoint lies more than 45 degrees off the bow while its route goes on, answers so that the ship keeps the speed of
  the widest free turning circle that reaches the point; other models' units get the game's answer. No general form
  carries it: the ship and submarine models inherit the base function, whose sharp-turn test (0.7853982 either way)
  and braking rule are constants and tests in its text, not data a mod could set.
- `EEPhysicsModel::TurnToward` (`src/Empire Earth/Physics Thread/EEPhysicsModel.cpp`, Empire Earth.exe 0x5484d9;
  marked simulation): Age of AI changes the point a land unit, hovercraft, ship or submarine is turned toward (its
  formation point on a march, a point sliding ahead along its route so it rounds corners in arcs, the goal's facing
  for a ship sliding sideways to its spot), then calls the game's turn with that point; on a formation march it
  overwrites a ship's turn rate and heading after. No general form carries it: those four models inherit the one base
  function (the airplane, air animal and sea animal models define their own), the target point is an argument of the
  call, and no event or table stands between the model's step and its turn.
- `EEPlayer::RefreshTerrainVisibility` (`src/Empire Earth/Player/EEPlayer.cpp`, Empire Earth.exe 0x55bc4e; marked
  presentation): after the game has copied the viewed player's visibility of every tile into the terrain mesh's sight
  counts (the low byte of the tile's entry), Age of AI writes each tile's whole 16-bit count there. No general form
  carries it: the copy is a loop over the map in code with four direct callers (the units' restart and refresh, a
  player's move to another slot, a change of stance), and no event stands after it.
- `EERandomMap::CreateRandomMap` (`src/Empire Earth/Random Map/EERandomMap.cpp`, Empire Earth.exe 0x66d402; marked
  simulation; the static one of seven parameters, not the member of the same name): when the map type's name is Age of
  AI's own it makes the whole map itself (ground, objects, each player's capitol and citizens, the view's start) and
  returns 0 without the game's generator, plug-in or script; any other type goes to the function underneath. No
  general form carries it: a generator here is a row of the generators' list run by the game's own plug-in and script,
  and no registered class makes a map in their place.
- `EEUIEDSOpen::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEDiplomacyEvents.cpp`, Empire Earth.exe 0x5c3a3a;
  marked presentation): after the game has filled the diplomacy form Age of AI rewrites the civilization label of each
  vassal's row to the civilization and its vassal text. No general form carries it: the form's open event is this
  class, set by the game's text, and no event follows the fill; the rows' labels are filled in code, not from a table.
- `EEUIELEActivateMultiPlayerClient::ProcessEvent` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire
  Earth.exe 0x5ceb65; marked presentation): Age of AI notes that this PC joined a multiplayer game, so that its
  options button stays hidden, and forgets an earlier lobby's host options, runs the game's set-up of the lobby, then
  brings the button up to date. No general form carries it: the lobby's opening is three event classes of the game and
  no event names which of them ran.
- `EEUIELEActivateMultiPlayerServer::ProcessEvent` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire
  Earth.exe 0x5ce4bd; marked presentation): Age of AI notes that this PC hosts and forgets an earlier lobby's host
  options, runs the game's set-up of the lobby, then brings its options button up to date. No general form carries it:
  the lobby's opening is three event classes of the game (host, client, single player) and no event names which of
  them ran.
- `EEUIELEActivateSinglePlayer::ProcessEvent` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire Earth.exe
  0x5cecd9; marked presentation): Age of AI notes a single-player set-up and forgets an earlier lobby's host options,
  runs the game's set-up of the lobby, then brings its options button up to date. No general form carries it: the
  lobby's opening is three event classes of the game and no event names which of them ran.
- `EEUIELEGameMapType::ProcessEvent` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire Earth.exe 0x5cfb5b;
  marked simulation: the game's text writes and sends the map type): after the game has handled a change of the map
  type box Age of AI shows its options button beside the list when its own map type is chosen, else hides it and gives
  the list its width back. No general form carries it: the box's event is this class, set by the game's text, and no
  event follows a change of a lobby box.
- `EEUIELEGameType::ProcessEvent` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire Earth.exe 0x5cf2e5;
  marked simulation: the game's text writes and sends the options' load type): after the game has handled a change
  of the game type box (random map, saved game, scenario) Age of AI refits the map type list's width and shows or
  hides its options button. No general form carries it: the box's event is this class, set by the game's text, and no
  event follows a change of a lobby box.
- `LobbyCheckStart` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire Earth.exe 0x5c9d54; marked
  presentation): Age of AI runs the game's check and, when it passes on a multiplayer host with its own map type and
  more than one human, sends the host's map options to every PC before the game's start-loading message. No general
  form carries it: the check is a free function with one caller, `EEUIELEStart::ProcessEvent`, which sends start
  loading directly after it; no event stands between the two.
- `LobbyUpdateForm` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`, Empire Earth.exe 0x5cacb8; marked
  presentation): after the game has brought the visible lobby up to date Age of AI makes its options button when the
  form has none, then fits the map type list and the button to what is chosen. No general form carries it: the refresh
  is a free function called from two places in code, and no event tells a mod that the lobby was refreshed or rebuilt.
- `EEUIEMGChangeGameSpeed::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEMainGameEvents.cpp`, Empire Earth.exe
  0x64a2a3; marked simulation): Age of AI gives the two speed keys its own ladder (0.25 to 2.5, then 5, 10, 20 and
  40), so that a key press sends the next speed of it; the locked-speed test stays. No general form carries it:
  the game's text adds one step (world table value 0x2c) within two limits (value 0x2b), three numbers that cannot
  say a ladder of uneven steps, and the event is made by the main game form, not by a registry.
- `EEActiveGroup::ComputeValues` (`src/Empire Earth/Units/EEActiveGroup.cpp`, Empire Earth.exe 0x5dce49; marked
  simulation): after the game's text has recomputed the group's speeds, Age of AI sets the speed of a group it has
  put on the march together to the slowest unit's (`mMinSpeed`) instead of the average capped at world table value
  0x31 times the slowest. No general form carries it: the cap factor is one number for every group and cannot name
  the groups that march, and no event is announced after the recomputation.
- `EEComplexUnit::LastDereference` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ed71e; marked
  simulation): Age of AI skips and logs the release of a unit that is already released (`mIsNodeFreed` set and no
  tile node) or still valid (`mIsValid`), so that the pool never hands one block to two units; otherwise the game's
  release runs. No general form carries it: the text is three statements (`FreeNode`, the count to 0,
  `sMemoryPool.Delete`) with no test and no event, reached only through the virtual table from the inline
  `Dereference` of `ee/EEUnit.h`.
- `EEComplexUnit::SetGoal` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5f05bd; marked
  simulation): when a goal is set with the current one kept on a queue that is not empty, the game reads
  `mCommand->mType` unchecked; Age of AI first puts a unit that has no command into the idle action, then lets the
  game's text run. No general form carries it: the read is a statement in the middle of the function with no event
  before it, and a unit's command is no table's entry.
- `EEComplexUnit::StepAside` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Empire Earth.exe 0x5ed8c3; marked
  simulation): Age of AI answers false without the function underneath when the unit's action is
  `kActionWaitForOpenPosition` and its goal is not an `EEUGGather`; the game's text calls `FindGatherSpot` on the
  `dynamic_cast`'s result unchecked there. In every other case it runs the function underneath. No general form
  carries it: the cast and the call on its result are in the function's own text with no event between them, and the
  callee `EEUGGather::FindGatherSpot` could only be guarded by a call with a NULL object.
- `EEBuildWallGhosts` (`src/Empire Earth/Units/EEGhostUnit.cpp`, Empire Earth.exe 0x5f4a1c; marked presentation):
  Age of AI replaces the caller's tiles by the ones the wall will really be built on before the game's text makes
  the ghosts, then joins the ghosts and fits them to the ground; only the picture of the wall being placed. No
  general form carries it: the tiles and corners come as arguments from its one caller
  (`EEFOFindNewTargetNearOldTarget.cpp`:584) and the ghosts are made in the loop with no event after it.
- `EEGroup::RequestPath` (`src/Empire Earth/Units/EEGroup.cpp`, Empire Earth.exe 0x5f670a; marked simulation): with
  its ship routes on, Age of AI reads the cluster's units (`EEGroupCluster::mUnits`) and, when every one is a unit it
  routes itself, asks no shared path for the cluster, so that each ship asks for its own whole route; a mixed or other
  cluster goes to the function underneath. No general form carries it: the function asks the path manager for the path
  itself, with no event before it, and whether a cluster gets a shared path is a test of its units, not a number or a
  table (one caller, `EEActiveGroup::RequestPaths`).
- `EEUCBasicCitizen::FindNextResource` (`src/Empire Earth/Units/EEUCBasicCitizen.cpp`, Empire Earth.exe 0x5ff50c;
  marked simulation): Age of AI runs the function underneath and, for a hunter of a player it plays whose pick is a
  living wild animal, gives NULL instead when the animal already has 4 hunters or when its herd is to be kept (before
  farms); the citizen then waits for the mod's next look. No general form carries it: both callers (`EEUGGather.cpp`)
  hand the result straight to `EEUGGather::SetResource`, so no event stands between the pick and its use, and the
  refusal is a test of the animal's hunters and the mod's own state, not a table.
- `EEUGBuildRepair::ReplaceUnit` (`src/Empire Earth/Units/EEUGBuildRepair.cpp`, Empire Earth.exe 0x60d759; marked
  simulation): Age of AI returns without the function underneath when the replacing unit is NULL (citizens working on
  a gate: `RetargetGatePart` passes `EEGetAttackPart`'s result in unchecked), so the goal keeps its building; the
  game's text reads `inNew->mPlayer` unchecked. No general form carries it: the read is in the function's own text, a
  virtual method of the goal with no event before it; a NULL test in the source would change the original code.
- `EEUnit::MoveTo` (`src/Empire Earth/Units/EEUnit.cpp`, Empire Earth.exe 0x616f9d; marked simulation): Age of AI
  brings a tile outside the map's square, other than the game's own (-10000, -10000) of an off-map unit, back to the
  nearest tile on the map, moves the unit's position there too, then runs the function underneath. No general form
  carries it: the function has no bounds test and no event before it writes the tile, region and influence tables and
  calls `gWorld.ResortUnit`, and the tile must be changed before that text runs.
- `EEUnitAction::Evaluate` (`src/Empire Earth/Units/EEUnitAction.cpp`, Empire Earth.exe 0x619ff5; marked simulation):
  Age of AI guards the two calls of a unit's AI step: when the unit's action is NULL at the second call (after its
  finished goals were dropped), or the answer is 1 with no next action, it puts the unit into the idle action and
  answers 0 instead of running the game's text. No general form carries it: `unit_action_changing` is announced after
  both calls, and no table or registered class stands between `EEComplexUnit::AIStep` and its action.
- `EEComplexUnit::GetInverseMaxVelocity` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth.exe 0x626391; marked
  simulation): Age of AI returns one over the unit's speed when speed times the game's answer is above 1 (a ship its
  formation speeds up past its top speed), so `EEUnitClass::UpdateRipples` never makes ripples faster than at top
  speed. No general form carries it: the rate is computed in code from the unit's stats or its active group, no event
  is announced there and no table holds it; the result steers the saved `mWakeTimer`, hence simulation.
- `EEMakeBuilding` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62ef8a; marked simulation): after the game's text has created the site and taken its price, Age of AI stands a
  leaning unit type onto the ground (the unit's matrix) and, for a tower, notes its tiles so that wall ends in line
  with it become pieces into it. No general form carries it: `unit_placed` is another moment (announced from
  `EEPlayer::UnitPlaced`, only while the game screen is up and no saved game loads), and the site is made in code by
  its three callers, with no table or registered class between.
- `EEMakeWallJunctions` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x62e73b; marked simulation): after the game's text has turned the pieces with three or more wall neighbours into
  plain pieces, Age of AI refits every piece of this layout and the older wall pieces around them onto the ground,
  empties its list of the layout and notes the area for its joins pass. No general form carries it: no event marks the
  end of a wall layout (the two callers are `EEPlanWall` and `EERandomMap::PlaceWall`), and the pieces' matrices are
  written in code.
- `EEShapeWall` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Empire Earth.exe
  0x638628; marked simulation): after the game's text has set a wall piece's frame set and matrix, Age of AI fits the
  piece onto the ground (it rewrites the unit's matrix) and keeps it in its list of the layout under way, for the refit
  at the layout's last step. No general form carries it: no event is announced as a wall piece is shaped (its three
  callers are `EEPlanWall` twice and `EERandomMap::PlaceWall`), and the shape is computed in code, not read from a
  table.
- `RTSMap::ExploreUnseen` (`src/RTS Engine/Map/RTSMap.cpp`, Empire Earth.exe 0x5190ae; marked simulation): Age of AI
  does nothing here when the call comes from the first update of one of its own computer players (it knows the call by
  being inside its override of `EEComputerPlayer::Update`), so that player starts with the map unexplored; the cheat's
  and `EEWorld`'s calls run the game's text. No general form carries it: the reveal is an unconditional call in
  `EEComputerPlayer::Update`'s start-up, with no setting, event or table to turn it off.
- `RTSMiniMap::Ping` (`src/RTS Engine/Map/RTSMiniMap.cpp`, Empire Earth.exe 0x519bc1; marked presentation): Age of AI
  leaves out the battle flag of the mini map when the hit that asks for it came from the local player's own unit (it
  remembers the attacking player's number while `EEUnit::TakeHit` runs underneath its own override); the damage stays.
  No general form carries it: Ping receives only the map point, the `unit_damaged` event is a notification that cannot
  hold the flag back, and a question event in TakeHit would be silent under Art of Conquest, whose own TakeHit text
  calls Ping too.
- `RTSTile::AddSight` (`src/RTS Engine/Map/RTSTile.cpp`, Empire Earth.exe 0x519f4f; marked simulation): Age of AI
  replaces the add of one viewer to a tile's count for a player: it keeps the count in the player's whole 16 bits and
  writes it so that the low byte still reads 0, 1 or 2 and above, where the game's text stores 2 again whenever the
  low byte reads 0 (a tile with 256 viewers). No general form carries it: the count is arithmetic on the tile's
  visibility word inside this function, read through the inline `GetVisibility` (& 0xff); no event, table or
  registered class stands between the callers and the word. Goes with `RTSTile::RemoveSight`.
- `RTSTile::RemoveSight` (`src/RTS Engine/Map/RTSTile.cpp`, Empire Earth.exe 0x519e26; marked simulation): Age of AI
  replaces the removal of one viewer from a tile's count for a player: the whole 16-bit count less one while it is
  above 1, written so that the low byte reads as before, where the game's text tests the low byte only. No general
  form carries it: the count is arithmetic on the tile's visibility word inside this function; no event, table or
  registered class stands between the callers and the word. Goes with `RTSTile::AddSight`.
- `RTSUnit::FreeNode` (`src/RTS Engine/Units/RTSUnit.cpp`, Empire Earth.exe 0x628bc6; marked simulation): Age of AI
  runs a guard before the game's text: when the unit's tile node is set and still has a next or previous link, it
  takes the unit out of its tile's chain with the game's own `RTSUnit::Unlink`, then lets the node be deleted as
  before, so a node freed while linked leaves no dangling link in the chain. No general form carries it: the delete of
  the node is a statement of this function with no event before it, and no table or registered class decides it.

### Functions opened for override for Age of AI (2026-12-10)

Age of AI's per-shot and per-step rules, its formations and its editor undo, opened for any mod as the 2026-12-05
list above, each a function a mod's override lies over in load order and calls the function underneath (`F$next`).
Unlike that list, three of these change their unit's text besides the mark (a function of its own, one text of both
games, a store made a call), and each line names the entry that says so; with no mod running each slot holds the
game's text: one indirect jump, and the body no longer put into its callers. 5 functions:

- `EEMiniMap::RedrawRect` (`src/Empire Earth/Map/EEMiniMap.cpp`, Empire Earth.exe 0x520115; marked presentation):
  the mini map's terrain redrawn over a box of the map, a virtual (+0x08) whose only callers are the scenario editor's
  three paint tools, after each box of ground they changed (`EESEAPaintElevation`, `EESEAPaintMoutains`,
  `EESEAPaintTerrain`; left, right, top, bottom as they pass them). Age of AI's editor undo keeps the ground the paint
  tools change: it takes the ground at `editor_action`'s "before" and keeps only the box this gives it after. No
  general form carries it: the box is worked out inside each paint tool's `Virtual4` and handed to the mini map alone,
  with no event or table between; `editor_action` tells the action, not the ground it changed.
- `EEActiveGroup::MakeSlotGoal` (`src/Empire Earth/Units/EEActiveGroup.cpp`, not in the original; marked simulation):
  LayOutFormation's move goal of a unit at its slot. Age of AI gives each unit its own planned spot and facing in its
  group's formation, the goal its march follows. No general form carries it: the goal is made inside LayOutFormation's
  loop over the slots, with no event or table between the slot and the goal; the function is new ("LayOutFormation's
  slot goal is a function of its own (2026-12-10)").
- `EEComplexUnit::StartReloadTimer` (`src/Empire Earth/Units/EEComplexUnit.cpp`, Art of Conquest 0x5fea22; marked
  simulation): the reload's start after a shot. Age of AI gives Empire Earth's units Art of Conquest's wait, the
  reload time scaled by a random 80-120% (world value 87), and calls the function underneath. No general form carries
  it: the time is a store with a draw of the game's generator, code, at four callers; Empire Earth's text of it is new
  ("The reload's start is a function in both games (2026-12-10)").
- `EEFindDropLocation` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Art of Conquest
  0x64939d; marked simulation): where a shot or a dropped unit lands. Age of AI leads moving targets, steers homing
  missiles to where an aircraft will be, and keeps the target a launcher's missiles in flight will already kill. Its
  callers are the shot, the range tests the target search and the units' reach ask (`EECanBallisticHit`,
  `EEGetHitDistanceSquared`), homing missiles at each step, aircraft's and air animals' attack and bombing runs, and
  the unit AI: an override that leads a target moves the range tests' point too. One text of both games (the Art of
  Conquest tree has none; its texts call the exe's). No general form carries it: the point is worked out from the
  model's drop point and the target's tile, with no event or table between them and the callers.
- `EEUUTargetSearch::IsCandidate` (`src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, Art of
  Conquest 0x64ffca; marked simulation): whether a unit is a candidate of the automatic target search. Age of AI lets
  attack-moves pass buildings that cannot shoot, and a resigned player's roaming soldiers skip buildings, then asks the
  function underneath. No general form carries it: the test is called per unit of each tile the search walks, with
  no event or table between; it is one text out of line now ("The target search's candidate test is Art of Conquest's
  text in both games, out of line (2026-12-10)").

### LayOutFormation's slot goal is a function of its own (2026-12-10)

- **Code:** `EEActiveGroup::LayOutFormation` (`src/Empire Earth/Units/EEActiveGroup.cpp` and Art of Conquest's text,
  `src/Art of Conquest/Empire Earth/Units/EEActiveGroup.cpp`); the new `EEActiveGroup::MakeSlotGoal`
  (`EEActiveGroup.cpp`, outside the two-game guard; `include/ee/EEPlayer.h`).
- **The original's behaviour:** LayOutFormation gives each unit of a location goal the move goal at its slot, made
  inline: `new EEUGLocation` of the slot's point, the group's goal's flags and the slot's heading.
- **What we do:** that goal is made by `MakeSlotGoal(unit, the group's goal, the slot's point, the slot's heading)`,
  opened for override (the list above), and both texts call it. Art of Conquest's text, carried by its module, calls
  the exe's slot, so a mod's override is reached in both games.
- **Consequences:** none without a mod: the same constructor with the same operands in the same order, one call
  through the slot.
- **Off switch:** none needed; no running mod with an override of `MakeSlotGoal`.

### The reload's start is a function in both games (2026-12-10)

- **Code:** `EEComplexUnit::StartReloadTimer` (was `Fn1FEA22`, Art of Conquest 0x5fea22; `include/ee/EEUnit.h`):
  Empire Earth's text of it, new (`src/Empire Earth/Units/EEComplexUnit.cpp`, in the two-game guard), and Art of
  Conquest's (`src/Art of Conquest/Empire Earth/Units/EEComplexUnit.cpp`); Empire Earth's `EEUnitClass::FireShot`
  (twice), `EEUGAttackGround::Step` and `EEUGAttackUnit::Step` call it; Art of Conquest's texts of the same four calls
  take the new name.
- **The original's behaviour:** Empire Earth stores the reload at the four places inline (`SetReloadTimer`); Art of
  Conquest calls its function 0x5fea22 there, which stores the time scaled by a random draw between world value 87's
  two numbers.
- **What we do:** Empire Earth's text of the function is the plain store, opened for override (the list above), and
  Empire Earth's four places call it. Art of Conquest's text is its module's override of it. Under Art of Conquest the
  four callers are its carried texts, which call its text inside its module (`ee/EEModOverride.h`: "Inside the
  module, a call of F ... is the module's own definition"), so another mod's override is reached from none of them
  there: its reach is even (`EEUGAttackGround::Step` is left carried for it, though once both call the function it is
  Empire Earth's text; one text would reach an override from ground attacks alone). A mod that undoes Art of
  Conquest's variation under it has no form here.
- **Consequences:** none without a mod: the same store at the same four places, through the slot.
- **Off switch:** none needed; no running mod with an override of `StartReloadTimer`.

### The target search's candidate test is Art of Conquest's text in both games, out of line (2026-12-10)

- **Code:** `EEUUTargetSearch` (`include/ee/EEUnitUtilities.h`, back from both trees'
  `EEFOFindNewTargetNearOldTarget.cpp`) and `EEUUTargetSearch::IsCandidate` (`src/Empire Earth/User Interface
  Thread/EEFOFindNewTargetNearOldTarget.cpp`, outside the two-game guards; Art of Conquest's copy of the struct and
  its definition of the test gone from its tree).
- **The original's behaviour:** Empire Earth's test is inline in the struct (Empire Earth.exe 0x639993): an enemy's
  live unit that is not disabled. Art of Conquest's (0x64ffca, a COMDAT) also keeps a disabled unit a time warp
  protects (`IsProtected`). Each tree had its copy of the struct, the two the same but for the test.
- **What we do:** one struct in the header, so that a mod's override reads its members, and Art of Conquest's text of
  the test, out of line, in both games, opened for override (the list above). The tile searches of both trees call
  it through the slot, so an override stacks in either load order.
- **Why Empire Earth's game is unchanged:** Empire Earth never sets a protecting reason (`IsProtected` is false
  there, `EEComplexUnit::IsProtected`), so the test is Empire Earth's.
- **Consequences:** none in play; the calls go through the slot and are no longer inlined (a hot loop of the target
  search).
- **Off switch:** none.

### Art of Conquest's text of EEMPathTo::Execute lays its fifth kind of group over the function underneath (2026-12-10)

- **Code:** `EEMPathTo::Execute`, Art of Conquest's text (`src/Art of Conquest/Empire Earth/Communications/
  EEMessage.cpp`), its module's build only (`EE_MOD_NATIVE`; the `--game aoc` build keeps the text as it was).
- **The original's behaviour:** Art of Conquest's text snaps the point onto the map and off blocking large units,
  then moves the selection's groups of kinds 1 to 5 (the fifth its space units, "A selection's sixth kind of group"
  below); Empire Earth's text, the same lines, kinds 1 to 4. As the module's override it called nothing underneath, so
  another mod's override of the function (Age of AI's) earlier in the load order never ran.
- **What we do:** in the module the text calls the function underneath (`F$next`: Empire Earth's text, or a mod's
  override laid over it), which snaps the point and moves kinds 1 to 4, then moves kind 5 to the point it left in
  `mX`, `mY`, at its tile's height (0 at least), as the loop did. Nothing runs when the selection has no first unit,
  as before. Kinds 1 to 5 still go in order, each with its acknowledgement's random draw.
- **Consequences:** none in Empire Earth's game; Art of Conquest's game computes what it computed (the two texts
  differ only in the loop's end). With a mod's override underneath, its groups take kinds 1 to 4 (Age of AI's queued
  layout) and Art of Conquest's pass lays out the space units after it. An override underneath that replaces the
  function, or moves `mX`, `mY`, leaves them on a tile of the map, as the game's text does: this text reads that
  tile's height.
- **Off switch:** none.

### The Art of Conquest module carries Art of Conquest's text of the marked functions

- **Code:** the declarations of the game's variables that those texts use, marked `EE_DATA` (and the include of
  `ee/EEModData.h` where a file had none, marked): in `include/ee/` `EEAIContinentManager.h`, `EEAMiniMap.h`,
  `EECPBehavior.h`, `EECampaignFormManager.h`, `EECommunications.h`, `EEDatabaseTables.h`, `EEDoppelgangerManager.h`,
  `EEEffectManager.h`, `EEGameOptions.h`, `EEGamePreferences.h`, `EEGameSound.h`, `EEGameState.h`, `EEGraphics.h`,
  `EEMessage.h`, `EEMouse.h`, `EEROTerrain.h`, `EERandomMapClass.h`, `EERenderLists.h`, `EERenderObject.h`,
  `EESoundObject.h`, `EETechTreeTechID.h`, `EEUIFMGStatusBox.h`, `EEUIManager.h`, `EEUnit.h`, `EEWorld.h`,
  `EmpireEarth.h`; and the local `extern` lines of the Art of Conquest units that hold a text of a marked function
  that uses them (below `src/Art of Conquest/Empire Earth/`; the module compiles those of the functions the rules
  carry, the build's list names them, and the others' wait for their functions' obstacles: `AI Thread/EECPAttackGroup.cpp`, `AI Thread/EECPDefenseCommander.cpp`,
  `Campaign/EECampaignProgress.cpp`, `Empire Earth/EEGameState.cpp`, `Graphics Thread/EEEffect.cpp`,
  `Graphics Thread/EEROTerrain.cpp`, `Graphics Thread/EEROUnits.cpp`, `Map/EEMap.cpp`,
  `Scenario Manager/EESMEffect.cpp`, `Units/EEComplexUnit.cpp`, `Units/EEUnitAction.cpp`,
  `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, `User Interface Thread/EEUIFMGStatusBox.cpp`).
- **The original's behaviour:** each variable is declared `extern` with nothing more.
- **What we do:** the Art of Conquest mod's native module (`src/Art of Conquest/Mod`, its build description
  `module.build`) compiles Art of Conquest's text of the game's marked functions (tools/override_texts.py: which ones
  follows from the marks; each written again into the module's build folder with only what it needs), against the
  exe's headers, so that those texts override the game's when the mod runs. A text reaches the game's variables through
  the module's import table, so their declarations carry `EE_DATA`, as the entry "A variable of the game a native mod
  uses is marked EE_DATA" says (the mark carries no comment of its own). A function the module cannot carry yet is
  left out with the reason (the build's list: `python -I tools/override_texts.py list <the build>`); among them every
  function that touches what still differs between the games' layouts (tools/game_layouts.py LEFT_OUT and
  DIFFERING: a class whose bases or virtual tables differ, in its IR or in that of the inline functions it reaches;
  of another class, a member one game lacks or gives another type, which its text names; an object's bytes, a numeric
  offset added to its address or the address cast to a byte pointer), every function that names a value the two
  games give differently (its text read with the macros expanded, and the inline functions of the exe's headers it
  reaches), every function that calls the exe's text of a function the tree has another text of (until that callee
  comes too, or the two are one text: the caller of one game on the callee of the other is neither game's text), a
  function of the runtime with a state of its own the exe does not export (the module's copy is another), the address
  of a function of the exe stored or the virtual table of a class of the game made in the module (the module's are
  not the exe's), and every text of a unit of the game's engine module (its view of the headers exports the engine's
  classes, which a native module imports).
- **Why the games compute what they computed:** a pure rewrite (section 41 (c)): `EE_DATA` is nothing outside a
  native module (`ee/EEModData.h`), so every unit of both games' builds preprocesses to the same tokens as before, the
  include adding only that macro's definition.

### The third pass over the pairs left (rest1): eight functions of one text, and what the others need

- **Code:** `EECPAttackGroup::AssignSeaTask` (`AI Thread/EECPAttackGroup.cpp`); both
  `EECPAttackSubGroup::GroupUnitsByWaterArea` slots (`AI Thread/EECPAttackSubGroup.cpp`,
  `include/ee/EECPAttackSubGroup.h`); `EEUCBuilding::GetFacingQuarter`, `GetUnitFacingQuarter` and
  `GetSurroundingTiles` (`Units/EEUCBuilding.cpp`, `include/ee/EEUCBuilding.h`); `EEUCHelicopter::Update`
  (`Units/EEUCHelicopter.cpp`; a fact of `tools/adopt_facts.py`); `EEUGGather::ArriveAtResource`
  (`Units/EEUGGather.cpp`).
- **The original's behaviour:** Art of Conquest's sea sub group asks the wider `ChooseTask` with no space areas; its
  `GroupUnitsByWaterArea` body is the wider slot's, by a kind of area, where Empire Earth's is the narrower one's, by
  water body; it has no `GetFacingQuarter` or `GetUnitFacingQuarter` method (its callers ask its free
  `EEGetFacingQuarter` and `EEGetUnitFacingQuarter`), and its airport's runway tiles take `EEGetFacingQuarter`'s
  quarter; its helicopter regenerates when its stats' regeneration is above 0, where Empire Earth's asks whether the
  class's is not 0; its gatherer's hunt makes the attack goal with the convert flag false.
- **What we do:** each text is Art of Conquest's in both games (the narrower `GroupUnitsByWaterArea` slot asks the
  wider one for the water body), except the two facing quarter methods, which are Empire Earth's in both games (Art
  of Conquest's build has them and does not call them).
- **Why Empire Earth's game is unchanged (checked before any game ran):**
  - pure rewrites, by reading: Empire Earth's narrower `ChooseTask` is the wider one asked with no space areas, and
    `AssignSeaTask` now asks the wider one so; every caller of `GroupUnitsByWaterArea` in the base game's texts
    (`EECPASGSea::TakeRequestedUnits` and `PickSplitUnits`, `EECPASGSubmarine::PickSplitUnits`) asks the wider slot
    for kind 1, `kAIPathWaterBody`, the kind Empire Earth's body named, and no class overrides either slot;
    `ArriveAtResource`'s added `false` is what the attack goal's ctor takes when the flag is left out; the two facing
    quarter methods are added to Art of Conquest's build only;
  - the medium (`tools/medium.py`): no tile of a base game is of space, so `GetIsSpaceMap` is false and
    `EEGetFacingQuarter` takes the middle of the map, `EEUCBuilding::GetFacingQuarter`'s statements and floats (the
    entry "The second pass, mix3"), for the runway of `GetSurroundingTiles`;
  - data facts (`tools/adopt_facts.py`): a unit's stats are its player's copy of its class (`EEUnitClassUpgrade`'s
    ctor calls `Init`, which copies the class's regeneration; its `Load` reapplies the improvements), only an effect
    of the attribute 43 changes the copy's regeneration (`ApplyEventAttribute`, whose one caller,
    `EEEvent::RunEffect`, takes the effect from `gEventEffects`, the table `LoadEvents` reads from dbeffects), and no
    effect of Empire Earth's dbeffects sets it (the entry "An event's attributes 42 to 45 in both games"); no row of
    Empire Earth's dbobjects has a regeneration below 0 (724 of 724). So the stats' regeneration is above 0 exactly when the class's is not 0.
- **Not made one text, with what they need:** `EECPASGUAirBomber::Retarget` (it was one text in this pass and went
  back to two, its guard and Art of Conquest's unit `AI Thread/EECPASGUAirBomber.cpp` restored: Art of Conquest's
  text names its paratrooper plane, `kUnitTypeParatrooperPlane`, and one text took two field tests stacked in its
  place, an airplane with a transport capacity; it needs one role test, a role whose name is the owner's, as
  `IsCrusader` asks `HasRole`; one text since, by the paratrooper bomber flag: the entry "A paratrooper bomber's
  drop, a space transport's berth, every air traffic control and the teleporter count");
  `EECPAttackGroup::AssignTask` (`AssignSpaceTask` and the space ship
  sub group class, Art of Conquest's alone); `FindLandTransport` (the wider `GetTransportClass`, Art of Conquest's
  alone); `EECPResourceCenter::FindBuildSite` (the wider `CanBuildAt`, Art of Conquest's alone); `EECCTimeWarp`'s
  `Start` and `Stop` (the wider `SetDisabled`, Art of Conquest's alone); `EEAreaEffectTemplate::CoversUnit` (the wider
  `IsWithin`, Art of Conquest's alone); `EEUnitSet::Contains` (Art of Conquest's empty set also has no included set:
  Empire Earth's table has a set with no family, no unit type and an included set, so the base game's answer for it
  would change); `EEE3DTracers`' ctor (the ledger's); `EEE3DTracers::Step` (an event when a tracer reaches its
  target, carrying the effect and the target: Art of Conquest's impact effect and its `UnitDamaged`);
  `CreateSkyModel`, `ReleaseSkyModels` and `UpdateSkyColors` (each uses what only Art of Conquest has:
  `CreateStarModels` and the star statics `sOuterStarModel`, `sInnerStarModel`, `sStarTexture` and `sStarVertices`
  of its `EEROTerrain.cpp`; the first also its assertion lines); `UpdateCloudLayer` (it divides by the cloud repeat
  where Empire Earth's text multiplies by its reciprocal, and drops the cloud's index reset: another picture in the
  last bits);
  `EEIslandClumps`' ctor (Art of Conquest's generator's clumps take no total size and no team growth);
  `InitializeDefines` and `InitializeMapTypes` (the script words of Art of Conquest's generator: `tools/medium.py`
  reads them from the tokens only Art of Conquest has and from the base game's map types, so one text needs another
  source for the words the check bans); `ParseLine` (a terrain region's bounds are not scaled by 0.01: a base rule
  changed); `EEAQuickSaveLoad`'s `Virtual4` and `SaveToFile` (the quick save's folder, and the mods block the base
  text writes); `EESMCondition::GetPlayerValue` (the condition's value kind comes from scenario files, which no tool
  reads); the 27 `EEUCAirplane` pairs (Art of Conquest's texts are its `EEUCLandable`'s, a parent the exe's airplane
  has not: section 34's airplane chain); `EEUCBuilding::FindNearestTargetBuilding` (the wider
  `EEUUGetIsUnitClassTargetable`, Art of Conquest's alone); `EEUCBuilding::EvaluateCondition` (a building stays a
  calamity's target only as the Capitol: a base rule changed); `EEUCMissile::CheckGroundImpact`
  (`EEPlaceImpactDecal`, Art of Conquest's alone); `EEUCMissile`'s `LaunchProjectile`, `EvaluateCondition` and
  `Update` (a missile's lifetime of 300 s, a number no field holds); `EEUGAttackUnit`'s `DumpOutOfSynch` (the dump's
  text), `Clone` (the convert flag, which only Art of Conquest's `Load` reads: a goal the base text loads leaves it
  unset), `Step` (`EEGetAttackFrameSet` and the reload variation, Art of Conquest's alone), `Load` and `Save` (the
  save layout), `SetTarget` (the wider `EEUUGetIsUnitClassTargetable` and the assertion lines) and
  `EvaluateCondition` (the cloak test, a base rule changed); `EEUGGather::FindStorage` (`ReleaseFireEffect`, Art of
  Conquest's alone); `EEUIFMGStatusBar`'s ctor (a wider ctor and the assertion lines); `RTSMap::BuildAreaOutlines`
  (`AddOutlineEdge` and the continent list from its caller, Art of Conquest's alone).
- **Consequences:** none in a base game, by the reasons above; that is still to be proven by the wave's replay gate
  (the main session's).
- **Off switch:** none.

### The third pass over the pairs, rest2: 12 pairs one text

- **Code:** `EEAIContinentManager::CreatePathAreaKind` and `InSameArea` (`AI Thread/EEAIContinentManager.cpp`; the
  declaration of `InSameArea` in `include/ee/EEAIContinentManager.h` and its one base caller, `EEGetDockShipFacing`
  in `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`); `EECPUnitSelector::AllocateAlreadyDefinedUnits`
  (`AI Thread/EECPUnitSelector.cpp`); `EEComplexUnit::SetCloakable` (`Civilization Builder/EEAECloaking.cpp`); the
  three `EEE3DMultiEffect` ctors (`Graphics Thread/EEE3DMultiEffect.cpp`); `EEPlayer::AddUnitToHerd`
  (`Player/EEPlayer.cpp`); `EERandomMap::Fn288839` with Art of Conquest's global `gSpaceTerrain`, now in both games
  (`Random Map/EERandomMap.cpp`); `PlaceObjectsNearPlayer` (`Default/Unit12.cpp`);
  `EEActiveGroup::SpreadAroundResource` (`Units/EEActiveGroup.cpp`); `EEUIFMGMainGroup::Open`
  (`User Interface Thread/EEUIFMGMainGroup.cpp`); two facts of `tools/adopt_facts.py`.
- **The original's behaviour:** Art of Conquest's texts also grow the space and surface regions when asked for them
  and test the forest and the id of a path area inside each kind's branch; ask whether a run of tiles is in one region
  of a given kind (Empire Earth's: of the water body); count a selected space unit off the strategy's space share and
  take their own category count as the category that means none; have no `SetCloakable` (Art of Conquest's cloaking
  goes along the unit's chain); start a multi-effect's third linked effect when its record names one; paint the
  empty cells of a space map Space and flatten its dips; place no resource near a moon; pass the attack goal's
  convert flag as false; bind the status box's two status bars of the main game form (its controls 50 and 51).
  `AddUnitToHerd` is the same text in both games.
- **What we do:** each text is Art of Conquest's in both games (`AddUnitToHerd` and `SetCloakable`: the one text
  there was). `AllocateAlreadyDefinedUnits`' category that means none is each game's category count,
  `kUnitCategoryCount` (`include/ee/EEUnitClassIDs.h`, `EE_AOC_VALUE(0x1e, 0x23)`: Empire Earth's categories are
  0 to 0x1d, the fortress last, Art of Conquest's 0 to 0x22), the one name the requirement's ctor and `Clear`
  (`AI Thread/EECPAttackCommander.cpp`) and `EEAMouseClick::CreateLoadTransportMessage` take too, where each had the
  pair of numbers. `gSpaceTerrain` is set only by Art of Conquest's `InitializeValues` (still two texts, below).
- **Why Empire Earth's game is unchanged:**
  - `CreatePathAreaKind`: a pure rewrite and the medium's facts (`tools/medium.py`). Its base callers
    (`BuildRegions`, still two texts) pass the water body and the land mass alone, so the space and surface region
    branches never run and `mNextID12C` and `mNextID130` are not written. For the water body Art of Conquest's text
    leaves out a forest area or one with a water body id, as Empire Earth's did through its forest test and its
    branch's id test; for the land mass it runs an area that is not forest and has no land mass id, as Empire
    Earth's did; its land tiles also leave out the space terrain, which no tile of the base game has. `theFlag` is
    read only in the branch that sets it.
  - `InSameArea`: a pure rewrite; its one base caller passes `kAIPathWaterBody`, the kind Empire Earth's text named.
  - `AllocateAlreadyDefinedUnits`: the medium's facts: no class of the base game has the movement domain space, so
    the added branch (after every branch Empire Earth's had) is never taken; the category is the value Empire
    Earth's text named.
  - `SetCloakable`: Empire Earth's text, now also built in Art of Conquest's build, which has no caller of it (it
    linked without it): nothing of either game changes.
  - the multi-effect's ctors: a data fact, `tools/adopt_facts.py` over Empire Earth's dbgfxeffects: no effect of the
    multi-effect kind (`kEffect3DMultiEffect`) names a third linked effect that `EEGraphicEffect::LoadTable` makes an
    effect of (18 of 18: their index is 0, whose row has no id, or -1), so `mLinkedEffect3` is NULL and no third
    effect starts. Presentation only.
  - `AddUnitToHerd`: the same text (only the FUNCTION line differed).
  - `Fn288839`: the medium's facts: `mIsSpaceMap` is false in the base game (only the script word IsSpaceMap sets
    it, which no script of the base game names), so its dip test and cell branch give Empire Earth's results and
    `gSpaceTerrain` is never read.
  - `PlaceObjectsNearPlayer`: a map player is made only by `CMUGeneratePlayerPositions` and
    `CMUGenerateNeutralPositions` (a search of `mPlayers`' writes), which set `mIsMoon` false but for the moon loop,
    which runs only for NumMoons, which no script of the base game names (the entry "The random map's space maps and
    moons in both games"): no player is a moon, and the placement is Empire Earth's.
  - `SpreadAroundResource`: a pure rewrite: Empire Earth's text left the convert flag to the attack goal ctor's
    default, false (`include/ee/EEUGAttackUnit.h`).
  - `Open`: a data fact, `tools/adopt_facts.py` over Empire Earth's dbuicontrols: no control of the main game form
    (`kFormMainGame`) has the form index 50 or 51 (9 rows of those indices, none of that form; Art of Conquest's
    table has both), and a form's control at an index is its table row's (`UIControlsTable`, by `mFormID` and
    `mFormIndex`; no base code adds a control to the main game form by index: `UIForm::AddControl`'s other callers
    are the error form, the game settings form, the post-game summary and the scenario editor), else NULL; the form
    has 300 controls (dbuiforms), so both indices are inside it. So `mCAC` and `mCA8` stay the NULL the status box's ctor gives them,
    and no other base text writes them.
  Art of Conquest's unit `Graphics Thread/EEE3DMultiEffect.cpp` had nothing else and is gone.
- **Consequences:** none in play on Empire Earth's data (by reading and the facts; no replay was run). A mod's data
  with space terrain, space maps, moons, multi-effects with a third link or the two status bars gets Art of Conquest's
  behaviour.
- **Off switch:** none needed.
- **Not made one text in this pass, with what each needs** (the first word is the kind of step):
  - `EERandomMap::InitializeValues`: other: it was one text in this pass and went back to two (its guard and Art of
    Conquest's copy in `src/Art of Conquest/Empire Earth/Random Map/EERandomMap.cpp` restored; the medium's fact
    for it left `tools/medium.py`): one text took three devices for three differences, the class table's size
    (0x300 against 0x367), the check's source line (1630 against 1735) and the space terrain found by its type where
    Art of Conquest's text finds it by the name Space, which rewrote a line of Art of Conquest's own. It needs the
    class table's size as one form of both games (as `CreateUnitClasses` waits for) and Art of Conquest's name test
    kept as its text (a base game has no terrain named Space and never reads `gSpaceTerrain`).
  - `EEAIContinentManager::CreateContinentGrid`: other: Art of Conquest's text fills each continent's neighbour
    list (`EEAIContinent::mNeighbors`, read only by its continent chain search), which no base text fills: the
    owner's ruling that the base game may write a member no base text reads (as `RecountPopulation`); its tile kind
    4 / 5 is `kContinentCategoryMapEdge` and its space category the medium.
  - `EEAIContinentManager::RepairPathArea`: other: it gives every re-filed tile a space or surface region id
    (`mSpaceRegionID`, `mSurfaceRegionID`, `mNextID12C`, `mNextID130`), so a base game would write the surface region
    id of every land tile it re-files: the same ruling.
  - `EEAIContinentManager::BuildRegions`: AoC-only-callee: `NumberContinentChains` (`EE_AOC_ONLY`); it also grows
    the surface regions of every land tile (the same ruling).
  - `EECPExplorationManager::Update`: needs-role: a retired explorer circles when it is an airplane or a planet
    spaceship (its category) in Art of Conquest, any unit of the movement domain air (helicopters and air animals
    too) in Empire Earth: a role evaluated per game (a name such as `circles_when_retired`); its space explorers are
    the medium.
  - `EECPUnitManager::BalanceProduction`: one text since (`mBuildQueue`'s entry since "The build queue's entry, in
    both games", the research technologies' list since "The unit class's research technologies are a list in both
    games": its two texts then differed in their marks alone).
  - `EECPUnitManager::Load`: save-layout: the 15th epoch's requests skipped before 0xea.
  - `EEPathManager::NewPathMachine`: AoC-only-callee: `EEAIPathGoalModifierSpace` (Art of Conquest's class), for the
    path type 0x10 (`kAIMachineSpacePath`).
  - `EEPathManager::FindPath`, `FindBoundedPath`, `TryShortPath`, `FinishFailedPath`: AoC-only-callee:
    `EEAIBPGModifierSpace`'s ctor and slots (`EE_AOC_ONLY`).
  - `EEPathManager::FinishGraphPath`, `RequestPendingPaths`: AoC-only-callee: `RequestUnitPath` with its eighth
    argument (`EE_AOC_ONLY`).
  - `EEAECloaking::AppliedTo`: AoC-only-callee: `EEComplexUnit::SetCloakableChain` (it cloaks the units along the
    unit's chain too).
  - `EECivilizationManager::ApplyUpgradeLevel`: civ-power: the levels 0x26 to 0x3c are `ApplyPower` (the module's
    manager).
  - `EEWorld::CreatePlayers`: AoC-only-callee: `EEPlayer::ApplyMapRestrictions`; the class count 0x300 / 0x367 is
    the table's size and Art of Conquest's text has no players_created hook (both carried).
  - `EEEDamagedEffect::Load`, `Save`: save-layout: `mIsFinished` from 0xf9.
  - `EEPlayer`'s two ctors, `DelayWonderTimers`, `AddWonder`, `GetWonderTime`, `RemoveWonder`, `ResetWonderTimers`,
    `AddConstructionSite`, `GetNearestConstructionSite`, `RemoveConstructionSite`: made one text since (their only
    difference, `mWonders`' and `mConstructionSites`' type, is gone): the entry "A player's construction sites and
    wonders are Art of Conquest's pointers".
  - `EEPlayer`'s dtor: other: `UnloadAllMedia` and `UnloadPlayerEffects` (Art of Conquest's alone), four air traffic
    controls against two (a number) and the class count.
  - `EEPlayer::UnitsSwapped`: other: four air traffic controls against two (a number). One text since (the entry
    "A paratrooper bomber's drop, a space transport's berth, every air traffic control and the teleporter count").
  - `EEPlayer::RecountPopulation`: other: it writes `mNumVitalBuildings` on every count (the owner's ruling above).
  - `EEPlayer::CanProduce`: needs-role: the teleporter's limit of one (a unit type, counted in `mNumTeleporters` by
    `UnitPlaced` and `RecountHeroesAndTeleporters`).
  - `EEPlayer::UnitCompleted`: civ-power: Exploration's sight pulse (`PulseSight`, Art of Conquest's alone) and
    Camouflage's (`EnableCamouflagePower`) in the middle of the function; Art of Conquest's text also drops the
    population bonus (`mPopLimitBonus`: a base rule) and counts `mNumVitalBuildings`.
  - `EEPlayer::CanAffordSingleResource`, `CanAffordScaled`, `Pay`: civ-power: Metallurgy (gold and iron covering
    each other), at the hooks `can_afford` and `payment` since the entry "Three hooks more".
  - `EEPlayer::PayImprovement`: since made one text (the entry "The fourth pass (one2)": no resource is short when
    it pays, so Art of Conquest's branch is never reached in a base game).
  - `EEPlayer::UnitPlaced`: civ-power: Exploration's sight pulse (`PulseSight`); the teleporter count is a role.
  - `EEPlayer::RecountHeroesAndTeleporters`: needs-role: the teleporter count (a unit type). One text since (the
    entry "A paratrooper bomber's drop, a space transport's berth, every air traffic control and the teleporter
    count").
  - `EEPlayer::Reset`: AoC-only-callee: `EEPlayer::LoadPlayerEffects`; also four air traffic controls, the class
    count and starting values Empire Earth's Reset never set (`mJITManufacturing`, `mResourceTrade`,
    `mNumVitalBuildings`).
  - `EEPlayer::Load`, `Save`: save-layout.
  - `EERandomMap`'s ctor: other: Empire Earth's text sets Art of Conquest's map data (the moons, the terrain bands,
    `mIsSpaceMap`) where Art of Conquest's leaves them to the script, and prints a debug line: one text would add
    initialisations to the text Art of Conquest's build compiles.
  - `EERandomMap::Generate`: needs-override: Art of Conquest's text sets the load progress after a step's result is
    tested, not before (on a failed step the bar is not moved: presentation a base game would show differently);
    its planets map bands and `gUsingCarbon` are the medium.
  - `EEEvent::Trigger`: AoC-only-callee: `EEEvent::RunEffect` with the unit (Art of Conquest's argument list).
  - `EEEvent::RunEffect`: needs-number: `mRunOnLoad`, which Art of Conquest's dbeffects has and Empire Earth's has
    not (a base game runs every effect while a save loads: its rows need that value from data); also
    `ConvertEventUnits` with the unit (Art of Conquest's argument list).
  - `EEUCLand::CallParatroopPlane`: AoC-only-callee: `EECreateCarrierAircraft`; the slot's base body does nothing
    and the module's class gives the body (a registered class).
  - `EEUCProjectile::CheckGroundImpact`: AoC-only-callee: `EEPlaceImpactDecal` (and `mShellHoleEffect`, which only
    Art of Conquest's class ctor sets).
  - `EEUCProjectile::EvaluateCondition`: AoC-only-callee: the wider `EEUUGetIsUnitClassTargetable` (its ammunition
    test is the ledger's); and the flight time trigger.
  - `EEUCProjectile::Update`: AoC-only-callee: `SetOpacityChain` (`EE_AOC_ONLY`); its orbitals come from the
    projectile's model files (not checked).
  - `EEUIFMGMainGroup::SetUnit`: needs-role: the market's cloak mode (a unit type, `kUnitTypeMarketCP`), with
    `EEAddCloakEffect` and `EERemoveCloakEffect` (Art of Conquest's alone).
  - `EEUIFMGMainGroup::ShowCommandButton`: needs-role: its shift hot keys are for the market's mode 4, which only
    `SetUnit`'s market sets; the check's lines are two values.
  - `EEUIFMGStatusButton::CopyData`, `GetHelpString`: AoC-only-callee: the trade buttons (`EECanAffordTrade`,
    `EEDecodeTradeButton`, `EEGetTradePrice`); also the teleporter and cost-0 calamity buttons (a role, data).
  - `FSFileSpec::Create`: other: Art of Conquest's text refuses a name with a character Windows forbids or a blank
    one (`kErrorFailed`), where Empire Earth's tries to create it: a front-end change of the base game (one of the
    fixes of section 28's list); the owner's ruling to take it as a fix of FIXES.md.

### The computer player's space chats in their groups

- **Code:** `EECPPlayerInteractionManager::SendChat` (`AI Thread/EECPPlayerInteractionManager.cpp`).
- **The original's behaviour:** a computer player's chat picks one of ten variants of its message, not the last one
  of the message's group; Art of Conquest puts its two space messages, 12390 (its space groups are on their way) and
  12430 (it has no space dock), in the groups 3 and 4. Empire Earth's text gives them the group 0.
- **What we do:** the text is Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** the two ids are passed only by `EECPCombatManager::Attack`: 12390 for a
  sub group of the kind `kASGKindSpaceship`, of which the base game makes none (no class of that kind is registered:
  `EERegisterAttackSubGroupClasses`, `AI Thread/EECPAttackGroup.cpp`; a mod registers one), and 12430 only on a space
  map, of which the base game has none (`tools/medium.py`: no tile of the space terrain in its data, so
  `GetIsSpaceMap` is false; the entry "A planets map and a space map"). Every other caller names one of the original's
  messages, whose groups are the same in both texts. 1 pair became one text; Art of Conquest's `AI
  Thread/EECPPlayerInteractionManager.cpp` had nothing else and is gone.
- **Consequences:** none without a mod's space sub groups or a space map.
- **Off switch:** none; it is how the code asks.

### A radius-0 area effect reaches every unit, and a protected unit's effects none

- **Code:** `EEAEManager::CollectEffects` and `SetAffectedByAreaEffectFunctor` (Art of Conquest's class and its
  `Apply`, now in both games: `Civilization Builder/EEAEManager.cpp`); a fact of `tools/adopt_facts.py`.
- **The original's behaviour:** Art of Conquest's area effects of a template with a radius of 0 or less are given to
  every unit of every player they cover, not to the units of the rectangle around the location, and the effects of
  a protected unit (`IsProtected`: disabled by a time warp) are given to none. Empire Earth's text gives every effect
  to the covered units of the rectangle.
- **What we do:** the text is Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** a data fact, `tools/adopt_facts.py` over Empire Earth's dbareaeffect: a
  template is made only from a row whose `mID` is above 0 (`EEAEManager::Load`), and every such row has an `mRadius`
  above 0 (41 of 41; its rows of radius 0 are its holes and its row 0), so the radius-0 branch never runs; and
  `IsProtected` is false for every unit of a base game, a member only Art of Conquest's code writes (the entry "Four
  pairs take Art of Conquest's text: what they add only Art of Conquest's code writes"). 1 pair became one text.
- **Consequences:** none without a mod's templates of radius 0 or a mod that protects units.
- **Off switch:** no running mod with such templates.

### A tech of the kind 3 stays available once researched

- **Code:** `EETechTreeNode::GetIsAvailable` (`Tech Tree/EETechTreeNode.cpp`); a fact of `tools/adopt_facts.py`,
  which now reads dbtechtree's records too (its epochs' and their techs') and takes a number where the code names one.
- **The original's behaviour:** a tech that makes no unit can be researched once; Art of Conquest's techs of the
  kind 3 (its repeatable ones) stay available after they are researched.
- **What we do:** the text is Art of Conquest's in both games.
- **Why Empire Earth's game is unchanged:** a data fact, `tools/adopt_facts.py` over Empire Earth's dbtechtree: no
  epoch or tech of its table is of the kind 3 (0 rows; Art of Conquest's has 3), so the added test is false for
  every node, as Empire Earth's text had it. (`EETechTreeEpoch` answers by its own `GetIsAvailable`.) 1 pair became
  one text.
- **Consequences:** none without a mod's techs of the kind 3.
- **Off switch:** no running mod with such techs.

### Six pairs of the third pass (rest4): the targetable test given no attacker, the citizen's update and the airport's footprint

- **Code:** `EEUUGetIsUnitClassTargetable(EEUnitClass*)` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`,
  `include/ee/EEAreaUtilities.h`), now in both games beside Art of Conquest's wider function; the computer player's
  target filters `EECPALandTargetFilter::Accept`, `EECPAAirTargetFilter::Accept`,
  `EECPASeaTargetFilter::AcceptAlternate` and `EECPAHelicopterTargetFilter::Accept`
  (`AI Thread/EECPASGAirTransport.cpp`); `EEUCBasicCitizen::Update` (`Units/EEUCBasicCitizen.cpp`);
  `EEGetFootprintTiles` (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`).
- **The original's behaviour:** Art of Conquest has no narrower targetable test: its filters ask its wider
  `EEUUGetIsUnitClassTargetable(inAttacker, inClass)` with no attacker (NULL), where Empire Earth's ask the narrower
  one; that is the four filters' only difference. The two games' `EEUCBasicCitizen::Update` are the same call of
  `UpdateCitizen` (what Art of Conquest adds is in its `UpdateCitizen`, the override ledger's). Art of Conquest's
  `EEGetFootprintTiles` turns the airport's footprint by `EEGetFacingQuarter`, Empire Earth's by the building class's
  `GetFacingQuarter`.
- **What we do:** the narrower `EEUUGetIsUnitClassTargetable` is in both games (its guard and its declaration's
  `EE_BASE_ONLY` gone); Art of Conquest's wider function stays its own (its ammunition test, section 22 of the plan).
  The four filters take the narrower test in both games, `Update` is the one call, `EEGetFootprintTiles` is Art of
  Conquest's text; the guards and Art of Conquest's copies are gone.
- **Why Empire Earth's game is unchanged (checked before any game ran):**
  - pure rewrites, by reading: the wider test given no attacker skips its ammunition branch and runs the narrower
    test's statements, the same tests in the same order, so Art of Conquest's build answers as its own text did; the
    base game's filters keep their text. `Update` is token for token the same in both games' texts.
  - the medium: no map a base game loads has a space tile (`tools/medium.py`; the entry "Ten pairs of the second
    pass"), so `GetIsSpaceMap` is false and `EEGetFacingQuarter` takes the middle of the map: then its statements are
    `EEUCBuilding::GetFacingQuarter`'s (which reads nothing of its class), the same floats in the same order, and the
    airport's footprint tiles are the same.
- **Not made one text, with what they need (65 pairs of the list):**
  - a base rule changed (the override ledger, or a ruling): the military counters' `CountRequest`, `CountUnit` and
    `CountUnits` (Art of Conquest's text leaves the naval and space buildings out, and Empire Earth's two aircraft
    carriers are naval buildings that move: they would stop counting as military units); `EEFindPlaceOnTile` (a tree
    takes no room for a unit that crosses forest: Empire Earth's units that do would change);
    `EEUUGetIsUnitClassTargetable` (the wider form, with the attacker) and `EEFindTargetNear` (the ammunition 0x3c
    test, `gU4E8708[family][0x3c]`: the rulings of sections 22 and 24 leave it an override in the dll's bodies, not a
    number in data).
  - a function only Art of Conquest's build has: `Regroup` (`AreConnected`), `EnterEpoch` and `ResearchToEpoch` (the
    wider `ResearchKind` and `ResearchAll`; an epoch's nodes are a vector in Empire Earth, a map by id in Art of
    Conquest), `Research` (the epoch's wider `Research`), `OnResearched` (the wider slot and the unit's
    `ResearchCompleted`), the land model's `Step0`, `Step1`, `Step4` and `EEPhysicsModel::Move` (`IsSwimming`),
    `EESEAPlaceUnit::Virtual4` (`SetCloakableChain`, `SetCloakedChain`, the wider `LoadCargo`), `EEMovePassengers`
    (the wider `LoadCargo`), `EEPickTileNear` and `EECanPlaceUnitOnTile` (`AreConnectedForUnit`, `AreConnectedByID`),
    `EEFindPlacement` (`GetPassableFlags`, `AreConnected`), `EECanPriestConvert` (`EECanConvert`: Art of Conquest's
    priest building is no `EEUCBasicPriest`), `EEIsAttackReachable`, `EEUUTargetSearch::Score`, `EEIsInRangeToHit`
    and `EECanBallisticHit` (`IsOnOtherContinentThan`), `EEGetDockShipFacing` (`EEGetDockShipPlacement`),
    `EEFindNearbyTarget` (`EESearchTargetAlongList`), `EECanTargetClass` and `EEIsEnemyWithinRange` (the wider
    `EEUUGetIsUnitClassTargetable` with the attacker), `TestScenario` and `SaveAndTestScenario`
    (`EEUpdateLandContinents`).
  - a hook: `EEPlanWall` and `EEReplaceUnit` (a wall or gate piece finished: Art of Conquest adds the space wall's
    and gate's energy walls).
  - a role: `SendToNearestBase` (the space transport's base, Art of Conquest's space dock by its unit type; one
    text since, by the medium: the entry "A paratrooper bomber's drop, a space transport's berth, every air traffic
    control and the teleporter count"),
    `EEGetPlayerClassGraphic` (the robotic farm's foundation is another class's model).
  - a number in data: `EEComputerPlayer::Init` (the favourite space type 730 and the behaviour record 117),
    `ChooseCivilization` (each premade civilization's epochs and map conditions), `LoadDamageTables` (the world
    entry 0x59, which Empire Earth's table of 84 entries has not, and the bound 57 or 60, a two-valued constant),
    `EEPMBuilding::Step2` (a sinking building's tilt per step), `EEIsInWorkReach` (the robotic farm's work reach 2.0).
  - civilization powers (the dll's): the civilization builder's `DrawCategoryLine`, `DrawUpgradeLine`,
    `FormatUpgrade` and `SortLines`.
  - save layouts (the saves step): `EECPResearchManager::Load`, `EEComputerPlayer::Load` and `Save`,
    `EETechTree::Load`, `EEComplexUnit::Load` and `Save`.
  - other: `EECCEarthquake::Update` (Art of Conquest's text asks the caster's region, and a quake may have no
    caster); `EEUGCastCalamity::GetTargetLocation` (Art of Conquest's calamity 0x1b6c lands on its caster: a field of
    the calamity the design has not); `EEGamePreferences::Load` and `Save` (a key the base game's settings have not: a
    mod's setting); `EEInitPhysicsModels` (a registry of physics models); the play campaign form's events, each by
    the campaign files it names, which are the exe's text in both games (a list of campaigns from data, a concept the
    design has not): `EEUIEPCECampaign1::ProcessEvent`, `EEUIEPCECampaign2::ProcessEvent` and
    `EEUIEPCECampaign3::ProcessEvent` (each starts Art of Conquest's Roman, Pacific or Asian campaign where Empire
    Earth's starts its Greeks, British or Germans), `EEUIEPCECampaign4::ProcessEvent` (Empire Earth's fourth campaign,
    the Future: Art of Conquest has no fourth campaign and no text of this function), `EEUIEPCEMouseOver::ProcessEvent`
    (three buttons' descriptions, indices 3 to 5, against Empire Earth's four, 3 to 6) and
    `EEUIEPCEFormOpen::ProcessEvent` (loads three campaigns' descriptions and hooks three buttons, against four);
    `UpdateWaterAnimation` and `AddWaterPolys` (Art of Conquest's water material list); `TrackVisibleEdges` (an inline
    helper of the two texts of `UpdateVisibleTerrain`, with its edge statics); `GETexture::Load` (the .tga reader: no
    tool shows that no texture of the base game ends in .tga).
- **Consequences:** none in play, by the reasons above; not yet through the gates.

### The third pass, rest5: fifteen pairs are one text

- **Code:** `EECPASGAir::AttackWith` and `HasUnitOffMap` (`AI Thread/EECPASGAir.cpp`);
  `EECPASGLand::ChooseSpaceUnloadPoint` (`AI Thread/EECPASGLand.cpp`); `EECPCombatManager::ChooseTask`
  (`AI Thread/EECPCombatManager.cpp`, `include/ee/EECPCombatManager.h`) with its callers in
  `AI Thread/EECPAttackGroup.cpp` (the ranged attack's task) and `AI Thread/EECPDefenseCommander.cpp`;
  `EECPResourceManager::FindFish` (`AI Thread/EECPResourceManager.cpp`); `EEGraphicsShutdown`
  (`Empire Earth/Empire Earth.cpp`) with the list `gU4E8EF0` (`Graphics Thread/EERenderObject.cpp`); the Default
  random map generator's `CMUCreateLandWaterMap` and `CMUGenerateResources`
  (`CMU Map Generator.cpp`, `CMU Map Generator.h`), `EERMPIMCreatePlayerLandWaterMap` (`Default.cpp`),
  `PlacePlayerObjects` (Art of Conquest's function, now in both games: `Unit12.cpp`, `Unit12.h`),
  `EELandClumps::IsValidLocation` and `Claim` (`EELandClumps.cpp`); `EESMEffect::ExpandTokens`
  (`Scenario Manager/EESMEffect.cpp`) with `EEScenarioManager::FindObjectByID` (Art of Conquest's function, now in
  both games: `Scenario Manager/EEScenarioManager.cpp`, `include/ee/EEScenarioManager.h`); `EEUCBasicPriest::GetConversionCost` (`Units/EEUCBasicPriest.cpp`,
  `include/ee/EEUCBasicPriest.h`); `EEUCFortress::CargoAdded`, both slots (`Units/EEUCFortress.cpp`,
  `include/ee/EEUCFortress.h`); `EEUnitClass::UnitDamaged` (`Units/EEUnitClass.cpp`).
- **The original's behaviour:** Art of Conquest's air sub group gives its attack goals the convert flag (false); its
  land sub group picks a space transport's unload point by the shore rules in water mode, a slot Empire Earth has
  not; its combat manager's task chooser takes the space areas, where Empire Earth's callers had an argument list
  without them; its fish limit is the player's mining limit, Empire Earth's the world's value 22; its graphics
  shutdown also releases the space-cliff textures; its map generator grows every owner at once (Empire Earth's
  `CMUCreateLandWaterMap` was told which owners grow, players or neutrals, and counted the players for their
  share), places the moons' resources, and gives the moons, the earth and mars maps and the space map their own
  tests and tile bit; its scenario effects expand the `/#OA`, `/#PA` and `/#OC` tags of a message;
  its priest's conversion cost is a free function (`EEGetConversionCost`), Empire Earth's the class's; its fortress's
  slot that takes a garrisoned unit's population is the wider one, with a flag that skips it; its unit class rocks a
  space unit that takes damage. Empire Earth's air sub groups have the slot `HasUnitOffMap`, which nothing calls.
- **What we do:** each function is one text in both games, Art of Conquest's where the two differed, and Art of
  Conquest's copy is gone. `ChooseTask`'s narrower argument list is gone: Empire Earth's two callers (in their own
  texts) ask the wider one with no space areas (false), what the narrower one asked. `gU4E8EF0` is defined in the base
  game's unit; `PlacePlayerObjects`, `FindObjectByID` and the fortress's narrower `CargoAdded` are in both games. `GetConversionCost`
  and `HasUnitOffMap` are Empire Earth's, in both games (Art of Conquest's texts call its own free function, and
  nothing calls `HasUnitOffMap`). The fortress has both slots in both games: the wider one is Art of Conquest's
  text, the narrower one asks it with false, as the slot pairs of the entry "Only Art of Conquest's members and slots
  differed: the AI's continents, ..." whose narrower slot asks the wider one.
- **Why Empire Earth's game does what it did (checked before any game ran):**
  - pure rewrites, shown by reading: the attack goal's ctor of three arguments is its ctor of four with the convert
    flag false (`EEUGAttackUnit.h`); `ChooseTask`'s callers pass what the narrower one passed; the fortress's
    narrower slot takes the cost off as its body did (Empire Earth's one caller of the slot, `LoadCargo`, asks the
    narrower one; nothing of Art of Conquest's build asks it of a fortress); `CMUCreateLandWaterMap`'s one caller grew
    players and neutrals both, and the players' share is divided by the owners less the outer and inner neutrals,
    which is the count of players Empire Earth's text made: Empire Earth's `EERandomMap::Generate` places the players,
    then exactly `mNumOuterNeutrals` and `mNumInnerNeutrals` neutrals (`CMUGenerateNeutralPositions`), before it
    grows the land; `EELandClumps::IsValidLocation` reads the map's water border, which Empire Earth's ctor copied
    into the grower (the script reader and the map's defaults set it before any grower is made).
  - functions no text of Empire Earth's build calls (the search for their calls outside `src/Art of Conquest`):
    `ChooseSpaceUnloadPoint` (asked only by `ChooseUnloadPoint` of a space transport sub group, a kind only a mod
    registers: no unit of Empire Earth's table is of the space categories, `tools/medium.py`), `ExpandTokens` (only
    Art of Conquest's `Execute`) and the `FindObjectByID` it asks, `UnitDamaged` (only Art of Conquest's texts; no class overrides it),
    `HasUnitOffMap` (none), the fortress's wider `CargoAdded` (none in Empire Earth's text).
  - a member and a list only Art of Conquest's code writes (the search for their writes): `mMiningLimit`, which
    Empire Earth's text sets only in `EEPlayer::Reset`, to the world's value 22 that `FindFish` read (the entry "Art
    of Conquest's text where Empire Earth's data never reaches what it adds"); `gU4E8EF0`, which only Art of
    Conquest's text of `EERenderObject.cpp` fills, so the base game's shutdown releases nothing more.
  - the medium (`tools/medium.py`): no base random map script names the moons, the space map or the earth, mars or
    planets characteristics, and the base script reader defines no `NumMoons` or `IsSpaceMap` token
    (`kRMTokenNumMoons` and `kRMTokenIsSpaceMap` are Art of Conquest's only, `include/ee/EERandomMapIDs.h`), so the
    moons' count stays 0 and `mIsSpaceMap` false: no map owner of a base game is a moon (`PlacePlayerObjects` places,
    and draws, nothing; `Claim` sets no bit 15; the space map's tests are never reached;
    `EELandClumps::IsValidLocation`'s earth or mars test is gated by `mIsSpaceMap` too).
- **Consequences:** none on Empire Earth's game by the reasons above, still to be proven by the wave's replay gate
  (the random map generator's texts on the base BigMatch's map, the AI's in its play). With a mod: a space transport
  sub group gets an unload point, a moon gets its resources, a unit class of the space movement domain rocks when
  `UnitDamaged` is asked (Art of Conquest's callers), and `ExpandTokens` is asked only by Art of Conquest's `Execute`.
- **Not made one text (56 pairs of the list), with what each needs:** `CMUAdjustPositions` (it was one text in
  this pass and went back to two, its guard and Art of Conquest's copy in its `CMU Map Generator.cpp` restored, the
  moons' step and radius with it: Art of Conquest's earth or mars border is gated only by the characteristics' bits 8
  and 16, which the base script reader ORs in from any number of a script's `MapCharacteristics` line, so a player's
  own script with 8 or 16 there would place its start points differently from retail Empire Earth; `tools/medium.py`
  reads only the install's scripts. One text needs the border out of a base game's scripts' reach, which a medium
  test stacked on the text would not give); a function only Art of Conquest has (or has in a wider
  form), in both games first: `AreConnected`, `AreConnectedByID`, `AreConnectedFromIDs` with
  `EEPlayer::GetCitizenPassability` (`BuildSettlementFor`, `FindMines`, `FindFarm`, `FindForestTarget`,
  `FindResourceTarget`, `SendToGather`), `EEGetFarmType` (`GetUnfinishedFarms`, `EEGhostUnit::Create`,
  `ReplantFarm`), `SetDisabled` with the disabled reason (`FreezeUnits`, `TaskUnitsToObject`, `TaskUnitsToArea`),
  `EECanConvert` and `HideConversionEffects` (`ConvertTarget`, `CanConvert`, `EvaluateCondition`), `LoadCargo` with
  its third argument (`EEUGLoadTransport::LoadUnit`), `EEUUGetIsUnitClassTargetable` with the attacker
  (`ApplyAreaDamage`, `FindImpactUnit`), `LaunchShot` with its cargo (`LaunchFromTurret`), `SetCloakedChain`
  (`UpdateCloakDetection`), `FillDockSquare` (`FillSquare`), `EERunBalancer` (`EEParseCommandLine`); two functions of
  the override ledger the census did not match (`EECPCombatManager::Update`, named `EECombatManager::Update` there,
  and `EEE3DTracerBeam`'s ctor); a base rule Art of Conquest changes (`GetPathCosts`: Art of Conquest rounds the
  readiness quotient where Empire Earth keeps it unrounded; `EEE3DTracerBeam::Step`, `ApplyHit`,
  `GetNumGoalQueues`, `SharesResearch`, `ESShowVerification`, `MakeLookAtTransform`); the generator's clumps, one
  text together with the flat, tree and island clumps' ctors (`CMUCreateFlatMap`, `CMUCreateTrees`,
  `CreatePlayerClumps`, `EEClumps`' and `EELandClumps`' ctors); facts over the scenario files that no tool reads yet
  (`SetPlayerAttribute`, `SetAIVariable`); `EESMEffect::Execute` (the wider `EETechTree::Research`, the calamity
  count, the object's first living unit); a registry of calamity kinds (`LoadCalamityClasses`); the load order and
  the civilization powers' table (`EEInitializeDatabase`); the class's other parent (`EEUCAirplane`'s two ctors); the
  class table's sizes (`CreateUnitClasses`); the unit class's ctor (the research list's type, the kind rules' unit
  types; with it the dtor, `LoadMedia` and `UnloadMedia`); two space buildings' heights (`LevelGround`); the save
  layout (`EEE3DTracerBeam::Load`, `Save`); the owner's ruling (`ESFilterDebugOutput`); the scenario editor's layout
  (`EEUIFSEUpgradePanel`'s ctor).

### The third pass over the pairs still two texts (rest6): four are one text

- **Code:** `EEHerd::Attack` and `UpdateAttacking` (`AI Thread/EEHerd.cpp`); `EEAIBPGModifierStormShaper::GetCost`
  (`Empire Earth/EEEMStorm.cpp`, `include/ee/EEStormModifiers.h`); `UString::NestedTokenize` (`Low-Level
  Engine/Utilities/UString.cpp`, Empire Earth's Low-Level Engine.dll 0x100802cc).
- **The original's behaviour:** Art of Conquest's herd passes the attack goal's convert flag (false) where Empire
  Earth's call leaves it out; its storm shaper takes the path modifiers' wider `GetCost` (with the parent tile, which
  it does not read) where Empire Earth's takes the narrower one; its `NestedTokenize` closes a part whose brackets
  open and close with one character, where Empire Earth's counts the closing one as another opening.
- **What we do:** Art of Conquest's texts serve both games; the guards and Art of Conquest's copies are gone (its
  units `AI Thread/EEHerd.cpp`, `Empire Earth/EEEMStorm.cpp` and `Low-Level Engine/Utilities/UString.cpp` had nothing
  else and are gone). The storm shaper declares the wider slot alone in both games, as the wall pather does.
- **Why a base game does the same** (by reading; each search outside `src/Art of Conquest`):
  - `EEHerd::Attack`, `UpdateAttacking`: a pure rewrite. The attack goal's ctor is one text with the convert flag
    false when left out (the entry "Pairs with more than one difference, each carried by a form: twenty-one pairs are
    one text"), so the call that passes false makes the same goal.
  - `EEAIBPGModifierStormShaper::GetCost`: a pure rewrite. Every caller of a modifier's step cost asks the wider slot
    (`EEAIAStarBoundedPathGoal::GetCost` and `EEAIAStarPathfindingGoal::GetCost`, both one text); the narrower one is
    asked only by the wider one's base body (`EEAIPathGoalModifierBase::GetCost`, of the base game's build). Before,
    the wider call reached that body and it the shaper's narrower one; now it reaches the shaper's, the same
    statements on the same three arguments.
  - `UString::NestedTokenize`: the random map's callers (`EERandomMap.cpp`, `Default/Unit10.cpp`) pass "()", for
    which the added test is always true, so they split as before; the one caller with one character for both
    brackets is the command line's (`EEParseCommandLine`, its quotes), and there the base exe's command line now
    parses as retail Art of Conquest's: before, the closing quote raised the depth again, it never fell to 0, and the
    command holding the quoted argument and every later one were dropped; now they run. This is Art of Conquest's own
    text (the expansion closed the one-character bracket; its unit had the test), not a fix of this repository: the
    test is marked `// DEVIATION (AoC as a mod):` and FIXES.md has no row for it. It is not one of the front-end
    fixes of the plan's section 34 item 14 but what enables the command-line ones among them (section 29's
    `EEHostGameFromCommandLine`, `EEJoinByIPFromCommandLine`, `EEParseCommandLineFirstPass`, `EERun`), which read
    the arguments it now hands on. Nothing of the simulation reads it.
- **Not made one text, with what they need** (rest6's other 67; the pairs are named by their base text):
  - a function only Art of Conquest has, or its wider form: `FindAntiAirSiteAround`, `FindGranarySite`,
    `FindShoreSite`, `FindWonderSite` (`CanBuildAt`'s wider argument list, a ledger function); `FindSite`
    (`FindSpaceSite`); `EECPPersonnel::AddNewUnit` (`FindSpotNearDock`, `FindSpotNearTownCenter`); the four
    `EECCTeleport` functions (`SetDisabled`'s wider form, a ledger function); `EEFlatClumps`' and `EETreeClumps`'
    ctors (`EEClumps`' other argument list); `EEComplexUnit::LoadCargo` (`CargoAdded`'s wider form, and its own
    wider list's callers); `TakeOffMap` (`ClearTint`, `ReleaseFireEffect`); `SetLocationXY`, `SetLocation`,
    `SetTransformation` (`MoveToLocation`, which also refreshes the contacts before the model moves);
    `CanReachTile` (`IsOnOtherContinent`); `EEBuildGate` (`EECreateSpaceGateEnergyWall`, and an early
    `EEDoesWallGateFit` return); `EEUGBuildRepair::FinishBuilding` (`EECreateSpaceWallEnergyWall`, the wider
    `EETechTree::Research`).
  - a base rule changed (the ledger's kind): `EEAIBPGModifierSea::GetCost` (Art of Conquest's sea walker takes the
    folded space walker's cost: space blockers, +6 per turn, the wider margin from Atomic WW1), with
    `EEAIPathGoalModifierBase::GetCost` (its base body forwards so that Empire Earth's sea walker answers) and
    `EEIsSeaBlocker` (Empire Earth's text alone); `EECPBuildManager::StartBuilding` (the airport and a waterless
    map's dock and navy yard count as done); `FindAirportSite` (a site reachable rather than on the centre's
    continent); `EECPMayDraft` (Empire Earth's aircraft carriers, of the naval building category, no longer
    drafted); `KillUnitsForMilitary` (one more citizen before the limit); `EEPhysics::GetUnitSwapKind` (a swap
    within one player that changes whether the unit is a citizen answers 5 to 8: the scenario's unit replacement,
    `EEEvent.cpp`, makes such swaps in a base game); `EEUGBuildRepair::IsFootprintClear` (the first blocked tile
    decides); `EEComplexUnit::UnloadCargoAt` (an air unit unloaded from a holder that is not an air base is lifted
    to its cruise altitude, not shown never to happen in a base game; also the space fighter's unit type, a role).
  - a two-valued constant (wave 6): `EEMAttackUnit::Execute`, `EEMLoadTransport::Execute` (also its living-unit
    filter), `EEMUnloadTransport::Execute` (the selection split's bound, 5 or 6); `EEPhysics::GetOutOfSynchChecksum`
    (the air traffic controls, 2 or 4).
  - other: `EEMessage::BuildEEMessage` (a registry of message kinds, not built, for Art of Conquest's four messages;
    its assert lines); `EEMAttackUnit::ExportMessage` and `ImportMessage` (the 11-byte wire layout comes with the
    mod's messages, the plan's section 34 item 10); `EECampaignFormManager::GetBuiltInCampaign` (the built-in
    campaigns and their checksums as data); `EETreeClumps::Claim` (the planets map's tree type -1, which only Art of
    Conquest's ctor sets); `GETextureManager::LoadTexture` and `ReloadTexture` (a .tga before the .sst: a fact over
    the base install's texture files, a kind of fact no tool has); `EEUnitRoleRule` (Art of Conquest's rules are
    what its mod's data must give its units); `EEComplexUnit`'s ctor (the two members the stored recording holds
    unset, until it is remade); `OutOfSynchDump` (the dump's text); the build queue's users
    (`QueueResearch`, `RemoveResearch`, `StartProduction`, `ReplaceResearch`: what each needs is in "The build
    queue's entry, in both games"); the scenario editor (`EESEGamePage`'s ctor and dtor,
    `Load`, `Save`, `EEUIFScenarioEditor`'s ctor) and the game settings' control the base form has not
    (`GetGraphicsQuality`, `SetGraphicsQuality`, `ApplySettings`).
  - civilization powers: `EEMessage::ExecuteSelectionMessage`, `EEPhysics::Tick` (Just In Time
    Manufacturing, whose state Empire Earth's build never sets); `EEComplexUnit::StartAction` and `AIStep`
    (Camouflage's `UpdateCamouflage`).
  - the save layout (the saves stream's): `EEE2DImpact::Load`, `Save`; `EEPhysics::Load`, `Save`.
- **Consequences:** none in a base game's play. With no mod loaded, the commands holding a quoted argument
  (`-hostgame "a" "b"`, `-joinbyip`, `-loadgame "file"`) and any command after them (an `-update_saved_games` there
  now runs, and quits) now run; before, they were silently dropped and the main menu opened. A mod class derived from
  `EEAIBPGModifierStormShaper` that overrides only the narrower `GetCost` is no longer reached: its step cost is the
  wider slot.
  To be proven by the wave's replay gate (the main session's).
- **Off switch:** none.

### A player's construction sites and wonders are Art of Conquest's pointers

- **Code:** `include/ee/EEPlayer.h` (`mConstructionSites`, `mWonders`, `GetNumWonderUnits`); `Player/EEPlayer.cpp`
  (the two ctors, the dtor, `DelayWonderTimers`, `AddConstructionSite`, `AddWonder`, `GetNearestConstructionSite`,
  `GetWonderTime`, `GetNumWonderUnits`, `Load`, `UnitsSwapped`, `RemoveConstructionSite`, `RemoveWonder`,
  `RepairPointers`, `Save`, `ResetWonderTimers`); `tools/game_layouts.py` (`LEFT_OUT`, `DIFFERING`).
- **The original's behaviour:** Empire Earth holds the player's construction sites and wonders as two
  `UReferenceContainer<EEComplexUnit*>` members, built and destroyed with the player; Art of Conquest holds a pointer
  to each, newed at the end of both ctors and deleted in the dtor's body. Empire Earth inlines `GetNumWonderUnits`;
  Art of Conquest calls it (0x56565f). The difference is structure only: the Maximum Reasoner's ruling (wave 4's
  review, S2) that the layouts be made equal in Art of Conquest's form.
- **What we do:** both games hold the pointers. The ctors (Empire Earth.exe 0x553c81, 0x553ee0), `DelayWonderTimers`,
  `AddConstructionSite`, `AddWonder`, `GetNearestConstructionSite`, `GetWonderTime`, `RemoveConstructionSite`,
  `RemoveWonder` and `ResetWonderTimers` are Art of Conquest's texts in both games (their only difference was the
  members' form), and `GetNumWonderUnits` is Art of Conquest's out-of-line function in both; the guards and Art of
  Conquest's copies are gone. The base texts that stay two (the dtor, `Load`, `UnitsSwapped`, `RepairPointers`,
  `Save`) read the lists through the pointer ("->" for "."); the base dtor deletes them at the end of its body.
  `EEPlayer` stays in `tools/game_layouts.py`'s list for `mAirTraffic` alone (2 / 4 controls).
- **Why a base game does the same** (a pure rewrite, by reading; the search for both names outside `src/Art of
  Conquest` finds only `Player/EEPlayer.cpp` and the header):
  - The lists hold the same units in the same order: every statement that adds, removes, replaces, walks or counts
    them is the same call on the same container, reached through the pointer. Each list is newed empty by both
    ctors before any of these runs: what runs before it in a ctor (`RTSPlayer`'s ctor, the members' ctors, `Reset`,
    the tech tree's `SetPlayerIndex` and `SetPlayer`) names neither list. No code copies an `EEPlayer`, takes its
    size or an offset into it.
  - The saved bytes are the lists' contents, not the pointer: `Save` writes `mConstructionSites->GetSize()` and each
    unit's `mUnitID`, then `mWonders->GetSize()` and each unit's `mUnitID`, as it wrote the members' size and ids;
    `Load` reads the ids into `mConstructionSiteIDs` and `mWonderIDs` (vectors, unchanged) and, for a save before
    0xe2, clears `mWonders` as before; `RepairPointers` adds the units of those ids to the lists, as before. A save
    written before this change loads the same, and one written after it is byte for byte what it was.
  - The dtor: `mConstructionSites` is cleared in the body as before; its delete frees an empty list. `mWonders`'
    delete dereferences its units, as its member dtor did after the body; now that happens before the dtors of the
    members declared after it (`mWonderIDs`, `mQueuedImprovements`, `mEvents`: ids, numbers and the event list's
    events and sounds, none of which reaches a unit), at the player's end, after its last tick.
  - `GetNumWonderUnits`: the same expression, called where it was inlined (`EECPCombatManager`, `EECPUnitSelector`,
    `EEVCWonder`).
  The Art of Conquest build is unchanged: its header already had the pointers, and its own texts are the ones both
  games now use.
- **Not made one text, with what they need:** the dtor (`UnloadAllMedia` and `UnloadPlayerEffects`, Art of
  Conquest's alone; four air traffic controls against two; the class count 0x300 / 0x367); `UnitsSwapped` (four air
  traffic controls against two: a number); `Load`, `Save`, `RepairPointers` (the save layout; `RepairPointers` is
  also a marked function).
- **Consequences:** none in play. A player is smaller by the two containers and larger by two pointers and two heap
  blocks. The Art of Conquest module may now carry marked functions that name these lists (they no longer differ).
  To be proven by the wave's replay gate (the main session's).
- **Off switch:** none.

### The build queue's entry, in both games

- **Code:** `EEComplexUnit::mBuildQueue` and `EEProductionEntry` (`include/ee/EEUnit.h`); the base texts that read
  the queue's elements: `EEComplexUnit::QueueResearch`, `RemoveResearch`, `StartProduction`, `ReplaceResearch`
  (`Units/EEComplexUnit.cpp`), `EEComplexUnit::Load`, `RepairPointers`, `Save` (`Units/EEComplexDoppelganger.cpp`),
  `EEPlayer::RecountHeroesAndTeleporters` (`Player/EEPlayer.cpp`), each marked once above the function; one text
  now: `EECPUnitManager::GatherUnits`, `UnitLost` and `BalanceProduction`, `EEComplexUnit::UpdateJITManufacturing`
  and `CancelQueuedProduction`, `EEUIFMGMainGroup::Update`;
  `tools/game_layouts.py` (`LEFT_OUT`, `DIFFERING`).
- **The original's behaviour:** Empire Earth's build queue holds the technologies, a `std::vector<long>`; Art of
  Conquest's holds an 8-byte `EEProductionEntry` per order, the technology and a flag (its `QueueResearch` sets the
  flag from Just In Time Manufacturing, its `StartProduction` reads it, its `Load` and `Save` read and write it).
- **What we do:** a structure-only difference kept (the Maximum Reasoner's ruling on wave 4, S2: equal layouts):
  both games hold Art of Conquest's entry. Empire Earth's texts make an entry with the flag 0 where they made an
  element (`QueueResearch`, `Load`), read the entry's `mTechnology` where they read the element, and keep whole
  entries where they kept elements (`RemoveResearch`'s and `RepairPointers`' lists). The five pairs whose only
  difference was the element's form are Art of Conquest's text in both games; their guards and Art of Conquest's
  copies are gone. `EEComplexUnit`'s layout is now the same in both builds, member by member, and it is no longer
  left out by `tools/game_switch.py layouts` (nor any class that holds it).
- **Saved games:** Empire Earth's `EEComplexUnit::Load` reads the count and each technology as before and makes
  each entry with the flag 0; its `Save` writes the count and each entry's technology alone. A base game's save
  holds the bytes it held, and a retail Empire Earth save loads as before (the retail layout converted on the way
  in). Art of Conquest's `Load` and `Save`, its own texts, read and write the flag as before.
- **Why a base game does the same** (each use of `mBuildQueue` outside `src/Art of Conquest` read):
  - the flag: a member only Art of Conquest's code reads. The search for `mFlag` outside `src/Art of Conquest`
    finds no queue entry (the minimap's dots, the editor's tabs, a WON exception); Empire Earth's texts only write
    0 into it.
  - the reads: each `mBuildQueue[i]`, `front()`, `back()` and `*(begin() + i)` that gave the technology now gives
    the entry's `mTechnology`, the same value (`QueueResearch` and `Load` put it there): `BalanceProduction`,
    `GatherUnits`, `UnitLost`, `UpdateJITManufacturing`, `CancelQueuedProduction`, `RemoveResearch`,
    `StartProduction`, `ReplaceResearch`, `RecountHeroesAndTeleporters`, `EEUIFMGMainGroup::Update`,
    `RepairPointers`, `Save`.
  - the search: `EEComplexUnit::IsResearchQueued` (one text, unchanged) runs `std::find` over the entries with a
    long: `EEProductionEntry::operator==(long)` compares the entry's `mTechnology`, so the entry found is the one
    whose technology the long found before.
  - the comparisons: `ReplaceResearch` and `EEUIFMGMainGroup::Update` compare `mTechnology` where they compared the
    element; `RemoveResearch` hands it to `EEIsSameResearch`. `ReplaceResearch` writes the new technology into
    `mTechnology`, the flag (0) kept.
  - erasing, copying, counting: `erase` (`PopProductionQueue`, `CancelQueuedProduction`, `RemoveResearch`,
    `StartProduction`, `ReplaceResearch`), `pop_back`, `clear` (`ResetEEComplexUnit`, `RepairPointers`,
    `EEConvertUnit`, `Load`), the copies (`CopyFrom`, `RepairPointers`, `RemoveResearch`), `size`, `empty` and
    `GetBuildQueueSize` (`EEMResearchTechnology::Execute`, `EECPUMQueueLess`, `EEUCLandCitizen::Update`,
    `OutOfSynchDump`) act on as many entries, in the same order, as there were elements. `BalanceProduction` takes
    the technologies out and queues them again through `QueueResearch` (the flag 0), as before.
  - the five made one text: a pure rewrite, shown by reading: each of Empire Earth's texts differed from Art of
    Conquest's only by `.mTechnology` where it read the element. `BalanceProduction` became one text after the
    next entry (`EEUnitClass::mResearchTechnologies` a list in both games): its two texts, comments taken out,
    were then the same line for line.
  - nothing reads the queue's storage by address; an element is 8 bytes, not 4.
- **Not made one text, with what they need:** `QueueResearch` (the flag from `mJITManufacturing`, which Empire
  Earth's build never sets: Just In Time Manufacturing, a civilization power; Art of Conquest's text has no
  research_queued announcement); `RemoveResearch` (Art of Conquest's text has no research_cancelled announcement:
  the hook put in Art of Conquest's text, the owner's call); `StartProduction` (the flag's two-tick production, the
  same power; `IsAircraft` against the category and air traffic test); `ReplaceResearch` (Art of Conquest counts a
  hero that replaces the current research: a base rule changed); `RecountHeroesAndTeleporters` (the teleporter
  count, a role); `EEComplexUnit::Load`, `Save` (Art of Conquest's save layout); `RepairPointers` (a ledger
  function: a dying unit's goals, the research of an unbuildable unit kept).
- **Consequences:** none in play. A queued order takes 8 bytes of the queue's storage, not 4.
- **Off switch:** none.

### The unit class's research technologies are a list in both games

- **Code:** `EEUnitClass::mResearchTechnologies` and `GetNumResearchTechnologies` (`include/ee/EEUnit.h`); Empire
  Earth's `EEUnitClass` ctor (`Units/EEUnitClass.cpp`; the count's guard in Art of Conquest's too) and
  `EECPUnitManager::BalanceProduction`'s loop (`AI Thread/EECPUnitManager.cpp`); a fact of `tools/adopt_facts.py`.
- **The original's behaviour:** Empire Earth's class holds the 200 technology ids of its record (a memcpy of
  `mAttributes`) and, apart, the record's `mNumAttributes`, how many of them count; Art of Conquest's holds a
  `std::vector<long>` of the record's first `mNumAttributes` ids, its size the count, with
  `GetNumResearchTechnologies` out of line.
- **What we do:** Art of Conquest's vector in both games (a structure-only difference, kept by the owner's rule "keep
  structure, note the deviation"): Empire Earth's ctor fills it from the record's first `mNumAttributes` ids, each
  read as 32 bits, and an epoch a mod added is pushed onto it under Empire Earth's limit of 200;
  `mNumResearchTechnologies` is gone and `GetNumResearchTechnologies` is the list's size, one inline text for both
  games (Art of Conquest's out-of-line copy is gone: 1 pair became one text); `BalanceProduction` counts with Art of
  Conquest's line, and with its build queue's entry type (the entry before this one) its two texts were the same
  but for their marks: Art of Conquest's text in both games now, its copy and guard gone (1 more pair one text).
  `tools/game_layouts.py` now finds `EEUnitClass` differing in `mPopLimitBonus` alone (Empire Earth's member), so
  the dll built against the exe's headers sees Art of Conquest's list where it names `mResearchTechnologies`.
- **Why Empire Earth's game is unchanged:** a pure rewrite with a data fact under it. Every base text that reads the
  ids reads below the count (the ctor's epoch and calamity loops, `EECPASGUProphet`, `EECPAttackSubGroup`,
  `BalanceProduction`, `EEUnitClass`'s two tech-tree walks, `EEUIFMGMainGroup::ShowCommands`, each by
  `GetNumResearchTechnologies` or the count), the only write past it is the ctor's append (the same limit of 200),
  and nothing saves, hashes or copies the class's bytes (no memcpy, memcmp, save or sync dump names the member; the
  comparison's recording reads only `EEUnitClass::mName`, by its offset in `layout.json`, and `mName` does not
  move). The ids kept are the ones those readers read: a data fact, `tools/adopt_facts.py` over Empire Earth's
  dbobjects: every row's `mNumAttributes` is 0 to 200 (724 of 724), so the list never reads past the record's 200
  ids, as Empire Earth's array never read past its own. Both ctors hold the count to 0 to 200 (a port guard for a
  mod's row: a count below 0 made the vector throw, one past 200 read past the record's ids); by the same fact
  (848 of 848 rows in Art of Conquest's dbobjects) no retail row is held. Art of Conquest's build is otherwise
  unchanged (its ctor and member were already these; the call is inline now).
- **Consequences:** none in play. A unit class holds a vector where it held 200 ids and a count: it is smaller.
- **Off switch:** none.
- **The layout census reads its dumps in order:** `tools/game_layouts.py` took a class from whichever unit's dump
  finished first, so a class with two definitions could be taken from different units in the two games.
  `EESEAMoveUnit` had two: its header (`include/ee/EESEAMoveUnit.h`) and a copy local to
  `Scenario Editor/EESEUnit.cpp`, laid out with a 16-byte gap for the entries' vector. The original had one class
  (one ctor, 0x1a75e0, which both name, and one virtual table, 0x44597c; the header's member names follow the
  copy's): `EESEUnit.cpp` now includes the header, and on 64 bits its `new EESEAMoveUnit` is the size the ctor fills
  and `mIsMoving` is read where it is kept (the copy newed the action 16 bytes short and read `mIsMoving` inside the
  vector: the scenario editor only). The census now reads the dumps in the units' order, and a class laid out
  differently by two units of one game fails it (one definition), so another such copy is found, not hidden. The
  check found two more, each kept by its reason in the tool's `TWO_LAYOUTS`, the larger layout compared:
  `EERandomMap` (the generator PIM's state and the exe's class, two modules) and `EEUnitPicker` (its header declares
  the members only where `lle/GEViewport.h` came first; the census had compared its 8-byte form, now its whole one,
  the same in both games). A type spelled `class UWideString` where it is only declared is not a second layout.

### Art of Conquest's declarations in both games: the functions and ids its marked texts call

- **Code:** declared in both games (each line's `EE_AOC_ONLY` gone): `EEComplexUnit::StartReloadTimer` (was `Fn1FEA22`),
  `SetOpacityChain`, `IsCloaked`, `ClearTint`, `Fn1FA98C`, `SetCloakableChain`, `SetCloakedChain`, `ReleaseFireEffect`,
  `QueueSquadronGoals`, `SetSquadronGoals`, `SetCamouflaged`, `HasSwimAnimation`, `IsSwimming`;
  `EEUnitClass::GetPassableFlags`, `CreateRemainsUnit`, `LaunchStoredMissile`; `EERemoveCloakEffect`, `EEIsTileFree`,
  `EEPlayUnitEffect` (`include/ee/EEUnit.h`); `EEGetConversionCost`, `EECanConvert`, `EEGetAttackFrameSet`
  (`include/ee/EEAreaUtilities.h`); `EECPDefenseCommander::CheckSpace`, `CheckSpecials`;
  `EEAIContinentManager::AreConnected`, `AreConnectedFromIDs`, `AreConnectedForUnit`;
  `EEActiveGroup::SplitCalamityCasters`, `EEPlayer::DisableCamouflagePower`, `GetCitizenPassability`
  (`include/ee/EEPlayer.h`); `EEE3DFarm::GetCropKind`, `GetCropFrame`; `EEUCBasicPriest::ShowConversionEffects`,
  `HideConversionEffects`; `EEGetDockFacing`, `EEGetUnitFacingQuarter`, `EEGetSpaceDockYaw`
  (`include/ee/EEUCBuilding.h`); `EECalamityManager::IsCalamityActive`; `EEUIFMainGame::StartFlare`;
  `EEE2DImpact::UpdatePosition`. Art of Conquest's wider forms, declared in both games beside Empire Earth's own:
  `EEUUGetIsUnitClassTargetable(inAttacker, inClass)`, `EEAreaEffectTemplate::IsWithin(..., inUnit)`,
  `EEPathManager::RequestUnitPath(..., inArg8)`, `EEUnitClass::LaunchShot(..., inCargo)`. The unit-AI ids only Art
  of Conquest registers (`include/ee/EEUnitAction.h`: six actions, eight triggers).
  `GETerrainMesh::GetVisibleSpaceTilePercentage` (`include/lle/GETerrainMesh.h`: inline in both games; Art of
  Conquest's out-of-line copy in its `Low-Level Engine/Graphics Engine/GETerrainMesh.cpp` is gone).
  `EEAIAStarPathAreaGoal::ClassifyTile` (`include/ee/EEAIAStarPathAreaGoal.h`): a member in both games.
- **The original's behaviour:** Empire Earth's headers have none of these: the functions are Art of Conquest's alone
  (for the four wider forms, Art of Conquest's in place of Empire Earth's narrower one), the ids are registered by
  Art of Conquest's `EEUnitAction::RegisterAll` and `EEUnitTrigger::RegisterAll` alone, and Empire Earth's
  `ClassifyTile` is a static function (Empire Earth.exe 0x41b627) where Art of Conquest's is a member.
- **What we do:** the declarations are in both games' headers. The base game has no body for the functions (nothing
  of it calls them); the Art of Conquest module brings Art of Conquest's bodies with the marked functions whose texts
  call them (55 of the module's refusals were "aoc-only-line": a declaration only Art of Conquest's build had; by the
  build record after these, the module carries 11 of them, 43 are refused for another reason and 12 keep the reason).
  Each of Empire Earth's narrower forms stays as it was, declared for the base game only. The ids keep their numbers.
  `GetVisibleSpaceTilePercentage` is inline, as the original had it (Art of Conquest's text named it an inline member;
  its build defined it out of line). `ClassifyTile` drops `static`; its texts stay two (the mark's).
- **Why Empire Earth's game is unchanged:** a declaration that nothing calls changes no code (a search of every call
  outside `src/Art of Conquest`: none names a function of the list; each wider form takes one argument more than
  Empire Earth's, so no call of the base game can reach it; no member of the list hides a name of a base class); an
  id no text of the base game names is a constant nothing reads, and no other id of its enumeration has its number;
  `GetVisibleSpaceTilePercentage` has no caller in the base game. `ClassifyTile` is a pure rewrite: Empire Earth's
  body reads nothing of the goal, and its one caller (`ClassifyTile(inTile, inX, inY, inArg)`) calls it through
  `this`: the same statements on the same arguments (the generated code passes one register more).
- **Consequences:** none in either game's play. The Art of Conquest build's one caller of
  `GetVisibleSpaceTilePercentage` (`EEAmbientSoundManager::UpdateTerrain`) reads the member inline, the same value.
- **Off switch:** none needed.

### The cargo load is one text

- **Code:** `EEComplexUnit::LoadCargo` (`Units/EEComplexUnit.cpp`; `include/ee/EEUnit.h`), and the base game's
  callers: `Scenario Editor Actions/EESEAMoveUnit.cpp`, `EESEAPlaceUnit.cpp`, `Units/EEUCAirplane.cpp`,
  `EEUCBuilding::ReleaseUnit`, `Units/EEUGLoadTransport.cpp`, `EEUnitClass::UpdateBuilding` and
  `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`; the comments of `CargoAdded` (`include/ee/EEUnit.h`,
  `Units/EEUnitClass.cpp`, `Units/EEUCFortress.cpp`).
- **The original's behaviour:** Art of Conquest's `LoadCargo` (0x5f5da1) takes a third argument and tells the
  container's class through the wider `CargoAdded` with it; Empire Earth's (Empire Earth.exe 0x5e8715) has no third
  argument and asks the narrower `CargoAdded`.
- **What we do:** Art of Conquest's text serves both games, with the base text's `cargo_loaded` hook where it was
  (after the class is told); Empire Earth's callers pass false. The guard and Art of Conquest's copy are gone.
- **Why Empire Earth's game is unchanged:** a pure rewrite, by reading every override of the slot (a search outside
  `src/Art of Conquest`): `EEUnitClass`'s wider body asks the narrower slot, and the only class of the base game that
  overrides either is `EEUCFortress`, whose wider body given false takes the garrisoned unit's population cost off,
  as its narrower one (which asks the wider one with false) did. So for every class of the base game
  `CargoAdded(this, inCargo, false)` runs what `CargoAdded(this, inCargo)` ran.
- **Consequences:** none in a base game's play. The Art of Conquest build now announces `cargo_loaded` too (nothing
  without a running mod's handler: one test). A mod's registered class that overrides only the wider slot is now
  reached by a load; one that overrides only the narrower one still is, through the wider one's base body.
- **Off switch:** none.

### The refused declarations left as they are, and what each needs

- **Code:** none changed; the Art of Conquest module still refuses these for a declaration only Art of Conquest's
  build has, or for what its chain needs.
- **What each needs:**
  - Two argument lists whose texts differ, each a marked function: `EEComplexUnit::SetDisabled` (Art of Conquest's
    keeps the reason and untints a re-enabled unit that is not cloaked: a base game's re-enabled tinted unit would
    change); `EEPathManager::RequestUnitPath` (also the path type by the unit's terrain, a second difference);
    `EEAreaEffectTemplate::IsWithin` (the zero radius and the continent test);
    `EECPCivilizationManager::GetTransportClass` (the Atomic Modern epoch's sea-first rule, the reason it is marked).
    Each needs its marked signature to be the wider one in both games, which is not a pure rewrite of the base text,
    so none is forced.
  - `EEEvent::Trigger`, `RunEffect`, `EETechTree::Research` and `EETechTreeEpoch::Research` (callers
    `EETechTreeNode::ResearchNode`, `EEPlayer::AddUnit`, `EEUCBasicCitizen::UpdateCitizen`): Art of Conquest's chain
    reaches `EEEventEffect::mRunOnLoad`, a member only Art of Conquest's record has (88 bytes, Empire Earth's 68),
    and `EETechTreeEpoch`, whose layout still differs: the shape's work, not a declaration.
  - `EEAIPathGoalModifierSea::GetCost`: Art of Conquest's text is the wider virtual slot, an override the base
    game's class lacks: the shape's work.
  - `gAOCRomanChecksum`, `gAOCPacificChecksum`, `gAOCAsianChecksum` (`EELoadNetworkSettings`): variables of the exe
    naming Art of Conquest's campaigns; the built-in campaigns and their checksums as data (above).
  - Classes only Art of Conquest's own headers declare: `EECPASGSpaceship` and `EECPASGSpaceFighter`
    (`EECPAttackGroup::PlaceInSubGroup`), `EECCSpecialAttack` (`EECPAttackSubGroup::AttackWith`),
    `EEUCBuildingPriest` (`EEUCBasicPriest::ActionChanged`, `Update`, `UpdateConversion`), `EEE2DBattlefieldAmbient`
    with `EEPlaceTrackDecal` (`EEUCBasicCitizen::ActionChanged`), the messages of `ee/EEMessageAoC.h`
    (`EEUIFMGStatusButton::Command`): registered classes, or the module's own headers.

### The unit class table holds a class per row of the unit table

- **Code:** `gUnitClassTable`, `gUnitClassTableSize` and `EEGrowUnitClassTable` (`include/ee/EEUnit.h`);
  `gUnitClassStore`, the grow's text, `EEUnitClass::RegisterUnitClass`, `ReleaseUnitClasses`,
  `GetClassesInSet` and both games' `CreateUnitClasses` (`Units/EEUnitClass.cpp`, and Art of Conquest's); the
  table's size where the code took the array's: `EEHeldSpaceClass` (`AI Thread/EECPCivilizationManager.cpp`),
  `EECPCombatManager::Attack` (`AI Thread/EECPCombatManager.cpp`), `EERandomMap::Fn288426`
  (`Random Map/EERandomMap.cpp`) and `EEUnitSetFunctorModifyPathfindingBehavior::Execute`
  (`Scenario Manager/EEEvent.cpp`); where it wrote the original's length: `EEMLoadUnitData::Execute`
  (`Communications/EEMessage.cpp`); the players' upgrades behind those two: both games' `EEPlayer::Reset` and
  `~EEPlayer` (`Player/EEPlayer.cpp`, and Art of Conquest's). `Database/EEAnimal.cpp` takes the table's
  declaration from `ee/EEUnit.h`.
- **The original's behaviour:** the class table is an array of 768 entries (Art of Conquest: 871), a class at its
  unit type; the linking pass of `CreateUnitClasses` pairs entry i with the unit table's row i. A unit table of
  more rows writes past the array.
- **What we do:** the table is a store and its size (the plan's section 34 item 7: a table of N rows allows N). It
  starts as the original's array, its size the array's. `EEGrowUnitClassTable` gives it a store of more entries, the
  classes kept at their unit types (a store it made before is freed, the original's never): `CreateUnitClasses`
  grows it to the unit table's rows before it clears it, and `RegisterUnitClass` to a unit type past its end. The
  clearing loop of both `CreateUnitClasses`, `ReleaseUnitClasses`, `GetClassesInSet`, the unit hack of
  `EEMLoadUnitData::Execute` and the four readers of the array's size read `gUnitClassTableSize`. `Reset` sizes
  the player's upgrade vector by it and makes an upgrade per class it holds (the original: 0x300, 0x367), and the
  dtor deletes them by the vector's size, so the bounds that now follow the table index no upgrade past the end. A
  native module, built with the exe's headers, now indexes the exe's table whatever its size: the eleven marked
  functions the Art of Conquest module left out for the array's two lengths (`ConvertEventUnits`,
  `EECPBuildManager::CanBuildAt`, `Update`, `EECPCivilizationManager::CheckBuildingCounts`,
  `EECPResearchManager::ResearchCheapest`, `EECPUnitManager::RequestUnits`, `StartProduction`,
  `EECPUnitSelector::AllocateSpecialUnits`, `EEComputerPlayer::RepairPointers`, `EEMResearchTechnology::Execute`,
  `EEUnitClass::UpdateBuilding`) no longer name a two-valued value.
- **Why Empire Earth's game is unchanged:** a data fact, `tools/data_facts.py` (`unit_class_table`, over both
  games' retail tables): the unit table has 724 rows in Empire Earth and 848 in Art of Conquest, no more than the
  original's 768 and 871, and every unit type a row names is below them. So the store is never grown, the table is
  the original's array at its size, and every reader of the size reads the original's number: 0x300 in Empire
  Earth's build, 0x367 in Art of Conquest's (the four `sizeof` sites and the loops and bounds that wrote the length
  out: a pure rewrite). The capacity stays the retail cap, so no loop over the table runs another count. The
  upgrade vector is 0x300 (0x367) long as before, the dtor deletes as many, and `Save`, which writes by its size,
  writes the same bytes.
- **Not yet:** the other loops and bounds over a unit class by the original's length (`EETechTree.cpp`'s class
  test, the players' upgrade bounds (`Load`'s three id tests, which load an upgrade past the original's length
  into the dummy that `Save` writes by the vector's size; the forwarders' and media loops'
  `EE_AOC_VALUE(0x300, 0x367)`; `Reset`'s unit hack "none", 0x300, which a larger table holds as a class),
  `EEComputerPlayer`, `EECPResourceManager`, `EEUnitSet.cpp`, `EEWorld.cpp`; Art of Conquest's 0x367 in its own
  texts) are no refused function's and walk their own arrays or the table by the original's length: they are to
  read the size with the rest of the two-valued constants (wave 6).
- **Consequences:** none for either game's tables. A mod's unit table of more rows than the original's, or a row of
  a unit type past its end, gets its class registered instead of written past the table.
- **Off switch:** none.

### The continents' categories are numbered as in Art of Conquest

- **Code:** `kContinentCategorySpace`, `kContinentCategoryMapEdge` (`include/ee/EEAIKindIDs.h`); Empire Earth's
  texts of `EEAIContinentManager::CreateContinentGrid` (`AI Thread/EEAIContinentManager.cpp`) and
  `EEAIAStarPathAreaGoal::ClassifyTile` (`AI Thread/EEAIAStarPathAreaGoal.cpp`), which wrote the map edge as 4;
  `EECPBuildManager::Restore` (`AI Thread/EECPBuildManager.cpp`).
- **The original's behaviour:** a continent's category is 1 land, 2 deep water, 3 cliff and, in Empire Earth, 4
  the map edge; in Art of Conquest 4 is space and 5 the map edge. Art of Conquest's texts write space as 4 (its
  build manager's `CollectSiteTiles(4)`, its unit selector's `GetLargestContinent(4)`, its chain search's `mKinds`,
  by category) and the map edge as 5 (its `CreateContinentGrid`).
- **What we do:** one numbering, Art of Conquest's, in both games: space 4, the map edge 5 (the space category's
  two-valued constant of the medium's entry above is one now). Empire Earth's two texts that wrote the map edge's 4
  name it. A native module built with the exe's headers computes with the numbers the exe's continents have, and
  Art of Conquest's texts with their own numbers agree with them: `EECPASGLand::PrunePath` and
  `EECPUnitSelector::ComputeDomainShares`, left out of the Art of Conquest module for the two constants, no longer
  name a two-valued value. `EECPBuildManager::Restore` takes Art of Conquest's text, in both games: the space sites
  are recollected after the water sites.
- **Why Empire Earth's game is unchanged:** by reading. A category is a number the AI gives its continents while a
  game runs (the continent fill's `AcceptTile`, from the tile's terrain and the map's edge): continents are never
  saved or loaded, the continent manager's checksum is only ever set to 0, and no table, file or message holds a
  category. Every reader compares it with a name of the enum or with another continent's category (the continent,
  path area and path sector goals, the manager's `GetLargestContinent`, `GetRandomContinent`,
  `AllNeighborsOfKind`, the computer player's tests); none counts with it, orders it or indexes by it in Empire
  Earth's code, and its two texts that wrote the number name it now. So the map edge's other number changes no
  answer; Art of Conquest's build keeps its numbers. `Restore`: a data fact, `tools/medium.py` (no terrain record
  of the space type, no map tile of it): a base game has no space continent, so `CollectSiteTiles` of the space
  category finds none (`GetLargestContinent` answers 0, whose row of the adjacency flags `CreateContinentGrid`
  never sets), leaves `mSpaceSites` (written by no other base text) empty and returns as the water call before it
  did. Art of Conquest's copy in `src/Art of Conquest/Empire Earth/AI Thread/EECPBuildManager.cpp` is gone.
- **Consequences:** none in a base game. To be proven by the wave's replay gate (the main session's).
- **Off switch:** none.

### The status box's attribute icons: still two lengths

- **Code:** `EEUIFMGStatusBox::sIconBitmaps` (`include/ee/EEUIFMGStatusBox.h`, `EE_AOC_VALUE(48, 50)`), with
  `sIconCells` (`User Interface Thread/EEUIFMGStatusBox.cpp`).
- **Not carried:** `EEUIFMGStatusBox::Fill` and `Refresh` stay out of the Art of Conquest module. Art of Conquest's
  texts show icons 48 and 49, two cells of its own on the third texture. The exe's cells table holds Empire Earth's
  48 (a table of the program, not of the data); taking Art of Conquest's two cells into it would put that mod's
  texture layout in the exe. It needs the attribute icons' cells as data a mod adds to (the UI's tables, which the
  design has not yet), with `sIconBitmaps` sized from them as the class table is above.

### A mod's module makes the unit class of a category (Art of Conquest's airplane classes: not yet in its module)

- **Code:** `EEUnitClass::CreateUnitClasses` (`Units/EEUnitClass.cpp`, Empire Earth.exe 0x62188d) and the registry
  `gUnitCategoryClasses` (`include/ee/EEUnit.h`, defined in `Units/EEUnitClass.cpp`); the declarations of
  `gPhysicsModels` (`include/ee/EEUnit.h`, `include/ee/EEUCLandPriest.h`) take `EE_DATA`, as every variable of the
  game a module reads (the classes' ctors pass a physics model).
- **The original's behaviour:** the switch on a dbobjects record's category makes the category's class; a category
  not in it makes none. Art of Conquest's copy has five categories more, and its airplane (category 3) and flying
  animal are other classes than Empire Earth's: `EEUCLandable` stands between the airplane and `EEUnitClass`, with a
  slot of its own (`UpdateFlightState`), and the airplane has another (`FindUnloadTiles`): the two games'
  `EEUCAirplane` differ in their bases and virtual tables (its header is one of the two Art of Conquest replaces
  whole). The plan (section 34 item 2): Art of Conquest's module registers its own airplane classes, the exe's
  header unchanged.
- **What we do:** the registry is asked first for the record's category: a running mod's native module may register
  a function that makes the class (`EEModHost::mRegisterClass`), and the switch makes the game's own for a category
  none registered. The game registers nothing in it: its own classes are the switch's, as they were (the plainest
  form; the other registries' game kinds are registered functions because their switches became them). A mod's
  function takes the place of the game's class for that category, and a later mod's of an earlier one's: the
  registry's rule for every kind (`ee/EEClassRegistry.h`), so a second registration is not refused. A mod's class is
  not counted in `theCounts` (it holds the game's categories; nothing reads its total). The registrations count in
  the mods' checksum by registry and kind (`EEClassRegistry::AddModToChecksum`), the module itself by its mod's id and
  version. Art of Conquest's copy of the function, which its build keeps, does not ask the registry.
- **Why a base game does the same (a pure rewrite, by reading):** nothing registers in the registry without a mod
  (no unit of the game calls its `Register`; the host's `mRegisterClass` serves a running mod's module only), so
  `Find` gives no function for any category and the switch runs as before, the same classes made in the same order.
  `EE_DATA` is nothing in the game's own units.
- **Art of Conquest's classes in its module: not built, with what they need.** The road tried: a unit of the module
  that takes in Art of Conquest's `Units/EEUCLandable.cpp` and `Units/EEUCAirplane.cpp` and the one text of
  `Units/EEUCAirAnimal.cpp` from where they are, its include order giving Art of Conquest's two headers in place of the
  exe's `ee/EEUCAirplane.h` for that unit only (`#pragma include_alias`), with the factory's five inline ctors of Art
  of Conquest's `EEUnitClass.cpp`, and registering the airplane and the flying animal categories (the animal derives
  from the airplane: Empire Earth's airplane text under it would differ, its `FlyToGoal` lacks the landing point). It
  compiles once four declarations stand in both games (below); it does not link, and its texts would not be all Art of
  Conquest's:
  - it links only with `EEComplexUnit::LoadCargo`'s wider form (the boarding of a carrier in
    `EEUCLandable::ActionChanged`, and `EECreateCarrierAircraft`), which the exe has not; its text cannot come into
    the module, as it calls `TakeOffMap`, whose two texts differ (`ClearTint`, `ReleaseFireEffect`);
  - declarations only Art of Conquest's build has: `kActionSendParatrooperPlaneOffMap`, `kActionFadingOutInSpace`
    (`include/ee/EEUnitAction.h`), `EEComplexUnit::SetOpacityChain` (the module defines it: its text is the
    landable's unit's) and the wider `LoadCargo` (`include/ee/EEUnit.h`): in both games they change nothing;
  - `EEPlayer::mAirTraffic` holds 2 air traffic controls in the exe and 4 in Art of Conquest, which the landable
    indexes by a class's air traffic kind (`ReturnToAirport`, `ActionChanged`, `UnitCreated`, `EvaluateCondition`;
    the animal's `ReturnToAirport`): the shape step of `EEPlayer`;
  - the exe's texts where Art of Conquest's differ, which the module's classes would call: `EEFindTargetNear`,
    `EETechTreeEpoch::Get`, `EEUGAttackUnit::SetTarget`, `EEComplexUnit::SetTransformation` and `StartAction`, and
    `EEUnitClass`'s ctor, dtor, `LoadMedia` and `UnloadMedia`, which every class of a module inherits;
  - `gUnitClassTable`'s size (768 or 871) where `EECreateCarrierAircraft` reads a fighter's class;
  - the attack ground goal's virtual table made in the module (its inline ctor in `EEUCLandable::ActionChanged`).
  The three marked functions of Empire Earth's `EEUCAirplane` (`ActionChanged`, `ApproachRunway`, `Update`) stay
  marked: the class is not replaced yet.
- **Consequences:** none without a mod that registers a unit class.
- **Off switch:** no running mod that registers a unit class.

### A unit's epoch in its record counts from 1

- **Code:** `EEUnitClass`'s constructor (both games' texts, `Units/EEUnitClass.cpp`); the script reader's unit
  `epoch` (`Mods/EEModScript.cpp`, `EEModMoveNever`) and its model in `tools/data_mod.py`.
- **The original's behaviour:** a unit class without a tech takes its record's epoch as it is. The unit table's
  epoch counts from 1, 0 for none (Empire Earth's: 0 for its 337 resources and projectiles, 1 for the Prehistoric
  units, 14 for the Nano ones; Art of Conquest's 15 for its Space ones), where the tech tree's epoch ids count from
  0.
- **What we do:** the constructor turns the record's value less one, a stable id, into the game's number and adds
  the one back (0 stays 0), where it turned the value itself, as if it were the id. The reader writes an epoch's id
  plus one for `unit.epoch = an epoch` and 0 for nil, and reads them so; a new epoch moves no unit's value (none is
  0, which no epoch takes), so `EEModMoveNever` moves only the never-obsolete techs and epochs and the chain's last
  epoch's next.
- **Why the base game is unchanged (a pure rewrite):** with no mod, and with any mod that keeps the chain in the
  table's order (Art of Conquest's adds its epoch at the end), `EEEpochNumber` gives every stable id itself ("What
  is kept exactly", "The epochs are a chain" above) and any value that is no epoch's itself: the new form gives
  (v - 1) + 1 = v and 0 for 0, as the old form gave v. Only a mod that reorders the chain sees a difference, and
  there the old form named the epoch after the right one.
- **Consequences:** none without a mod that reorders the epochs. A mod's script reads a Nano unit's epoch as Nano
  (it read nil) and a resource's as nil (it read the Prehistoric epoch); the generated Art of Conquest mod writes its
  Space units `epoch = ee.epochs.space` (it wrote nil, and the Nano units Space, the two errors cancelling).
- **Off switch:** none.

### A game with other players: the host's settings, a refusal that names the mods, the registry of message kinds

- **Code:** `ee/EEModJoin.h` and `Mods/EEModJoin.cpp` (new: our players' join request, the refusal's list; the
  host's settings travel in the join package, "A mod's synced files" below);
  `EEModManager::GetHostSettings`, `SetHostSettings`, `EndHostSettings` and `ApplyLiveOptions` (`Mods/EEModOptions.cpp`)
  and `GetModsChecksum` (`Mods/EEModManager.cpp`); the openings: `EEServer::ProcessConnectionRequest`
  (`Communications/EEServer.cpp`: the host's own join ends a game's host settings),
  `EELobbyGame::GetJoinGameRequestHook` and `HandleJoinGameRequestHook`
  (`WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyGame.cpp`: our players' simulation mods after a join request's original
  fields, written and checked), `StagingLogic::JoinGame` (`WONAPI/WONLobby/StagingLogic.cpp`: whether the refusing host
  is a retail game), `EEClient::EEClient` (`Communications/EEClient.cpp`: a join beginning ends them),
  `EEUIEMSEOpen::ProcessEvent` (`UI Events/EEUIEMainScreenEvents.cpp`: the main menu ends them),
  `LobbyGame::HandleJoinRequest` and `HandleJoinReply` (`WONAPI/WONLobby/LobbyModel.cpp`: the host's simulation mods
  after a refused join's status for a wrong version or other files, written and read),
  `EELobbyGame::GetStatusStringHook` (`WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyGame.cpp`: the text of a refusal for
  a wrong version or other files), `EEMessage::RegisterKnownMessages` (`Communications/EEMessage.cpp`: the factory it
  gives the network engine asks the registry `gMessageClasses` first, `ee/EEMessage.h`).
- **The original's behaviour:** a host refuses a player whose version text or join checksum is not its own; the
  lobby's refusal is a status number alone (`LobbyGame::GetJoinReply`), shown as "wrong version" or "other files".
  The game's messages are made by one factory, `EEMessage::BuildEEMessage`, for the kinds 0x41..0xfd.
- **What we do:** our players' simulation mods are checked on a channel of ours: the lobby's join request of one of
  our players carries, after the original's fields, a marker and its running simulation mods' checksum
  (`EEModWriteJoinRequest`; `GetModsChecksum`: their ids and versions, their Startup settings that are not Cosmetic,
  their registrations), and a host of ours refuses one whose checksum is not its own, as for other files
  (`EEModReadJoinRequest`). A request with no marker is a retail player's, taken by the retail identity alone. The
  host keeps by name which players' last join request was one of ours (`EEModIsOurPlayer`). The settings of a
  running simulation mod that apply at once are not in the checksum (its Startup settings are: they were read as the
  data loaded and cannot be given to a joining player). The host's values of them go in the joining player's join
  package, its settings section before the synced files, on the game's socket outside the communications ticks ("A mod's
  synced files" below): a section of at most 0x40000 bytes, 1024 settings, a mod's Id and a key of at most 64 characters
  (`EEModManager::kLongestName`; a mod with a longer one does not run), a value of at most 0x10000 bytes with no 0 in it
  (`ee/EEModJoinWire.h`); a setting beyond them is left out and logged by the host. The joining player's game takes them
  (`SetHostSettings`) on the loading thread as the game is made, once the whole package came and its digest is right
  (`EEModSealSyncedFiles`), before `EEGameState::Create`: the values are written only while no game runs, and the game's
  other threads, which read them with no lock (`GetSetting`), read them only once it does. He plays them until a game of
  his own starts, another join begins (`EEClient`'s constructor) or the main menu opens; his own values are kept beside
  them, and the Mods page shows and changes his own.
  The host's answer to a refused join in the lobby carries the names and versions of its running simulation mods and
  their checksum after a refusal for a wrong version or other files; the refused player's game reads them and the
  lobby's text says what differs: the mods (the host's and his own by name) or, with the same checksum, the game's
  version. A refusal with nothing after the status is a retail host's, which refused every retail identity the game
  presents: the text names the versions tried (the lines are English after the lobby's sentence: the game has no
  strings of its own). A received game message is made by the function a running mod (or the mod layer) registered for its
  kind, else by `BuildEEMessage` as before; the game registers only the mod layer's kind, and only when a simulation
  mod runs this start (`EERegisterMessageClasses`, which `EEModDatabase::Start` runs after `EEModManager::Startup` has
  fixed the running mods); a tags message received when every simulation mod was left out since
  is made by `BuildEEMessage`.
- **What a retail game sees** (by reading the original's code, its reconstruction here): a join request of ours
  has 8 bytes after the original's fields (and the synced files' digests: 2 bytes, and 8 a
  digest), which a retail host's `LobbyGame::HandleJoinRequest` does not read (its
  game code reads the version text and the checksum, and the request is answered from those); a refusal of ours has
  the mods' list and checksum after the status, which a retail player's `HandleJoinReply` does not read. The join
  package goes only to players whose lobby join was one of ours, so a retail player never receives a byte of it: a
  retail player that joins a host of ours running simulation mods plays the retail game the identity says, with the
  host's mods' settings unsent. The game registers nothing in the registry with no simulation mod (the kind 0xfc only
  with one running), so every received message, 0xfc too, is made by `BuildEEMessage` as before (one lookup more per
  received message). A new `EEClient` returns from `EndHostSettings` at once, as no game played the host's values.
  Unproven until a retail host and a retail player are met: that both ignore the bytes after the fields they read.
  Every network message keeps its bytes
  (tools/wire_check.py: every member written to the wire has a fixed width, read back in the order it is written, the
  constant sizes add up; the mod layer's tags message is in its list).
- **Consequences:** two players with the same simulation mods and other settings that apply at once now join, and
  play the host's. The settings are sent once, as the player joins, and never again: none can change before the game
  starts, as no screen between the join and the start opens the Mods page (the Game Settings form opens from the
  main menu, `EEUIEMSEOpen`, and from the in-game menu, `EEUIEMGOEGameSettings`, by reading), and in a game in play
  a simulation mod's settings are shown, not changeable (`EEModOptionIsLocked`, `Mods/EEModSettingsPage.cpp`; a
  Cosmetic one stays changeable, being each player's own), on every player's screen. A received settings section is
  read against its true length and its limits, after the package's digest (`EEModDecodeJoinSettings`; fuzzed,
  `tests/mods/mod_join_fuzz.cpp`). A save made while playing the host's values
  does not record them (the saved game's mods block holds the mods, not their values). The WON lobby's refusal text names the
  mods; the game connection's own refusals (`EEServer::ProcessConnectionRequest`) are shown by the lobby as a failed
  connection, as before. Not as the design's section 31 has it, for the owner's ruling: the settings are copied as
  the player joins, not at the game's start, and the Startup ones are not copied but counted in the mods' checksum,
  so a player whose Startup settings differ from the host's is refused (they are read as the data loads, before any
  join, and cannot be given). Section 3a's "a running simulation mod's values count in the join checksum, which is
  made again on OK" is no longer so: only the Startup ones that are not Cosmetic count, in the mods' checksum, and it
  is made once. A player who connects without the lobby (a test's direct join, `EEServer::ProcessConnectionRequest`
  alone) is checked by the retail identity only, and is sent no settings. Unproven without
  two machines (or two instances): that a joining player is sent the host's values and plays them in step with the
  host over a game, also with a mod of many settings and long values, that his Mods\<folder>.ini is
  unchanged afterwards and his own values are back at the main menu, that a refused player is shown both lists,
  that a retail Empire Earth player joins and is joined by our game, and that a retail host asked again takes the
  next identity.
- **Off switch:** no simulation mod running.

### The fourth pass, first list: fifteen pairs made one text

- **Code:** `EECCTeleport::Start`, `Stop`, `Teleport` and `HoldCaster` (`Calamities/EECCTeleport.cpp`, Empire
  Earth.exe 0x4ac171, 0x4ac207, 0x4ac2d8, 0x4ac57d), `EECCTimeWarp::Start` and `Stop`
  (`Calamities/EECCTimeWarp.cpp`, 0x4ac886, 0x4ac93d), `EESMEffect::FreezeUnits`, `TaskUnitsToObject` and
  `TaskUnitsToArea` (`Scenario Manager/EESMEffect.cpp`, 0x5af0bb, 0x5b1f5b, 0x5b32cb), with
  `EEComplexUnit::SetDisabled`'s argument list (`include/ee/EEUnit.h`, `Units/EEComplexUnit.cpp`);
  `EEMessage::BuildEEMessage` (`Communications/EEMessage.cpp`, 0x4b1b31) with Art of Conquest's four message kinds
  registered by its build (its `Communications/EEMessage.cpp`), and `EEMessage::ExecuteSelectionMessage` (0x4b18c5;
  the fifth list's pair, beside it in Art of Conquest's unit) with `mJITManufacturing` set false by Empire Earth's
  `EEPlayer::Reset` (`Player/EEPlayer.cpp`); `EESEAMoveUnit::Virtual4`
  (`Scenario Editor Actions/EESEAMoveUnit.cpp`, 0x597472) with `EEGetUnitFacingQuarter` (`Units/EEUCBuilding.cpp`),
  Art of Conquest's function now in both games; `EEComplexUnit::RemoveResearch` (`Units/EEComplexUnit.cpp`,
  0x5ef738); `EEUGAttackUnit::Clone` (`Units/EEUGAttackUnit.cpp`, 0x60b017); `GETextureManager::ReloadTexture`
  (`Low-Level Engine/Graphics Engine/GETextureManager.cpp`, Low-Level Engine.dll 0x10045975).
- **The original's behaviour:** Empire Earth's `SetDisabled` takes the flag alone; Art of Conquest's also a reason
  (it keeps it, and tints a time warp's target). Art of Conquest's message factory has four kinds more and other
  assert lines. Art of Conquest's scenario editor asks the free `EEGetUnitFacingQuarter`, Empire Earth's the airport
  class's member. Art of Conquest's attack goal's copy keeps its convert flag. Art of Conquest's texture reload asks
  the cache for a .tga name first. Empire Earth's `EECCTimeWarp::Stop` named the airplane category, Art of Conquest's
  that and its planet spaceship's. Art of Conquest's selection message clears the player's Just In Time
  Manufacturing flag (a civilization power).
- **What we do:** Art of Conquest's text in both games, its copy gone, but for three. `BuildEEMessage` is Empire
  Earth's text in both games: Art of Conquest's build registers its four kinds (0xab..0xae) in the registry of message
  kinds as it starts, the way its effects are registered, so the factory is asked only for the original game's kinds
  (the registry is asked first, `EEBuildRegisteredMessage`). `EECCTimeWarp::Stop` is one text with the role airplane
  it had (the role's rule holds each game's categories) and Art of Conquest's `SetDisabled(0, 0)`. `RemoveResearch` is
  Empire Earth's text in both games, with its research_cancelled announcement. `SetDisabled` takes Art of Conquest's
  argument list in both games; Empire Earth's text of it (a marked override) does not read the reason. Art of
  Conquest's units `Calamities/EECCTeleport.cpp`, `Calamities/EECCTimeWarp.cpp` and
  `Scenario Editor Actions/EESEAMoveUnit.cpp` had nothing else and are gone. The earlier entries that list these
  pairs as not made one text (the waves' lists above) stand as their wave's record; for these this one holds.
- **Why Empire Earth's game is unchanged:**
  - `SetDisabled`'s reason (the nine callers): a pure rewrite: each caller's two texts differed by that argument
    alone (shown by comparing the texts with their comments taken out; `TaskUnitsToObject`'s also writes out the
    attack goal's last argument, false, its default), Empire Earth's `SetDisabled` does not read it, and no other
    text of the base game sees it.
  - `EECCTimeWarp::Stop`: a pure rewrite: Empire Earth's text, the reason added.
  - `BuildEEMessage`: by reading: the game registers no message kind with no mod (the mod layer's only with a
    simulation mod running), so its factory makes every message as before; the text is Empire Earth's. In Art of
    Conquest's build the four kinds are made by the same `new` of the same classes, by the registry; an unknown kind's
    assert names line 1205 and a NULL buffer's 787, where Art of Conquest's said 1275 and 841 (debug text, structure
    only).
  - `ExecuteSelectionMessage`: a member only Art of Conquest's code writes: the search for the writes of
    `mJITManufacturing` outside `src/Art of Conquest` finds only the new line of Empire Earth's `Reset`, false (both
    player ctors call it; the base game never set the member, and no text of it read it), so the added block, which
    runs only while the flag is on, never runs in a base game. The same line is on the third and fifth lists'
    branches, for their pairs that read the flag.
  - `EESEAMoveUnit::Virtual4`: `EEGetUnitFacingQuarter` is `EEGetFacingQuarter` at the unit's tile, and
    `EEUCBuilding::GetUnitFacingQuarter` is `GetFacingQuarter` at the unit's tile: the same answer on a map that is
    not a space map (no base map is, `tools/medium.py`; the entry of `EEGetFacingQuarter` above).
  - `RemoveResearch`: a pure rewrite: Empire Earth's text is unchanged. Art of Conquest's build now asks for a
    research_cancelled handler where its text asked nothing: with no handler registered (no mod) it does what it did.
  - `Clone`: a member only Art of Conquest's code reads: `mIsConvert` is read by Art of Conquest's texts alone
    (the crusader's tests, its `Load`, `Save` and dump), so giving the copy the goal's value changes nothing in a base
    game (a goal made by the load ctor and Empire Earth's `Load` leaves it unset; the copy copies it as it is).
  - `ReloadTexture`: `LoadTexture` is Art of Conquest's text in both games too, and the reason both load what
    Empire Earth's loaded is a fact over the data's names (the entry "The texture manager loads a texture's .tga
    before its .sst, in both games").
- **Not made one text, with what they need** (the rest of the list; the helpers' form did not hold):
  - `EECPBuildManager::FindAirportSite`, `EECPCivilizationManager::RepairBuildings`, `EECPResourceManager::FindMines`
    (other): Art of Conquest's texts ask `EEAIContinentManager::AreConnected`, which in a base game (no continent
    chain is numbered: `EEAIContinent::mCounts` is written by Art of Conquest's code alone) answers "the same
    continent, and there is one"; Empire Earth's texts ask "the same continent", also where neither tile has one. That
    a tile of the map always has a continent holds while the continent grid is kept; a small game drops the grid
    (`BuildRegions`) and then asks the tile's path sector for the continents its sub-sectors gave it
    (`FindContinent`), where a tile can have none. Not shown the same, so two texts.
  - `EEAIPathGoalModifierBase::GetCost` (other): Art of Conquest's `return 1` needs both sea modifiers' Empire Earth
    texts in the wider slot, `EEAIPathGoalModifierSea::GetCost` (a ledger function) and `EEAIBPGModifierSea::GetCost`
    (an override of this wave's marks list): their argument list is the override's to settle.
  - `EEPathManager::FinishFailedPath` (other): `EEAIBPGModifierSpace`'s two slots are Art of Conquest's step cost
    (`GetStepCost`, its alone) and its passability: Art of Conquest's walker's code in the exe.
  - `EECBUIListBox::DrawCategoryLine` (other): Art of Conquest's category in bold by its string; no tool states a
    fact over the civilization builder's category names and the strings.
  - `EEROTerrain::ReleaseSkyModels` (needs-override): the star models and texture are statics of Art of Conquest's
    unit, made by its `CreateStarModels`; the exe releasing them would name the mod's statics.
  - `EEPMLand::Step4` (other): `IsSwimming` and `HasSwimAnimation` are Art of Conquest's alone, and no tool states the
    fact (which classes move by the land model, and every writer of a unit's terrain mask).
  - `EEPlayer::Pay` (needs-hook): Art of Conquest's text is Metallurgy's, which waits on the can_afford and payment
    hooks of the owner's ruling of 2026-11-23 (not built); a handler would leave Art of Conquest's build without its
    text.
  - `CMUCreateFlatMap` (other, the owner's rule): three unrelated devices (the moons, the clump ctor's argument list,
    the debug print Art of Conquest dropped).
  - `EELandClumps`'s ctor (other): it rests on `EEClumps`' ctor, another list's pair of this wave (the whole clump
    family at once).
  - `EETechTree::Research`, `EETechTreeEpoch::ResearchNode` (other): the researching unit passed down to the epoch's
    `Research` and the nodes' widened `ResearchNode` slot, pairs that rest on the epoch's `mNodes`.
  - `EETechTreeEpoch::IndexPlacedNodes`, `MakeObsolete` and its dtor (other): `mNodes` as Art of Conquest's map in
    both games changes every function of the epoch at once (spread over every list of this wave), and that the
    placeholder rows Empire Earth's vector keeps have no effect is not shown.
  - `EETechTreeNode`'s ctor (other): the default obsolete epoch is kept only by those placeholder nodes; with
    `EEEpochFrom` it would also depend on when a node is made against the chain being read.
  - `EESelectedGroup::ShowSelectionAreas` (other): it rests on `RTSMap::BuildAreaOutlines`' wider form, another
    list's pair, and that every region id is 0 on a base map is not shown.
  - `EEUGUnloadTransport::Unload` (module-class): an airplane transport's drop is Art of Conquest's `EEUCAirplane`,
    the mod's own class.
  - `EEUnitClass::LevelGround` (needs-number): two of Art of Conquest's units sit higher by their unit types; by type
    the exe would hold that mod's units as a rule: a lift in the unit's data.
  - `EEIsEnemyWithinRange` (needs-role): the wider `EEUUGetIsUnitClassTargetable` with the attacker (the ammunition
    0x3c test); a wider free function whose Empire Earth body ignores the attacker is the function the owner's ruling
    of 2026-11-22 rules out.
  - `EEUIManager::CreateUserDefinedControl` (other): the status bar's wider ctor is Art of Conquest's alone (its pair
    first; an Empire Earth body ignoring the flag would be such a function too).
  - One text already when this pass began (the layouts made equal before it): `EECPUnitManager::GatherUnits`,
    `EEPlayer::GetWonderTime`, `AddWonder`, `EEUIFMGMainGroup::Update`.
- **Consequences:** none in a base game. Art of Conquest's build makes its four messages through the registry, its
  assert texts name Empire Earth's lines, and it asks for a research_cancelled handler. To be proven by the wave's
  replay gate (the main session's).

### The fourth pass (one2): nine pairs are one text, and a sea walker's helper in both games

- **Code:** `EEUGLoadTransport::LoadUnit` (`Units/EEUGLoadTransport.cpp`); `EECPDefenseCommander::AssignSubGroupTask`
  (`AI Thread/EECPDefenseCommander.cpp`); `EEMUnloadTransport::Execute` (`Communications/EEMessage.cpp`);
  `EERenderObject::FillUnit` and `FillGhostRecords` (`Graphics Thread/EERenderObject.cpp`);
  `EEPlayer::PayImprovement` and `RecountPopulation` (`Player/EEPlayer.cpp`); `EEUnitClass::FindImpactUnit`
  (`Units/EEUnitClass.cpp`; `FillGhostRecords` is the fourth list's pair: it rests on `FillUnit`'s fact);
  `EEUIFMGStatusBar`'s ctor
  (`User Interface Thread/EEUIFMGStatusBar.cpp`, `include/ee/EEUIFMGStatusBar.h`); `EEIsSeaBlocker`
  (`AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`); `tools/adopt_facts.py` (two facts).
- **The original's behaviour:** Art of Conquest's load into a transport passes the cargo load's third argument (Empire
  Earth's text already did, the entry "The cargo load is one text"); its defence commander gives a spaceship or
  space transport sub group the combat manager's space tasks alone; its unload order splits the selection over a
  fifth slot, the movement domain space, and counts a paratrooper bomber with cargo as a transport; its render unit
  sizes the selection circle by the unit's line of sight (`GetLineOfSight`, the stat with the sight bonus) and lowers
  a space turret's and an orbital space station's foundation by their heights, and its ghost records lift
  the two by the same heights; its improvement payment takes what is short of gold from iron and of
  iron from gold; its population count also counts the vital land buildings (`mNumVitalBuildings`); its
  projectile's search for a unit to hit ends at the target for a flaming arrow, a pilum and the computer player's
  ICBM, passes over a paratrooper bomber when the shot's launcher is one, and lets a meteor hit buildings, and asks
  its wider targetable test with no attacker; its status bar's constructor takes a tenth argument and keeps it
  (`mArg10`), and its two verification lines are 125 and 148 (Empire Earth's: 114 and 137). Empire Earth's sea
  walker's blocker test is an inline helper Art of Conquest has not.
- **What we do:** Art of Conquest's texts serve both games; the guards and Art of Conquest's copies are gone (its
  units `Units/EEUGLoadTransport.cpp` and `User Interface Thread/EEUIFMGStatusBar.cpp` had nothing else and are gone).
  In `FindImpactUnit` the one call is the narrower targetable test, what the wider one given no attacker asks (the
  entry "Six pairs of the third pass (rest4)"), as the computer player's target filters have it. The status bar's
  constructor is declared once, Art of Conquest's argument list, its tenth argument false when left out, as Empire
  Earth's callers have it (the attack goal's convert flag is declared so): a structure-only difference, logged here.
  `EEIsSeaBlocker` is in both games (its guard gone); nothing of Art of Conquest's build calls it.
- **Why Empire Earth's game does the same (checked before any game ran):**
  - pure rewrites, by reading: `LoadUnit`'s two texts were the same but for the marks. The status bar's callers in a
    base game pass no tenth argument, so `mArg10` is false as before (Empire Earth's text set it false); the
    verification lines are read only when a part's allocation failed, and name Art of Conquest's lines then.
    `EEIsSeaBlocker` is inline: the base game's code is the same, Art of Conquest's build emits none of it.
  - `PayImprovement`: its added branch runs only when a resource is short of the cost. Both of its callers ask
    `CanBuy` first (`QueueImprovement`, `EECPAttackGroup`'s improvements, `EEComputerPlayer::PayImprovement`
    forwarding to it after crediting the resource manager's needs, which are not the player's resources), and `CanBuy`
    asks `CanAffordTechnology`, which is `CanAffordScaled` of the same node with the same float scale (the cost factor
    times the improvement level, rounded once to a float in both) and unit class 0: every resource holds at least
    `ScaleCost((long)(GetCost(i, 0, 1.0f) * theScale + 0.0001f))`, the cost the payment computes, with nothing taken
    between. So no resource is short when it pays, and the branch is never reached in a base game.
  - the medium (`tools/medium.py`: no unit record of the space categories): Empire Earth's text of the unit class's
    ctor sets the movement domains land, air and sea alone, never `kMovementSpace`, so `GetSubGroupKind` gives no
    sub group the kinds 9 or 10 (a base save holds only kinds a base game made), and the defence commander's two
    cases are never reached; the unload order's fifth slot (`IsInFormationSlot` 5, the domain's bit) fills its group
    with no unit, which is dereferenced (the group's ctor and `Fill` touch no state of the game: no counter, no
    unit, no player), as for any empty slot before.
  - members only Art of Conquest's code writes (the search for their writes): `mIsParatrooperBomber`, which Empire
    Earth's `CreateUnitClasses` sets false for every class (the entry "A space fighter's family and the paratrooper
    flag in both games"), so the unload order's and the projectile's tests answer as Empire Earth's;
    `EEComplexUnit::mSight`, which Empire Earth's text sets only to 0.0f (the entry "A unit's line of sight is Art of
    Conquest's"), so the selection circle is the stat times 2, the same float.
  - a member no text of the base game reads (the search for its reads): `mNumVitalBuildings`, which
    `RecountPopulation` now writes on every count. Only Art of Conquest's texts read it (the vital buildings' tests
    of its `EEComplexUnit.cpp`, `EEUnitClass.cpp` and `EEPlayer.cpp`), and Empire Earth's `Save`, dump and checksums
    do not hold it; the count's two tests (`IsLandBuilding`, `mIsVital`) change nothing. The earlier entries left
    this pair for the owner's ruling that a member no base text reads may be written; it is taken here as the
    plainest reading, and is the owner's to strike.
  - data facts (`tools/adopt_facts.py`): no unit of Empire Earth's table is of the space turret's or the orbital space
    station's unit type, nor of the flaming arrow's, the pilum's, the ICBM's or the meteor's (a unit's class is the
    table's at its unit type), so `FillUnit`'s foundation heights, `FillGhostRecords`' lifts and
    `FindImpactUnit`'s three ends and meteor test are never reached.
- **Not made one text (of the list), with what they need:**
  - an argument list of a marked function, wider in Art of Conquest, that the exe takes in one step for all its base
    callers (not a pair's step): `FindAntiAirSiteAround` (`EECPBuildManager::CanBuildAt`'s eight arguments: its
    eleven base callers in `EECPBuildManager.cpp` and `EECPResourceCenter.cpp`); `RequestPendingPaths`
    (`EEPathManager::RequestUnitPath`'s eighth argument; its body also takes the path type by the unit's terrain).
    `EECCTeleport::HoldCaster` is made one text with `EEComplexUnit::SetDisabled`'s argument list and its other
    callers on the first list's branch (its entry).
  - a function Art of Conquest's build alone has a body of: `FindFarm` (`AreConnectedFromIDs` with
    `GetCitizenPassability`; also, a tile of no continent, id 0, makes `AreConnected` false where Empire Earth's id
    test was true, not shown never to happen); `EEPMLand::Step0` (`IsSwimming`, `HasSwimAnimation`, with a fact over
    the land model's units' terrain no tool has); `EESEAPlaceUnit::Virtual4` (`SetCloakableChain`,
    `SetCloakedChain`); `EESMEffect::SetAIVariable` (`SetUnitsPerSpaceDock`, `SetSpaceDockMax`, and a fact over the
    scenario files no tool reads); `EEComplexUnit::StartProduction` (`IsAircraft`, which also differs from Empire
    Earth's test for a land building with air traffic, an air base, in a build queue: no tool rules it out; its flag's
    two-tick production would be carried, `mFlag` is only 0 in a base game); `EEIsInRangeToHit`
    (`IsOnOtherContinentThan`, `IsOnOtherContinent`).
  - another pair first: `EETechTreeNode::SetObsolete` (`EEEvent::Trigger`'s wider argument list, its own pair, whose
    chain reaches the event record's `mRunOnLoad`); `CMUCreateTrees` (`EETreeClumps`' ctor's argument list, one text
    with the other clumps' ctors); `EETechTree::ResearchToEpoch` (the epoch's wider `ResearchAll` and `ResearchKind`).
  - the epoch's nodes, a vector in Empire Earth and a map by id in Art of Conquest: `EETechTreeEpoch::GetNodeIDs`,
    `ObsoleteOutdatedNodes` (it also walks the other way), `ResearchAll`, `UnloadMediaOfKind`: the class's layout, a
    step of its own over every function of it and its `Load` (and the placeholder rows Empire Earth's vector keeps).
  - a hook: `EEUCBasicPriest::EvaluateCondition` (its two calls are Art of Conquest's free functions `EECanConvert`
    and `EEGetConversionCost`; the can_convert question of the plan's section 53, not built, is what lets one text
    ask the priest's own).
  - the override ledger (the plan's section 51): `EEUnitClass::ApplyAreaDamage` (the wider targetable test with the
    attacker, its ammunition test, stays the module's: a body of it in the exe would be a function for the mod to
    fill).
  - a registry of calamity kinds (approved, not built): `EECalamityManager::LoadCalamityClasses` (nine classes of
    Art of Conquest's; its verification lines go with the switch).
  - facts no tool has, over files a player may make: `EECBUIListBox::DrawUpgradeLine` (a civilization file's upgrades
    are read unchecked, and Art of Conquest's builder writes its powers, level index 0x26 and up, into its files);
    `EETreeClumps::Claim` (a base game's tree type is one of the script's, and a player's own script may give -1,
    which Empire Earth plants as it is: the install's scripts do not prove it, as for `CMUAdjustPositions`);
    `GETextureManager::LoadTexture` (a .tga before the .sst, a name already ending .sst: the install's texture files
    and a player's own).
  - the base text would change Art of Conquest's build: `EECreatePlayCampaignEvent` (a row of Art of Conquest's
    control events table raises the Campaign IV event too, where its text makes no event: the campaigns as data).
  - one text already when this pass began: `EECPUnitManager::UnitLost`, `EEPlayer`'s ctor.
- **Consequences:** none in a base game's play, by the reasons above; to be proven by the wave's replay gate (the main
  session's). With a mod: a space sub group takes the space tasks, a space unit in a selection unloads, a paratrooper
  bomber with cargo unloads, a mod's unit class of those unit types gets Art of Conquest's foundation height and
  projectile ends, and a short resource on a mod's affordable improvement is covered by gold or iron as in Art of
  Conquest (Empire Earth's text took it below zero).

### The fourth pass, one3: thirteen pairs are one text, and two argument lists are Art of Conquest's

- **Code:** one text in both games, Art of Conquest's: `EECPBuildManager::FindGranarySite`, `FindAntiAirSiteAround`,
  `FindShoreSite` and `FindWonderSite` (`AI Thread/EECPBuildManager.cpp`, Empire Earth.exe 0x466abe, 0x46646b,
  0x466c95, 0x4679b2; the last three are the second, fourth and fifth lists' pairs: they rest on the same argument
  list), `EECPResourceCenter::FindBuildSite` (`AI Thread/EECPResourceCenter.cpp`), `EECBUIListBox::FormatUpgrade`
  (`Civilization Builder/EECBUIListBox.cpp`), `EEMAttackUnit::Execute` (`Communications/EEMessage.cpp`),
  `EETechTree::OnResearched` (`Tech Tree/EETechTree.cpp`, with the base text's `research_completed` hook after it),
  `EEComplexUnit::QueueResearch` (`Units/EEComplexUnit.cpp`, with the base text's `research_queued` hook after it),
  `GETransformation::MakeLookAtTransform` (`Low-Level Engine/Graphics Engine/GETransformation.cpp`); Empire Earth's:
  `EEUCBuilding::FindNearestTargetBuilding` (`Units/EEUCBuilding.cpp`), `EEUIFMainGame::Fn265D7A` and
  `GetRepairCommand` (`User Interface Thread/EEUIFMainGame.cpp`; `GetRepairCommand`, Empire Earth.exe 0x64f1e0, is the
  fourth list's pair, the same difference in the same unit). Art of Conquest's argument lists in both games: the
  marked `EECPBuildManager::CanBuildAt` (`include/ee/EECPBuildManager.h`: the centre tile `inX`, `inY`), whose Empire
  Earth body takes the argument and does not read it, and `EETechTree::OnResearched` (`include/ee/EEPlayer.h`: the
  researching unit). The base game's other callers of `OnResearched` pass Art of Conquest's arguments, each call
  marked: the epoch's research in `Tech Tree/EETechTreeEpoch.cpp` and `EETechTreeNode::ResearchNode` (NULL).
  (`EECCTeleport::Start` and `EESMEffect::TaskUnitsToObject`, pairs of this list, are made one text with
  `EEComplexUnit::SetDisabled`'s argument list and its other callers on the first list's branch: its entry.)
  `EEPlayer::Reset` (Empire Earth's text) sets `mJITManufacturing` false. Art of Conquest's copies are gone; its units
  `AI Thread/EECPResourceCenter.cpp` and `Low-Level Engine/Graphics Engine/GETransformation.cpp` had nothing else and
  are gone. `tools/adopt_facts.py`: two facts more.
- **The original's behaviour:** Art of Conquest's `CanBuildAt` (0x46b0fb) takes the centre tile its civilization
  power's reachability test starts at, its `OnResearched` (0x5ccdac) the unit it tells; Empire Earth's (Empire
  Earth.exe 0x4686e0, 0x5bc3b1) take none, and the callers differ by those arguments. `FindBuildSite` also builds the
  priest tower as a tower and the computer player's missile base as a production building, and asks a house's
  continent of its unit; `FormatUpgrade` names an upgrade index above 0x25 from the civilization powers' strings;
  `EEMAttackUnit::Execute` splits the selection into five slot kinds (the fifth, the movement domain space) and gives
  the attack goal the message's convert flag; `QueueResearch` writes the player's Just In Time flag into the queue
  entry and keeps a tech of the kind 3 allowed; `MakeLookAtTransform` builds a whole camera basis where Empire Earth's
  sets two rows; Art of Conquest's `FindNearestTargetBuilding`, `Fn265D7A` and `GetRepairCommand` ask the wider
  targetable test with no attacker.
- **What we do:** the texts above, each with `// DEVIATION (AoC as a mod):` and the function's Empire Earth address.
  The Art of Conquest module can now give `CanBuildAt` (marked) its own body under the exe's argument list: it
  refused it before for "another argument list".
- **Why Empire Earth's game is unchanged (checked before any game ran):**
  - pure rewrites, by reading: an argument a body does not read changes nothing it computes (`CanBuildAt`'s Empire
    Earth body: the four site searches' two texts differed by those two arguments alone, shown by comparing the texts
    with their comments taken out; `OnResearched`'s unit, which both callers pass as NULL, so the unit's
    `ResearchCompleted`, slot +0x70, is never called, and the hook is told as before, last). `FindBuildSite`'s house
    asks `GetContinent(EEUnit*)`, which asks `GetContinent` of the unit's tile (mTileX, mTileY), what `GetTile()`
    gave; the unit it also keeps only feeds `CanBuildAt`'s centre. The wider targetable test given no attacker is the
    narrower test's statements (the entry "Six pairs of the third pass (rest4)"), so Art of Conquest's build answers
    as its own text did. `MakeLookAtTransform` has no caller outside `src/Art of Conquest` (a search of the tree): the
    base game never runs it. An upgrade's index is a level of its category's record, 1 to the record's 37 levels in
    Empire Earth (0x25: `ForEachUpgradeOfCategory` makes the upgrades the builder lists and a civilization takes), so
    `FormatUpgrade` names it from the bonus strings as before; an index above 37 would read past its category's record
    (`GetCategoryLevel`) in both texts.
  - members only Art of Conquest's code writes: `EEMAttackUnit::mIsConvert` is false for every message of the base
    game (its ctor and `ImportMessage` set it so), so the attack goal gets false, as the three-argument ctor gave;
    `mJITManufacturing` is written by Art of Conquest's code alone (its messages and its `Reset`), and Empire
    Earth's `Reset` now sets it false as Art of Conquest's does (the base game never set it, and no text of it read
    it), so the queue entry's flag is 0, as before.
  - the medium: no class of Empire Earth's table is of the movement domain space (`tools/medium.py`: no unit record
    of the space categories), so `IsInFormationSlot(.., 5)` takes no unit; the fifth group is made, filled with
    nothing (sort 1: no sort of the selection, no random draw) and dereferenced, as the base text's empty groups of
    the four other slots are.
  - data facts (`tools/adopt_facts.py`): no unit of Empire Earth's table is of the priest tower's or the missile
    base's unit type, so the unit class table has no class there and `FindBuildSite` is never asked for one; no
    tech of Empire Earth's is of the kind 3 (`QueueResearch`'s new test is true for every node).
- **Not made one text, with what they need** (the rest of the list; the pairs by their base text):
  - other: `EECPASGLand::GetPathCosts` (the water branch: Empire Earth's text subtracts the unrounded quotient, as
    the original kept it on the x87 stack, Art of Conquest's the float it stored, so the weight can differ in its
    last bit; the forest crossing also comes from the unit's stats' terrain mask, not the class's flag);
    `EECPResourceManager::FindForestTarget` and `EEComputerPlayer::Regroup` (`AreConnectedByID` and `AreConnected`
    compare continents and want them not NULL: a unit and a forest of id 0, or a centre and a town on no continent,
    count in Empire Earth's text and not in Art of Conquest's; no tool shows that never happens);
    `EEAECloaking::AppliedTo` (which units an Empire Earth cloaking effect reaches, against the units with following
    parts, is a fact not made); `EEClumps` and `EETreeClumps` (ctors: the family's argument list is one change across
    its five ctors, three of them other streams' pairs); `EEUIFSEUpgradePanel` (the editor's layout numbers differ,
    out of scope, so the texts cannot be one); `EETechTreeEpoch::AddSOL` (`EEEvent::Trigger`'s wider argument list,
    an unmarked function of another stream's pair, whose body passes the unit on); `EETechTreeEpoch::SetPrerequisite`,
    `ResearchKind` and `Get` (the epoch's nodes as Art of Conquest's map is one change of the class for all its
    pairs, and the order fact for Empire Earth's placeholder rows is not shown); `EEComplexUnit`'s ctor (the Art of
    Conquest build would zero `mU356` and `mU35E`, which its stored recording holds unset: it waits for the
    recordings, section 43 of the plan); `EEUnitRoleRule` (Art of Conquest's build loads no data.lua: its roles
    come from its own rule); `DX7Rasterizer::DrawTerrainMaterial` (whether a skipped triangle leaves the picture the
    same depends on the pass's render state, not read); `EEPlayer`'s ctor and `ResetWonderTimers` (already one
    text: "A player's construction sites and wonders are Art of Conquest's pointers").
  - a function only Art of Conquest has (section 51 of the plan: the caller is overridden):
    `EERenderObject::Fn10E8D1` (its space-cliff textures by their file names and the mesh's space-cliff functions);
    `EECanBallisticHit` (`IsOnOtherContinentThan`).
  - a hook the design has not: `EEPhysics::Tick` (the resource timer runs once a tick, `player_tick` once a
    player; and the Art of Conquest build, which runs no module, would lose it); `EEPlayer::UnitCompleted` (Art of
    Conquest's powers run before the footprint is cleared, the hook after the site is removed; the same build).
  - a module's class: `EEPathManager::NewPathMachine` (`EEAIPathGoalModifierSpace`, Art of Conquest's own class);
    `EEUGUnloadTransport::CanUnloadAtDestination` (the branch is Art of Conquest's airplane's, `EEIsTileFree` stands
    in its airplane unit); `EEUnitClass::CreateUnitClasses` (its five categories' classes, its record fields and
    unit sets).
- **Consequences:** none in a base game's play, by the reasons above; not yet through the gates (the main session's
  replay). The Art of Conquest build now tells `research_completed` and `research_queued` there too (nothing without
  a running mod's handler: one test each).

### The fourth pass (one4): the fourth list's pairs, where each is made one text and what the others need

- **Code:** none on this list's branch (this entry is its record). Six of the list's pairs are made one text on
  other lists' branches of this pass, each with the change it rests on, which is one change for all its pairs:
  `EECCTeleport::Stop` and `EESMEffect::TaskUnitsToArea` with `EEComplexUnit::SetDisabled`'s argument list (the first
  list's entry); `EECPBuildManager::FindShoreSite` with `EECPBuildManager::CanBuildAt`'s argument list and
  `EEUIFMainGame::GetRepairCommand` beside `Fn265D7A` (the third list's entry); `EERenderObject::FillGhostRecords`
  with `FillUnit`'s data fact (the second list's entry). Already one text before this pass (the entries "A player's
  construction sites and wonders are Art of Conquest's pointers" and "The cargo load is one text"):
  `EEPlayer::RemoveConstructionSite`, `DelayWonderTimers`, `EEComplexUnit::LoadCargo`.
- **Not made one text, with what they need:**
  - a function or class only Art of Conquest has, which would come into the exe with more than the pair's own
    difference: `EECPAttackGroup::FindLandTransport` (the space transport sub group, Art of Conquest's class, and the
    marked `GetTransportClass` in its wider argument list, whose texts differ by the Atomic Modern epoch's sea-first
    rule), `EEPathManager::TryShortPath` and `FindPath` (the space walker's modifier, whose step cost is Art of
    Conquest's `GetStepCost`: a registry of path modifiers by machine type, or the module's class),
    `EEUGUnloadTransport::FindUnloadTiles` (`EEUCAirplane::FindUnloadTiles`, the airplane chain the module's classes
    bring), `EEInitPhysicsModels` (the spaceship's physics model: there is no registry of physics models, and the
    array's size is a two-valued constant), `EEAEManager::HasEffect` (`FindEffect` and `EEAreaEffect::IsInRange`
    into the exe, and the marked `EEAreaEffectTemplate::IsWithin` in its wider argument list, whose texts differ by
    the zero radius and the continent test), `RTSMap::BuildAreaOutlines` (`AddOutlineEdge`, the continents' list of
    `EESelectedGroup`'s caller, and no tool shows that a base map's morale buildings lie in one non-space region),
    `EECPResourceManager::SendToGather` and `FindResourceTarget` (`AreConnected`, `AreConnectedFromIDs` and
    `EEPlayer::GetCitizenPassability` with a body in the exe, and the citizen's passability as a fact over his terrain
    mask and every upgrade of it, which no tool checks yet; `SendToGather`'s base test is also true where both ids are
    0, Art of Conquest's is not, and `FindResourceTarget` also asks `GetContinentAt` of the unit where Empire Earth's
    text asks the land mass of its tile, not shown the same).
  - a role: `EEComplexUnit::CanReachTile` and `EEIsAttackReachable` (`IsOnOtherContinent` and
    `IsOnOtherContinentThan` would come into the exe with Art of Conquest's space dock, turret and station by unit
    type, and the air branch's `CanGetTo` is false for a unit off the map, not shown unreached; `EEIsAttackReachable`
    also takes the Legionnaire's heal range by its unit type), `EEUCBuilding::EvaluateCondition` (the Capitol by unit
    type; no tool reads which buildings' behaviours ask `CalamityTargetStillValid`).
  - an override or a mark not settled: `EECanTargetClass` (the wider targetable test with an attacker is the
    ammunition test, which sections 22 and 24 of the plan leave to the module's bodies; the wider form has no body in
    the exe and no mark), `EEUnitClass::LaunchFromTurret` (the wider `LaunchShot` has no body in the exe; the narrower
    one is opened for override this wave, and which form the mark takes decides the caller).
  - the epoch's nodes: `EETechTreeEpoch::Load`, `Unload`, `LoadMedia`, `Unlock` (Art of Conquest's map by id against
    Empire Earth's list: the container is the class's layout, read by every function of the epoch at once, and the
    effect of the placeholder rows Empire Earth keeps and Art of Conquest's `Load` drops is not shown), `ResearchSelf`
    (the epoch's wider `Research`, whose texts differ by more: the node container, the `epoch_advanced` hook, the
    wider `Trigger`).
  - other: `EEEvent::Trigger` (the wider `RunEffect`, whose texts differ by `EEEventEffect::mRunOnLoad`, a member only
    Art of Conquest's record has); `EERandomMap`'s ctor (Empire Earth's text prints a debug line retail Empire Earth
    prints, a difference in a base game as `ESFilterDebugOutput`'s, and its zeroing of the map's moon and band members
    would set members retail Art of Conquest leaves unset); `EEFlatClumps`' ctor (the clumps' argument list changes
    for the whole family at once: `EEClumps`, `EELandClumps`, `EETreeClumps`, `EEIslandClumps` and their callers);
    `InitializeDefines` (the moons' and the space map's words would be read in a player's own base script, which
    retail Empire Earth refused as unknown, as for `CMUAdjustPositions`); `EECBUIListBox::SortLines` (the
    civilization builder's powers line: `IDS_SPECIAL_POWERS` is Art of Conquest's string, and with none in Empire
    Earth's table the sorter's test of an empty name is not shown to be the plain comparison); `EEE3DFarm::DrawPass2`
    (the farm's opacity, `Fn23CEE2`: asked through `unit_opacity`, the Art of Conquest build, which runs no handler,
    would draw its farms at 1.0); `TrackVisibleEdges` (an inline helper of `UpdateVisibleTerrain`, whose two texts
    are in two units: each needs its own copy).

### Eight pairs of the fourth pass (one5): three wider argument lists, the Just In Time flag, the tracer's end, a unit class's release

- **Code:** the wider argument lists of three ledger functions, in both games:
  `EECPCivilizationManager::GetTransportClass` (`include/ee/EECPCivilizationManager.h`; its callers in
  `AI Thread/EECPAttackGroup.cpp`), `EEPathManager::RequestUnitPath` (`include/ee/EEPathManager.h`; its callers
  `RequestPendingPaths` and `EEUnitClass::PathToGoal`, `Units/EEUnitClass.cpp`), `EEAreaEffectTemplate::IsWithin`
  (`include/ee/EEAreaEffectTemplate.h`; its caller `EEAEManager::HasEffect`); made one text:
  `EECPCivilizationManager::ChooseTransportClass` (Empire Earth.exe 0x46d0ef), `EEPathManager::FinishGraphPath`
  (0x4a2a4c), `EEAreaEffectTemplate::CoversUnit` (0x664b52), `EETechTreeNode::GetCost` (0x5be8b4),
  `EEE3DTracers::Step` (0x4f3d0a), `EEUnitClass`'s destructor (0x61d4fe) and `LevelGround` (0x61d80b; the first
  list's pair, beside the destructor in Art of Conquest's unit), `EEGetDockShipFacing`
  (`User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, 0x62d91e); Empire Earth's `EEPlayer::Reset` and
  `EEUnitClass` ctor set Art of Conquest's members; three facts of `tools/adopt_facts.py`. (`FindWonderSite`, a
  pair of this list, is made one text with `EECPBuildManager::CanBuildAt`'s argument list on the third list's
  branch; `EECCTimeWarp::Stop` and `EEMessage::ExecuteSelectionMessage` on the first list's: their entries.)
- **The original's behaviour:** Art of Conquest's `GetTransportClass` takes a space transport (inSpace), its
  `RequestUnitPath` a flag that skips the short search with 7 waypoints or more (inArg8), its `IsWithin` the unit
  whose continent it asks (inUnit); Empire Earth's have none of them. The first three functions differ only by those
  arguments and what they read on a space map; `GetCost` scales a rally-point class's cost by world values 90 / 93
  while the player's Just In Time Manufacturing flag (a civilization power) is on; Art of Conquest's tracer places
  its graphic effect's first linked effect at the path's end and tells its target's class that it was damaged; its
  unit class also releases the shell-hole, unused and blood-stain effects and the packed and remains classes, and
  its ground levelling lifts a space turret and an orbital space station by their heights; its
  `EEGetDockShipFacing` asks `EEGetDockShipPlacement(..., true, ...)`.
- **What we do:** each of the three ledger functions has Art of Conquest's argument list in both games: Empire
  Earth's body does not read the new arguments, and its callers that are still Empire Earth's text pass what Art of
  Conquest's own texts pass for none (false; false; NULL), each marked; the narrower declarations are gone. Seven
  of the eight are Art of Conquest's text in both games (`GetCost` keeps Empire Earth's hook tech_cost, asked after
  the Just In Time scaling); `EEGetDockShipFacing` is Empire Earth's text in both games. Their guards and Art of
  Conquest's copies are gone. Empire Earth's `EEPlayer::Reset` sets `mJITManufacturing` false and Empire Earth's
  `EEUnitClass` ctor sets `mShellHoleEffect`, `mEffect0D0`, `mBloodStainEffect`, `mPackedClass` and `mRemainsClass`
  to NULL (Empire Earth's texts left them unset); Art of Conquest's texts of both are unchanged.
- **Why Empire Earth's game is unchanged (checked before any game ran):**
  - the three argument lists: pure rewrites, by reading: Empire Earth's bodies read none of the new arguments, so
    every call does what it did. The override entry now meets Art of Conquest's argument list on each (the module
    refused all three for another argument list).
  - `FinishGraphPath`: a pure rewrite: the one difference is the call's new argument.
  - `ChooseTransportClass`: the medium and a data fact. No map a base game loads has a space tile (`tools/medium.py`),
    so `GetIsSpaceMap` is false: the airport count is Empire Earth's test, the space dock branch never runs and the
    airport branch is Empire Earth's statements; and no unit of Empire Earth's dbobjects has the space dock's unit
    type (`tools/adopt_facts.py`, 0 rows; Art of Conquest's: 1), so the computer player, which files a unit by its
    class's unit type, counts none and the third argument is false.
  - `CoversUnit`: a data fact already checked (`tools/adopt_facts.py`, `EEAEManager::CollectEffects`): every row of
    Empire Earth's dbareaeffect that makes a template has a radius above 0 (41 of 41), and the radius is written
    only by the ctor (1.0) and by `Init` from that row, so the radius test is true and the rest is Empire Earth's
    test (the wider `IsWithin` does not read the unit).
  - `GetCost`: a member only Art of Conquest's code writes: the search for the writes of `mJITManufacturing`
    outside `src/Art of Conquest` finds only the new line of Empire Earth's `Reset` (both player ctors call it), so
    the flag is false in a base game, and the added block, which runs only while it is on, never runs (the world
    values 90 and 93 are read only inside it).
  - `EEE3DTracers::Step`: a member only Art of Conquest's code sets and a data fact. Empire Earth's tracer ctor gives
    its effect no unit (0; Art of Conquest's, the override ledger's, gives the target); the effect's unit is
    otherwise written only by a load (the id saved from it, so none), by `EEEffect::ReplaceUnit` (only when it is the
    old unit) and by `Reinit` (particles only): so it is NULL and no class is told. And no tracer row of Empire
    Earth's dbgfxeffects names a first linked effect (`tools/adopt_facts.py`, 10 of 10: the index is -1 or a row that
    makes no effect, which `LoadTable` links to NULL; Art of Conquest's: 0 of 13), so no effect is placed.
  - `EEUnitClass`'s destructor: members only Art of Conquest's code writes: the search for the writes of the five
    members outside `src/Art of Conquest` finds only the new lines of Empire Earth's ctor, NULL, so the added
    releases release nothing.
  - `LevelGround`: a data fact (`tools/adopt_facts.py`): no unit of Empire Earth's table is of the space turret's
    or the orbital space station's unit type (0 rows; Art of Conquest's: 2), and a unit's class is the table's at
    its unit type, so the two lifts are never reached.
  - `EEGetDockShipFacing`: a pure rewrite, by reading: Art of Conquest's `EEGetDockShipPlacement` given true is Empire
    Earth's text statement for statement (the kind 1, `kAIPathWaterBody`, for the continent and area tests, the sea
    domain for the blocking units, the space search skipped), the same floats in the same order, so Art of Conquest's
    build answers as before; `EEGetDockShipPlacement` stays Art of Conquest's, for its space dock.
- **Not made one text, with what they need:**
  - needs-override (a base rule changed, or a mark the owner has not approved): `EEMovePassengers` (Art of Conquest
    passes the conversion flag to `LoadCargo`, and the fortress's `CargoAdded`, one text, then leaves the population
    count alone when a converted fortress takes its garrison); `EEUCProjectile::EvaluateCondition` (the wider
    targetable test given the projectile: its ammunition 0x3c test stays the dll's by sections 22 and 24; also
    `EEUGAttackUnit`'s other argument list and the flight time trigger, which Empire Earth registers too).
  - needs-hook: `EEUIFMainGame::GetTransportCommand` (`EECanConvert` has no body in the exe: the can_convert
    question of section 53; and the crusader and priest tests in place of the cast).
  - needs-number: `InitializeMapTypes` (the script word SpaceEpoch names the epoch 14: the epochs' words from the
    epoch chain, section 21).
  - module-class: `EEPathManager::FindBoundedPath` (`EEAIBPGModifierSpace`'s slots are Art of Conquest's sea step
    cost, another rule than Empire Earth's sea modifier: the space path modifier would be Art of Conquest's rule in
    the exe; a modifier registered by the module carries it).
  - forced (the owner's rule): `EERandomMap::InitializeValues` (three devices for three differences, and the terrain
    named Space; back to two texts in wave 4 by the same rule); `GETexture::Load` (three tests of the .tga format
    through the loader, and no tool reads every texture name the base game loads).
  - other: `EECPResourceManager::BuildSettlementFor`
    (`AreConnected` of two equal continent ids is false where the id's entry is NULL, Empire Earth's id test true:
    not shown for every unit; and `AreConnected`, `GetCitizenPassability` have no body in the exe); `EEPMLand::Step1`
    (`IsSwimming` and `HasSwimAnimation` have no body in the exe, and the fact over the units that move by the land
    model is not written); `EEUGUnloadTransport::EvaluateCondition` (Art of Conquest's text answers in range for a
    transport whose class is no `EEUCTransport`, where Empire Earth's calls through NULL: that no such unit is given
    an unload goal rests on its ten makers, not shown); `EEIslandClumps`' ctor (the clump family's argument list,
    which other lists of this pass give Art of Conquest's form, and Empire Earth's `mTeamGrowth`);
    `EETechTreeEpoch`'s `FindNode`, `LoadMediaOfKind`, `UpdateAvailability` and `Research` (an epoch's nodes as Art
    of Conquest's map in both games changes the class's member and every function of it, and the placeholder rows
    Empire Earth's vector keeps and the map drops are not shown to do nothing); `EESMCondition::GetPlayerValue` and
    `EESMEffect::SetPlayerAttribute` (a value kind or attribute of 61 or more: no tool reads the scenarios'
    conditions and effects).
- **Consequences:** none in play. A unit class and a player hold Art of Conquest's members at known values.

### An idle air group's paratrooper planes and the market's Shift hot keys in both games

- **Code:** `EECPASGAir::GoIdle` (`AI Thread/EECPASGAir.cpp`) with the fact `paratrooper_bombers`
  (`tools/data_facts.py`); `EEUIFMGMainGroup::ShowCommandButton` (`User Interface Thread/EEUIFMGMainGroup.cpp`).
- **The original's behaviour:** Art of Conquest's air sub group, going idle, sends its paratrooper planes off the map
  (the unit action SendParatrooperPlaneOffMap) and drops them from the group; a command button of the market (the main group's mode 4, set by Art
  of Conquest's `SetUnit`) also gets its hot key with Shift; the two verifications of an unknown behaviour or
  formation push the source lines 415 and 462. Empire Earth has none of these, and pushes 441 and 488.
- **What we do:** the two are Art of Conquest's texts in both games. `GoIdle` asks the class's paratrooper bomber
  flag (`mIsParatrooperBomber`, the unit set 0x96, which the base texts already ask: the entry "A space fighter's
  family and the paratrooper flag in both games") where Art of Conquest named the paratrooper plane's unit type: a
  field that answers, so no role (as `EECPASGUAirBomber::Retarget` on the branch w6/data2, with the same fact). The verification lines keep each game's number (`EE_AOC_VALUE(441, 415)` and `EE_AOC_VALUE(488, 462)`).
  Art of Conquest's `AI Thread/EECPASGAir.cpp` and `Data Pre-Loading Thread/EEMusicObject.cpp` had nothing else
  and are gone (the music's Space comes from the mod: Art of Conquest adds it with `ee.epochs.add` after Nano, and an
  epoch a mod adds has the music of the epoch it was made from, `EEMusicObject::GetRandom`: the song keeps Empire
  Earth's text, its 14 flags); its `ShowCommandButton` copy is gone from its `EEUIFMGMainGroup.cpp`.
- **Why Empire Earth is unchanged:** `GoIdle`: the flag is false on every class of a base game (Empire Earth's
  `CreateUnitClasses` sets it from the unit set 0x96, which Empire Earth's table does not have: `tools/data_facts.py`,
  `no_flag_sets`), so every plane of a base game takes the other branch, Empire Earth's statements; in Art of
  Conquest's build the flag is the unit set 0x96, which in its table holds the paratrooper plane's unit type and
  nothing else (`tools/data_facts.py`, `paratrooper_bombers`), so it answers as its unit type test on every class.
  `RemoveUnits` of the empty list runs no loop and refreshes nothing (its only body,
  `EECPAttackSubGroup::RemoveUnits`): a pure rewrite. The song: by reading. `mInEpoch` holds `gEpochCount` entries: 14
  in Empire Earth's build, its starting value and its tech tree's epochs alike (`EETechTree` sets it from the tree),
  so the space epoch's index 14 is not in it whenever a song is made; 15 in Art of Conquest's, whose text set the
  space flag at once. `ShowCommandButton`: by reading. Its only caller, `ShowCommands`, calls it in the modes 1 and 3
  alone in Empire Earth's text, and `mMode` is written 0 or 3 by Empire Earth's `SetUnit` alone (the search for its
  writes outside `src/Art of Conquest`), so the Shift hot keys after `GetMode() != 4` never run; the verification
  lines are Empire Earth's numbers in its build.
- **Not made one text, with what they need (35 pairs of the list):**
  - a base rule changed (the override ledger): `EECPUGatherMilitaryUnitsCount::CountUnit` (as `CountRequest`: Art of
    Conquest's text leaves the naval and space buildings out of the army count, and Empire Earth's two aircraft
    carriers, naval buildings that move, would stop counting); `EECPMayDraft` (the same carriers would no longer be
    drafted); `EEUnitClass::SharesResearch` (Art of Conquest's male and female citizens share research, and both are
    Empire Earth's units too); `EEFindNearbyTarget` (the ammunition 0x3c test, which sections 22 and 24 of the plan
    leave in the module's bodies).
  - a callee only Art of Conquest's build has (section 51: the caller's override): `EECPBuildManager::FindSite`
    (`FindSpaceSite`, with four more site kinds by unit type and the farm branch by the class asked);
    `EECPResourceManager::GetUnfinishedFarms` and `EEGhostUnit::Create` (`EEGetFarmType`, which reads the robotic
    farm upgrade's node, not in Empire Earth's tech tree; the ghost also lays a robotic farm's pieces as wall
    pieces); `EEPhysicsModel::Move` (`IsSwimming`).
  - a number no table of either game holds: `EECPCivilizationManager::SetNextEpochAdvanceTime` (the catch-up quarter
    from 3 epochs behind); `EEComputerPlayer::ChooseCivilization` (each premade civilization's epochs and map
    condition: Art of Conquest's text names Japan and Korea); `EEPMBuilding::Step2` (the collapsing building's tilt
    per step, +0.07 against -0.03); `EEPlayer::UnitPlaced` and `CanProduce` (the teleporter's limit, max_per_player:
    sections 38 and 39 rule it a number, not a role; `UnitPlaced` also pulses Exploration's sight, the civ power's
    `unit_placed` handler); `EEUIEPCECampaign2::ProcessEvent`, `EEUIEPCECampaign4::ProcessEvent` and
    `EEUIEPCEFormOpen::ProcessEvent` (the campaigns of the campaign form, with their descriptions, first scenarios
    and buttons, as data); `EEUCMissile::EvaluateCondition` (the missile's lifetime, 300 s in Art of Conquest's
    `Update`: without one a base missile's `mCloaked` is 0 and the hit-unit trigger would fire with no target);
    `EEUGAttackGround::Step` (the reload variation, Art of Conquest's world value 87, which Empire Earth's world
    table lacks, drawn in `StartReloadTimer`, Art of Conquest's text); `EEUGCastCalamity::GetTargetLocation` (whether a
    calamity lands on its caster: 0x77c, and Art of Conquest's 0x1b6c); `EEUnitClass::UnloadMedia` (the airport's
    rally-flag effects as data: Empire Earth's effects table has no record 245, so `Get` gives NULL; as
    `LoadMedia`); `EEGetPlayerClassGraphic` (the class whose model a foundation shows: the Robotic Farm's is the Space
    Fallow Farm's); `EEIsInWorkReach` (a building's work reach: the Robotic Farm's 2.0).
  - other: `EEAIContinentManager::RepairPathArea` and `CreateContinentGrid` (the owner's ruling that a base game may
    write members no base text reads, as `EEPlayer::RecountPopulation`: the surface region id and its counter of
    every re-filed land tile, each continent's neighbour list); the `EECPCivilizationManager` ctor (its three keys
    more are walked by `CheckBuildingCounts`, which reads `gUnitClassTable` at the key unbounded, and 0x302 is past
    Empire Earth's 768 entries: that read bounded by `gUnitClassTableSize` first; the Priest Tower's 12 and 16 are
    numbers written in the code); `EECCEarthquake::Update` (a scenario's location calamity has no caster,
    `CreateLocationCalamity` with -1 in `EESMEffect`, and Art of Conquest's text reads the caster's tile); the
    `EEUnitClass` ctor (Empire Earth's `mPopLimitBonus`, set on 54 units of its table, which Art of Conquest's record
    and text lack, and the space transport boarders' kind flag on Empire Earth's boarders: several devices);
    `EESMObject::IsNearUnit` and `FindPlacement` (Art of Conquest reads the line of sight through `mComplexUnit`,
    NULL for a plain unit, `EEUnit::Init` of a tile, which a scenario object may hold: not shown by reading);
    `EEComplexUnit::ReplaceResearch` (a scenario's unit conversion, `ConvertEventUnits` through
    `EEReplaceQueuedTechnology`, may replace a unit's research by a hero's in a base game, which Art of Conquest's
    text counts as a hero in production); `EEParseCommandLine` (a base exe given -balancer would start no client and
    open no main menu: a front-end change for the owner); `EEGamePreferences::Save` (Art of Conquest's "Display
    Battlefield Ambients" key in a base game's config.ini: a setting read before the mods start, as `Load`);
    `EEAQuickSaveLoad::SaveToFile` (the quick save's folder, data\Scenarios against the startup folder: the
    owner's call, with `Virtual4`); `ESShowVerification` (a breakpoint before the abort: a failed verification
    raises an exception where a base exe aborted; the owner's call); the `EEUIFScenarioEditor` ctor (the scenario
    editor's layout: out of scope).
- **Consequences:** none in a base game. Under the Art of Conquest mod an idle air group sends its paratrooper
  planes off the map only once their class has the flag: Empire Earth's `CreateUnitClasses` still sets it false (as
  for every other base text that asks it); the action it starts must be one the mod registers. Art of
  Conquest's `ShowCommands`, which its module brings,
  now calls the exe's `ShowCommandButton`, Art of Conquest's text.

### A paratrooper bomber's drop, a space transport's berth, every air traffic control and the teleporter count

- **Code:** `EECPASGUAirBomber::Retarget` (`AI Thread/EECPASGUAirBomber.cpp`), `EEComputerPlayer::SendToNearestBase`
  (`AI Thread/EEComputerPlayer.cpp`), `EEPlayer::UnitsSwapped` and `RecountHeroesAndTeleporters`
  (`Player/EEPlayer.cpp`); the facts `paratrooper_bombers` (`tools/data_facts.py`) and
  `EEPlayer::RecountHeroesAndTeleporters` (`tools/adopt_facts.py`).
- **The original's behaviour:** Art of Conquest's bomber entry sends its paratrooper plane (its unit type) to drop
  its cargo on a land target with an unload goal, where every other bomber retargets; its computer player sends an
  empty space transport to the berth of its nearest space dock, as a naval transport to a dock; its player replaces
  swapped units in four air traffic controls (Empire Earth: two, the length of each game's `mAirTraffic`) and also
  recounts its teleporters (`mNumTeleporters`, by their unit type) with its heroes. Empire Earth's texts have none
  of these.
- **What we do:** `Retarget`, `SendToNearestBase` and `RecountHeroesAndTeleporters` are Art of Conquest's text in
  both games; `Retarget` asks the class's paratrooper bomber flag (`mIsParatrooperBomber`, the unit set 0x96, which
  the base texts already ask: the entry "A space fighter's family and the paratrooper flag in both games") where Art
  of Conquest named the paratrooper plane's unit type: a field that answers, so no role. `UnitsSwapped` is Empire
  Earth's text with the loop over every control the array holds (its length, as `kIconCount` is the cells table's),
  in place of the original's 2 (Art of Conquest's 4). Four pairs are one text; Art of Conquest's unit
  `AI Thread/EECPASGUAirBomber.cpp` had nothing else and is gone, its copies of the other three with it.
- **Why Empire Earth's game is unchanged:** `Retarget`: the flag is false on every class of a base game (Empire
  Earth's `CreateUnitClasses` sets it from the unit set 0x96, which Empire Earth's table does not have:
  `tools/data_facts.py`, `no_flag_sets`), so the bomber branch, Empire Earth's text, always runs. In Art of Conquest's
  build the flag is the unit set 0x96, which in its table holds the paratrooper plane's unit type and nothing else
  (`tools/data_facts.py`, `paratrooper_bombers`), so the flag answers as its unit type test on every class.
  `SendToNearestBase`: the medium's data fact (`tools/medium.py`): no unit of Empire Earth's dbobjects is of a space
  category, the space transport among them, so the new branch is never taken. `UnitsSwapped`: a pure rewrite: the
  array's length is 2 in Empire Earth's build and 4 in Art of Conquest's (`EE_AOC_VALUE(2, 4)` in `ee/EEPlayer.h`,
  which stays), the bounds each original wrote. `RecountHeroesAndTeleporters`: a data fact (`tools/adopt_facts.py`: no
  unit of Empire Earth's dbobjects is of the teleporter's unit type) and a member only Art of Conquest's code reads:
  `mNumTeleporters` is written in Empire Earth's texts only by `Reset`, to the same 0 this sets, and read by none, so
  it keeps its value.
- **Consequences:** none in a base game. Under the Art of Conquest mod a paratrooper plane drops its cargo only once
  its class has the flag: Empire Earth's `CreateUnitClasses` still sets it false (as for every other base text that
  asks it); its space transports berth at its space docks, and its teleporters are counted for its own texts.
- **Left as two texts, with what they need** (the rest of this pass): `EEAIContinentManager::BuildRegions` (other:
  the owner's ruling that a base game may write members no base text reads, as `RecountPopulation`; else an
  override: `NumberContinentChains` is Art of Conquest's alone); `EECPUGatherMilitaryUnitsCount::CountRequest` and
  `CountUnits` (needs-override: Art of Conquest also leaves Empire Earth's two aircraft carriers out of the army
  count, so a role's rules would differ on Empire Earth's own units, which `tools/unit_roles.py` refuses: a base rule
  changed); `EECPCivilizationManager::AdjustUnitCount` (needs-constant: the space turret's key, 0x302, indexes the
  class table past Empire Earth's 768 in `CheckBuildingCounts`); `EECPExplorationManager::Update` (needs-override:
  a retired explorer circles when its category is airplane or planet spaceship, in Empire Earth when it is any air
  unit, its helicopters too: a base rule changed; its space explorers ask `kTechSpaceDock` of the tree before the
  map's space test); `EECPPersonnel::KillUnitsForMilitary` (needs-number: one place short of the limit, a value no
  table holds); `EEComputerPlayer::Init` (other: the owner's ruling above, for seven members only Art of Conquest's
  code reads, and the favourite space unit type 730, a value no table holds);
  `EECampaignFormManager::GetBuiltInCampaign` and the campaign form's `EEUIEPCECampaign1`, `EEUIEPCECampaign3` and
  `EEUIEPCEMouseOver` events (needs-number: the built-in campaigns, their checksums, descriptions and first
  scenarios, as a list no table holds); `EETerrainTypeTable::LoadDamageTables` (needs-number: the world entry 0x59,
  which Empire Earth's table of 84 entries has not); `EEGamePreferences::Load` (other: the battlefield ambients key
  is a mod's own setting, read before any mod starts); `EEInitializeDatabase` (needs-constant: about 55 assertion
  lines); `EEPhysics::GetOutOfSynchChecksum` (needs-constant: the assertion's line, 519 against 544; its four
  controls could then be a loop over the array's length); `ParseLine` (needs-number: the TerrainRegion bounds'
  form, and the moon defines of Art of Conquest's generator alone); `EEAQuickSaveLoad::Virtual4` (other: the
  owner's ruling on the quick save's folder); `EEEvent::RunEffect` (needs-number: the effect's `mRunOnLoad`, a field
  Empire Earth's dbeffects has not, and the wider argument list); `EESMObject::IsNearTile` (other: Art of Conquest
  reads the line of sight of `mComplexUnit`, which is NULL for a unit without a complex part, where Empire Earth
  reads the unit's own stat); `EETechTreeNode::Load` (needs-number: the record's `mResearchedWithEpoch`, a field of
  Art of Conquest's record alone; the mod gives its word through `EEModGetHasNoEpoch`); `EEGhostUnit::FillSquare`
  (needs-override: `FillDockSquare` is Art of Conquest's alone; its units are the role `orbits_planet`'s);
  `EEUCMissile::LaunchProjectile` and `Update` (needs-number: a missile's lifetime, 300 s in Art of Conquest, a
  value no table holds); `EEUGAttackUnit::SetTarget` (needs-constant: the assertion lines; the wider targetable
  test holds the 0x3c hack); `EEUnitClass::ReplantFarm` (needs-number: the farm a player replants, from a
  technology Empire Earth's tree has not); `GetNumGoalQueues` (needs-number: the airport's 5 and the navy yard's 3,
  units of both games, a value no table holds); `LoadMedia` (needs-number: the paratrooper rally flag, a graphic
  effect record Empire Earth's table has not, loaded with no test); `UpdateCloakDetection` (needs-override: the
  cloak along the part chain and the camouflage radius, Art of Conquest's civilization power);
  `EEUUTargetSearch::Score` (needs-override: `IsOnOtherContinentThan` is Art of Conquest's alone; the anti-missile
  battery's score is a role); `EEFindTargetNear` (needs-override: the ammunition 0x3c test, the hack that stays out
  of base code, and a building priest that searches with no attack); `EEUIFMGMainGroup::SetUnit` (needs-override:
  `EEAddCloakEffect` is Art of Conquest's alone); `ESFilterDebugOutput` and `FSFileSpec::Create` (other: the
  owner's ruling on a front-end change of the base exe, FIXES.md or two texts). `EECPBuildManager::Restore` was one
  text already (the entry "The continents' categories are numbered as in Art of Conquest").
- **Off switch:** none.

### Three hooks more: can_afford, can_convert and unit_action_changing, with Metallurgy and Adaptation's conversions in the module

- **Code:** the three events (`include/ee/EEModEvents.h`, `src/Empire Earth/Mods/EEModEvents.cpp`, their entries
  under `## Hooks`); a script handler's arguments may be a number or a yes / no (`EEModScriptCall`,
  `Mods/EEModDatabase.h`, `Mods/EEModScript.cpp`), and `payment`'s script handler is given the unit class and the
  scale too; `tech_cost`'s rule for a handler that is not the simulation's is `can_afford`'s and `can_convert`'s too
  (`EEModIsAskedBySimulationToo`, `Mods/EEModScript.cpp`, `Mods/EEModProperties.cpp`); the places:
  `EEPlayer::CanAffordSingleResource` and `CanAffordScaled` (`Player/EEPlayer.cpp`), `EEUCBasicPriest::CanConvert`
  (`Units/EEUCBasicPriest.cpp`), `EEComplexUnit::StartAction` and `AIStep` (`Units/EEComplexUnit.cpp`), each Empire
  Earth's text; `tools/mod_events.py` takes an event announced in more than one function when its entry names each;
  the Art of Conquest module's handlers (`src/Art of Conquest/Mod/EEAoCCivPowers.cpp`).
- **The original's behaviour:** nothing outside the game answers what a player can afford or whom a priest may
  convert, or hears of a unit's action before it changes.
- **What we do:** the owner's ruling of 2026-11-23 (the design's section 53): `can_afford` (a question: the player,
  the node, the unit class, the scale, the count and the test's answer) at the end of both tests of what a player
  can afford, with which of the two it is; `can_convert` (a question: the priest, the target and the answer) before
  `CanConvert`'s last return; `unit_action_changing` (a notification of the simulation: the unit, its action and the
  new one) before the command is replaced, in `StartAction` past a dying unit's refusal and in `AIStep` where the
  evaluated action replaces it directly. The payment's shape: the cost in each resource is `tech_cost`'s (asked in
  `GetCost`, which the tests and the payment both call); whether other resources pay it is `can_afford`'s where the
  game checks and `payment`'s where it pays, given the same player, node, unit class and scale; `Pay` chooses how it
  pays by the single resource's test, which asks `can_afford`, so a check and its payment cannot disagree. The
  module answers them with Art of Conquest's texts:
  - Metallurgy at `can_afford`: Art of Conquest's `CanAffordSingleResource` (0x5652a0) and `CanAffordScaled`
    (0x56542e) are Empire Earth's with one block more, taken only where the test so far failed at gold or iron:
    gold and iron together against both costs. So they answer yes wherever Empire Earth's do (by reading), and the
    handler keeps a yes, and answers a no for a player with the power with Art of Conquest's text of the test asked.
  - Metallurgy at `payment`: Art of Conquest's `Pay` (0x56b09e) takes gold and iron together at two places: a cost
    in gold or iron alone that is more than that stock, when both together are enough; and, where the single
    resource does not pay, when only gold and iron are short and both together pay their two costs (with the other
    resources). There the handler takes the payment as that text does, lowers the required statistic where the text
    does, and answers no; every other payment is the game's.
  - Adaptation at `can_convert`: Art of Conquest's `EECanConvert` (0x60da86) with the power lets a priest that is no
    crusader and no priest building convert a town center of full resistance, and from the Copper epoch a town
    center or a settlement although the priest does not convert buildings. Where Empire Earth's text asks the hook
    (past its first tests, with this priest's class), Art of Conquest's answers yes wherever it does (by reading: its
    other tests are Empire Earth's, or a priest building's, or the power's); the handler keeps a yes, and answers a
    no with the lines of Art of Conquest's text that the power reaches, the shield's flag with them. (Since the entry
    "Civilization powers on offer and given under the mod": `CanConvert` is marked and the module carries Art of
    Conquest's text of it; this handler is gone.)
- **Why the base game does what it did (a pure rewrite, section 41 (c)):** with no handler each list is empty and
  each place adds a test of it and nothing else: no statement, call, draw or write before or after it; the tests'
  and `CanConvert`'s answers are the variables they returned, unchanged; `StartAction`'s and `AIStep`'s test stands
  before the command is set, which it does not read. A script's arguments are made only when a list holds a
  handler; a whole number (an id: an unsigned long cast to long as before, then held in a double, exact below 2 to
  the 53rd) is pushed as the integer it was. The Art of Conquest build compiles its own texts of the six functions,
  unchanged, and the mod layer, which computes nothing of its game without a handler.
- **Not made one text, with what they need:** `EEPlayer::CanAffordSingleResource`, `CanAffordScaled`
  (Metallurgy), `EEUCBasicPriest::CanConvert` (Adaptation), `EEComplexUnit::StartAction`, `AIStep` (Camouflage's
  `UpdateCamouflage`, before the action changes): with the hook each differs only by the power's lines, which the
  module now brings; but the Art of Conquest build runs no mod, so its copies keep the powers in its own text, and
  one text would take them out of the build that is compared with retail Art of Conquest. Each is one text when the
  two-game switch is stripped (Empire Earth's text with its hook). `EECanPriestConvert` besides: Art of Conquest's
  priest building is no `EEUCBasicPriest` (the role priest takes its category), so Empire Earth's `static_cast` and
  the class's slot cannot be asked of it: a dynamic cast with a fact that every base priest class is one, or the
  function through the ledger. `EEPlayer::Pay` (not one of the ten): Art of Conquest's text takes nothing of a cost
  the player cannot pay, at both places, where Empire Earth's takes it all (a base rule changed, with or without the
  power), so with the mod on Empire Earth's exe the payment is Empire Earth's but for Metallurgy's; it needs the
  ledger. `PayImprovement` needs none: it is one text, Art of Conquest's (the entry "The fourth pass (one2)").
  Camouflage's handler at `unit_action_changing` is not written: `UpdateCamouflage` is Art of Conquest's alone,
  also called from its `CopyFrom`, where no event is, and its other places are in ledger functions.
- **Consequences:** none without a mod that listens. With the Art of Conquest mod on, none yet in play: no player has
  a power until the civilizations offer them (`EECivilizationManager::Load`, a ledger function). Not run: no game has
  loaded the module with these handlers.
- **Off switch:** no running mod with a handler of the events.

### The effects from a unit to a unit are registered classes

- **Code:** `EEEffectManager::CreateEffectBetweenUnits` (`Graphics Thread/EEEffectManager.cpp`, EXE 0x505e21, one
  text in both games before and after); its registry `gBetweenUnitsEffectClasses`
  (`include/ee/EEEffectManager.h`); `EERegisterEffectClasses`.
- **The original's behaviour:** the function's switch on the graphic effect's kind makes the effect from the one
  unit to the other: the smoke muzzle blast, the tracers, the linear projectile and the tracer beam when both units
  have their complex unit, the winter breath when the first has, the shells always; without the units a kind needs
  it returns 10, and 10 for a kind not in the switch.
- **What we do:** as "The effects are registered classes" did for the manager's other four ways to make an effect:
  each of the six cases became a function of the same body (the same class and arguments, the same test giving 10),
  registered for the case's kind in `EERegisterEffectClasses`; the switch asks the registry, and a kind with no
  function gives 10 as the switch's default. It is the one place left where the game made the tracer beam (kind
  0x40) by a switch: a mod's native module that adds to the beam's saved record registers its class for the kind in
  the three registries that make it (this one, `gPointEffectClasses`, `gSavedEffectClasses`), so that every beam of
  a game with the mod is of the class that writes and reads the record. The Art of Conquest mod's module does
  (`src/Art of Conquest/Mod/EEAoCSaveLayout.cpp`, `EEAoCRegisterSaveLayout`, which `EEModMain` does NOT call yet: see
  the Consequences): it registers Art of Conquest's save layout (0.250) and its
  classes for the impact, the blood impact, the muzzle flash, the damaged effect and the tracer beam, each the
  game's class with Art of Conquest's `Load` and `Save` (the game's record, then Art of Conquest's member: the tag
  index from 0.245, the finished flag from 0.249, the weapon tag point from 0.250). The pairs `EEE2DImpact::Load` and
  `Save`, `EEEDamagedEffect::Load` and `Save`, `EEE3DTracerBeam::Load` and `Save` stay two texts until the switch
  is stripped: Empire Earth's is the game's record, Art of Conquest's build keeps its own.
- **Why the base game does the same (a pure rewrite, by reading):** the six functions hold the six cases' lines;
  the game's own kinds are registered before a game exists (`EEModDatabase::Start`), and no other registration is
  made without a mod, so `Find` gives each of the six kinds its case's function and no other kind any. The effect
  made, the result and the calls after the switch are the same. No saved byte changes: the classes made are the
  game's own, with their own `Save`. Art of Conquest's build compiles the same text and registers nothing in this
  registry.
- **Consequences:** none without a mod that registers a class here. With the Art of Conquest mod, a saved game holds
  Art of Conquest's record of these five effects and the game's own record of every class the game makes by no kind
  (the player, the computer player and its managers, the complex unit, the attack goal, the physics, the world
  helper, the tech tree): 17 of Art of Conquest's `Load` and `Save` texts wait for marked overrides, so such a save
  would be read back by the game with the mod alone, and would not be retail Art of Conquest's 0.250 layout; once the
  17 are carried the same header (0.250, the mod's name) would mean another layout, with nothing in the file to tell
  the two apart. So the registration is held: `EEModMain` does not call `EEAoCRegisterSaveLayout` until the 17 are
  carried, and until then a game with the mod saves the game's own layout (0.231) with its mods block.
- **Off switch:** no running mod with a class registered for one of the kinds.

### Art of Conquest's own classes in its module

- **Code:** the registries `gPhysicsModelClasses` (`include/ee/EEUnit.h`, in `Physics Thread/EEPhysicsModel.cpp`) and
  `gCalamityClasses` (`include/ee/EECalamityManager.h`, defined in `Calamities/EECalamityManager.cpp`), asked by
  `EEInitPhysicsModels` (Empire Earth.exe 0x547f3d) and `EECalamityManager::LoadCalamityClasses` (0x4a8b09);
  `gPhysicsModels` twelve in both games (`include/ee/EEUnit.h`, `include/ee/EEUCLandPriest.h`, `EEFreePhysicsModels`);
  declared in both games (each line's `EE_AOC_ONLY` gone): the calamity enums 23 to 26
  (`include/ee/EECalamityManager.h`), `kASGUKindSpace` and `kASGUKindSpaceCarrier`
  (`include/ee/EECPAttackSubGroupUnit.h`), `EEAEManager::Remove` (`include/ee/EEAreaEffect.h`), `AddGroundQuad`
  (`include/ee/EEEffect.h`). `EE_DATA` on `gAEManager`, `gEffect2DModel`, `gU4E8DF4`, `gAmbientEffectsEnabled`,
  `gDrawBlood`, `gFreeCamera` and, in Art of Conquest's `EEPMSpaceship.cpp`, `gCollisionPeriod` (the entry "A variable
  of the game a native mod uses is marked EE_DATA"). Art of Conquest's tree: its `EEUnitClass.cpp` takes the inline
  ctors of its own unit classes and of `EEUCBuilding` and `EEUCTransport` from a header its module includes too
  (`src/Art of Conquest/Mod/ee/EEAoCUnitClassCtors.h`, the same texts); its `EEEffectManager.cpp` registers its
  effects from its static initialiser only in its own build (`EE_MOD_NATIVE`); its `EEEffect.cpp` reads
  `sEffectGroundBatch` through `EE_DATA`. The module: `src/Art of Conquest/Mod/EEAoCClasses.cpp` and `Classes/`;
  `tools/build.py` and `tools/override_texts.py` (a function the module's own units call that only the tree has comes
  from the tree, as a marked function's callee does).
- **The original's behaviour:** Empire Earth makes eleven physics models and the calamity classes of its switch; Art
  of Conquest's build makes a twelfth model (the spaceship's) and nine calamity classes more (enums 18 to 26), with
  its own unit classes, effects, sub group entries and unit trigger names.
- **What we do:** the two registries are of the kind of `gUnitCategoryClasses` (the entry "A mod's module makes the
  unit class of a category" above): the game registers nothing in them; the place that asks makes the game's own where
  no running mod registered (the switch; the eleven models), and a mod's function in place of the game's own where one
  did (a model of a slot the game fills replaces it: the game's is deleted first). The Art of Conquest module compiles
  Art of Conquest's own units whole from where they are (one unit of the module for each, `Classes/`) and registers,
  from its `EEModMain`: the unit classes of categories 30 to 33 (building priest, spaceship, space building, space
  transport) in `gUnitCategoryClasses`; the spaceship model in slot 11; six of its nine calamity classes (special
  attack, drop object, cloaking, meteor storm, line of sight, special location); its six effects in the effect
  registries (Art of Conquest's own make functions, compiled from its `EEEffectManager.cpp`); the two space entries of
  the attack sub groups; its nine unit trigger names in `gUnitTriggerNames` (the names `EEUnitTrigger::RegisterAll`
  adds after the game's own). The registration lines are the module's (the kinds Art of Conquest's build registers or
  switches on; the sub group entries' two make functions and the trigger names repeat its `EECPAttackGroup.cpp`'s and
  `EEUnitAction.cpp`'s, whose units are its copies of the game's and cannot come whole). The registrations count in
  the mods' checksum by registry and kind (`EEClassRegistry::AddModToChecksum`), the module itself by its mod's id and
  version.
- **Why a base game does the same:** a pure rewrite, by reading. Nothing registers in the two registries without a mod
  (no unit of the game calls their `Register`), so `Find` gives nothing: `EEInitPhysicsModels` makes the same eleven
  models, `LoadCalamityClasses` the same classes. The twelfth slot of `gPhysicsModels` is NULL with no mod (nothing of
  Empire Earth passes or reads it; `EEFreePhysicsModels` deletes only a non-NULL slot). The enums and declarations
  change no code (nothing of Empire Earth names them); `EE_DATA` is nothing in the game's own units. Art of Conquest's
  build: the ctors are the same texts in a header, its static initialiser unchanged, `EE_DATA` nothing in its units.
- **Not in the module, with what each needs:** its airplane, its flying animal, `EEUCLandable` and the planet
  spaceship (category 34): Art of Conquest's `ee/EEUCAirplane.h` replaces the exe's class of that name whole (the
  entry above), and the landable indexes a player's air traffic controls by a class's air traffic kind (four in Art of
  Conquest; in this branch the exe's `EEPlayer` holds two, and the exe's texts of `EEPlayer::Reset`, `Load`, `Save`,
  `RepairPointers` and `UnitsSwapped` make and keep two). Its spaceship, space transport and space fighter sub groups:
  `EECPASGSpaceship`, which the other two derive from, has its texts in Art of Conquest's copies of the game's units
  (`EECPASGSea.cpp`, `EECPASGSeaTransport.cpp`). Its mind control and logic bomb calamities: they call Art of
  Conquest's two-argument `EEComplexUnit::SetDisabled`, whose text the module refuses while `EEPlayer`'s air traffic
  controls differ (with it declared in both games the module's link did not find it). Its conscription: it calls Art
  of Conquest's `EEPlayUnitEffect`, whose text calls `EEPlayer::Research` of another argument list. The classes the
  module makes inherit the exe's texts of `EEUnitClass` (ctor, dtor, `LoadMedia`, `UnloadMedia`), `EECalamityClass`
  and the other bases where Art of Conquest's differ (the entry above): what that changes against retail Art of
  Conquest is for a game with the mod to show.
- **Consequences:** none with no mod.
- **Off switch:** no running mod that registers a physics model or a calamity class.

### The epochs' table is one in both games

- **Code:** `EETechTreeEpoch::ResearchNode()` and `ResearchNode(EEComplexUnit*)` (`include/ee/EEPlayer.h`; `Tech
  Tree/EETechTreeEpoch.cpp`, Empire Earth's the wider one, Art of Conquest's the narrower one);
  `tools/game_layouts.py` (`DIFFERING`).
- **The original's behaviour:** Empire Earth's epoch gives the narrower slot a body (Empire Earth.exe 0x5bdd7e), Art
  of Conquest's the wider one (0x5ce862); each game's epoch took the other slot's body from `EETechTreeNode`, which
  asks the other slot: Empire Earth's wider body `this->ResearchNode()`, Art of Conquest's narrower one
  `this->ResearchNode(NULL)` (both bodies a DEVIATION already, the node's entry above).
- **What we do:** both games' epochs give both slots a body; the one a game's original lacked asks the other slot as
  the node's body did. The epoch's table is the same in both builds, slot for slot and class for class, so
  `tools/game_layouts.py` finds `EETechTreeEpoch` differing in `mNodes` alone (Empire Earth's vector of nodes, Art of
  Conquest's map of pointers), and the Art of Conquest module no longer refuses every text that touches an epoch: only
  one that names `mNodes`, or one whose callee has another text (`tools/override_texts.py`). `EETechTreeNode`'s
  `using` line in the class is gone (the class declares both).
- **Why neither game changes:** a pure rewrite, by reading. A call through the slot the epoch did not override ran
  the node's body, one virtual call of the other slot on the same object; it now runs the epoch's body, the same
  call. No class derives from `EETechTreeEpoch` (a search of both trees). The base game's callers through the wider
  slot (`ResearchEventTechnology`'s `ResearchNode(NULL)`, `EETechTree::ApplySavedResearch`'s) reach
  `EETechTreeEpoch::ResearchNode()` as before. Art of Conquest's build: its callers through the narrower slot reach
  its wider body with NULL, as before.
- **Consequences:** none with no mod. With a mod that overrides `EETechTreeNode::ResearchNode(EEComplexUnit*)` (a
  marked function), an epoch researched through that slot runs the epoch's own body, not the override (as Art of
  Conquest's epoch has its own body). The module's refusals for the class move to what still differs: `mNodes`, and
  `EETechTreeEpoch::Get`, whose two texts read the two storages (every text that asks the tree for a node by id
  reaches it through `EETechTree::Get`, inline): Empire Earth's vector keeps a node at each id's place, an empty one
  where the table skips an id, and `Get` returns it where Art of Conquest's map has none. One storage in both games
  would rewrite Empire Earth's epoch texts (the nodes newed and owned, copied by the tree's `operator=`, empty places
  gone), not a structure-only change: not made.
- **Off switch:** none.

### A player's air traffic controls: four in both games

- **Code:** `EEPlayer::mAirTraffic` (`include/ee/EEPlayer.h`); `tools/game_layouts.py` (`LEFT_OUT`, `DIFFERING`); a
  fact of `tools/adopt_facts.py`.
- **The original's behaviour:** Empire Earth's player holds two air traffic controls, Art of Conquest's four (a
  class's `mAirTrafficType` less one is the control it uses).
- **What we do:** four in both games, Art of Conquest's count (a structure-only difference, kept by the owner's rule
  "keep structure, note the deviation"). Empire Earth's texts are unchanged: `Reset` makes the first two, the dtor
  frees them, `Load`, `Save`, `RepairPointers`, `UnitsSwapped` and the physics' checksum and dump take two; the other
  two are left unset, never read. `EEPlayer` is no longer left out by `tools/game_switch.py layouts` (its layout is
  the same in both builds), so the Art of Conquest module may carry texts that name the controls.
- **Why a base game does the same:** every use of the member outside `src/Art of Conquest` (a search) is one of
  those loops of two or an index by a class's `mAirTrafficType` less one (`EEComplexUnit`'s airport, `EEUnitClass`'s
  production); a data fact, `tools/adopt_facts.py` over Empire Earth's dbobjects: every row's `mAirTrafficType` is 0
  to 2 (724 of 724), so no index reaches the two more. Nothing copies a player's bytes, takes its size or saves the
  array (each control saves itself). Art of Conquest's build is unchanged (it had four).
- **Consequences:** none in a base game's play; a player is 16 bytes larger. Under the Art of Conquest mod, the
  base texts still make two controls (`Reset`'s loop and the others: Art of Conquest's types 3 and 4 then find an
  unset control, as they read past the array before): the count is a number the mod needs (from the classes' types,
  or Art of Conquest's texts of those functions), not yet done.
- **Off switch:** none.

### More of Art of Conquest's declarations in both games, for its marked texts

- **Code:** declared in both games (each line's `EE_AOC_ONLY` gone): `EEGetFarmType` (`include/ee/EEWheel.h`),
  `EEAIFindUpgradableUnit` (`include/ee/EEArtificialIntelligence.h`), `EECPUnitSelector::GetDomainShare`,
  `EEComputerPlayer::ChooseFavoriteSpaceType`, `EECivilizationManager::MakePowerUpgrade`,
  `EEComplexUnit::UpdateCamouflage`, `EEUnitClass::ProduceUnit` (`include/ee/EEUnit.h`), `EEHasCivilizationUpgrade`
  (`include/ee/EEUnitUtilities.h`), `EEPlayer::UpdateFreeUnitPower` (`include/ee/EEPlayer.h`); `EEGetHitDistanceSquared`
  (a function of both games, Empire Earth.exe's text in both) declared in `include/ee/EEAreaUtilities.h` too.
  `EE_DATA` on `gModelManager`, `gPathManager`, `EEUnitBehavior::sTable` and `kHeightEpsilon`
  (`include/ee/EEGlobalConstants.h`) (the entry's `EE_DATA` paragraph above).
- **The original's behaviour:** Empire Earth's headers have none of the nine: they are Art of Conquest's functions
  alone. `EEGetHitDistanceSquared` is declared with the flying classes' helpers (`ee/EEUCAirplane.h`), which Art of
  Conquest's own build finds in its airplane header (`ee/EEUCLandable.h`), a header a native module built against the
  exe's headers does not have.
- **What we do:** the declarations are in both games' headers, as the entry "Art of Conquest's declarations in both
  games" did for the others. The base game has no body for the nine (nothing of it calls them); the Art of Conquest
  module brings Art of Conquest's bodies with the marked texts that call them (`EECPCivilizationManager::
  CheckBuildingCounts`, `EECPUnitManager::RequestUnits`, `EECPUnitSelector::ComputeDomainShares`,
  `EEComputerPlayer::RepairPointers`, `EEConvertUnit`, `EEComplexUnit::CopyFrom`, `EEUnitClass::UpdateBuilding`, the
  module's refusals "aoc-only-line" by these names) where nothing else holds them back. `EEUnitClass::EvaluateCondition`
  finds `EEGetHitDistanceSquared`; `EEComplexUnit::ResetEEComplexUnit`, `EEE3DFarm::BuildCrops`, `BuildGroundModel`
  and `EEUnitClass::PathToGoal` reach the three variables through the module's import table.
- **Why Empire Earth's game is unchanged:** a declaration that nothing calls changes no code (a search of every call
  outside `src/Art of Conquest`: none names one of the nine; no class of the base game has a member of those names
  in a base or derived class that the new one would hide); a second declaration of a function changes nothing; `EE_DATA`
  is nothing in the exe's units.
- **Consequences:** none in either game's play.
- **Off switch:** none needed.

### The texture manager loads a texture's .tga before its .sst, in both games

- **Code:** `GETextureManager::LoadTexture` and `ReloadTexture` (the low-level engine's
  `Graphics Engine/GETextureManager.cpp`), `GETexture::Load` (`Graphics Engine/GETexture.cpp`).
- **The original's behaviour:** Empire Earth's texture manager asks the data path for `<name>.sst` only, and its
  `GETexture::Load` reads only the texture file's header and frames. Art of Conquest's asks for `<name>.tga` first,
  then `<name>.sst`, takes a name that already holds `.sst` as it is, keys the texture by the file it found, and its
  `Load` reads a `.tga` file as one frame of type 0 (`GESurface`'s Targa). Under the Art of Conquest mod the exe
  found none of the mod's `.tga` textures (its new full backgrounds, `textures\bkg_title` and the others, are
  `.tga` files only) nor a name its tables give with `.sst` (`textures\EEGenericBack.sst`, whose tiles are then
  `EEGenericBack_1_1.sst`), and `UIBFull::LoadBackground` used the NULL texture: the second boot's access violation
  in `GETexture::SetStageAlphaMode`, before the main menu.
- **What we do:** the three functions are Art of Conquest's text in both games; Art of Conquest's units
  `GETextureManager.cpp` and `GETexture.cpp` held nothing else and are gone. A mod's textures may be `.tga` or
  `.sst` files (or `.png`, as before).
- **What is kept exactly (why it does the same in a base game, checked before any game ran):** Art of Conquest's
  text differs only for a name that holds `.sst` or one whose `.tga` is on the data path; with no mod the path is
  the game's own data. A data fact that `python -I tools/adopt_facts.py check` checks (`texture_names`): no string
  of any of Empire Earth's retail tables (33763) and no texture name of any of its models (1566) holds `.sst` or
  is the stem of one of the 31 `.tga` files of its data, or, given the `_n` or `_row_column` the terrains and the
  full backgrounds add, the start of one; those 31 are the ones the code names whole and reads through
  `GEFindTargaFile` (the mouse pointers, `textures\ColorPalette.tga`, `textures\Volcano.tga`, and the like). The
  code's own names (by reading: `textures\raindrop`, `snowflake`, `fx_cloudtexture`, `AreaEffect`,
  `CircleAreaEffect`, `DottedLine`, the three command confirmations, `UnitSelection`, `UnitAreaEffectCircle`,
  `Unit Facing Arrow`, `scenunit`, `SE Buttons`, `scenpart`, `gold star`, the three unit improvements, `Dither`,
  `Flare`, `UIControls`) are none of them. So every name finds its `.sst` (or its `.png`, served as the `.sst` and
  keyed by the `.sst` name, as before) and the same key; `GETexture::Load` is given no `.tga` file but by this
  lookup, so it reads every file as before.
- **Consequences:** none in a base game. A missing texture is still NULL, as in both originals: the full and
  bitmap backgrounds use it unchecked (both games' text), so a mod that names a texture it does not ship stops the
  game there, as a missing file of the game's own does.
- **Off switch:** none.

### The join of the fourth pass: the reviewer's fixes

- **Code:** `EEPlayer::UnitsSwapped` (`Player/EEPlayer.cpp`); `EECalamityManager::LoadCalamityClasses`
  (`Calamities/EECalamityManager.cpp`); `EEUnitClass::LevelGround` and the ctor's two comments
  (`Units/EEUnitClass.cpp`); the `can_afford` text (`Mods/EEModEvents.cpp`); the Art of Conquest module's `EEModMain`
  and a handler's two locals (`src/Art of Conquest/Mod`).
- **What we do:** `UnitsSwapped` replaces units in the air traffic controls the game makes, `EE_AOC_VALUE(2, 4)`, as
  `UpdateAirTraffic` beside it: the array holds four in both games ("mAirTraffic" above), Empire Earth's `Reset`
  makes two, and the bound "the array's length" that one branch wrote would have reached the two that are never
  made once the other branch widened the array. The calamity classes' switch stands in its own else block (the
  registry's answer first), its lines as they were. `LevelGround`'s two constants say what they lift. The module's
  save layout is not registered yet (the entry "The effects from a unit to a unit are registered classes").
- **Why the base game does the same:** the loop's bound is the original's 2 again; the switch's lines are moved in by
  one level and nothing else; the rest is comments, a text and the module.
- **Off switch:** none.

### A save layout's owner reads its files with no mods block; the save layout's functions are opened

- **Code:** `EEModHost::mRegisterSaveLayout` (`include/ee/EEModNative.h`, `Mods/EEModNative.cpp`),
  `EEModRegisterSaveLayout`, `EEModTakesSaveLayout` and the new `EEModGetOwnerOfSaveWithNoBlock`
  (`include/ee/EEModSaveLayout.h`, `Mods/EEModSaveLayout.cpp`); `EEModSaveWarning` (`Mods/EEModSaveBlock.cpp`); the
  new `EEGetSaveGameMinorVersion` (`Persistent/EESaveLoad.cpp`, `include/ee/EESaveGameFiles.h`). The seventeen
  `Load` and `Save` functions marked `EE_OVERRIDABLE` with the ledger's reason "save layout" (the ledger above). The
  Art of Conquest module's `EEModMain` (`src/Art of Conquest/Mod/EEAoCMod.cpp`, `EEAoCSaveLayout.cpp`).
- **The original's behaviour:** a saved game, a scenario and a campaign file carry their version and nothing that
  says which program wrote them; retail Art of Conquest writes 250 and reads everything up to it, Empire Earth's
  files among them.
- **What we do:** a mod's module says, as it registers its save layout, whether it reads the files of its layout
  that carry no mods block too (the third argument of `mRegisterSaveLayout`): the files of the program whose layout
  it is. While that mod runs, a file with no block above the game's own version and not above the layout's is taken
  by the header check and read by the mod's code; the load screen's mods question counts such a save as saved with
  that mod (it asks about any other mod that is on, as for every save). With no layout standing a file with no block
  is read as before (the game's own up to 250); while a layout stands whose owner did not say so it is refused, as
  before. The owner's ruling on the one conflict: a file of 232 to 250 with no block is the layout owner's while it
  runs, although the Empire Earth build's own earlier saves have the same header. The seventeen functions that read
  and write the records of the game's classes made by no kind are opened for override, so that a mod of a layout
  brings its text of each. The Art of Conquest module registers its layout (0.250, reading the files with no block)
  when its build brought all of them ("The save layout's functions come to the module together or not at all").
- **Why a game with no mod does the same:** no layout stands without a mod's module, so `EEModTakesSaveLayout`
  answers as before on every path (the one changed line splits the same test in two) and
  `EEModGetOwnerOfSaveWithNoBlock` gives NULL, which leaves `EEModSaveWarning` as it was; a mark changes nothing
  while every slot holds the game's own text.
- **Consequences:** with the Art of Conquest mod, once its module registers its layout, a saved game is Art of
  Conquest's 0.250 record followed by the mods block, and retail Art of Conquest's saved games, scenarios and
  campaigns are taken. Not run: a save, a load, a retail file.
- **Off switch:** no running mod with a save layout.

### A player's air traffic controls: the ones Reset made

- **Code:** `EEPlayer::Reset`, `UnitsSwapped`, `UpdateAirTraffic` (`Player/EEPlayer.cpp`);
  `EEPhysics::GetOutOfSynchChecksum` (`Physics Thread/EEPhysics.cpp`, made one text: Empire Earth.exe 0x545ebf, Art
  of Conquest's 0x5520cf; Art of Conquest's copy is gone).
- **The original's behaviour:** Empire Earth's player has two air traffic controls and Art of Conquest's four; every
  text names its game's count (a loop to 2 or 4, or the controls one by one).
- **What we do:** the array holds four in both games ("mAirTraffic" above). Empire Earth's `Reset` sets the two it
  does not make to NULL, and the texts both games share go over the array and take the controls the player has:
  `UnitsSwapped`, `UpdateAirTraffic` and the out-of-synch checksum and its dump, which is one text with that (its
  assertion's line is `EE_AOC_VALUE(519, 544)`). So a game whose `Reset` is a mod's (Art of Conquest's makes four)
  updates, swaps and sums what that `Reset` made, where the bound `EE_AOC_VALUE(2, 4)` gave the exe two whatever was
  made. `Reset`, the dtor, `Load`, `Save` and `RepairPointers` keep their own counts: they are the texts a mod of
  another count brings together (all five are marked).
- **Why the base game does the same:** the constructors call `Reset` before anything reads the array, and nothing
  else writes its last two elements in Empire Earth's texts (the search for `mAirTraffic`: the dtor, `Reset`,
  `Load`, `RepairPointers` and `Save` loop to 2 or to the saved count, which a base save writes as 2;
  `EEComplexUnit`'s airport lines index by an air traffic type, 1 or 2 in Empire Earth's data as before). So the
  shared texts reach the same two controls in the same order, and the checksum adds the same two terms. In Art of
  Conquest's build `Reset` makes all four before any of them is read, so the tests are always true and the four
  terms are added in the order its text named them.
- **Consequences:** none in a base game. The two pointers are written where the original left them unset; no text
  saves, hashes or sends a pointer.
- **Off switch:** none.

### The class registrations count in the mods' checksum

- **Code:** `EEClassRegistry::AddModToChecksum` (`include/ee/EEClassRegistry.h`, `Mods/EEClassRegistry.cpp`),
  called by `EEModManager::GetModsChecksum` (`Mods/EEModManager.cpp`). All of it is the mod layer's own code.
- **What we do:** for each running simulation mod, after its overrides, every registration its native module made
  in a class registry is added: the registry (by the order in which the mods first registered in the registries)
  and the kind. Two players whose modules registered other kinds cannot play together.
- **Why a game with no mod does the same:** the sum is taken over the running simulation mods; a mod that registered
  nothing adds nothing.
- **Off switch:** none.

### Art of Conquest's message kinds, two more calamities and its space sub groups in its module

- **Code:** `include/ee/EEUnit.h` (`EEComplexUnit::GoFanatic` declared in both games, its `EE_AOC_ONLY` gone);
  `include/ee/EEMessage.h` (`EEMAttackUnit`'s three-argument ctor, Art of Conquest's, in both games and inline);
  `include/ee/EEMessageID.h` (the kinds 0xab to 0xae declared in both games, their `EE_AOC_ONLY` gone). Art
  of Conquest's tree: its four message classes only it has (`EEMExchangeResources`, `EEMGoFanatic`,
  `EEMJITManufacturing`, `EEMPackUnpack`, with `CanUnpack`), their make functions and their registration moved whole
  from its `Communications/EEMessage.cpp` into a unit of their own, `Communications/EEMessageAoC.cpp` (its
  registration in its own build only: `EE_MOD_NATIVE`); its `EEMAttackUnit` ctor moved from that unit to the header.
  Its `EEAEMindControlFunctor.cpp` loses its own declaration of `gEffectManager`, which the header it includes already
  declares (with `EE_DATA`). The module: `src/Art of Conquest/Mod/EEAoCClasses.cpp`, `Classes/` (the mind control
  calamity and its functor, the logic bomb, its spaceship, space transport and space fighter sub groups: the
  spaceship's texts are its `AI Thread/EECPASGSeaTransport.cpp`, which holds only them), `EEAoCHeaders.h`. Art of
  Conquest's tree: `EECPASGSpaceship::IsAtLocation` (its whole `AI Thread/EECPASGSea.cpp`, now gone) and
  `EECPASpaceshipTargetFilter`'s two functions (from its `EECPASGAirTransport.cpp`) moved into its
  `EECPASGSeaTransport.cpp`, so the spaceship sub group is one unit, the texts unchanged.
- **The original's behaviour:** Art of Conquest's build makes its four message kinds (0xab to 0xae) from
  `BuildEEMessage` and the calamity classes of enums 19 to 21 (mind control, conscription, logic bomb) from
  `LoadCalamityClasses`.
- **What we do:** the module registers the four message kinds in `gMessageClasses`, the two calamity classes in
  `gCalamityClasses` and the three space sub groups (kinds 9 to 11) in `gAttackSubGroupClasses`
  from its `EEModMain`, as it registers its other classes (the entry "Art of Conquest's own classes
  in its module"); the classes are Art of Conquest's texts, compiled whole from where they are. The blocker that entry
  names for mind control and logic bomb is gone (the two-argument `SetDisabled` is declared in both games). Not yet:
  conscription, which calls Art of Conquest's `EEPlayUnitEffect`, whose text calls `EETechTreeEpoch::Research` of Art
  of Conquest's wider argument list.
- **Why a base game does the same:** a pure rewrite, by reading. The four kinds' names change no code (nothing of
  Empire Earth names them; `BuildEEMessage` makes nothing for them with no mod). `GoFanatic` is a declaration with no body in the base
  game, which never calls it. The three-argument `EEMAttackUnit` ctor is a declaration the base game never calls (its
  own two-argument ctor is unchanged). Art of Conquest's build: the same texts in another unit, its ctor the same text
  inline; its registration unchanged.
- **Consequences:** none with no mod.
- **Off switch:** none.

### Art of Conquest's declarations in both games, for its marked texts (the wave 7 list)

- **Code:** declared in both games, each line's `EE_AOC_ONLY` gone and a `// DEVIATION (AoC as a mod)` line above:
  `EECPAttackSubGroupUnit::TryCastCalamity`, `EECPIsSiteClass` and `EECPBuildManager::FindSpotNearDock`,
  `EEAIContinentManager::AreConnectedByID`, `EEComplexUnit::PayInsurance` and `MoveToLocation`,
  `EEGraphicObject::PickPoint`, `EECreateSpaceWallEnergyWall`, `EEPlayer::LoadPlayerEffects`, `UnloadAllMedia` and
  `ApplyMapRestrictions`, `Fn23CEE2` (`ee/EEE3DFarm.h`), `EECanAffordTrade` and `EEDecodeTradeButton`,
  `EEPlaceTrackDecal` (`ee/EEPhysicsModel.h`, beside `EEPlaceImpactDecal`);
  `UIForm::RemoveHotKey`'s five-argument form (`lle/UIForm.h`);
  `gAOCRomanChecksum`, `gAOCPacificChecksum` and `gAOCAsianChecksum` (`ee/EmpireEarth.h`: the exe defines none, nor
  the three campaign names; the Art of Conquest module defines all six, `src/Art of Conquest/Mod/EEAoCCampaigns.cpp`,
  so that the exe names no mod). `EE_DATA` on
  `DX7Screen::sScreens` and `sScreensCaptured` (`dx7/DX7Screen.h`, with its include), `gMiniMap` (with its include of
  `ee/EEModData.h`), `gCircleAreaEffectTexture`, `gRenderEnvironment`,
  `gCameraFollowing`, `gLoadingSavedGame`, `gWorldClearing`, `EEAIUnitTargetingTable::sTable` (with its include),
  the database files' names `kDb...File` (`ee/EEDbObject.h`, with its include), and in Art of Conquest's `EERenderObject.cpp` its
  declaration of `gU4E8EF0`.
- **The original's behaviour:** Art of Conquest's texts of the game's marked functions call these; Empire Earth has
  none of them.
- **What we do:** the exe's headers declare them, so that the Art of Conquest module compiles its texts of the marked
  functions that call them (their own texts come from its tree with them, tools/override_texts.py). No body is added
  to the exe.
- **Why a base game does the same:** a pure rewrite, by reading: a declaration of a non-virtual function changes no
  code and no layout, and nothing of Empire Earth calls them; `EE_DATA` is nothing in the game's own units.
- **Consequences:** none.
- **Off switch:** none.

### The unit texts get their final form (wave 7, Units): one pair one text, 36 functions opened for override

- **Code:** `EEUGUnloadTransport::EvaluateCondition` (`Units/EEUGUnloadTransport.cpp`, Empire Earth.exe 0x615fc4), one
  text; the 28 functions of `src/Empire Earth/Units` and the 8 of `Physics Thread`, `Calamities` and `Database`
  marked `EE_OVERRIDABLE` in this pass, each with its line under "Functions opened for override" above (from
  `EEComplexUnit::StartProduction` to `EEPhysicsModel::Move`).
- **The original's behaviour:** Art of Conquest's unload goal answers "the container is in range" without asking for
  a place to unload when the transport is the Teleporter or is not of the transport class (its airplane that carries
  units); Empire Earth's always asks the transport class for a place.
- **What we do:** Art of Conquest's text in both games, its copy gone, the Teleporter named by the role
  unloads_anywhere (the role the unload goal's other tests ask already) and its unused cast to the airplane class
  left out. The 36 marked functions keep their base text and their guard (the ledger's entry says what a mark is);
  the owner's ruling of wave 7 opened the ledger: a function is marked where no general form carries Art of Conquest's
  difference without forcing.
- **Why Empire Earth's game is unchanged:** `EvaluateCondition`: a pure rewrite with the role: no base unit has
  unloads_anywhere (its base rule answers false), and a base game's unload goal is made for a unit of the transport
  class only (the base text called through the cast unasked, so a transport of another class could not have run it):
  the place is asked exactly when it was, after the same two tests in the same order. The marks: with no mod running
  every slot holds the game's own text.
- **Left in their guards without a mark, each with the form that carries it:**
  - the 27 functions and the two inline ctors of `EEUCAirplane` (`Units/EEUCAirplane.cpp`, `Units/EEUnitClass.cpp`):
    Art of Conquest's airplane is another class (its texts are its `EEUCLandable`'s), which its module registers for
    the airplane's category (section 34 item 2); the base class's functions are no pairs of a function to override,
    and a mark on each would open a class that is replaced whole. The three marked before (`ActionChanged`,
    `ApproachRunway`, `Update`) stand until the module's class is registered;
  - `EEComplexUnit::StartAction` and `AIStep`: the hook unit_action_changing, which both ask where Art of Conquest's
    texts update the camouflage (the module's handler is the powers' work);
  - `EEUCBasicPriest::CanConvert`: the hook can_convert (Adaptation's handler is written; the protected target's gap
    is the powers' work, by a mark or the hook asked earlier);
  - `EEComplexUnit::Load` and `Save`, `EEUGAttackUnit::Load` and `Save`: the save layout, marked with the layout's
    other functions;
  - `EEUnitClass::CreateUnitClasses`: the registry of unit classes, which the base text asks, carries Art of
    Conquest's categories; a mark would bring a text that does not ask the registry and counts another table size.
    Still open in it: the packed and the remains class (fields of Art of Conquest's record alone) and the booby trap
    and paratrooper bomber unit sets;
  - `EEUnitRoleRule`: the roles' base rules; Art of Conquest's come from its data;
  - `EEComplexUnit`'s ctor: Empire Earth's text sets two members more to 0 and nothing of Art of Conquest's is
    missing from it: nothing to carry;
  - `EEUCLand::CallParatroopPlane`: the exe's empty slot; it goes with its only caller, Art of Conquest's land class's
    `ActionChanged`, a slot the exe's class has not;
  - `EEPhysics::Tick`: the hook player_tick, which the base text asks where Art of Conquest's runs its Just In Time
    Manufacturing timer; `EEPhysics::Load` and `Save`: the save layout; `EEInitPhysicsModels` and
    `EECalamityManager::LoadCalamityClasses`: the registries of physics models and of calamity classes, which the
    base texts ask.
- **Numbers for the data layer** (each function is marked until a table holds its number): a missile's lifetime
  (`EEUCMissile::LaunchProjectile`, `EvaluateCondition`, `Update`: Art of Conquest 300 s, Empire Earth none); a unit
  type's number of goal queues (`GetNumGoalQueues`: airport 4 and 5, navy yard 2 and 3); the reload variation
  (`EEUGAttackGround::Step`); a calamity that lands on its caster (`EEUGCastCalamity::GetTargetLocation`: 0x77c in
  both games, 0x1b6c in Art of Conquest); the farm a player's granary lays (`EEGhostUnit::Create`, `ReplantFarm`);
  the groups of units that share their research (`SharesResearch`: a role per group); the two scaled damage tables'
  scales (`EETerrainTypeTable::LoadDamageTables`: 0.714 and 1.4, Art of Conquest's world constant 0x59); a
  collapsing building's tilt a step (`EEPMBuilding::Step2`: +0.07, Art of Conquest -0.03).
- **Consequences:** none in a base game: a marked function is called through its slot.


### The AI, tech tree and player pairs take their final form (wave 7, ai)

- **Code:** `EEAIContinentManager::CreateContinentGrid` (`AI Thread/EEAIContinentManager.cpp`), Art of Conquest's copy
  deleted; 74 functions under `AI Thread`, `Tech Tree` and `Player` marked `EE_OVERRIDABLE`, each with its line under
  "Functions opened for override" above.
- **What we do:** `CreateContinentGrid` is Art of Conquest's text in both games by the owner's ruling that a base
  game may write a member no base text reads: it also fills each continent's neighbour list (`EEAIContinent::
  mNeighbors`, read only by Art of Conquest's continent chain search), and its space category test meets no base
  continent; the map edge keeps its name, `kContinentCategoryMapEdge` (5 in both games). Every other two-text function
  of the three folders is marked: the computer player's own rules (ai), the path manager's, the continent manager's,
  the tech tree's and the player's (simulation), the save records (their layout owner's). `EETechTreeEpoch` is opened
  whole (its 23 functions): its techs are a vector in Empire Earth and a map by id in Art of Conquest, and Empire
  Earth's storage is not rewritten.
- **Left as they are:** `EEPlayer::CanAffordSingleResource`, `CanAffordScaled` and `Pay` are carried by the hooks
  `can_afford` and `payment` (the module's Metallurgy); their guards stay while Art of Conquest's build, which runs no
  module, keeps its own text. `EECPCMSameContinent` is one text, Empire Earth's: Art of Conquest's 16-byte test is a
  struct of its own (`EECPCMConnectedContinent`, its tree), which its marked `RepairBuildings` brings.
  `EEAIContinentManager::RepairPathArea` is marked, not made one text: base texts read the surface region id it would
  write (`GetContinent` with `kAIPathNonSpace`).
- **Why the base game does the same:** the neighbour lists are written and never read in a base game; a mark calls
  the game's own text through its slot.
- **Off switch:** none.



### Random map, scenario, editor and campaign pairs take their final form (wave 7, ai)

- **Code:** 17 functions under `Random Map`, `Scenario Manager`, `Scenario Editor`, `Scenario Editor Actions` and
  `Campaign` marked `EE_OVERRIDABLE`, each with its line under "Functions opened for override" above.
- **What we do:** none of the 17 had a general form that carries its difference without forcing: the map generator's
  start, the events' and effects' wider argument lists and value kinds, the scenario objects' sight, the editor's
  layout (no layout work), the quick save's folder (ruling 7: a base game would save elsewhere), the placed unit's
  cloaked chains and the built-in campaigns. The editor, quick save and campaign functions are marked presentation.
- **Why the base game does the same:** a mark calls the game's own text through its slot.

- **Off switch:** none.

### The front end takes Art of Conquest's text where a player who does nothing new sees no change

By the owner's ruling (wave 7, decision 7), these functions of the base exe are Art of Conquest's text in both games;
Art of Conquest's copies of `EECommandLine.cpp`, `EEPreferences.cpp`, `EESaveLoad.cpp` and `FSFileSpec.cpp` held
nothing else and are gone.
- **The command line** (`EECommandLine.cpp`): `EEHostGameFromCommandLine` and `EEJoinByIPFromCommandLine` set the
  player's name (and the hosted game's name) before the menu; `EEParseCommandLine` takes the `balancer` command
  (`EERunBalancer` has an empty body in both retail games, so it only counts as a command: no client is started);
  `EEParseCommandLineFirstPass` reports whether the intro movies play (not when the command line hosts or joins a
  game), and `EERun` passes it to `EEPlayIntroMovies(bool inSkipMovies)`, Art of Conquest's argument list in both
  games. A game started without those commands runs as before.
- **The battlefield ambients preference** (`EEGamePreferences::Load` and `Save`): the key "Display Battlefield
  Ambients" is read and written in the Game section of the base game's settings too (its default where it is
  missing); the base game draws no battlefield ambients, so nothing a player sees changes.
- **File names** (`FSFileSpec::Create`, `OpenSaveFile`): a name with a character Windows forbids, or all blanks, is
  refused before the file is made (`kErrorFailed`, as a bad path is), and the save screen then says the name is
  invalid (`IDS_INVALID_FILE_NAME`, a string of both games) instead of the general creation error. A valid name is
  made as before. Every base caller of `FSFileSpec::Create` (16) sets the file's name alone, apart from its volume and
  directory, and none with a colon: none is refused (the wave 7 review).
- **The error system** (`ESFilterDebugOutput`): a Filter.txt line "OutputToDebugger" sets a flag nothing reads
  (`gOutputToDebugger`, in both games) instead of standing as a filter; it touches no game a player plays.
  `ESShowVerification` stays two texts: Art of Conquest's breaks into the debugger before it aborts, which would end
  a base game by an exception instead of abort()'s exit code, and `__debugbreak` is no name of the non-Windows
  targets.
- **The intro movies** (`EEPlayIntroMovies`) stay two texts (each game's own developer's movie) and are opened for
  override, presentation: an expansion plays its own intro movies.
- **Off switch:** none.

### Civilization powers on offer and given under the mod

- **Code:** `ee/EECivilizationManager.h` (`EECivilizationCategoryEntry::mLevels` 60 levels in both games,
  `kCivilizationRecordSize`, `kCivilizationRecordLevels`, `EECivilizationManager::mLevelCount`); `src/Empire Earth/
  Civilization Builder/EECivilizationManager.cpp` (the constructor, Empire Earth's `Load`,
  `ForEachUpgradeOfCategory`); `ee/EEPlayer.h` (`PulseSight`, `EnableCamouflagePower`, `AddLoadedMedia` declared in
  both games); `EEUCBasicPriest::CanConvert` marked (its line under "Functions opened for override"); the module:
  `src/Art of Conquest/Mod/EEAoCCivilization.cpp` (new), `EEAoCCivPowers.cpp` (Camouflage at `unit_action_changing`;
  Adaptation's `can_convert` handler gone); `tools/build.py` (a marked function the module's own units define is not
  taken from the tree); `tools/game_layouts.py` (the category record no longer differs).
- **The original's behaviour:** Empire Earth's category record is the file's, 37 levels (0x1a0 bytes); Art of
  Conquest's is its file's, 60 (0x258), and its `Load` appends the powers' category (levels 0x26..0x3c), which
  `ApplyUpgradeLevel` applies through the powers' manager.
- **What we do:** the record in memory holds 60 levels in both games; Empire Earth's `Load` reads the file's 0x1a0
  bytes of each record into it (the rest 0) and says a category has 37 levels (`mLevelCount`), which
  `ForEachUpgradeOfCategory` counts to (Art of Conquest's build: the constructor's 60, as its record's). The mod's
  data writes the civilization file in Empire Earth's layout, so Art of Conquest's text of `Load` cannot be the
  module's; the module defines `Load` and `ApplyUpgradeLevel` itself (ee/EEModOverride.h): the game's text (`$base`)
  and Art of Conquest's lines more: the powers' category (all 60 levels a category then) and the levels 0x26..0x3c
  applying their power; `MakePowerUpgrade` with the category it records; `EECivPowersManager::ApplyPower` as Art of
  Conquest's text but the research, the one exe's `EETechTree::Research` (Art of Conquest's passes a researching
  unit, here none). `PulseSight`, `EnableCamouflagePower` and `AddLoadedMedia` come from Art of Conquest's tree with
  the module (functions only the tree has). Camouflage: `unit_action_changing`'s handler calls Art of Conquest's
  `EEComplexUnit::UpdateCamouflage` (StartAction and AIStep's place); its third caller, `CopyFrom`, is marked.
  Adaptation's conversions: `EEUCBasicPriest::CanConvert` marked (Art of Conquest's text answers a disabled but
  protected target, which the hook, asked past the first tests, never sees); the module's `can_convert` handler is
  gone, the hook stays for other mods.
- **Why the base game does what it did (a pure rewrite, section 41 (c)):** `Load` reads the same 0x1a0 bytes of
  each record into the same first fields (the entry is zeroed first, as before); every reader of a level indexes
  1..37 as before (`ForEachUpgradeOfCategory` counts to `mLevelCount`, 37 after `Load`, which runs before any
  upgrade is enumerated; `GetCategoryLevel` takes the index an upgrade carries, which the civilization builder makes
  of those 37). The category table is not saved, hashed or sent. A level index past 37 (a `.civ` file not made by the
  game's builder) reads 0 where the original read the next category's bytes. Art of Conquest's build: its record is
  600 bytes as before, its `Load` unchanged, `mLevelCount` 60 from the constructor (the bound its loop had).
  `CanConvert`'s mark: with no mod its slot holds the game's text.
- **Consequences:** with the Art of Conquest mod on, the civilization builder offers the powers' category and a
  player with a power has it applied as in Art of Conquest. Not run: no game has loaded the module with these texts;
  not linked in this slice (whether the tree's `PulseSight`, `EnableCamouflagePower`, `AddLoadedMedia`,
  `UpdateCamouflage` and `EECanConvert` come with the module is the link's answer).
- **Off switch:** none for the base game's part (structure); the mod off for the rest.

### The paratrooper bombers' and booby traps' flags from their unit sets in both games

- **Code:** `EEUnitClass::CreateUnitClasses` (`src/Empire Earth/Units/EEUnitClass.cpp`, Empire Earth's text): Art of
  Conquest's two lines; `EEUnitSetManager::Contains` (`src/Empire Earth/Calamities/EEAreaEffectFunctor.cpp`, one
  text of both games); `tools/data_facts.py` (`no_flag_sets`).
- **The original's behaviour:** Empire Earth's `CreateUnitClasses` leaves `mIsParatrooperBomber` and `mIsBoobyTrap`
  as the heap had them (this tree set them false); Art of Conquest's sets them from the unit sets 0x96 and 0x97.
  `Contains` indexes the set table without a bound.
- **What we do:** Empire Earth's text sets the two flags from those sets, as Art of Conquest's does, so a mod's
  paratrooper plane and booby traps have them (the Art of Conquest mod: its paratroopers). `Contains` answers false
  for a set past the table's end, as `GetSet` does: the original read past the vector there.
- **Why the base game does what it did (a data fact, section 41 (a)):** Empire Earth's unit set table has 146 sets,
  the largest id 145, and no set 0x96 or 0x97 (`tools/data_facts.py`, `no_flag_sets`), so both flags are false on
  every class, as the earlier text set them. `Contains`' bound changes only a set past the table's end, which no
  base text asks (the constant sets of the base texts are below 146; a data table's set ids are the table's own).
  The Art of Conquest build: its text unchanged; its table holds both sets, inside the bound.
- **Consequences:** none in a base game. With the Art of Conquest mod, its paratrooper plane is a paratrooper bomber.
  Not run.
- **Off switch:** none.

### The game's own texts by key, in its Strings files: the join refusal's

- **Code:** `EEModGameString` (`src/Empire Earth/Mods/EEModStrings.cpp`, `Mods/EEModDatabase.h`); the join refusal's
  text (`EEModJoinRefusalText`, `Mods/EEModJoin.cpp`); `src/Empire Earth/Language/Strings/0409.txt` (new: the game's
  English texts by key); `tools/build.py` (the folder put in `<out>/Strings`, beside `<out>/mods`).
- **The original's behaviour:** every text the game shows is a string of its table (Language.dll, by id); the
  refusal's lines this tree added were English in the code, after a translated string.
- **What we do:** a text the game adds to the original's is the game's own by key, in a mod's Strings file's form:
  `Strings\0409.txt` in the data root and, over it, `Strings\<language>.txt` (the game's language), read when first
  asked, with or without a Mods folder. Such a text is no string of the table and takes no id, so it shifts no
  mod's new strings. A key neither file has shows as the key. The refusal's six lines are there; `%s` in a line
  stands for a list of mods (replaced, never a printf format). A translation is a file beside the English one.
- **Why the base game does what it did:** the refusal text is shown only where a simulation mod is on one side
  (`EEModJoinRefusalText` is empty otherwise); nothing else reads the files. The simulation does not.
- **Consequences:** a play folder needs the `Strings` folder beside the exe (as its `Mods`), or the refusal shows
  keys. Not run.
- **Off switch:** none.

### A world value with a default: the damage tables' scales

- **Code:** `EEWorldTable::GetFloatValue` and `GetFloatValue2` with a default (`ee/EEDatabaseTables.h`);
  `EETerrainTypeTable::LoadDamageTables` (`src/Empire Earth/Database/EETerrainTypeTable.cpp`, Empire Earth's text);
  `tools/data_facts.py` (`world_rows`).
- **The original's behaviour:** Empire Earth scales the two twin damage tables by 0.714 and 1.4 written in the code;
  Art of Conquest by its world value 0x59 (its two floats).
- **What we do:** the general form for a number a later game moved into the world table: the read of a world row with
  the original's number as its default, where the table has no such row. Empire Earth's text reads the two scales
  so: a mod's data that gives the world row 0x59 (Art of Conquest's does) scales the tables by its values.
- **Why the base game does what it did (a data fact, section 41 (a)):** Empire Earth's world table has 84 rows and so
  no row 0x59 (`tools/data_facts.py`, `world_rows`): the reads give 0.714f and 1.4f, the same floats, in the same
  product. The Art of Conquest build: its text unchanged. The pair stays two texts (the families' bound: the
  original's 60 in Art of Conquest's text, the row's 0x44 columns in Empire Earth's).
- **Consequences:** none in a base game. With the Art of Conquest mod the tables are scaled as in Art of Conquest.
  Not run.
- **Off switch:** none.

### A unit's own numbers: the numbers no table holds, given by a mod's data

- **Code:** `EEModTable::IsOwnNumber` and `GetOwnNumber` (`src/Empire Earth/Mods/EEModTable.cpp`, `kModOwnNumbers`);
  `EEModDatabase::GetUnitNumber` (`Mods/EEModDatabase.cpp`); `EEModGetUnitNumber`, `EEModUnitNumber`
  (`ee/EEModManager.h`); `EEUnitClass::GetNumGoalQueues` (`Units/EEUnitClass.cpp`) and `EEIsInWorkReach` (`User
  Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`), Empire Earth's texts; `tools/data_mod.py` (the model reads
  `kModOwnNumbers` from the reader's source; `CODE_NUMBERS`, written as the units' own numbers).
- **The original's behaviour:** how many goal queues a class has, and the radius a worker reaches a unit at, are
  numbers in the code (the airport's 4; the robotic farm's 2.0 in Art of Conquest's text, which also gives the
  airport 5 and the navy yard 3).
- **What we do:** the general form for a number of a unit that its record has no place for: a field of the unit to a
  script (`goal_queues`, `work_radius`: read, written, copied with `based_on`), kept beside the row, 0 until a
  script gives it, and 0 is the game's own rule. The game asks it by unit type (`EEModGetUnitNumber`) where the
  original had the number: `GetNumGoalQueues` takes a mod's count before its own tests, `EEIsInWorkReach` a mod's
  radius in the place where Art of Conquest's text put the robotic farm's. The Art of Conquest mod's data gives the
  airport 5 and the navy yard 3 goal queues and the robotic farm a work radius of 2. The numbers are handed to the
  game once, where the mods' scripts have run (`EEModDatabase::RunScripts`): every thread only reads them. The two
  functions were not marked for override (the review of wave 7, S1); then (part 8) `GetNumGoalQueues` is one text
  of both games (its two numbers by the switch's value, Empire Earth's navy yard answered as its building rule did:
  `tools/data_facts.py`, `navy_yard_building`) and `EEIsInWorkReach` is marked again (its line names Art of
  Conquest's unit type; the ledger's line says so).
- **Why the base game does what it did (a pure rewrite, section 41 (c)):** with no running mod no row has an own
  number, so each read is 0 and the original's statements run as before (a map lookup and a test before them). The
  Art of Conquest build: its texts unchanged. The two pairs stay two texts (the lines "needs-number" above: the
  numbers now have their form), as the Art of Conquest build runs no mod; each is one text when the switch goes.
- **Consequences:** none without a mod that gives them. Not run.
- **Off switch:** no running mod's script gives them.

### The save layout's functions come to the module together or not at all

- **Code:** the module's build description (`src/Art of Conquest/Mod/module.build`: its lines `Together` and `Same`),
  read by `tools/build.py` and `tools/override_texts.py` (`carry`: the reason word "together", and the callees named
  `Same`); `src/Art of Conquest/Mod/EEAoCSaveLayout.cpp`, `EEAoCMod.cpp`. None of it is the exe's code.
- **What we do:** a module's build description may name marked functions that come together or not at all: when the
  build leaves one of them out, it leaves the others out too, each with the reason. The Art of Conquest module names
  the readers and writers of its saved record (the 17 `Load` and `Save` functions above, `EECPBuildManager::Load`, the
  three `RepairPointers`, the six effect `Load` and `Save` functions) and the player's `Reset` and dtor, which make and
  free the four air traffic controls its `Save` writes: a game never runs half of them. The module registers its
  save layout only when its own override table holds them (it looks for the player's `Save`); built without them it
  logs so and the game saves its own layout with the mods block. The module's own classes for the impact, the
  damaged effect and the tracer beam ("The effects from a unit to a unit are registered classes") are gone: those six
  functions are marked now, and Art of Conquest's texts of them come with the rest (a class of the module's reading
  its member after an overridden `Load` had read it would read it twice). A description may also name functions of
  the game whose text in its tree is another and which do the same for a caller (`Same`): the tree's callers of them
  come and run on the game's text (the epoch's `Get` over the game's vector of nodes; `StartAction`, whose Art of
  Conquest line the game carries by its hook).
- **Why a game with no mod does the same:** nothing of the exe's code changed but two declarations given `EE_DATA`
  (`gDataPreLoading`, `gGameScreenActive`), which is nothing in the game's own units.

### Session 5's marked functions carried: variables read by the module and declarations in both games (wave 7)

- **Code:** `EE_DATA` on the game's variables Art of Conquest's marked texts read: `gGameWindow`, `gSavedMainGameForm`,
  `gLoadingSavedGame`, `gPlayerName` (`ee/EmpireEarth.h`), `gConductor` (`ee/RTSGraphics.h`), `gAmbientSoundManager`
  (`ee/EEAmbientSoundManager.h`), `EEE3DFarm::sCircle` (`ee/EEE3DFarm.h`), `gTagPointKindNames` (both games'
  `EEGraphicObject.cpp`), and Art of Conquest's own declarations of `gCircleAreaEffectTexture`, `gSkyColors` and
  `sCloudTexture`, `gTexturePixelDepth`, `gTrilinearFilter` (its `EEROTerrain.cpp`); then `gTextureManager`,
  `EEE3DFarm::sCircleBuilt`, `gInstance` (both games' `Empire Earth.cpp`), `gTextureMipLevelsToDrop`, `gGameWindowWidth`
  and `gGameWindowHeight` (`ee/EEGraphics.h`), `gU4E9220` (`ee/EERenderLists.h`), `gUnitPicker` (`ee/EEUnitPicker.h`).
  Art of Conquest's functions declared in both games (the base game has no body): `EEAEManager::FindEffect`,
  `EEUnit::IsOnOtherContinentThan` and `IsOnOtherContinent`, `EEAddCloakEffect`, `EESearchTargetAlongList`,
  `EECreateSpaceGateEnergyWall`, `EEAreaEffect::IsInRange`, `Fn23CEE2` (`ee/EERenderLists.h`; `ee/EEE3DFarm.h` declared
  it already). `EEUIFMainGame`'s keyboard and mouse tests are 22 in both games (tools/game_layouts.py no longer lists
  the class).
- **The original's behaviour:** Empire Earth's main game form has 20 of each test, Art of Conquest's 22.
- **What we do:** Art of Conquest's 22: Empire Earth's text asks the first 20 only (its UI states are below 20); its
  ctor sets the two more to the form's own "nothing" tests (`EEModeMouseNone`, `EEModeKeyboardNone`), so that a state 20
  or 21 a mod reaches without its own ctor calls no unset pointer; Art of Conquest's ctor (the module's override) fills
  them with its own.
- **Why the base game does the same:** `EE_DATA` is empty in the exe; a declaration without a body changes no code; the
  two entries more of each array hold the form's own "nothing" tests and are never asked by Empire Earth's text (the
  form is no saved object).

### Art of Conquest's members a shared class holds are set as Art of Conquest sets them, in both games

- **Code:** `EEPlayer::Reset` (`Player/EEPlayer.cpp`), `EEComputerPlayer::Init` (`AI Thread/EEComputerPlayer.cpp`),
  the `EEUnitClass` ctor (`Units/EEUnitClass.cpp`): base texts only (inside their `#ifndef EE_AOC`), so Art of
  Conquest's build, the one compared with retail, is unchanged.
- **Original behaviour:** Empire Earth's texts set none of these members (Empire Earth's classes had none of them);
  Art of Conquest's set them: a player's `mResourceTrade` and `mNumVitalBuildings` 0; a computer player's
  `mFavoriteSpaceType` 730, `mSpaceDockMax` and `mUnitsPerSpaceDock` from behaviour record 117, `mLF14`, `mLF18`,
  `mLF1C`, `mLF20` -1; a unit class's `mHasSpecialAttack` from its record and `mCanEnterNavyYards` true for the one
  unit type the role `enters_navy_yards` names.
- **What we do:** the classes hold the members in both games (one layout), so the base texts set them: the same
  values, but `mHasSpecialAttack` false (Empire Earth's record has no such byte) and `mCanEnterNavyYards` from the
  role `enters_navy_yards` (`EEUnitRolesOf`, the roles `RegisterUnitClass` gives the class). Found by the first run
  of the exe with the mod against the Art of Conquest build (`aocmod_cross.sh`): the players' members held the heap's
  fill (0xbaadf00d) at PT 0, where Art of Conquest's hold 0; under the mod the exe's texts of these functions run
  (none is carried).
- **Why the base game does the same:** no base text reads them: `mResourceTrade` only Art of Conquest's trade texts;
  `mNumVitalBuildings` is counted by the base text but read by none ("Only Art of Conquest's members and slots
  differed" above); `mFavoriteSpaceType` only for a strategy's space units, and a base strategy's space share is 0;
  the space docks' record 117 is not in Empire Earth's behaviour table (its records 109, 115 to 119 and 122 are
  absent: the values are 0); `mLF14` to `mLF20` and `mHasSpecialAttack` are read by no base text; `CanEnter` reads the
  role, not `mCanEnterNavyYards`. Nothing of them is saved or hashed by a base text.

- **Off switch:** none.


### More of Art of Conquest's declarations in both games, and EE_DATA, for its marked AI, player and scenario texts (wave 7, carry-ai)

- **Code:** declared in both games (each line's `EE_AOC_ONLY` gone): `EEAIContinentManager::NumberContinentChains`,
  `AreConnectedByID`; `EECPIsSiteClass`, `EECPBuildManager::FindSpaceSite`, `FindSpotNearDock`;
  `EECPAttackSubGroupUnit::TryCastCalamity`; `EEPlayer::LoadPlayerEffects`, `UnloadPlayerEffects`,
  `RemoveLoadedMedia`, `EnableCamouflagePower`, `PulseSight`, `UnloadAllMedia`; `EEComputerPlayer::SetUnitsPerSpaceDock`.
  `EECPBuildManager::FindSpotNearTownCenter`, `EEComputerPlayer::SetSpaceDockMax`. `EETechTreeEpoch::Research` and
  `EETechTree::Research` take Art of Conquest's argument list in both games, `(inID, inUnit)`: Empire Earth's texts
  do not read `inUnit`, and their callers pass NULL (as `SetDisabled` before; `EEPlayer::AddUnit`,
  `EESMEffect::Execute`, `EEUGBuildRepair`'s and `EEUnitClass`'s research). `EE_DATA` on `gConductor`, `gGameScreenActive`, `gLoadingSavedGame`, `gFontTahoma12`, `gFontTahoma14`, `gFontTahoma16`, `EETerrainTable::sTable`,
  `gFontTahoma10`, `gLoadSaveErrorMessage`, `EETerrainTable::sCliffTable`,
  `EEAIUnitTargetingTable::sTable`, `gTechTree`, `sGoalCounter` and `sEditorTabs`, and on the Art of Conquest tree's
  own declarations of `gSpaceTerrain` and `gEmptyString`.
- **What we do:** as "Art of Conquest's declarations in both games": the base game has no body for these and calls
  none of them; the Art of Conquest module brings their bodies with the marked texts that call them. Later, for
  `NumberContinentChains` (the chain search of `EEAIContinentManager::BuildRegions`): `EEAIAStarGraphStorage::Push`
  and `Pop` declared in both games, the chain search's two headers included in the base unit
  (`AI Thread/EEAIContinentManager.cpp`), and its machine's typedef declared in the function, its one user. (The wider
  `EEEvent::RunEffect` and `Trigger` are one text of both games since Tak 1's slice 3 on w7/blockers.)
- **Why the base game does the same:** declarations and an import mark change nothing in the exe.
- **Off switch:** none.

### "No cheat unit class" is the class table's size in both games

- **Code:** `EEPlayer::Reset` (both texts), `EEWorld`'s cleanup and its `SetHackUnitClass`, `EEMHackANewUnit::Execute`
  (`Communications/EEMessage.cpp`), the cheat click in `EEUIFMainGame` (`User Interface Thread/EEUIFMainGame.cpp`).
- **What we do:** a player's `mHackUnitClass` is set, and the cheat click sends, `gUnitClassTableSize` where the
  original wrote 0x300 (Art of Conquest: 0x367); every test asks "at or above the table's size" (a value no class
  has, whatever the size), as `EEMLoadUnitData::Execute` already did (the message's test was "equal to 0x300": a
  larger type would have indexed past the table). The table only grows while
  the database loads and as the mods register their classes, before any game resets its players, so the size is one
  mark of "none" for the whole game and is never a class. Under a mod whose table is larger, 0x300 was a real class
  (the Play session's cross run: 768 against retail Art of Conquest's 871).
- **Why the base game does the same:** the base game's table is 0x300 entries, so every value and test is the
  original's.
- **Off switch:** none.

### The marked unit functions into the module (wave 7, the carry of Units)

- **Code:** declarations in `include/ee/EEUnit.h`, `EEGhostUnit.h`, `EEMap.h`, `EEUnitUtilities.h`, `EEUnitPicker.h`,
  `EEUnitBehavior.h`, `EmpireEarth.h`; the variables' declarations in Art of Conquest's units `Units/EEUnitClass.cpp`,
  `Units/EEUnitAI.cpp`, `Units/EESelectedGroup.cpp`, `Physics Thread/EEPhysics.cpp` and `EEPhysicsModel.cpp`;
  `EEUnitClass::LaunchShot` and `LaunchFromTurret` (`Units/EEUnitClass.cpp`, Empire Earth.exe 0x62028b, 0x623a53).
- **The original's behaviour:** Empire Earth's `LaunchShot` takes the unit, the target and the place; Art of
  Conquest's also a cargo unit (a paratrooper bomber's passenger, dropped in place of a new projectile).
- **What we do:** what refused the module Art of Conquest's text of a marked function is taken away by the means the
  entries above use, and nothing else:
  - a variable of the game that a carried text reads is declared `EE_DATA` (`gToHitTable`, `gF5636A4`,
    `sCloakFadeRate`, `gUnitAIWaitScale`, `gContinentManagerChecksum`, `gCollisionPeriod`, `gU531CF0`, `gU531CF4`,
    `sAreasShown`, `gGhostUnitsChanged`, `gUnitPicker`, `gWeaponToHitFactors`, `gWorldClearing`);
  - a function of Art of Conquest's alone that a carried text calls is declared in both games, the base game with no
    body and no call, so that its text comes from the tree with its caller: `EEGhostUnit::FillDockSquare`,
    `EEGetWallPiecePart`, `EEComplexUnit::IsOnOtherContinent` and `IsOnOtherContinentThan`, `EEUnitClass::IsAircraft`,
    `RTSMap::BuildAreaOutlines` with the continents and `AddOutlineEdge`, `EESearchTargetAlongList`,
    `EECreateSpaceGateEnergyWall`;
  - `LaunchShot` takes Art of Conquest's argument list in both games (Empire Earth's text of it, a marked override,
    does not read the cargo; its narrow declaration is gone), so that Art of Conquest's text is a text of the marked
    function. Its two base callers pass NULL, and `LaunchFromTurret`, whose two texts then differ in nothing but the
    attack goal's last argument written out (false, its default), is one text: its mark and its ledger line are gone.
- **Why Empire Earth's game is unchanged:** `EE_DATA` is nothing in the game's own units. A declaration with no body
  that no base text calls compiles to nothing. `LaunchShot`: a pure rewrite: the same text with one argument more
  that it does not read, passed NULL by `FireShot` and `LaunchFromTurret`; no other text of the base game calls it.
- **Consequences:** none in a base game. Under the mod the module carries more of the marked functions (the count is
  in the commits).
- **Off switch:** none.

### What held the marked functions across the folders (wave 7, the carry's blockers)

- **Code:** `EETerrainTypeTable::LoadDamageTables` (`Database/EETerrainTypeTable.cpp`, Empire Earth.exe 0x4d5ff9), one
  text; the nine functions marked in this pass, each with its line under "Functions opened for override" above
  (`EECanPriestConvert`, `EEPlayer::Pay`, and of the random map generator `CMUCreateFlatMap`, `CMUCreateTrees`,
  `CreatePlayerClumps`, `EETreeClumps::Claim`, `InitializeDefines`, `InitializeMapTypes`, `ParseLine`); declarations in
  `include/ee/EEAIPathGoalModifierBase.h`, `EEAIBoundedPathGoalModifierBase.h`, `EEAreaEffect.h`, `EECPBuildManager.h`,
  `EEAirTrafficControl.h`; `EE_DATA` on declarations in the headers and in Art of Conquest's units; the Art of
  Conquest module's `EEAoCCivilization.cpp` and `module.build`.
- **The original's behaviour:** Empire Earth scales the two scaled damage tables by 0.714 and 1.4, written in the
  code; Art of Conquest by the two values of world constant 0x59, and it takes at most 60 rows.
- **What we do:**
  - `LoadDamageTables` is Empire Earth's text in both games, its mark and ledger line gone and Art of Conquest's unit
    `Database/EETerrainTypeTable.cpp`, which held nothing else, gone: the scales are read from world value 0x59 with
    the base game's two numbers as their defaults (the entry of the damage scales above), so the number is data's.
  - Declared in both games, the base game with no body and no call, so that a carried text's callee comes from the
    tree: `EEAIPathGoalModifierBase::GetStepCost`, `IsSeaBlocker` and `IsLandBlocker`; `EEAIBPGModifierSpace`'s
    constructor and its two slots (the base game makes no object of the class, so its table is made where they are
    defined, a mod's module); `EEAreaEffect::IsInRange`; `EEIsSpaceDockSiteOpen`;
    `EEAirTrafficControl::GetFreeCargoWeight`.
  - The tokens of Art of Conquest's four map script words (`kRMTokenIsSpaceMap`, `kRMTokenNumMoons`,
    `kRMTokenMoonSize`, `kRMTokenMoonResources`, `include/ee/EERandomMapIDs.h`) are declared in both games, at their
    numbers, so that the module carries its texts of `InitializeDefines` and `ParseLine`. The base game's own texts
    add no such word and have no case for one; with the mod its scripts' words are read, and none of Empire Earth's
    55 retail map scripts holds one of them. `tools/medium.py` no longer takes the words from the tokens only Art of
    Conquest's build declared: it takes the names Art of Conquest's `InitializeDefines` adds and the base generator's
    does not, and checks, as before, that no retail script names one and no map has space (the owner's ruling, by the
    orchestrator, 2026-11-23: what must hold is the data fact, not the absence of the declaration).
  - `EE_DATA` on the variables a carried text reads (`gAmbientSoundEnabled`, `gArtificialIntelligence`,
    `gDCGameSpeed`, `gEmptyString`, `gFontTahoma10`, `gFontTahoma12`, `gFortressUnloadCost`, `gGameVariants`,
    `gGameWindowHeight`, `gGameWindowWidth`, `gInCinematic`, `gInstance`, `gTextureManager`, `gU4E9220`,
    `sCloudTexture`, `EEE3DFarm::sCircleBuilt`, `EETerrainTable::sTable`, `gDefaultCampaignUser`, `gGameResources`,
    `gMapTypes`, `gNumSpaceTiles`, `gTextureMipLevelsToDrop`, `gTexturePixelDepth`, `gToHitTable`).
  - The module's `ApplyPower` passes NULL for the researching unit (Art of Conquest's own text does), now that the
    tech tree's `Research` takes it in both games; its build description names `EEPlayer::CanAffordSingleResource`
    and `CanAffordScaled` as pairs a hook carries whole (can_afford), so that they do not refuse their callers.
- **Why Empire Earth's game is unchanged:** `LoadDamageTables`: Empire Earth's text, unchanged. Art of Conquest's
  build now runs it: the same two numbers multiplied the other way round (a product does not depend on the order),
  read from its own world table, and its table has fewer rows than either bound. The declarations compile to
  nothing in a game that does not call them; `EE_DATA` is nothing in the game's own units; a mark leaves the game's
  own text in its slot.
- **Guards left without a mark, and why** (the strip rehearsal's list):
  - inline and local helpers, which cannot take a mark and come from the tree with the marked text that uses them:
    `EEUUTargetSearch::Score` (its `IsCandidate` one text since 2026-12-10), `TrackVisibleEdges`,
    `EECPCMSameContinent`'s constructor and call operator, `EEMAttackUnit`'s two-argument constructor,
    `EEUIEHKUnitSelection`'s constructor, `GETerrainMesh::GetWaterMaterialCount` and `GetWaterMaterialList`;
  - `RTSMap::BuildAreaOutlines`: the base game's form has no Art of Conquest text (its wider one is another function,
    which comes with its marked caller `EESelectedGroup::ShowSelectionAreas`);
  - the five clump constructors (`EEClumps`, `EEFlatClumps`, `EEIslandClumps`, `EELandClumps`, `EETreeClumps`): Art of
    Conquest's take other argument lists and keep `mType` in the parent, so a mark could not be overridden by its
    text; they come with their marked callers once the clump classes have one layout in both games;
  - `DX7Rasterizer::DrawTerrainMaterial`: its unit is the retail display plug-in's text, which this build does not
    compile;
  - `EERun`: the program's start, which runs before any mod is loaded; Art of Conquest's differences are its window's
    name and the order of two calls, and the one exe keeps Empire Earth's;
  - `EEInitPhysicsModels`, `EECalamityManager::LoadCalamityClasses`, `EEUnitClass::CreateUnitClasses`: the registries
    their base texts ask; `EEUnitRoleRule`: the roles' base rules, Art of Conquest's from its data; `EEPhysics::Tick`:
    the hook player_tick (no handler runs Art of Conquest's Just In Time Manufacturing timer yet); `EEComplexUnit`'s
    constructor: nothing to carry.
- **Consequences:** none in a base game.

### An epoch's techs: both games' storages in both games

- **Code:** `EETechTreeEpoch` (`include/ee/EEPlayer.h`): `mNodes`, Empire Earth's vector, and `mNodesByID`, Art of
  Conquest's map by id (its `mNodes`, renamed in `src/Art of Conquest/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`), in
  both games; `DeleteNodes` declared in both games; `ResearchAll(inAllNodes)` and `ResearchKind(inKind, inEpochOnly)`
  take Art of Conquest's argument lists in both games (Empire Earth's texts do not read the flags; their callers in
  `EETechTree::ResearchToEpoch` and `EEComputerPlayer`'s epoch entry pass false and true, which ask what Empire
  Earth's texts do). `tools/game_layouts.py` no longer lists the class. The Art of Conquest module's build names the
  functions that touch either member as one group (`Together.epoch`, `src/Art of Conquest/Mod/module.build`).
- **The original's behaviour:** Empire Earth keeps an epoch's techs in a vector indexed by id less the first id; Art
  of Conquest in a map of node pointers by id.
- **What we do:** each game's texts read their own member: the base game never touches the map (structure only: it
  is constructed empty and destroyed empty); under the Art of Conquest mod every function that reads or writes either
  member runs Art of Conquest's text, or none does (the group), so the map holds the techs and the vector stays empty.
  Empire Earth's storage is not rewritten.
- **Why the base game does the same:** its texts are unchanged but for the two flags they do not read; the map is an
  empty member.
- **Off switch:** none.

### A tech's record is read by one text of both games

- **Code:** `EETechTreeNode::Load` (`src/Empire Earth/Tech Tree/EETechTreeNode.cpp`) is Art of Conquest's text in both
  games (its copy and Empire Earth's text gone, the mark and its ledger line gone). `EETechTreeEpoch::LoadRecord`
  (`src/Empire Earth/Tech Tree/EETechTreeEpoch.cpp`, declared in `include/ee/EEPlayer.h`), one text of both games,
  holds the lines both games' `EETechTreeEpoch::Load` texts had alike: the epoch's record and the unit classes after
  it; both Loads call it and keep only how they store the epoch's nodes.
- **The original's behaviour:** each game's Loads read a record of the tech tree file by its bytes (`FSFile::Read`
  into an `EETechTreeRecord`: Empire Earth 0x108 bytes, Art of Conquest 0x10c). Art of Conquest's node Load gives a
  tech no epoch when the record's "researched with the epoch" is off and it names no prerequisite; Empire Earth's
  every tech an epoch.
- **What we do:** the record is read only by texts of the exe, each game by its own record (ee/EETechTreeRecord.h):
  the Art of Conquest module's epoch Load asks the exe's `LoadRecord`, and the node's Load is the exe's, so under the
  mod the base game's file is read by the base game's layout, never by Art of Conquest's. The node's text asks the
  record's word by its accessor (`IsResearchedWithEpoch`: Art of Conquest's line its field, Empire Earth's a running
  mod's epoch word, else yes); its research delay is set to 0 after the read, which the constructor gave already.
- **Why the base game does the same:** with no mod's word the accessor answers yes, so no tech is without an epoch,
  as Empire Earth's text had it; with a mod's word the next line set it alike in both texts. `LoadRecord` is the base
  Load's own lines in their order. A node is loaded once, fresh, so its delay was 0.
- **Off switch:** none.

### Art of Conquest's whole units under the mod: the continental chain search's headers in both games (wave 7)

- **Code:** `include/ee/EEAIAStarGraphContinentalChainGoal.h` and `include/ee/EEAIAStarGraphTerrainStorage.h`, moved
  from `src/Art of Conquest/include/ee` (the texts unchanged, each with its DEVIATION line);
  `EEAIAStarGraphStorage::Push` and `Pop` declared in both games (`include/ee/EEAIAStarGraphStorage.h`).
- **The original's behaviour:** only Art of Conquest's build declares the continent chain search (its
  `EEAIContinentManager::NumberContinentChains` numbers the chains of continents a unit's terrains connect).
- **What we do:** the two classes are declared in both games, so that the mod's module compiles Art of Conquest's texts
  that chain the continents (`NumberContinentChains`, whose caller `EEAIContinentManager::BuildRegions` is marked) and
  its unit `AI Thread/EEAIAStarGraphContinentalChainGoal.cpp`, one of the units the strip takes out of the exe's lists.
- **Why the base game does the same:** declarations only: the base unit `AI Thread/EEAIContinentManager.cpp` includes both headers (carry-ai,
  for the module's view of `NumberContinentChains`), but no body is added to the exe and no layout of the game's
  classes changes.
- **Off switch:** none.

### The sea walkers' step cost: Art of Conquest's wider slot in both games

- **Code:** `EEAIPathGoalModifierSea::GetCost` and `EEAIBPGModifierSea::GetCost`
  (`AI Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, Empire Earth.exe 0x412fe7, 0x4136b9; marked) and their
  declarations (`include/ee/EEAIPathGoalModifierBase.h`, `include/ee/EEAIBoundedPathGoalModifierBase.h`).
- **The original's behaviour:** Empire Earth's sea modifiers override the narrower slot, the step alone; Art of
  Conquest's the wider one, which also has the parent tile, and its texts price a turn by it.
- **What we do:** both games' sea modifiers override the wider slot, as the wall pather's already did. Empire Earth's
  texts keep their bodies and do not read the parent tile; the mark is on that slot, so the Art of Conquest module's
  texts replace them.
- **Why the base game does the same:** both path goals ask the wider slot, whose base body called the narrower one,
  so both reached these same bodies; nothing else calls the narrower slot of a sea modifier.
- **Off switch:** none.

### The class table's size where its number was written out (retail multiplayer read, wave 7)

- **Code:** 29 lines that wrote `EE_AOC_VALUE(0x300, 0x367)` or `EE_AOC_VALUE(0x2ff, 0x366)` in texts both games share:
  `EEPlayer.cpp` (thirteen: the class media, buttons, sounds and upgrades by class, which read the size of the store
  they index, `mUnitClassUpgrades`, that `Reset` makes the table's), `EEComputerPlayer.cpp` (two),
  `EECPResourceManager.cpp`, `EEUnitSet.cpp`, `EECheatCodes.cpp`, `EERandomMap.cpp` (three), `EESETSObject.cpp`,
  `EESEUnit.cpp`, `EESMObject.cpp`, `EETechTree.cpp`, `EEUIFMainGame.cpp`, and the selection's "any unit type"
  (`EEALasso.cpp`, `EESEUICTriggerSelectUnits.cpp`, `EEUICSelectUnits.cpp`).
- **The original's behaviour:** Empire Earth's table has 768 entries (Art of Conquest's 871); the loops run over it
  and the bounds guard the per-class store by that number; "any unit type" in a selection is the last entry, 0x2ff
  (0x366). The selection's value goes on the wire (`EEMSelectUnits`).
- **What we do:** each reads `gUnitClassTableSize` (less one for "any unit type"); the signed comparisons stay
  signed. The stores they guard follow the same size (`EEPlayer::Reset` sizes `mUnitClassUpgrades` by it; the
  others index `gUnitClassTable`).
- **Why the base game does the same:** with Empire Earth's data the table is the original's 768 entries (the data
  fact of `tools/data_facts.py`, unit_class_table), so every number read is the original's. With the Art of
  Conquest mod the module grows the table to 871 first, so the numbers are retail Art of Conquest's, on the wire too.
- **Consequences:** under the mod a player counts, limits, upgrades and selects Art of Conquest's units of types 768
  to 870, which were refused. Not run.
- **Off switch:** none.

### A selection's sixth kind of group, Art of Conquest's space units (retail multiplayer read, wave 7)

- **Code:** `EEMAddPatrolPoint`, `EEMAttackGround`, `EEMExplore`, `EEMHealUnit`, `EEMLoadGarrison`, `EEMPathTo` and
  `EEMPatrol` `::Execute` (`Communications/EEMessage.cpp`): each was one text looping over the formation slots to
  `EE_AOC_VALUE(5, 6)`; now Empire Earth's text (to 5) is marked and Art of Conquest's (to 6) is in its tree.
- **The original's behaviour:** a received order splits the sender's selection into a group per formation slot,
  four in Empire Earth, five in Art of Conquest (slot 5: the space units, `EEActiveGroup::IsInFormationSlot`).
- **What we do:** two texts, the base's marked, so that under the mod the module's run the fifth slot. One value
  would not do: each pass makes a group and `Fill` sorts the selection again, so a base game's extra empty pass is
  not shown neutral.
- **Why the base game does the same:** its texts are the original's, the number written as 5.
- **Consequences:** under the mod, once the module carries them, a selection's space units get these seven orders.
  Not linked here, so the carry is not yet shown.
- **Off switch:** none.

### A mod states the online lobby community it plays in (retail multiplayer, the owner's ruling 2026-11-23)

- **Code:** `EELobbyInit` (`WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyInit.cpp`): the community it gives
  `LobbySetProductName` is `EEModLobbyCommunity` (`Mods/EEModJoin.cpp`): mod.ini's `Community` of the running
  simulation mods, the later in the load order's (`EEModManager::GetCommunity`; Mods\mods.log names the one taken and
  the others), else the game's own. The Art of Conquest mod states "EEAOC".
- **The original's behaviour:** each game logs into its own community, Empire Earth's "EmpireEarth" and Art of
  Conquest's "EEAOC" (a community's CD keys are its own).
- **What we do:** a mod that stands for an original game states that game's community beside its version text
  (`GameVersion`) and window title (`WindowTitle`), so its players are listed where that game's are. Only the room:
  whether a retail player and ours then join each other is the join check's (version text and install sum), and
  the install sum is not stated yet (phase4\handoff\wave7\retail_multiplayer.md says what still stands).
- **Why the base game does the same:** with no mod stating one, the game's own community.
- **Off switch:** none.

### A routing message an op cannot read is written to routing.log (diagnosis)

- **Code:** `RoutingConnection::MsgCallback` (`WONAPI/WONRouting/RoutingConnection.cpp`), its `catch` of a
  `ReadBufferException`: `RoutingLogUnreadable` appends to `routing.log` in the data root the time, the op the message
  was handed to (its class), whether it was an unsolicited one, the status it is finished with, and the whole
  message in hex.
- **The original's behaviour:** the op is finished with the status the last op's `HandleReply` gave, often
  `WS_RoutingOp_DontWantReply` from an op the message was not for, so the lobby shows that ("Routing Failure (Code:
  WS_RoutingOp_DontWantReply)", seen on the room list query as the lobby reconnects after a match) and nothing says
  which bytes could not be read.
- **What we do:** the same, and the log line.
- **Why the base game does the same:** the dispatch and the finish are unchanged; the file is written only when a
  message cannot be read.
- **Off switch:** none.

### A saved option's "random epoch" is the file layout's original game's (the owner's ruling 2026-11-23)

- **Code:** `EEGameOptions::Load` and `Save` (`Empire Earth/EEGameOptions.cpp`) give `EEEpochFromSaved` /
  `EEEpochToSaved` the random value `EEModSavedEpochCount` (`Mods/EEModSaveLayout.cpp`) answers for the file's
  version: the standing mod layout's original epoch count, which the mod gives as it registers the layout
  (`EEModHost::mRegisterSaveLayout`'s fourth argument; Art of Conquest's: 15), when the version is its layout's;
  else the game's own, 14.
- **The original's behaviour:** the saved options hold an epoch number with "random" as the game's epoch count:
  Empire Earth's 14, Art of Conquest's 15 (its Space being 14).
- **What we do:** the saved form is the stable id with that random value, so a retail Art of Conquest save reads
  under the mod with its own random and Space, a save of ours under the mod is written so, and a retail Empire Earth
  save (no layout standing, or a version that is not the layout's) keeps 14.
- **Why the base game does the same:** with no mod's layout the value is 14, the number the code wrote before.
- **Off switch:** none.

### Strip readiness: the three two-valued constants Art of Conquest's texts named

- **Code:** `EEUnitClass::EEUnitClass(EEUnitClassRecord*, ...)`'s loop over the epochs a mod added (both games'
  texts: `src/Empire Earth/Units/EEUnitClass.cpp`, `src/Art of Conquest/Empire Earth/Units/EEUnitClass.cpp`);
  `EEDbObject::mRecord` (`ee/EEDbObject.h`) and `EEDbObject::Load` (`src/Empire Earth/Database/EEDbObject.cpp`);
  `EEUIFMGStatusBox::sIconBitmaps` (`ee/EEUIFMGStatusBox.h`, its definition), `LoadIcons` and `UnloadIcons` marked;
  the module's `src/Art of Conquest/Mod/EEAoCStatusBox.cpp` (new).
- **The original's behaviour:** three values that differ between the games and that Art of Conquest's texts name:
  the original's epoch count (14 / 15), the unit record's bytes (0x79c / 0x7a8), the status box's icons (48 / 50).
  Once the switch is stripped a text the module carries would compute with Empire Earth's value, unseen (the strip
  dry run: `tools/game_switch.py ready`, its count 1).
- **What we do:**
  - the loop over the epochs a mod added starts at 0, not at kOriginalEpochCount: an epoch of the game's own has no
    source (`EEModGetEpochSource`: -1), so it names no count; under the Art of Conquest mod the epoch it adds (its
    Space Age) is reached, where 15 would have passed it by;
  - `EEDbObject::mRecord` is Art of Conquest's 0x7a8 bytes in both games, and `Load` reads the game's record into it,
    `sizeof(EEUnitClassRecord)` (Empire Earth's 0x79c, Art of Conquest's 0x7a8: the record's own two layouts);
  - `sIconBitmaps` holds Art of Conquest's 50 in both games; Empire Earth's text loads, reads and releases the 48
    its cells table holds; the module defines the marked `LoadIcons` and `UnloadIcons` as the game's text (`$base`)
    and Art of Conquest's two icons (48, 49), which its carried `Fill` and `Refresh` show.
- **Why the base game does what it did (a pure rewrite, section 41 (c), and structure):** the loop: the epochs below
  the original count have no source, in every game (`mEpochSources` holds the epochs a mod added, none without a
  mod), so the loop does what it did. `mRecord`: `Load` reads 0x79c bytes as before (the record's size in Empire
  Earth's build, its static_assert); no base text reads past the record (every reader casts it to
  `EEUnitClassRecord`); the 12 bytes more of each object are never read or written. `sIconBitmaps`: every loop over
  it counts `kIconCount`, the cells Empire Earth's table holds (48); the two entries more stay empty, unread. No
  base loop or read or written byte follows a wider value. The Art of Conquest build: 15 epochs (the loop: no mod,
  no source), 0x7a8 bytes (its record's size, as before), 50 icons (its 50 cells, as before).
- **Consequences:** none in a base game. With the Art of Conquest mod: its added epoch's research buildings, its two
  icons. Not linked in this slice, not run.
- **Off switch:** none.

### Strip readiness: Art of Conquest's declarations its texts need, in both games

- **Code:** the exe's headers: `EEAEManager::FindEffectAtTile`, `EEAIContinentManager::NumberContinentChains`,
  `EEAIPathGoalModifierBase::IsSeaBlocker` and `IsLandBlocker`, `EEAirTrafficControl::GetFreeCargoWeight`,
  `EECPAttackGroup::AssignSpaceTask` and `FindSpaceTarget`, `EEIsSpaceDockSiteOpen`, `EECPBuildManager::FindSpaceSite`
  and `FindSpotNearTownCenter`, `EEComputerPlayer::SetSpaceDockMax` and `SetUnitsPerSpaceDock`,
  `EEMap::AddOutlineEdge`, `EETechTreeEpoch::ResearchAll(bool)` and `ResearchKind(long, bool)`, `EEFn24E68F`,
  `EEGetDockShipPlacement`, `EEFindDockShipPlacement` (each a function, none virtual), and the variables
  `gSpaceUnloadSoundID`, `gAOCRomanChecksum`, `gAOCPacificChecksum`, `gAOCAsianChecksum`; the module's
  `src/Art of Conquest/Mod/EEAoCMod.cpp` (the four variables).
- **The original's behaviour:** each was declared in Art of Conquest's build alone (an `EE_AOC_ONLY` line); the
  strip deletes those lines, so a text of Art of Conquest's that names one could never come with its mod
  (`tools/game_switch.py ready`, its count 2).
- **What we do:** each is declared in both games, the line `// DEVIATION (AoC as a mod): Art of Conquest's function
  (variable), declared in both games` above it. A function has no body in the base game (the module brings Art of
  Conquest's text with the texts that call it); a variable has no definition in the exe and the module defines it
  with Art of Conquest's value (its campaigns' checksums 1, until its own reading of them; the unload sound 498).
- **Why the base game does what it did:** a declaration only: no base text names any of them, so nothing is called,
  read or written (the exe links as before, with no reference to them). `ResearchAll(bool)` and `ResearchKind(long,
  bool)` stand beside Empire Earth's `ResearchAll()` and `ResearchKind(long)`; every base call has the base
  signature's arguments, so overload resolution chooses what it chose. The Art of Conquest build: the same
  declarations it had, its own definitions.
- **Left (ready's count 2: 16), each needing another form than a declaration:** fields of on-disk records the one
  exe's files have no place for (`EEUnitClassRecord::mCanMoveInSpace`, `mPackedType`, `mRemainsType`: a data form,
  as the units' own numbers, and Art of Conquest's texts reading it; the effect's and the tech's: the entry "Strip
  readiness: the tech record's and the effect record's fields"); the random map generator's four tokens
  (`kRMTokenIsSpaceMap` ...: with the generator's unmarked guards); the scenario editor's `mUseCarbonCheckBox` (out
  of scope); `GETerrainMesh::NumSpaceCliffTextures` and `SetSpaceCliffTextures` (a class of the engine, LLE_API: a
  module cannot give it a body); `EEUCLandable`, `FlyOffMap`, `EECreateCarrierAircraft` (the airplane header Art of
  Conquest replaces whole: with the airplane's guards).
- **Consequences:** none in a base game. Not linked in this slice, not run.
- **Off switch:** none.

### Strip readiness: the tech record's and the effect record's fields Empire Earth's records have not

- **Code:** `EETechTreeRecord::IsResearchedWithEpoch` (`ee/EETechTreeRecord.h`) and `EEEventEffect::RunsOnLoad`
  (`ee/EEEvent.h`), one line per game each, asked by Art of Conquest's `EETechTreeNode::Load` and by both games'
  `EEEvent::RunEffect`; `ee/EEModOwnNumbers.h` (new, narrow: the rows' own numbers and a tech's epoch word, which the
  record headers include in place of the mod manager); the rows' own numbers generalised (`EEModOwnNumber`,
  `EEModGetOwnNumber`, `EEModGetOwnNumberOr`; `EEModTable::HasOwnNumber`; `EEModDatabase::ReadOwnNumbers`: a unit's
  keyed by its unit type, another table's row by its place), with the effects' `run_on_load` (`kModOwnNumbers`,
  `Mods/EEModTable.cpp`); `tools/data_mod.py` (the Art of Conquest mod's data writes `run_on_load = 0` on each of its
  effects whose record says 0: 807 of 2000).
- **The original's behaviour:** Art of Conquest's tech tree record (0x10c bytes) has two fields more in its middle,
  available / researched with the epoch; its effect record (0x58) has a run-on-load byte and more after Empire
  Earth's 0x44. Its texts read them; Empire Earth's records have no place for them.
- **What we do:** the records stay each game's file record (the table specs are made of them, tools/eedata). Each
  question is the record's, one line per game, and each line asks what its game's data holds: Art of Conquest's line
  its record's field; Empire Earth's a running mod's data, with the original's answer where no mod gives one. A
  tech is researched with its epoch unless a mod's `epoch` says it has none (`EEModGetHasNoEpoch`, which
  tools/data_mod.py writes from that field); an effect runs while a save loads unless a mod's `run_on_load` says 0
  (the effect asked by its place in the table, `RunsOnLoad(inEffect)`). Empire Earth's `RunEffect` asks it too, so a
  mod may use the field in a base game. Under the Art of Conquest mod the module's texts read the one exe's records,
  the layout of the mod's files, and the two words come from its data. No accessor only returns a constant.
- **Why the base game does what it did (a pure rewrite, section 41 (c)):** the records and every read of them are as
  before; with no running mod no own number or epoch word is given, so `RunsOnLoad` answers yes and `RunEffect`'s
  test passes wherever it passed, and no base text asks `IsResearchedWithEpoch`. A unit's own numbers read as
  before (0 where no script gave one). The Art of Conquest build: its lines read its records' fields, as its texts
  did.
- **Consequences:** none in a base game. The epoch group's Load and Art of Conquest's RunEffect no longer name a
  field Empire Earth's records lack (the module's carry: its next link). Not run.
- **Off switch:** none.

### Strip readiness: the unit record's three fields, the editor's carbon check box, the terrain mesh's space cliffs

- **Code:** `EEUnitClassRecord::CanMoveInSpace`, `GetPackedType`, `GetRemainsType` (`ee/EEUnitClassRecord.h`, one line
  per game), asked by Art of Conquest's `EEUnitClass` ctor and `CreateUnitClasses`; the units' own numbers
  `can_move_in_space`, `packed_type`, `remains_type` (`kModOwnNumbers`, `ee/EEModManager.h`); `tools/data_mod.py`
  (`RECORD_NUMBERS`: the Art of Conquest mod's 11 units that move in space); `EESEGamePage::mUseCarbonCheckBox`
  (`ee/EESEPlayerControls.h`) and `tools/game_layouts.py`; `GETerrainMesh::NumSpaceCliffTextures` and
  `SetSpaceCliffTextures` (`lle/GETerrainMesh.h`, Art of Conquest's tree's `Low-Level Engine/Graphics Engine/
  GETerrainMesh.cpp`).
- **The original's behaviour:** Art of Conquest's unit record has three fields Empire Earth's has not (moves in
  space, the packed and the remains unit types; the last two 0 on every unit of its tables); its scenario editor's
  game page has a carbon check box; its terrain mesh has two inline members for the space cliff textures.
- **What we do:** the record's three by accessors, as the tech and effect records' (the entry before): Art of
  Conquest's lines read its fields, Empire Earth's answer a running mod's own numbers of the unit and else 0 (no
  unit moves in space, packs or leaves remains); the mod's data gives its 11 space units `can_move_in_space = 1`.
  The check box is a member of both games (structure). The two members are inline in both games, Art of Conquest's
  out-of-line copies gone (the original's were inline: 0x10012996, 0x100129af).
- **Why the base game does what it did:** no base text asks the accessors, names the check box or calls the two
  members (the member they touch, `mSpaceCliffTextures`, was in both games already); the editor's page object is 8
  bytes longer, which nothing saves or reads. The Art of Conquest build: its accessors read its fields; its member
  stays; the two inline members compute what its out-of-line ones did.
- **Left (ready's count 2: 7):** the random map generator's four tokens (ruled: declared in both games; tools/medium.py
  checks the retail scripts instead: Tak 1); `EEUCLandable`, `FlyOffMap`, `EECreateCarrierAircraft` (the airplane
  header Art of Conquest replaces whole: with the airplane's guards; the plainest form is Art of Conquest's airplane
  hierarchy as the module's own classes, EEUCLandable between, as the design's EEUCAirplane step says).
- **Consequences:** none in a base game. Not linked in this slice, not run.

### The refusals no session owns: variables and declarations the module's texts need (wave 7)

- **Code:** `EE_DATA` on `gFortressUnloadCost` (`ee/EEUCFortress.h`), `gFontArial18` and `gCampaignEEDemo`
  (`ee/EmpireEarth.h`), `gArtificialIntelligence` (`ee/EEArtificialIntelligence.h`), `gMusicManager`
  (`ee/EEMusicManager.h`), `gGameVariants` (`ee/EEGameVariant.h`, `ee/EEWorld.h`), and on Art of Conquest's own
  declarations of `gFortressUnloadCost`, `gEmptyString`, `gDamageTableScaled2`, `gAmbientSoundEnabled`, `gDCGameSpeed`
  and `gInCinematic` (its units' extern lines); then `gCampaignEELearning` (`ee/EmpireEarth.h`), `gEventEffects` and
  `EEEvent::sEvents` (`ee/EEEvent.h`), `gU531934` (`ee/EESETSConditionControls.h`, `ee/EESETSEffectControls.h`),
  `gGraphics` (`ee/EEGraphics.h`), `gGameResources` (`ee/EEUIEPostGameSummaryEvents.h`), and every variable Art of
  Conquest's units of the refused texts declare extern (its `EECPExplorationManager.cpp`, `EETerrainTypeTable.cpp`,
  `EEWorld.cpp`, `EEUIFMGStatusButton.cpp`, `EEUserInterface.cpp`, `Empire Earth.cpp`, `EEGraphicObject.cpp`,
  `EEUIFScenarioEditor.cpp`, `EEUICCommandUnits.cpp`, `EEMap.cpp`, `EEComplexUnit.cpp`). (`EEEvent::Trigger` and
  `RunEffect` take Art of Conquest's argument list in both games: the entry of w7/carry.)
  `EEAIPathGoalModifierBase::GetStepCost` (`ee/EEAIPathGoalModifierBase.h`) and `EEAIBPGModifierSpace`'s ctor and its
  two slots (`ee/EEAIBoundedPathGoalModifierBase.h`), Art of Conquest's, declared in both games (the base game has no
  body and makes no space modifier, so no table of the class is made in the exe). `EE_DATA` also on `gEventsEnabled`,
  `gU52A280`, `gU531930` and `gWonNet` where they are declared.
- **The original's behaviour:** only Art of Conquest's build declares the space modifiers' members.
- **What we do:** the module's texts of the game's marked functions read these variables from the exe and call the space
  modifiers' members, which the module brings from Art of Conquest's tree.
- **Why the base game does the same:** `EE_DATA` is empty in the exe; the declared members have no body in the base game
  and no base text calls them or makes a space modifier.
- **Off switch:** none.

### Strip readiness: the unit record's special attack, and its other fields that differ

- **Code:** `EEUnitClassRecord::HasSpecialAttack` (`ee/EEUnitClassRecord.h`, one line per game), asked by Art of
  Conquest's `EEUnitClass` ctor; the units' own number `has_special_attack` (`kModOwnNumbers`, `ee/EEModOwnNumbers.h`);
  `tools/data_mod.py` (`RECORD_NUMBERS`: the Art of Conquest mod's 6 units with one).
- **The original's behaviour:** Art of Conquest's unit record has a special attack byte (+0x7a4) Empire Earth's has
  not; its ctor copies it into the class.
- **What we do:** as the record's other three fields (the entry "the unit record's three fields"): Art of Conquest's
  line reads its byte, Empire Earth's asks the unit's own number, else no special attack. The record's other fields
  that differ need nothing: `mUnused18` and `mUnusedFlag5` (Art of Conquest's) are read by no text of either game, and
  `mPopLimitBonus` (Empire Earth's) by Empire Earth's ctor alone, which reads the one exe's record.
- **Why the base game does what it did:** no base text asks the accessor. The Art of Conquest build: its line reads
  its byte, as its ctor did.
- **Consequences:** none in a base game. Not run.
- **Off switch:** none.

### The random map's clump classes and terrain regions have one layout in both games

- **Code:** `EEClumps`, `EEFlatClumps`, `EELandClumps`, `EEIslandClumps`, `EETreeClumps` (their headers and units under
  `Random Map/Random Map Generators/Default`; the constructors Default.dll 0x10007b58 and its four derived ones),
  `EELandClumps::IsNearOtherClumps` (Art of Conquest's Default.dll 0x10009a4a); the constructors' three callers
  `CMUCreateFlatMap`, `CMUCreateTrees` (`CMU Map Generator.cpp`) and `CreatePlayerClumps` (`Default.cpp`);
  `EERMTerrainRegion` (`include/ee/EERandomMap.h`) and Art of Conquest's texts that read it (`EERandomMap::Generate`,
  `PaintTiles`, `ParseLine`); `tools/game_layouts.py`; the Art of Conquest module's `EEAoCCivPowers.cpp`.
- **The original's behaviour:** Empire Earth's clump classes each keep their own type (`mType`, the player or the
  grower's kind) and their constructors take a total size; its land clumps copy the map's water border and its
  island clumps the map's team growth flag. Art of Conquest keeps the type in the parent, takes no total size and no
  team growth flag, copies neither, and has one slot more (`IsNearOtherClumps`); its tree clumps take a tree per tile
  (type -1) on a planets map. A terrain region's bounds are fractions in Empire Earth (the script's numbers times
  0.01) and whole numbers in Art of Conquest.
- **What we do** (the owner's ruling by the orchestrator, 2026-11-23: every such layout one, structure only):
  - The clump classes are Art of Conquest's in both games: `mType` in `EEClumps`, set by its constructor; the five
    constructors are Art of Conquest's texts in both games, their copies gone (its units `EEClumps.cpp`,
    `EEFlatClumps.cpp`, `EEIslandClumps.cpp` and `EELandClumps.cpp`, which held nothing else, gone); Empire Earth's
    members `mWaterBorder` and `mTeamGrowth` are gone; `IsNearOtherClumps` is Art of Conquest's text in both games.
    The three callers, marked functions that keep Empire Earth's text, pass the new lists (no total size, no team
    growth flag).
  - `EERMTerrainRegion` holds both games' bounds under two names: `mFrom` and `mTo`, Empire Earth's fractions, which
    its texts set and compare as before; `mFromPercent` and `mToPercent`, Art of Conquest's whole numbers (its
    `mFrom` and `mTo`, renamed in its three texts), 0 where nothing sets them. `tools/game_layouts.py` no longer
    lists the struct as differing.
  - The module answers player_tick with Art of Conquest's Just In Time Manufacturing timer (`EEPhysics::Tick`'s
    block, at the place where the base text announces the tick): the form of that pair, which had no handler.
- **Why Empire Earth's game is unchanged (how I know, each by reading every use):**
  - the total size: `EEClumps`' constructor did not read it (its text set the target size, the count and the grow
    count from the other arguments), and the derived constructors only passed it on;
  - `mType`: the parent's constructor sets it to the value each derived constructor gave its own (the flat and
    tree clumps' type, the land clumps' player), before any text reads it; the other texts of the classes, one text
    already, read `this->mType`, which was the derived member and is the parent's now;
  - `mWaterBorder` and `mTeamGrowth`: written by the two constructors and read by no text (the land clumps ask
    `theMap->mWaterBorder`, the island clumps `this->mMap->mTeamGrowth`: searched over both trees);
  - the tree clumps' type -1: only on a map whose characteristics have the planets bit, and no retail map script of
    the base game names a space characteristic (`tools/medium.py` checks the 55 scripts), so the base game draws
    its tree type from the generator as before, the same draw at the same place;
  - `IsNearOtherClumps`: nothing of either game calls it; it takes the class's last slot, after every slot the base
    game has;
  - `EERMTerrainRegion`: nothing copies, sizes, clears, saves or loads the struct but the vector that holds it
    (searched: `ParseLine` fills a local and pushes it, `PaintTiles` reads its members by name), so its two members
    more are read by no base text; the base `ParseLine` and `PaintTiles` are unchanged.
- **Consequences:** none in a base game. The module's texts of the random map generator and its callers of the
  clump constructors now compile against the exe's classes.
- **Off switch:** none.



### An event is triggered with the researching unit in both games

- **Code:** `EEEvent::Trigger` and `RunEffect` (`Scenario Manager/EEEvent.cpp`, Empire Earth.exe 0x5ba072, 0x5ba0d2),
  `ConvertEventUnits` (the same unit, 0x5ba59d), their declarations (`include/ee/EEEvent.h`);
  `EETechTreeEpoch::AddSOL` (`Tech Tree/EETechTreeEpoch.cpp`, 0x5bd9b8) and `EETechTreeNode::SetObsolete`
  (`Tech Tree/EETechTreeNode.cpp`, 0x5bf4c8); the calls of `Trigger` in `EETechTreeEpoch::MakeObsolete`,
  `UpdateAvailability` and `Research` and in `EETechTreeNode::SetPrerequisite` and `ResearchNode`.
- **The original's behaviour:** Empire Earth triggers an event for a player and a tech; Art of Conquest also with
  the unit that researched it, which `RunEffect` passes to the one effect that reads it, the conversion of units
  (kind 0x13: its text converts that unit alone where the effect names a unit set).
- **What we do** (the owner's ruling by the orchestrator, 2026-11-23): `Trigger`, `RunEffect` and `ConvertEventUnits`
  take Art of Conquest's argument lists in both games. `Trigger` and `RunEffect` are then one text (their two texts
  differed in passing the unit on and in nothing else), their marks and ledger lines gone. `ConvertEventUnits` keeps
  Empire Earth's text, a marked override, which does not read the unit. Every caller in Empire Earth's texts passes
  NULL, what the narrow form meant. `AddSOL` and `SetObsolete`, whose two texts then differ in nothing, are one text,
  their marks and ledger lines gone.
- **Why Empire Earth's game is unchanged:** a pure rewrite. The unit reaches one reader, `ConvertEventUnits`, whose
  Empire Earth text ignores it; `Trigger` and `RunEffect` do with their other arguments what they did (shown by
  comparing the two games' texts with their comments taken out: the same but for the unit passed on); the seven
  callers pass the arguments they passed, and NULL.
- **Consequences:** none in a base game. The module's texts of the tech tree's functions that trigger events are
  texts of the exe's `Trigger` now.
- **Off switch:** none.

### Art of Conquest's airplane family is its module's own classes

- **Code:** the Art of Conquest module (`src/Art of Conquest/Mod`): `EEAoCAirplaneHeaders.h`, `EEAoCAirplaneClasses.cpp`,
  `ee/EEAoCAirplaneCtors.h`, `Classes/EEUCLandable.cpp`, `EEUCAirplane.cpp`, `EEUCAirAnimal.cpp`,
  `EEUCPlanetSpaceship.cpp` and `EEUGUnloadTransport.cpp`; Art of Conquest's `Units/EEUnitClass.cpp` (the family's
  inline ctors, now the header's); the game's `EEUCAirplane::ActionChanged`, `ApproachRunway` and `Update`
  (`Units/EEUCAirplane.cpp`, Empire Earth.exe 0x5fbba0, 0x5fe6aa), their marks; `EEUCLand::ActionChanged` and
  `CallParatroopPlane` (`include/ee/EEUCLand.h`, `Units/EEUCLand.cpp`); `EECreateCarrierAircraft`'s declaration
  (`include/ee/EEUCAirplane.h`).
- **The original's behaviour:** Empire Earth's airplane (`EEUCAirplane`, category 3) derives from `EEUnitClass`, and
  its flying animal from the airplane. Art of Conquest's airplane is another class of the same name: `EEUCLandable`
  stands between it and `EEUnitClass` with slots of its own, the planet spaceship (category 34) derives from the
  landable too, and its header replaces Empire Earth's whole. Art of Conquest's land class handles a new action
  itself: a radio man's special order calls the paratroop plane, a rotting body leaves its blood stain.
- **What we do** (the design's section 34 item 2, the owner's word by the orchestrator 2026-11-23):
  - The module brings Art of Conquest's family as its own classes, compiled whole from where they are, and registers
    them where the game makes a unit class by its record's category: its airplane for category 3, its flying animal
    for 28 (the game's one text of `EEUCAirAnimal`, compiled over Art of Conquest's airplane), its planet spaceship
    for 34. In those units of the module, and only there, `ee/EEUCAirplane.h` is Art of Conquest's, and its two
    classes of the game's names take the module's own (`EEAoCAirplane`, `EEAoCAirAnimal`): two classes of one name
    and two layouts would share a run-time type name, and a cast to one would take the other for it.
  - The three functions of the unload goal that ask whether the transport is an airplane
    (`EEUGUnloadTransport::CanUnloadAtDestination`, `FindUnloadTiles`, `Unload`, marked functions) are the module's own
    definitions: Art of Conquest's unit of them, compiled in the same view, so that the airplane they cast to is the
    module's.
  - The game's `EEUCAirplane::ActionChanged`, `ApproachRunway` and `Update` are no longer marked, their ledger lines
    gone: with the mod running the game's airplane class is not the one made, so nothing calls them, and the 27
    functions of the class that stand in a guard need no mark (the guard hides them from Art of Conquest's own build,
    which has the other class).
  - `EEUCLand::ActionChanged` is declared in both games, as `CallParatroopPlane` already was: the base game's body
    does what the class did without the override (`EEUnitClass::ActionChanged`). Both are marked: the module carries
    Art of Conquest's texts of them. Neither is original code of the base game, so neither has a ledger line.
  - `EECreateCarrierAircraft` is declared in both games; the module's landable unit defines it.
- **Why Empire Earth's game is unchanged:** with no mod nothing registers a unit class, so the factory's switch makes
  the game's classes as before. `EEUCLand::ActionChanged`: a pure rewrite: the land classes' slot held
  `EEUnitClass::ActionChanged`, and holds a function that calls it with the same argument. The marks' removal changes
  nothing a base game runs (the functions' own texts, called directly).
- **Why the mod has no half-made airplane:** every unit class is made by the factory, once, from its record's
  category; the registry is asked first, so with the mod running every class of categories 3, 28 and 34 is the
  module's. Outside their own units no text of the game names `EEUCAirplane` or `EEUCAirAnimal` but the factory and
  the two inline ctors it uses (searched over `src/Empire Earth`): nothing casts a unit class to the game's airplane
  or calls its members on another class's object. A unit's own state (its flight state, home base, cargo) is
  `EEComplexUnit`'s, saved and loaded by the unit, not by its class: a saved game holds no object of a unit class.
- **Consequences:** none without the mod. With it, airplanes, flying animals and planet spaceships run Art of
  Conquest's texts whole.
- **Off switch:** the mod not running.


### Families whole: the module's groups of functions that share state, and what lets them come

- **Code:** `src/Art of Conquest/Mod/module.build` (`Together.gamepage`, `Together.swap`, `Together.unitclass`,
  `Together.capitol`); `EETechTree::Research` (`src/Empire Earth/Tech Tree/EETechTree.cpp`) one text of both games,
  its override mark and ledger line gone; `gFontArial18` (`ee/EmpireEarth.h`) and `EEUCUpgradeTable::sTable`
  (`ee/EEUCUpgradeTable.h`) marked EE_DATA; `tools/game_layouts.py` (`BY_ACCESSOR`; `EEDbObject` off the lists, its
  `mRecord` at 0x7a8 in both games) and `tools/override_texts.py` (a field asked only through a record's accessor refuses no text).
- **The original's behaviour:** the readers and writers of one state run one game's texts.
- **What we do:** where the module carries some of such a family and the exe's text runs the rest (the audit
  phase4/handoff/wave7/half_families.md), the family is a group that comes whole or not at all: the scenario editor's
  game page (its ctor makes the carbon check box its Load, Save and dtor use); a unit swap's kinds (`GetUnitSwapKind`
  gives Art of Conquest's 5..8, which its `Kill` and `KillCargo` count apart from a death); a unit class (its ctor
  gives space units the space domain and reads the special attack, which `ActionChanged`, `PathToGoal`, `LaunchShot`
  and the exploration manager's `Update` test); the Settlement and Town Center techs under Expansionism (`AddUnit`,
  `UnitTaken`, `RepairPointers`). What kept members of them out: `gFontArial18` (the game page's ctor), now EE_DATA;
  `EETechTree::Research`, which `AddUnit` calls, now Art of Conquest's text in both games: it passes the researching
  unit down to the epoch, whose Empire Earth text does not read it (its line says so), so the base game researches
  as before; the unit class ctor's refusal on `mHasSpecialAttack`, a field the ctor now asks through the record's
  accessor (`EEUnitClassRecord::HasSpecialAttack`), whose name `EEUnitClass` has too: the carry's layout rule takes no
  accessor-asked field (a text naming the field itself would not compile against the exe's headers); the unit class
  ctor's `EEUCUpgradeTable::sTable`, now EE_DATA.
- **Why the base game does what it did:** `Research`: the one line that differs passes `inUnit` where it passed NULL,
  to a function that does not read it. `EE_DATA` is nothing in the exe. The groups and the tools are the module's
  build.
- **Consequences:** none in a base game. Under the Art of Conquest mod each group runs one game's texts; a group with a
  member that cannot come yet runs Empire Earth's. At this commit the game page (4) and the unit class (5) come; the
  swap group waits on `Kill`'s callee `UpdateFreeUnitPower` (through `ProduceUnit` to `EECreateCarrierAircraft`, the
  airplane header Art of Conquest replaces whole); `AddUnit` needs Art of Conquest's `GetUnitSwapKind` (it tests kind
  3, which Art of Conquest's splits into 7 and 8 for a citizen change), so the Expansionism group waits on the swap
  group, and the saved game's group (29, `RepairPointers` among them) with it: all three run Empire Earth's texts under
  the mod until the airplane work comes. Not run.
- **Off switch:** none.

### A unit class's packed form and its remains are linked from the unit's numbers

- **Code:** `EEUnitClass::CreateUnitClasses` (`Units/EEUnitClass.cpp`, Empire Earth.exe 0x61f8b1 in its retail place),
  the lines after the death spawn class.
- **The original's behaviour:** Art of Conquest's class factory links a class to the class its units pack into
  (`mPackedClass`, the record's packed type) and to the class they leave as their remains (`mRemainsClass`, the
  record's remains type); Empire Earth's record has neither field and its factory links neither.
- **What we do:** Art of Conquest's two blocks stand in the base text too, reading the two types through the record's
  accessors (`EEUnitClassRecord::GetPackedType`, `GetRemainsType`): in the base game these are numbers of the unit
  that a mod's data gives (`packed_type`, `remains_type`), in Art of Conquest's own build its record's fields.
- **Why Empire Earth's game is unchanged:** a data fact, by reading: with no mod running the two numbers are 0 for
  every unit (`EEModGetUnitNumber` answers 0 where no mod's data set the number), so neither block runs and both
  members stay NULL, as the base constructor leaves them. Every text that reads them tests for NULL.
- **Consequences:** none in a base game. With the Art of Conquest mod its units have their packed form (the pack and
  unpack order, whose message class the module registers and whose sender, the status button's command, the module
  carries) and leave their remains (`EEUnitClass::CreateRemainsUnit`, which comes with the module's text of
  `EEComplexUnit::Kill`). Another mod sets the two numbers of its own units the same way.
- **Off switch:** no mod that sets the numbers.

### The sea walkers price their steps in the wider slot, in both games (wave 7, the orchestrator's ruling)

- **Code:** `EEAIPathGoalModifierSea::GetCost` and `EEAIBPGModifierSea::GetCost` (`AI
  Thread/EEAIAStarBoundedPathGoalModifiers.cpp`, Empire Earth.exe 0x412fe7 and 0x4136b9; both marked simulation), and
  their classes' declarations (`ee/EEAIPathGoalModifierBase.h`, `ee/EEAIBoundedPathGoalModifierBase.h`).
- **The original's behaviour:** Empire Earth's two sea modifiers override the narrower slot, `GetCost(inFromX, inFromY,
  inX, inY)`; Art of Conquest's override the wider one, with the parent tile (`inParentX`, `inParentY`), so the module
  had no slot of the exe's to put Art of Conquest's texts in.
- **What we do:** a pure rewrite. Both classes override the wider slot in both games; Empire Earth's text of each is its
  narrower slot's body moved to the wider one unchanged (the two added arguments are not read). The narrower slot stays
  the base class's (`EEAIPathGoalModifierBase`, 1); the module now carries Art of Conquest's texts in the wider slot.
- **Why every base path computes the same cost as before:** a sea modifier's cost is asked at two places only, both
  through the wider slot: `EEAIAStarPathfindingGoal::GetCost` and `EEAIAStarBoundedPathGoal::GetCost` call
  `mModifier->GetCost(inFromX, inFromY, inX, inY, theX, theY)` (or with -10000, -10000), as they did before this change.
  Before: for a sea modifier that call reached `EEAIPathGoalModifierBase`'s wider body, which is the one statement
  `return this->GetCost(inFromX, inFromY, inX, inY)`, which reached the sea modifier's narrower override with the same
  four arguments. Now: the call reaches the sea modifier's wider override directly, whose statements are the narrower
  override's, in the same order, on the same four arguments and the same members; its two other arguments are read by no
  statement. So each statement computes what it computed, and the returned cost is the same value, for every tile pair
  and every modifier state. Nothing else asks a sea modifier's narrower slot: the game's only call of `GetCost` with
  four coordinates on a path modifier is that base wider body (a search of `->GetCost(` and `.GetCost(` over the base
  tree finds no other), and it is no longer reached for a sea modifier, which overrides the wider slot itself. No
  member, no saved byte, no checksum changes; the classes' tables keep the same slots, the sea modifiers' narrower entry
  now the base class's.
- **Art of Conquest's build:** unchanged (its classes already override only the wider slot; its texts are its own).

### Ready for the strip: every guard without a mark says what carries it

- **Code:** the 55 guards with no override mark (a line `// NO MARK (AoC as a mod): <form>: <reason>` as the first
  line of each guard: `Units/EEUCAirplane.cpp` and the two inline ctors of `Units/EEUnitClass.cpp`, 32; the rest in
  `Units/EEComplexUnit.cpp`, `EEUnitClass.cpp`, `EEUnitRoles.cpp`, `Physics Thread/EEPhysics.cpp`,
  `EEPhysicsModel.cpp`, `Calamities/EECalamityManager.cpp`, `Player/EEPlayer.cpp`, `Empire Earth/Empire Earth.cpp`,
  `AI Thread/EECPCivilizationManager.cpp`, `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, the engine's
  `Error System.cpp`, `GETerrainMesh.cpp` and its header, `RTSMap.cpp`, `DX7Rasterizer DrawTerrain.cpp`,
  `include/ee/EEMessage.h`, `EEUIEHotKeyEvents.h`); `tools/game_switch.py` (`ready`, the strip);
  the Art of Conquest module's
  `Classes/EECCConscription.cpp` and its registration.
- **The original's behaviour:** Art of Conquest has a conscription calamity.
- **What we do:**
  - A guard that needs no mark says why, where it stands: the form that carries Art of Conquest's difference (a
    hook, a registry, the mod's data, the module's own class) or that there is none to carry (an inline helper that
    comes from the tree with its marked caller, a text only the base game has, a unit no build compiles, the
    program's start before any mod is loaded). `python -I tools/game_switch.py ready` counts such a guard as carried
    by its form and lists the forms; the strip takes the line out with the guard. The tool's other two lists say
    what they cost: a name only Art of Conquest's build declares counts only where the last module build refused a
    text for it (the module is built without those names already, as it will be after the strip); a whole unit of
    Art of Conquest's in the exe's unit lists counts only when the module neither compiles it whole nor carries or
    defines its functions, and something outside it names it.
  - The module compiles Art of Conquest's conscription calamity whole and registers it (it waited on the tech tree's
    `Research` taking the unit, which it does in both games now).
- **Why Empire Earth's game is unchanged:** the NO MARK lines are comments. Nothing registers a calamity class with no
  mod.
- **Consequences:** none in a base game.
- **Off switch:** none.

### Powers proven by reading: Camouflage while a game loads, the civilization file's powers category

- **Code:** `EEComplexUnit::StartAction` (`src/Empire Earth/Units/EEComplexUnit.cpp`) marked for override (its NO MARK
  line gone, off module.build's `Same`); the module's `EEComplexUnit::StartAction` (`src/Art of Conquest/Mod/
  EEAoCCivPowers.cpp`); the module's `EECivilizationManager::Load` (`src/Art of Conquest/Mod/EEAoCCivilization.cpp`).
- **The original's behaviour:** Art of Conquest's `StartAction` runs `UpdateCamouflage` on every action change, among
  them the idle each unit takes as a saved game, a scenario or a campaign populates the world
  (`EEUnitClass::UnitCreated`), and the camouflage timers are in no save. Art of Conquest's `EECivilizationManager::
  Load` appends the powers' category whenever the file's count was read, numbered after the last category it read.
- **What we do:** under the mod, the hook unit_action_changing (whose handler is Art of Conquest's `UpdateCamouflage`)
  is not announced while a game loads, as no hook is; the module's `StartAction` runs Art of Conquest's text then,
  and the game's text (with both hooks, for every mod) at any other time. The module's `Load` was the game's text and
  then the category when the last record read OK, numbered after any category already there; it is now Art of
  Conquest's text with the one exe's record size and 60 levels a category.
- **Why the base game does what it did:** the mark alone changes nothing; no other line of the exe changed.
- **Consequences:** none in a base game. Under the mod, a loaded or populated unit's camouflage timers and cloak
  are Art of Conquest's; a civilization file that fails after its count still gets the powers' category. Not run.
  The module's handlers of conversion_chance (Adaptation), projectile_hit (Flaming Arrows) and payment (Metallurgy)
  are gone with their registrations: the module carries Art of Conquest's texts of their functions
  (`EEUCBasicPriest::UpdateConversion`, `EEUCProjectile::ActionChanged`, `EEPlayer::Pay`), so the game's texts with
  those hooks never run under the mod. The hooks stay in the game for any mod.
- **Off switch:** none.

### A mod's random map scripts: the lobby's map list and the scripts the generator reads

- **Code:** `EERandomMap::Initialize` (`src/Empire Earth/Random Map/EERandomMap.cpp`), `ReadScript`
  (`src/Empire Earth/Random Map/Random Map Generators/Default/Unit10.cpp`); new: `ee/EEModDataFiles.h`
  (`EEModDataFolders`, `EEModFindDataFile`, defined in `Mods/EEModDatabase.cpp`, which records the folders as
  `EEModAddDataDirectories` puts them on the data path).
- **The original's behaviour:** the list of map types is every `Data\Random Map Scripts\*.rmv` of the game's own folder
  (`gStartupDirectory`) that names an installed generator; the generator opens each script, and each script it
  includes, from that folder by its path. Neither goes through the game's data search path.
- **What we do:** the running simulation mods' `Data\Random Map Scripts` folders are listed first, in the data path's
  order, and a script a mod lists stands for the game's of that name; `ReadScript` opens a running simulation mod's
  file of the name ahead of the game's. A cosmetic mod's are not read (logged in mods.log when it has the folder): the
  map list and the scripts are the simulation's, and the join's checksum leaves a cosmetic mod out. The Art of
  Conquest mod's Data folder already held Art of Conquest's scripts (data_mod lays in every file of its data path that
  differs from Empire Earth's: Earth, Mars, the three Planets maps and their includes), but the game never looked
  there, so with the mod on the lobby listed Empire Earth's seven map types. A script's `StringTableID` may be a
  string's key in place of its number (`EEModFindString`): Art of Conquest's map titles (Planets Earth, 27009 ...) are
  strings only its table has, which the one exe's has not, and the mod's Strings file gives them new ids; data_mod
  writes the key into the five scripts that name such a number. Without the titles the list, sorted by title, would
  show file names in another order (the recordings' map type #5 would be Mars, not Planets Earth).
- **Why the base game does what it did:** with no mod the folder list is empty: the game's folder alone is listed and
  read, as before (the "listed already" test runs only with a mod's folder); a retail script's StringTableID is a
  number, read as before.
- **Consequences:** under the mod, Art of Conquest's map types (Planets Earth, Planets Mars ...) are in the lobby and
  generated from its scripts. Not run. Of Art of Conquest's Data\Db, two files are in no form of the mod, on purpose:
  `dbrandommap.dat` (its loader reads and drops every record; ten records in both games) and
  `dbterraingraytextures.dat` (no code opens it).
- **Off switch:** none.

### A mod's window title and game version (mod.ini's WindowTitle and GameVersion)

- **Code:** `ee/EEModManager.h` and `Mods/EEModManager.cpp` (`EEMod::mWindowTitle`, `mGameVersion`;
  `GetWindowTitle`, `GetGameVersion`, `LogStatedNames`; `mJoinChecksums` and `GetJoinChecksums` likewise, for "The
  join check of a retail install"), `Mods/EEModDatabase.cpp` (`EEModDatabase::Start`: the version
  taken once the native modules have loaded), `EEInitializeDisplay` (`Empire Earth/Empire Earth.cpp`: the window made
  with the title); `src/Art of Conquest/Mod/mod.ini` (retail Art of Conquest's: "Empire Earth: The Art of Conquest",
  "2002.8.17.v1.00").
- **The original's behaviour:** each game has its own window title and version string (`kGameWindowTitle`,
  `gGameVersion`, two values in this tree); the version is shown and is what a client presents to a host
  (`NEMClientConnectionRequest`), which refuses another (`EEServer`: kConnectionVersionMismatch).
- **What we do:** a running simulation mod may state both in its mod.ini (the owner's ruling, by the orchestrator,
  2026-11-23); the later in the load order wins where two do; a cosmetic mod's are not taken; Mods\mods.log says
  which. The window is made with the title (the mods have started before `EEInitializePart1` makes it); `gGameVersion`
  is the mod's from `EEModDatabase::Start` on, and the join identities (`ee/EEJoinIdentity.h`, from
  `EEInitializeNetwork`, later in `EEInitializePart1`) make of it what they make of the game's own: its text from "v"
  on and a retail join checksum's low 13 bits (the main menu shows "v1.00.2657" with the Art of Conquest mod, whose
  mod.ini states retail Art of Conquest's join checksums). What else a retail Art of Conquest host or client needs on
  the wire is the retail multiplayer read's, not this entry's.
- **Why the base game does the same:** with no mod stating them (no mod, or none of these keys) the title and the
  version are the game's own, as before.
- **Off switch:** none (a mod that states neither changes neither).

### The post game summary's slots come from its form, not from Empire Earth's numbers

- **Code:** `AddStatusBar`, `HideBars`, `ShowEpochs` (`UI Events/EEUIEPostGameSummaryEvents.cpp`, Empire Earth.exe
  0x5e2d2c and the two static functions; texts both games share) and the new helpers `PGSGoldStar`, `PGSControlAt`,
  `PGSFirstEpochBar` there; `kPostGameGoldStar` (`ee/EEUIManager.h`) is gone.
- **The original's behaviour:** the summary form's slots are numbers in the code: the gold star template 758, the epoch
  tab's bars from 0x216 (16 per epoch), the last bar 0x2f5, a bar's star 0x2c5 slots above it, the epoch titles
  0x208 to 0x215. Art of Conquest's text has its own numbers for its form, which has one epoch more: 790, 0x226,
  0x315, 0x2e5, 0x216.
- **What we do:** the gold star is the form's first bitmap from slot 0x32, and every other number follows from it and
  the form's epoch columns (its titles from 0x208, `PGSEpochColumns`): the bars end below the star, the epoch tab's
  are the last 16 per column, a bar's star lies `star - 0x31` above it. With either retail table these are exactly
  that game's numbers. A star's slot past the form's slots reads as no control. (The columns were the tech tree's
  epoch count, `gEpochCount`, until a mod's epochs made it more than the form's: see the next entry.)
- **Why:** the owner's crash (the tenth join's play build, Art of Conquest and NeoEE on, Exit on the summary): under
  the Art of Conquest mod the exe's numbers met Art of Conquest's form. `ShowEpochs` took slot 534 as the first
  epoch's bar, where Art of Conquest's table has the text label 'PGS Epoch - Title - 15'; `AddStatusBar` found no
  status bar there, made one for that slot and listed the slot, so the summary's Close event deleted the label and
  `UIForm::Close` deleted it again (its vtable already the abstract `UIControl`'s, whose deleting destructor is a trap:
  illegal instruction at Empire Earth.exe+0x3f3a, the form's database control 114 = slot 534). By reading the dump
  and both retail tables; NeoEE ships no control table.
- **Why the base game does the same:** Empire Earth's table gives the star at 758 and 14 epochs: the same numbers as
  before. Art of Conquest's build: 790 and 15, its own. The search for the star runs at most the form's slots per
  call.

### The post game summary's epoch tab has a column for every epoch of the chain

- **Code:** `ShowEpochs`, `HideBars`, `AddStatusBar` (`UI Events/EEUIEPostGameSummaryEvents.cpp`) and the new helpers
  `PGSEpochColumns`, `PGSAddedEpochSlot`, `PGSEpochNumeral`, `PGSEpochBar`, `PGSEpochTitle` there;
  `EETechTree::GetEpochNameID` (`Tech Tree/EETechTree.cpp`) and `EEModGetEpochNameID` (`Mods/EEModDatabase.cpp`).
- **The original's behaviour:** the epoch tab's columns are the form's: a title of the epoch's numeral (I to XIV) and
  a bar each, their tool tips the string 30145 + the column's place, the epoch of that place.
- **What we do:** an epoch past the form's columns gets one of its own in slots past the form's (from 0x600: a title,
  then its 16 bars), made the first time it is shown, as a player's bars are, after the form's last column (its
  numeral, its shade) and deleted by Close with them. Every column's title and bars name its own epoch in their tool
  tips (`GetEpochNameID`: the name a mod gave it, as a string of the interface's own, else 30145 + its stable id). The
  columns share the tab's width as before.
- **Why:** the owner's crash with a mod that adds two epochs (Extended Ages): with 17 epochs the code took the epoch
  bars to start three blocks early, among another tab's, and titles past the form's 14 were bars, deleted twice
  on Close (the trap at Empire Earth.exe+0x3f3a of the entry above). The tool tips named the epoch of the place: with
  Mesolithic after Paleolithic, column II said Stone Age.
- **Why the base game does the same:** without a mod's epochs every column is the form's, its tool tip the same
  string as before (the stable id is the place).

### Two-valued constants in texts of both games: media kinds, no category, families, first goal, first animation, load type

- **Code:** `EEGraphicEffect::sMediaByKind` and `SortMediaByKind` (`ee/EEGraphicEffect.h`, `Data Pre-Loading Thread/
  EEGraphicEffect.cpp`); `kUnitCategoryCount` (`ee/EEUnitClassIDs.h`); `EESMObject::AcceptsClass` and `PickUnitType`,
  `EESMEffect::BuildObject` and `CreateAIMilitaryGroup` (marked, two texts each, Art of Conquest's in its tree,
  module.build's `Together.families`); the editor's object panel `EESETSObject`'s ctor, `Store` and `Load` (marked
  the same, `Together.familypanel`, out whole while its ctor's strings have no answer); `EEUnitAction::sActionIDs`
  and `sActionNames` EE_DATA; `EEGhostUnit::Reset` and `EESEAPlacedUnit`'s ctor (marked, the same);
  `EECPCivilizationManager::Update` with a technology's own number `computer_first_goal` (`ee/EEModOwnNumbers.h`,
  `Mods/EEModTable.cpp`, `Mods/EEModDatabase.cpp`: keyed by the technology's id; `tools/data_mod.py` writes it on Art of
  Conquest's Future Research Sentinel); `EEGameOptions::operator=`. The list and the forms: phase4/handoff/wave7/
  two_valued.md (the class table's bounds, the squadron loops and the attack order's size: w7/retail-mp).
- **The original's behaviour:** each was one text of both games with a number of each game's: the one exe compiled
  Empire Earth's, whatever the mod's data says.
- **What we do:** the media kinds are 0x48 in both games (an effect of kind 0x46 or 0x47 indexed past Empire Earth's
  array); "no category" is 0x23 in both games (Empire Earth's 0x1e is Art of Conquest's building priest); the
  functions that hold the family numbers and the first animation are two texts, whose Art of Conquest texts the
  module carries; the computer player's first goal is the technology a running mod's data names, else each game's
  retail one; the load types pass below 6 in both games (Art of Conquest's 5 came through as 0).
- **Why the base game does what it did:** no effect of Empire Earth's has a kind past 0x45 (one would have read past
  the array); no unit of Empire Earth's has a category past 0x1d, and the sentinel is compared only with itself and
  asked of a group; the split functions' exe texts are Empire Earth's; with no mod no technology has
  computer_first_goal, so the Time Machine stays; no game of Empire Earth's sets load type 5.
- **Consequences:** none in a base game. Under the Art of Conquest mod: its effects of kinds 0x46 and 0x47 find media;
  the AI and a transport click no longer take a building priest for none; its scenarios' trigger objects are read by
  its family numbers (a scenario BUILT in the editor with the mod on still writes Empire Earth's family numbers on
  the editor's object page, until the panel's strings have an answer); its computer players go for the Future Research Sentinel first; its ghosts and placed
  units start in animation 7; its load type 5 is kept. Not run.

### A memory pool's chunk builds and destroys its objects one by one

- **Code:** `UMemoryPoolChunk<T>`'s ctor and dtor (`include/lle/UMemoryPool.h`; the Low-Level Engine's template, every
  pool of the game: units, doppelgangers, tile unit lists, the mini map's dots, the model nodes ...).
- **The original's behaviour:** `new T[inSize]` and `delete[]` (VC6: an array cookie before the objects).
- **What we do:** raw storage (`::operator new(sizeof(T) * inSize)`), each object default-constructed first to last
  with placement new, and on destruction each destroyed last to first, then the storage freed: what `new[]` and
  `delete[]` do, without either.
- **Why:** clang-cl deletes an array of a class with a virtual destructor through the vtable's deleting destructor
  with the array flag (MSVC's vector deleting destructor), but in our image the slot it reaches has no array path:
  `EEDoppelganger`'s slot 19 (play build d68c6962d, RVA 0x4dc6d6) destroys one object and frees the first object's
  address, 8 bytes past the allocation's start. The free finds the heap corrupt (0xc0000374) and the game dies at
  every exit that has made a doppelganger: `UShutdown` -> `EEDeleteDatabase` -> `EEDoppelgangerManager::Release` ->
  the pool's `Release` -> this dtor (each return address checked against its call). Eight of the owner's dumps
  (2026-11-22 and -23, three exes, with and without the Art of Conquest mod). The same path runs wherever a pool is
  released or resized (`UMemoryPool::SetSize`).
- **Why the base game does the same:** the same objects are built and destroyed in the same order; only the heap
  block lacks the cookie, which nothing reads (`mObjects` is the first object in both).
- **Off switch:** none.

### The scenario editor's layout is mapped to the window, control by control (the mapped form, 2026-11-24)

- **Code:** `UIAnchor` (`GetMapping`, `MapToDesign`, `MapToWindow`, `BeginMapping`, `EndMapping`, `GetDrawMapping`,
  `GetScaledFont`; `lle/UIAnchor.h`), `UIForm::SetMappedDesign`, `UIControl::SetMapAnchor`; in the original's texts
  `UIForm::CopyData`, `UIForm::DrawPolygons`, `UIForm::DrawClippedText`, `UIForm::UpdateMouse`,
  `UIForm::UpdateMouseLocation`, `UIControl::GetMouseLocation`, `UIControl::DrawBorder` (Low-Level Engine),
  `DX7Rasterizer`'s 2D drawing (`DX7MapVertices`, ours, in `DX7Rasterizer Draw2D.cpp`), `UIControl::GetLayoutBorder`
  (ours) in the controls' layout (`UIButton`, `UICheckBox`, `UIComboBox`, `UIEditBox`, `UIListBox`, `UIRadioButton`,
  `UIStatusBar`, `UITLScrolling`, `UITextLabel`, `UITriStateCheckBox`), `EEUIFScenarioEditor`'s constructor and
  `DrawBackground`, `EEUIMiniMap`'s scale, mouse and `DrawBorder` (ours).
- **The original's behaviour:** the scenario editor's form is built in code in the pixels of an 800 x 600 screen (its
  rectangle 0, 0, 799, 599) and the game is switched to that screen size for it; its pages compute each control's
  place from the others' rectangles and the fonts' heights, in those pixels.
- **What we do:** the screen size is the player's, so the editor was drawn pixel for pixel in the window's top left
  corner. The form now covers the window and is a mapped form of 800 x 600: every control keeps its rectangle in the
  design's pixels, so the pages' arithmetic stands untouched, and is mapped to the window where it is drawn (the vertices
  of each 2D primitive are scaled and moved as they are copied to the vertex buffer: a bitmap's or a rhombus's block
  of pixels lands on whole pixels of the window, so what lay edge to edge still does; a line or a point keeps its
  pixel's middle; the projection is the original's), where its text is drawn (the same face at the
  scaled size) and where the mouse is tested (each control is given the mouse in its own design's pixels). The scale
  is the menus' UI scale, or the window's height over 600 when none is set; each control is held across the window
  by an anchor of its own, centred unless set. A mapped form is drawn whole at every frame. A border stays the
  original's, one line of the window's pixels for each pixel of thickness, as a menu's is at every size of window:
  it is drawn in the window's own pixels at the rectangle the control's background is mapped to. Such a border is
  thinner than the room the design left for it, so a control lays its inside out by `GetLayoutBorder`, the part of
  a design pixel the border takes, where the original used the thickness: a list, its scroll bar or a dropdown's
  lines begin at the border, with no gap. The mini map is the exception (the owner's ruling, 2026-11-24): its
  picture keeps the design's size and place, and its border is drawn just outside the picture, outwards. A control with the
  anchor `kAnchorNone` lies in the window's own pixels (what works on the game view: the selection box, the paint
  controls, which take the window's size) and is tested for the mouse after every mapped control. The mini map's
  camera outline is clipped to the map's rectangle where it is mapped to.
- **Why the base game does the same:** a form that is not mapped takes none of this: the mapping is 1, 0, 0, the
  mouse point is the window's, the border one line a pixel.
- **Consequences:** the editor's panels are the design's at one scale both ways, held in the window by the anchors
  below. Art of Conquest's text of the editor's constructor (carried by its mod's
  module) is not mapped. The mouse's mapping is written and not yet run by any test.
- **Off switch:** none.

### The scenario editor's game view is the whole window on every tab (the owner's ruling, 2026-11-24)

- **Code:** `EEUIFScenarioEditor::GetWindowViewRectangle` (ours) and its callers, where the original set a smaller
  view: `EEUIFScenarioEditor`'s start (800 x 438), `EEUIFScenarioEditor::SetGameView` (the rectangle it is given,
  from the trigger tab and the hide-UI check box), `EESEUnit::Enter` (from 225 across) and `Leave`,
  `EESETriggerScreen::Enter` (800 x 279).
- **The original's behaviour:** the game view is the part of the 800 x 600 screen the tab's panels leave free, so
  it changes size with the tab: above the bottom panel, narrower on the unit tab, lower on the trigger tab.
- **What we do:** the view is the whole window on every tab and the panels are drawn over it. `SetGameView` still
  switches the tab's controls off and on with the hidden UI; the camera flags the tabs reset are untouched.
- **Why:** the owner's authorship: the view should not be squeezed by the tab.
- **Consequences:** the view's centre is the window's, so what the camera looks at lies lower on the screen than in
  the original, partly behind the bottom panel. Not a simulation matter: the editor is not a recorded game.
- **Off switch:** none.

### The scenario editor's full background is sized for the 800 x 600 it holds (2026-11-24)

- **Code:** `EEUIFScenarioEditor::CreateBackground`: `UIFullBackground("textures\\Scenfull", 4, 3, this, 800, 600)`,
  was `1024, 768`.
- **The original's behaviour:** the background of the editor's full-view tabs (players, instructions) is four by
  three tiles of 256 x 256 textures, laid out for a designed size of 1024 x 768 (that each holds 200 x 200 of art
  is inferred from the 0.78 below, not read from the files).
- **What we do:** the designed size is 800 x 600, so the tiles' art covers the window at every size, stretched to
  it (the owner's wish for this background). With 1024 x 768 it covered 0.78 of the window each way (800 / 1024),
  seen in a 1920 x 1080 window; why the original's number serves the original's own screen was not looked into.
- **Off switch:** none.

### The scenario editor's panels are not the game view (2026-11-24)

- **Code:** `EEUIFScenarioEditor::UpdateMouse`, `EEUIFScenarioEditor::GetIsOverPanel` (ours).
- **The original's behaviour:** the form gives the current tab group the mouse at every update, and each tab group
  acts on the map only when the point is inside the game view's rectangle, which ended at the panels.
- **What we do:** the game view is the whole window (above), so that test no longer keeps a click on a panel off
  the map behind it. Over a mapped control, the bottom panel, the unit tab's list panel, the trigger tab's panel or
  a full-view tab the tab group is given a point outside the view (-1, -1), which is what it was given there.
- **Consequences:** the map shows beside the panels and can be worked on there. The panels' rectangles are written
  out from the 800 x 600 design in `GetIsOverPanel`.
- **Off switch:** none.

### The scenario editor's tool bar buttons at Empire Earth's own places (2026-11-24)

- **Code:** `sToolbarButtons` (`EEUIFScenarioEditor.cpp`): `mX` and `mY` of the six buttons.
- **The original's behaviour:** retail Empire Earth.exe holds 415, 450, 485, 520, 555 and 590 across and 567 down
  (the table after the seven tabs, file offset 0x4ac8a0): the row of the tab buttons, left of the mini map. Art of
  Conquest's exe holds 647 to 822 across and 736 down, for its 1024 x 768 design.
- **What was wrong:** the reconstruction, made from Art of Conquest's exe, had Art of Conquest's numbers in both
  games, so in Empire Earth the buttons lay below an 800 x 600 design. Now `EE_AOC_VALUE` of the two.
- **Off switch:** none.

### The scenario editor's anchors (the owner's layout, 2026-11-24)

- **Code:** `EEUIFScenarioEditor::SetMapAnchors`, `DrawPanel` (ours) and their callers: the editor's constructor,
  `CreatePanels`, `DrawBackground`, `SelectTab`, `GetIsOverPanel`; `EESETriggerScreen::Draw`; `EESEUnit`'s constructor
  (the rotation button, the pane's controls), `LayOutPane` (ours), `Enter`, `Update`, `Draw`; `UIAnchor::GetMapping`
  (`kAnchorTop`, `kAnchorBottom`); `UIForm::SetHelpTextPopupLocation`; `UIControl::GetFormMapAnchor` (ours),
  `GetMouseLocation`, `GetLayoutBorder`; `UIListBox::SetLocation` (the scroll bar's page).
- **The original's behaviour:** the editor fills its 800 x 600 screen, so nothing is held anywhere: the bottom panel's
  texture (256 pixel tiles, `textures\scenpart`) is tiled over the design's 800, the trigger tab's panel likewise.
- **What we do:** in a window wider than the design at the UI scale, or taller (a UI scale under the fitted one):
  the tab buttons and the map, elevation, terrain and unit tabs' bottom panel controls are held bottom left; the
  unit tab's pane (the type buttons, the owner and sort buttons, the player combo box, the unit list) top left; the
  mini map, the tool bar buttons, the hide-UI check box and the unit tab's rotation button bottom
  right; the trigger tab's controls bottom middle; the full-view tabs' controls (players, instructions) in the middle;
  the load label top right. The bottom panel and the trigger tab's panel are drawn across the window: the same
  texture's tiles laid on from the window's left edge. The player combo box takes the anchor of the tab that shows
  it. A tool tip takes the anchor of the control it is about and is placed in that control's design (it was placed
  by the window's mouse point, wrong on a mapped form). The unit tab's pane reaches from the window's top down to
  the bottom panel: its texture's tiles (256 pixels, `textures\scenunit`) are laid on from the top, and the unit
  list is made longer by the design pixels a taller window gives (`LayOutPane`, at every update), so it shows more
  lines; nothing is scaled. A control's parts (a list box's scroll bar, the bar's slider and buttons) are given the
  mouse by the anchor of the form's control they belong to (`GetFormMapAnchor`: they are made with its index); they
  were given it by the default anchor, so the unit list's scroll bar took no clicks once the list left the middle.
- **Consequences:** between the left and the right group the bottom panel is empty. With a UI scale under the
  fitted one the unit list shows more unit types than the original's 24. The editor's button texture
  (`textures\SE Buttons`) is smoothed, set in the constructor: the original set no filter on it, and the game's
  controls table, which loads the same texture for one of the game's buttons, smoothed it from the first test game on.
  `EEUICCommandUnits` lies in the window's own pixels (`kAnchorNone`), as `EEUICSelectUnits` does: given the mouse
  in the design's pixels, a right press on the editor's view began far from the pointer and the facing drawn out
  of it was wrong. `ISMouse::HoldPointer` puts the system's pointer back where it was held when it lets go (the
  grab scroll, the free look): the game's pointer stood there, and the system's was left where the motion took it.
- **Off switch:** none.

### A box selects more than 63 units (the owner's authorship, 2026-11-24; first made in EmpireEarthGold, 2026-11-11)

- **Code:** `CompressUnits`, `EEMSelectUnits`'s second constructor and `CreateContinuation` (ours),
  `EEMAddAndRemoveUnitsFromSelectedGroup::CreateContinuation` (`EEMessage.cpp`, `EEMessage.h`); `EEALasso::SelectUnits`,
  `Virtual4` and the destructor (`mContinuations`); `NEMessage::GetContinuesPlayerInput` (ours) and
  `NESynchronousClient::ProcessUserInputMessage`.
- **The original's behaviour:** a selection box builds one `EEMSelectUnits` from every unit of the player's in the
  box, and the message's encoder (0x4c5e67) keeps 63 unit ids, in its order (the ids' middle 16 bits ascending, then
  as found): the rest are dropped. The selection itself has no limit: a second box with shift held
  (`EEMAddUnitsToSelectedGroup`) grows it past 63.
- **What we do:** the encoder returns the ids it had no room for, and the message makes the message that carries
  the next 63 of them, and so on: a selecting or an adding box's further messages are
  `EEMAddUnitsToSelectedGroup` (0x4f), a toggling box's are `EEMAddAndRemoveUnitsFromSelectedGroup` (0x50). The
  lasso sends them right after the first, in order. The first message is byte for byte the original's. The client's
  input throttle (the first input of a second and ten more; the rest are dropped) lets the further messages through
  uncounted, and the lasso sends them only when the first was taken.
- **Lockstep and retail players:** only message types, contents and an order the original's own shift-boxes
  produce; every player's game, a retail one too, executes them in tick order. Nothing new is on the wire: the two
  members added to the message (`mContinuesSelection`, `mUnitsLeftOver`) are not sent.
- **Consequences:** a box of 63 or fewer units sends exactly the original's one message. A box of n units sends
  ceil(n / 63) messages. Selecting by type (a double click) goes the same way.
- **Not brought over from EmpireEarthGold:** the selection box anchored in the world while the camera moves.
- **Off switch:** none.

### The icon bar's large selections

- **Code:** `SendTheseUnits` (`EEUICUnitIconBar.cpp`, ours) and the constructors of `EEMSelectUnits` and
  `EEMAddUnitsToSelectedGroup` that take a unit list (`EEMessage.cpp`, `EEMessage.h`).
- **The original's behaviour:** the bar holds 35 units at most, and `EEMSelectTheseUnits` (Ctrl click, Shift clicks)
  carries them in one message of 4 bytes each. Its `Execute` (0x4bcdda) reads every listed unit unchecked: when one
  died between the click and the message's tick, every original client in the game stops with an access violation.
- **What we do:** the selection goes in the messages a box's does: `EEMSelectUnits` for the first 63 units, and the
  rest follow in `EEMAddUnitsToSelectedGroup` messages; both skip a unit that is gone. They also keep each message
  under the 512 bytes of a client's datagram the server reads, which one message of more than about 125 units did not
  (our bar has no limit, below). An empty list, and one with another player's unit in it, which a box's message cannot
  name, still go in `EEMSelectTheseUnits`.
- **Lockstep and retail players:** only messages the original's own boxes and shift-boxes produce.
- **Off switch:** none.

### The icon bar shows every selected unit (the owner's authorship, 2026-11-24)

- **Code:** `EEUICUnitIconBar::Update`, `DrawPolygons`, `GetIconIndex`, `GetUnit`, `SetIconRectangle`, `SetRectangle`,
  `ExtendToGroupButtons` (ours), `mLayoutWidth` (ours), `kNoIcon` (`EEUICUnitIconBar.cpp`, `EEUICUnitIconBar.h`).
- **The original's behaviour:** the bar is 25 icons wide. Up to 24 selected units' icons lie side by side; more are
  squeezed into the same width, and the bar counts and draws 35 at most: the rest of a selection has no icon. The
  index 100 stands for "no icon".
- **What we do:** every selected unit (or unit of a lone transport's cargo) has its icon. The bar's rectangle is made
  to end just before the control group buttons (ids 881 to 890), which the widescreen layout holds at the window's
  right edge, so the icons are drawn and clicked across the whole empty strip; the icon keeps the size the layout's
  width gives it. The icons lie side by side while they fit that width and are squeezed beyond it, with no limit,
  down to a pixel each. "No icon" is -1. A click on the last icon's uncovered part gives the last icon.
- **Consequences:** how many icons lie side by side follows the window's width and the HUD's UI scale. Squeezed
  icons show a strip each and are harder to click.
- **Drawn in few draws:** `DrawPolygons` draws the pieces kind by kind (icons, bars, frames; a frame cut where the
  next icon begins, which covered it from there) inside `GERasterizer::Begin2DBatch` .. `End2DBatch` (ours;
  `DX7Rasterizer::Add2DBatch`, `Flush2DBatch`, `Draw(GEBitmap*)`, `Draw(GERhombus*)`, `Draw(GELine*)`,
  `Draw(GEPoint*)` in `DX7Rasterizer Draw2D.cpp`), which draws the bitmaps and rhombi that follow one another with
  one texture together, in their order. The original draws each icon's five pieces one by one, icon after icon;
  with no limit to the icons that was hundreds of draws at every frame of a scaled interface. The picture is the
  original's as long as an icon's picture and bars are opaque. While shift collects a selection (the red lines)
  the pieces go icon by icon as in the original.
- **Off switch:** none.

### The icon bar's cards: a card stands for one or more units (2026-12-10)

- **Code:** `EEUICUnitIconBar`'s constructor, destructor, `CopyData`, `GetUnit`, `GetUnitIDs`, `MouseLButtonUp`,
  `MouseRButtonUp` and `Update`; `DrawTextA`, `SetSpacing`, `FoldCards`, `GetSelectedUnit`, `GetCardIDs`,
  `EEUICCardKey` and the members `mCardUnits`, `mNumbers`, `mCopiedNumbers`, `mNumberTexts`, `mCardKeys`, `mIsFolded`
  (ours) (`EEUICUnitIconBar.cpp`, `EEUICUnitIconBar.h`).
- **The original's behaviour:** each selected unit has an icon with its health bar; a click selects that unit (Ctrl:
  every shown unit of its type; Shift collects units for a selection), a right click drops it from the selection. The
  bar draws no text.
- **What we do:** an icon is a card standing for one or more units. Without a handler of `selection_card` each card is
  one unit, and every line runs as before. With one, each unit entering the selection is asked its card, once while it
  stays selected; the units given the same card share the card of the first of them, which shows its picture and the
  plain average of their health. When some card holds two units or more the bar shows the cards, spaced as the icons are
  (`SetSpacing`: Update's lines), and each card's number (`selection_card_number`; the game's, its units when 2 or more)
  at its top left as a production button its queue count, in that count's font and colour, clipped to the part of the
  card the next one leaves (each number's text made by `Update`, on the interface's thread; `CopyData` sets it and
  copies it the first production button's count's font and colour, of the latest window size: the bar's record has
  no font). On a card a click selects its units still selected (`EEMSelectTheseUnits`, the Ctrl
  click's message), Ctrl every unit of the type on every card (each unit tested: a card may hold several types), Shift
  collects its units still selected, a right click selects the selection without them (`EEMSelectTheseUnits`, in place
  of `EEMRemoveUnitFromSelectedGroup`, which takes one). A lone transport's cargo is never folded.
- **Lockstep and retail players:** the clicks send only messages retail EE and AoC send and execute; the cards are the
  watching player's alone.
- **Consequences:** none without a handler of `selection_card`.
- **Off switch:** no running mod with a handler of `selection_card`.

### A production button shows its number (2026-12-10)

- **Code:** `EEUIFMGMainGroup::Update` (`EEUIFMGMainGroup.cpp`); `EEUIFMGStatusButton`'s constructor,
  `SetCommandButton`, `SetTechButton`, `CopyData` (both games' texts) and the member `mNumber` (ours)
  (`EEUIFMGStatusButton.cpp`, `EEUIFMGStatusButton.h`).
- **The original's behaviour:** Update zeroes every production button's count, then counts the panel's unit's queue
  into them; CopyData prints the count when it is not 0.
- **What we do:** a button has a number too, -1 (none) wherever the count is zeroed. After the count, each production
  button's number is its count when not 0, else -1, and, with a handler of `production_number`, the handlers' answer
  for a shown button. Both CopyData texts print the number when it is 0 or more.
- **Consequences:** none without a handler: the number is the count where the count is above 0, else none, so the
  button prints what it printed.
- **Off switch:** no running mod with a handler of `production_number`.

### The grab scroll holds the ground (the owner's authorship, 2026-11-24; a setting, off at first, 2026-12-04)

- **Code:** `EEUIEGrabScroll::ProcessEvent`, `BeginGrabGround`, `ScrollGrabGround`, `EEGrabScrollHoldsGround`,
  `EEScrollGrabGround` (ours) (`EEUIEScrollZoomEvents.cpp`); `EEGraphics::FrameStarting`;
  `RTSMouse::UpdateSystemPointer`, `RTSMakeSystemPointer`, `RTSMouseDrawOwnPointer` (ours) (`RTSMouse.cpp`);
  `EEAScroll::Update` (both games' texts); `EEGameSettings::mGrabScrollHoldsGround`
  (`EEPreferences.cpp`); `EEUserInterface::RunPass` (`EEUserInterface.cpp`); `ISMouse::HoldPointer`.
- **The original's behaviour:** with the middle button held the pointer stands still and the camera is scrolled by
  the mouse's motion times the zoom and the "Grab Scroll Speed" setting, in the motion's direction.
- **What we do:** the scroll is the original's unless config.ini's `[Game]` `Grab Scroll Holds Ground` is 1 (0 at
  first; config.ini only). With it the ground point under the pointer when the button goes down (picked on the
  terrain) stays under the pointer while the button is held. The pointer is left free. The renderer, at the start
  of each frame, reads the pointer's place and scrolls the camera by the way between the held point and the ground
  the pointer shows there, on the held point's level (`EEScrollGrabGround`). The ground the pointer shows is worked
  out in the view the grab began in plus the way the camera has gone since; a zoom or a mode change begins the grab
  anew at the pointer. "Grab Scroll Speed" is not read, and the screen's edges do not scroll during it. A grab
  begun off the map is the original's.
  During the grab the pointer on the screen is the frames' own: the system's pointer moves as the mouse does, the
  frames waiting to be shown ahead of the ground, so the frame carries the pointer at the place it scrolled by
  (`RTSMouseDrawOwnPointer`; the renderer draws it over the frame as it goes to the window, GX's
  `GXSetPointerOverlay`) and the system's is hidden. It is the system pointer's own scaled picture, pixel for pixel
  at the window's pixels (`PlatCursorScale`, kept by `RTSMakeSystemPointer`). The system's pointer is hidden once
  two such frames have gone to the window and shown again as soon as they stop: one of the two is on the screen at
  every moment. The frames take the pointer over at the first move of the mouse after the button went down and
  give it back at the first move after it was let go: for a frame or two of a change both or neither draw the
  picture's half-clear edge, which shows on a pointer at rest and not on one that moves.
  In both, the interface thread's pass takes up to 100 of the window's waiting events (it took one): the mouse's
  raw motion, which comes more often than the passes, waited, and the camera went on moving after the button was
  let go; and when a grab that held the pointer ends, the system's pointer is put back where the game's stood.
- **Consequences:** none in play: the camera is the player's own.
- **Off switch:** `Grab Scroll Holds Ground = 0`, the default, for the grab itself; none for the rest.

### The scenario editor's bottom panel grows up by the mods' rows (2026-12-10)

- **Code:** `EEUIFScenarioEditor::DrawBackground`, `GetIsOverPanel` (ours), `GetPanelRectangle`, `AddBandRow`,
  `FindBandRow`, `GetBandRow`, `FlowInBandRow`, `GetBandHeight` (ours) (`EEUIFScenarioEditor.cpp`);
  `EESEUnit::LayOutPane` (ours) (`EESEUnit.cpp`); `EESEPanelBand` (a new unit, `EESEPanelBand.cpp`).
- **The original's behaviour:** the bottom panel is the design's rows 438 to 599 on every tab that has it.
- **What we do:** on the map, elevation, terrain and unit tabs the mods may add rows to a band standing on the panel,
  stacked upward in the order asked (load order). The panel grows up by the current tab's band: its top edge and its
  texture are drawn from the band's top (the same `DrawPanel`, the same even scale), and the rows lie inside it. A
  click on the band is a click on the panel. The unit tab's pane and its unit list end at the band's top; the list
  keeps at least two lines (logged once when the band would take more).
- **Consequences:** none without a mod's row: the band is 0 high and the editor is the original's.
- **Off switch:** none.

### An edit box lets go of the keyboard at a click beside it, in every form (2026-12-10)

- **Code:** `UIManager::UpdateMouse` (`UIManager.cpp`); `EEUIEKeyboardScroll::ProcessEvent`
  (`EEUIEScrollZoomEvents.cpp`); `UIForm::ReleaseKeyboard`, `UIForm::GetIsEditBoxKeyboardCaptured` (ours).
- **The original's behaviour:** an edit box keeps the keyboard until another control takes it: after a click on the
  map, a panel or a button the keys still go into it, and in the game the arrow keys scrolled the camera while they
  moved the caret.
- **What we do:** in every form (the menus, the game, the scenario editor), a press of either mouse button outside
  the edit box that has the keyboard takes the keyboard from it as tabbing away does (its caret stops and its
  background is put back), while no control holds the mouse (an open list closes on its own click). The box's own
  rectangle is tested in the window as its anchor maps it. And the arrows' scroll does nothing while an edit box of
  the form has the keyboard.
- **Consequences:** a change without mods: the chat box, the menus' boxes and the editor's lose the keyboard on a
  click beside them; the camera stays while the player moves the caret with the arrows.
- **Off switch:** none.

### Map sizes past Gigantic: the mods' sizes in every list (2026-12-10)

- **Code:** `EEGameOptions::GetMapDimensions` and `EEGameOptions::operator=` (`EEGameOptions.cpp`);
  `EERandomMap::InitializeValues` (`src/Empire Earth/Random Map/EERandomMap.cpp` and Art of Conquest's text);
  `LobbyOpen` and `LobbyShowGameOptions` (`src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`); the scenario editor's
  map tab, `EEUIFSEMap`'s constructor (`EEUIFSEMap.cpp`); the online lobby's join (`EELobbyFillGameOptions`,
  `EELobbyInterface.cpp`), its option limits (`EELobbyInitOptionTypes`, `EELobbyGame.cpp`), its choices
  (`EELobbyGetOptionChoice`, `EELobbyMisc.cpp`) and its box (`EELobbyGameOptionsCtrl::InitComponent`); the list
  `kEEChoiceMapSize` (ours, `ee/EEGameOptionChoices.h`); the registry (ours, `ee/EEModMapSizes.h`,
  `Mods/EEModMapSizes.cpp`), a script's `ee.map_size` and a native module's `EEModHost::mAddMapSize`; gone, the
  scenario editor's own mod sizes (`ee.ui.editor_map_size`, `EEUIFSEMap::AddModMapSize`, `IsModMapSize`,
  `EESEGetModMapDimensions`), whose sizes the registry gives every list.
- **The original's behaviour:** six map sizes, Tiny to Gigantic (42 to 220 tiles a side): the set-up screen and the
  lobby fill them from their strings, the scenario editor's random map list the same; `operator=` makes any other
  size Small; `GetMapDimensions` gives any other 0 x 0; the online lobby takes 0 to 5 from a game room (another size
  leaves the player's as it was); the random map generator's size class of a side past 220 is a verification failure
  that leaves the class as it was.
- **What we do:** a simulation mod adds sizes as it starts (sides of 42 to 500 tiles, a shown name of its Strings
  file's), after the game's six in load order: 6, 7 ... One list of the sizes, the game's six and the mods', fills the
  set-up screen and the lobby, names the chosen size there, fills the online lobby's box and the scenario editor's
  random map list; the online lobby's join takes a size of the joining player's list (another leaves the player's as it
  was, as before), and `operator=` keeps a size the list has (any other is Small, as before). `GetMapDimensions` gives a
  mod's size its sides; the generator puts a side past 220 in Gigantic's size class (its scripts are Gigantic's). A
  cosmetic mod adds none. The path sectors of the computer players' maps (`EEAIContinentManager::CreatePathSectors`) are
  left as they are: a side past 220 takes the original's own answer there, which a retail scenario's blank map of 225 to
  400 tiles (the editor's width list) takes too, so changing it would change those games; its cost: 7-tile sectors,
  about 5,000 of them on a 500-tile side (Gigantic's would give about 600).
- **Multiplayer:** a size is its number in the list; the same mods give the same list. A retail player never meets
  a mod's size (a simulation mod's game takes no retail player); with the game's six every list and value is the
  original's.
- **Consequences:** none without a mod's size: six sizes, the same strings, the same values; no side past 220 reaches
  the generator.
- **Off switch:** no running mod that adds a size.

### The minimap's outline takes a mod's camera pitch (2026-12-10)

- **Code:** `EEMiniMap::Refresh` (`src/Empire Earth/Map/EEMiniMap.cpp`).
- **The original's behaviour:** the outline of the view on the mini map is the ground the screen's corners see from
  a copy of the camera tilted 30 degrees down (`kMinusSixthPi`), whatever the camera's own pitch.
- **What we do:** with a handler of `camera_pitch`, the copy is tilted by the camera's pitch,
  `EECameraControl::GetViewPitch` at its zoom (the mods' answer), so a mod's steeper or flatter camera has its
  outline; without, by 30 degrees as before.
- **Consequences:** none without a handler of `camera_pitch`. Not the simulation's.
- **Off switch:** no running mod with a handler of `camera_pitch`.

### A mod's camera shape: field of view, view distance, fog start (2026-12-10)

- **Code:** `EECameraControl::SetClippingDistances` and `EECameraControl::Update`
  (`src/Empire Earth/Empire Earth/EECameraControl.cpp`); `SetSceneFog`
  (`src/Empire Earth/Graphics Thread/EERenderObject.cpp`); the registry (ours, `ee/EEModCamera.h`,
  `Mods/EEModCamera.cpp`), a script's `ee.camera_shape` and a native module's `EEModHost::mSetCameraShape`.
- **The original's behaviour:** the camera's field of view is 30 degrees (`sCameraFieldOfView`, widened by Hor+ for a
  wide window); its rear clipping at the normal zoom is 35 (`kCameraRearNormal`, grown by Max Zoom); the fog runs from
  a band of fixed depth before the rear clipping distance to it.
- **What we do:** a mod declares any of the three as it starts (`ee.camera_shape{field_of_view = 50, view_distance =
  100, fog_start = 0.5}`: degrees, the distance at the normal zoom, the fog's start as a fraction of the rear clipping
  distance), a cosmetic mod too; for each field the last mod in load order that gave it wins. The field of view is
  taken in place of 30 degrees (Hor+ still widens it), the view distance in place of 35 (Max Zoom still grows it),
  and the fog starts at the fraction of the rear clipping distance. The free camera, the far rear clipping and the
  cinematics' camera mode keep their own distances (the fog's fraction is of those there), and the orthographic view
  its own.
- **Consequences:** none without a mod that declares a shape: 30 degrees, 35 and the game's fog. Not the simulation's:
  what is drawn, and what the pointer picks on the screen.
- **Off switch:** no running mod that declares a camera shape.

### The sound manager counts what it plays and drops (2026-12-10)

- **Code:** `SESoundManager::PlayAndReturnReferencedNode`, `SESoundManager::GetStatistics` (ours) and the member
  `mStatistics` (ours) (`src/Low-Level Engine/Sound Engine/SESoundManager.cpp`, `lle/SESoundManager.h`, whose class is
  0x98 bytes no more); the reader (ours, `ee/EEModSound.h`, `Mods/EEModSound.cpp`: the scripts' unit includes no
  Low-Level Engine header) and a script's `ee.sound.statistics()`.
- **The original's behaviour:** a play of a sample under the manager's lock is played on a free channel (or one it
  frees), played in place of another instance at the sample's or its category's limit, queued paused (a looping one
  with no channel) or dropped; nothing counts which.
- **What we do:** under the lock the play already holds, the manager counts for each sample the plays asked and what
  became of each: played, replaced, paused, dropped (a silent play or one of no sample returns before the lock, as
  before, uncounted). `GetStatistics` copies the counts, the channels and how many hold an instance, under the same
  lock; a native module calls it on `gSoundManager`, a script reads them with `ee.sound.statistics()` (the samples
  asked at least once, by id), from a handler that is not the simulation's (the counts are this machine's alone).
- **Consequences:** a few counts for each play; no sound plays, stops or waits otherwise (the silent loops' fix stays
  unapproved).
- **Off switch:** none (the counts change nothing that is heard).

## A full-screen background can be one whole picture

- **Code:** `UIBFull` (`src/Low-Level Engine/User Interface/UIBFull.cpp`): `EEIsOnePicture`, the constructor,
  `LoadBackground`.
- **Original:** a full-screen background is always a grid of tiles, `<file>_<row>_<column>`, of the row's columns and
  rows.
- **Ours:** when `<file>.png` is on the texture path, the background is a grid of one tile, that picture, stretched
  over the form as the grid is; its texture rectangle becomes the picture's own size. Whether the file is there is
  asked once, as the background is made (`mIsOnePicture`, `include/lle/UIBFull.h`). The main menu's picture comes
  this way: `src/Empire Earth/Data/Textures/mainmenuback.png`, the original's picture without its painted title.
  Without such a file a background is the original's grid. No off switch.

## The main menu's title is an element of its own

- **Code:** `EEAddMainMenuTitle`, called by `EEUIManager`'s constructor
  (`src/Empire Earth/User Interface Thread/EEUIManager.cpp`); the picture is the game's own file
  `src/Empire Earth/Data/Textures/mainmenu_logo.png`, which the build puts beside the exe (`Data`) and a play folder
  takes into its `Data`.
- **The original's behaviour:** the title is painted into the main menu's picture, which is stretched to the window:
  in a window wider than 4:3 the title is stretched with it.
- **What we do:** the title is drawn again as an element over the picture, where the picture's title lies and at its
  height, centred as the menu's other elements are and three to one, the file's shape, in every window (615 x 205
  pixels at 1920 x 1080, its edges on whole pixels). The picture still has its own title under it. The element is
  made only when the file is there, over whatever picture the menu has.
- **Consequences:** none in play: a menu's picture.
- **Off switch:** none; without the file the menu is the original's.

## A list box writes a marked line in red

- **Code:** `kUILBMarkedLine` (`include/lle/UILBString.h`), `UILBString::DrawTextA` and `UpdateTranslatedKey`
  (`src/Low-Level Engine/User Interface/UILBString.cpp`).
- **Original:** every line of a string list box is written in the list's one colour.
- **Ours:** a line that begins with `kUILBMarkedLine` (the character 1) is written in red, without that character,
  and a letter key finds it by the letter after the mark. The Mods page's list
  (`src/Empire Earth/Mods/EEModSettingsPage.cpp`) marks a mod that is switched off. No text of the game's begins
  with that character, so every other list is drawn, and answers the keys, as it did. No off switch.

## Art of Conquest: the ground's textures as Empire Earth lays them (a setting)

- **Code:** `GETerrainMesh::UpdateVisibleTerrain` (`src/Art of Conquest/Low-Level Engine/Graphics Engine/GETerrainMesh.cpp`),
  `gAoCTerrainAsEmpireEarth` (`src/Art of Conquest/Mod/EEAoCMod.cpp`), the mod's `config.ini`.
- **Original:** Art of Conquest gives every tile its texture's whole picture with the picture's top at the tile's far
  edge up the map; Empire Earth's coordinates run the other way (up the map, down the texture).
- **Ours:** the same, unless the mod's setting `terrain_as_empire_earth` is on (off by default; read as the mod
  starts): then a tile's texture is the other way up, as Empire Earth lays it. The shorelines' own coordinates stay.

## The scenario editor is Empire Earth's under Art of Conquest (its layout is not open to override)

- **Code:** `EEUIFScenarioEditor`'s constructor and `CopyData`, `EEUIFSEUpgradePanel`'s constructor, `EESEGamePage`'s
  constructor, destructor, `Load` and `Save` (`src/Empire Earth/Scenario Editor`): no longer marked `EE_OVERRIDABLE`
  (this entry stands over the earlier ones that list them as marked); the game page's four hooks
  (`editor_game_page_made`, `_loaded`, `_saved`, `_closed`: their entries under Hooks) and Art of Conquest's handlers
  of them (`src/Art of Conquest/Mod/EEAoCEditor.cpp`); `module.build`'s `Together.gamepage` is gone.
- **Before:** with the mod on, Art of Conquest's texts of those functions laid the editor out for its own 1024 x 768
  design, without the game's widescreen layout of the editor, and the editor came out wrong.
- **Now:** the editor is the game's own with or without the mod. The one thing Art of Conquest's game page adds, the
  Use Carbon Resource check box (`gWorld.mUsingCarbon`), is the mod's: its module makes it below the page's last
  check box, fills it, saves it and deletes it through the page's hooks. The game has no carbon check box.

## A control's border is drawn as filled strips

- **Code:** `UIControl::DrawBorder`, `EEDrawBorderStrip` (`src/Low-Level Engine/User Interface/UIControl.cpp`).
- **The original's behaviour:** each line of a control's bevelled border is drawn as a line, from its start up to, not
  with, its end (Direct3D 7's rule for the pixels of a line).
- **What we do:** each is drawn as a filled strip of exactly those pixels, in the original's order and colours. Which
  pixels a drawn line covers is the graphics API's to say; a border's line that came out a pixel outside its
  control's rectangle stayed on the screen when the control was hidden, since the form draws again only that
  rectangle (the thin lines left on the Game Settings screen after changing tabs).
- **Consequences:** none in play: the borders of the interface's controls.
- **Off switch:** none.

## A control that goes leaves a margin around it drawn again

- **Code:** `UIControl::GetLeftBehindRectangle` and its callers `UIControl::SetDisplayMode`, `SetLocation`,
  `SetRectangle` (`src/Low-Level Engine/User Interface/UIControl.cpp`) and `UIEntityGroup::Disable`
  (`UIEntityGroup.cpp`).
- **The original's behaviour:** a control hidden, moved or resized, or a group of them disabled (a tab changed), has
  the form draw again its rectangle where it was, and nothing around it.
- **What we do:** its rectangle and 3 pixels around it. A control's drawing can reach a little past its rectangle
  (at the window's size a pixel of the design is more than one of the window's); what lay there stayed on the screen.
  The strips of the entry above did not end it: after changing tabs, the Game Settings screen still showed a short
  line or two where the Video page's resolution list's right edge had been, wherever no control of the new page drew
  over it.
- **Consequences:** none in play: the form draws its background again over a slightly larger area as controls go.
- **Off switch:** none.

## A scroll bar's track ends at its arrows

- **Code:** `EEScrollBarTrack` (ours), the `UIScrollBar` constructor and `UIScrollBar::SetLocation`
  (`src/Low-Level Engine/User Interface/UIScrollBar.cpp`).
- **The original's behaviour:** the constructor makes a vertical bar's rectangle a pixel short of its arrows both ways
  (a horizontal one's also turned by a precedence slip, fixed), and the slider's track a pixel wider than the arrows
  and a pixel into the increment arrow: a list box's bar, placed against the list's right edge, drew the track's
  light border a pixel outside the list. `SetLocation` lays the parts out again from the bar's rectangle with other
  sums: the track as wide as the arrows, the increment arrow a pixel (after a plain move, two) above where the
  constructor puts it.
- **What we do:** the bar is the pixels its arrows cover, and both lay the parts out by one calculation: the track
  from the decrement arrow to the pixel before the increment arrow, as wide as the arrows, inside the list. Nothing of
  the bar reaches past the list for a tab change to leave on the screen (the margin of the entry above covered it).
- **Consequences:** the slider's thumb is a pixel narrower than the arrows from the start, as the original's
  `SetLocation` already left it. A bar made with its length in pixels (the classic list box, the scrolling text
  label, the controls table) keeps its down (right) arrow where it is when laid out again. Two callers gave a length
  a pixel short and lay the bar out again over the full strip, where the original's two errors cancelled: the
  multi-line edit box (`UIEditBox`'s constructor) and Art of Conquest's list box (`CheckScrollBar`,
  `src/Art of Conquest/include/lle/UIListBox.h`) now give the full length, so their down arrow stays put at a resize
  or move.
- **Off switch:** none.

## The settings name the graphics adapters and the renderer, and choose the adapter

- **Code:** `DX7Rasterizer::ActivateRasterizer`
  (`src/Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer.cpp`); `EEInitializeDisplay`
  (`src/Empire Earth/Empire Earth/Empire Earth.cpp`); `EEUIEGSEOutOfGameOk::ProcessEvent` and
  `EEUIEGSEVideoCardComboBox::ProcessEvent` (`src/Empire Earth/UI Events/EEUIEGameSettingsEvents.cpp`); the
  adapters' list, `GXGetRendererName` and `GXDirectDrawEnumerateEx` (`GX/GX.cpp`, `include/gx/GX.h`).
- **The original's behaviour:** the Video page lists the display devices DirectDraw enumerates under the names their
  drivers give, and the rasterizer plug-ins under their own names ("Direct3D Hardware TnL"); another device is taken
  at once.
- **What we do:** the displays are the graphics adapters of the machine that can draw, each once under the name it
  gives itself: first the one the system gives a game that asks for high performance, then the others, a graphics
  card before graphics built into the processor. A software renderer, which draws on the processor, is listed only
  when it is the system's own choice (a machine with nothing else), named so. No names are listed in the code: an
  adapter says its kind, and one that cannot draw is not listed by the graphics library at all. The program
  draws with one adapter, chosen as it starts: the one the settings keep (`Screen ID`, its place in the list), else,
  or when that one cannot be started, the first. So another video card chosen on the Video page takes a new start:
  from the main menu OK reads Restart and starts the game again (as for the mods); in a game it is kept for the next
  start. The rasterizer takes the name of what draws once its devices are enumerated: "WebGPU" with the system
  interface in brackets (Direct3D 12, Vulkan, Metal ...). That name is the one the settings keep (`Rasterizer Name`).
- **Consequences:** none in play: which adapter draws, and two names on the settings' Video page.
- **Off switch:** none; with one adapter the page has one video card, as before.

## The machine's own address is the one it reaches the network from

- **Code:** `PlatSocketGetRoutedAddress` (`include/platform/PlatSocket.h`); `IPAddr::GetLocalAddr`
  (`src/Empire Earth/WONAPI/WONSocket/IPAddr.cpp`); `NPIMGetLocalAddress`
  (`src/Low-Level Engine/Network Engine/TCP Protocol/TCP Protocol.cpp`).
- **The original's behaviour:** with no network adapter chosen, the lobby and the TCP/IP plug-in take the first
  address the machine's own name resolves to; the plug-in asks the system for the address of its route only when
  the name gives none.
- **What we do:** with no adapter chosen, both take the address of the system's route first (a datagram socket
  connected to an address outside every local network; nothing is sent), and the name's first address only when
  there is no such route. On a machine with a virtual adapter (a hypervisor's switch, a VPN) or whose name is its
  loopback address, the name's first address is not the one its traffic goes through: the lobby showed it as the
  local address, and a LAN game's host refused every player of the real network, whose addresses were not of that
  network (`LanLogic`'s join check). An adapter the player chose is used as before.
- **Consequences:** none in play: which of the machine's addresses the game names as its own.
- **Off switch:** none; a machine whose name resolves first to its routed address gets the address it had.

## The install's language: its code page, texts and fonts

- **Code:** `EEStartLanguage` (`src/Empire Earth/Language/EELanguage.cpp`, `include/ee/EELanguage.h`); the code page
  in `include/platform/PlatString.h` (`PlatSetCodePage`); the fonts' fallback faces in `include/platform/PlatFont.h`
  (`PlatFontRegisterFallback`); `UResourceFile::sLanguage`; `EEModReadGameLanguage` (`src/Empire Earth/Mods/EEModStrings.cpp`).
- **The original's behaviour:** a translated game was a translated install: its `Language.dll` held the strings in its
  language, the game's text was in the system's ANSI code page (1251 on a Russian Windows, 949 on a Korean one), and
  GDI drew the characters a face lacked from the system's linked fonts (Gulim, SimSun, MingLiU).
- **What we do:** the string table built into the program is English; the installer writes the install's own strings,
  from its `Language.dll`, as `Language\<language>.txt` in the data root, and that file names the install's language.
  At the start the game takes its code page from the language (on every system the same: Windows' own tables there,
  tables made from the same code pages elsewhere), gives the strings their install's texts, reads the game's and the
  mods' `Strings\<language>.txt` in it, and registers the fonts of the data root's `Fonts` folder (the installer's Noto
  Sans CJK for Korean and Chinese) as the faces the translation names and as every font's fallback for the characters
  its face lacks. The resource file's language is the install's (the original's Korean settings read it). With no
  `Language` folder the game is English, as before.
- **Consequences:** a Russian, Polish, Korean or Chinese install shows its language, as its original did; text typed or
  pasted, the clipboard and the lobby's text follow the same code page. The Korean and Chinese characters are Noto's,
  not Gulim's, SimSun's or MingLiU's. The Art of Conquest mod's tables do not take a translation's epoch titles, so
  that they are the same in every language.
- **Off switch:** none; an English install, or one with no `Language` folder, is in English.

## A civilization to the mods: its tags, its traits, and the mods' categories of upgrades (2026-12-02)

- **Code:** the mod layer's new units `src/Empire Earth/Mods/EEModCivilizations.cpp` (tags, traits, a unit replaced,
  the saved part), `EEModCivilizationTags.cpp` (a civilization file's block, the tags message) and
  `EEModCivilizationCategories.cpp` (the mods' categories), all of `include/ee/EEModCivilizations.h`; the script's
  `ee.civilization`, `ee.civilization_tag`, `ee.trait`, `ee.civ_builder.category`, the player's `tags`, `has_tag`,
  `add_tag`, `give_trait`, `replace_unit` (`EEModScript.cpp`); `EEModHost::mAddCivilizationCategory`
  (`ee/EEModNative.h`); the mods block's section 2 (`ee/EEModSaveBlock.h`); the message kind 0xfc
  (`kMessageCivilizationTags`, `ee/EEModJoin.h`; `ee/EEMessage.h`: a mod's own kinds are 0xaf..0xfb and 0xfd). The
  original's functions, each with its `DEVIATION` line:
  - `EECivilizationManager::Load` (Empire Earth.exe 0x669292): no longer marked `EE_OVERRIDABLE`, its ledger line gone;
    after the file's categories it adds the mods' (`EEModMakeCivilizationCategories`), numbered after the last the file
    added, and a category has all 60 levels while a mod adds one (`mLevelCount`), else the file's 37.
  - `EECivilizationManager::ApplyUpgradeLevel` (0x669b64): no longer marked, its ledger line gone; its text unchanged.
  - `EECBProcessUpgrade` (0x6823e2, 0x682409): it carries the upgrade's category (`mCategory`, from `ApplyUpgrade`), and
    `Execute` lets the mod whose category it is apply the level (`EEModApplyCivilizationLevel`) before the game does.
  - `EECBUIListBox::FormatUpgrade` (0x67dd4f): a mod's category's level is named by the mod
    (`EEModGetCivilizationLevelNameID`), every other as before.
  - `EECBUIListBox::DrawUpgradeLine` (0x665fc7): Art of Conquest's text in both games (no value drawn for a level from
    0x26, which only a mod's category has), no longer marked, its ledger line gone.
  - `EELoadCivilization` (0x680840), `CivBuilderLoadCivilization`, `CivBuilderWriteCivilization` (0x6802ef),
    `CivBuilderCreateCivilization` (0x680ffd), `EEApplyCivilizationFile` (0x6806e7) (`EECBCivilizationFiles.cpp`),
    `EECBEditableCivilization::Apply` and `EEUIEPDCSOk` (`EEUIEPDCSEvents.cpp`): a civilization file's tags and its
    mods' categories' upgrades read, written, sent and given to the player (below). `EELoadCivilization` reads the
    file through `EEModReadCivilizationFile`, the one reader of a declared civilization's file too: the name bounded
    by its buffer (the original read any length into 0x200 bytes), a list number kept by one rule (below).
  - `EEMCivUpgradesPurchased::Execute` and `EEApplyCivilizationFile`: `civilization_applied` is announced while a mod
    declares a tag or a trait too (`EEModHearsCivilizationApplied`), the civilization's traits applied first.
  - `EEEvent::RunEffect` (one text, Art of Conquest's): effect 2 runs again for a unit a player has in place of the
    effect's; effect 19 converts as the player's civilization has its units (`EEModConvertEventUnits`).
  - `EEWorld::Clear`: the players' civilizations as the mods have them go with the game, but while a saved game loads.
  - `EEGameStateLoader::Load`: the mods block's state is read before the save's own bytes load and kept once they did
    (`EEModReadSavedState`, `EEModKeepSavedState`); the properties' own include gone with the call that needed it.
  - The Art of Conquest module: its `EECivilizationManager::Load`, `ApplyUpgradeLevel` and the alias of the game's text
    are gone; it adds its powers' category through the host (`EEAoCRegisterPowersCategory`,
    `src/Art of Conquest/Mod/EEAoCCivilization.cpp`), and `module.build` lists `EECivilizationManager::Load` as one text
    for its callers (`Same`).
- **The original's behaviour:** a civilization is its name and its bought upgrades. Empire Earth's categories are the
  file's; Art of Conquest's `Load` appends its "Special Powers" category (levels 0x26..0x3c, its cost world value 0x56)
  and its `ApplyUpgradeLevel` applies those levels through the powers' manager.
- **What we do:**
  - A civilization has tags, which name what it is in no language: a premade's file name, the tags a mod gives that
    premade, the tags a made civilization's file carries after its upgrade list (where the original stops reading: the
    file's own layout is unchanged), and a handler's. A trait (a unit replaced: the player's technology that makes one
    unit makes another, with its name, picture and costs) is given free by a tag, by a handler, or bought.
  - A mod adds a category of upgrades: a module through the host, a script with `ee.civ_builder.category`, whose
    powers are traits a civilization buys. The game's table keeps its 35 categories (the file's 25 leave 10); one that
    finds the table full is left out, logged. A file keeps the upgrades of the game's own 25 categories in its list,
    by number, as the original binaries read them; an upgrade of a mod's category (a table row's, a module's, a
    script's) it names in the block after the list, by its category's name and its level's string key, since its
    number depends on the mods that run (as an epoch is named, not numbered). On reading, a name becomes the number it
    has with the mods running now; one no running mod has is left out, logged. A list number is kept when its
    category's number never moves: one of the file's categories, or a mod's that asks for its number and has it (Art
    of Conquest's powers ask for 27, after its file's 27, as retail numbers them, and are placed before any other
    mod's category; logged when the number cannot be had); any other is left out, logged.
  - A made civilization's tags travel in a message of their own (0xfc), sent before its purchase is requested, so that
    the purchase finds them and applies their traits; one that comes after it applies them to the civilization already
    applied. Only while a running mod declares a tag or a trait, and in a game with other players only when its host is
    one of ours (`EEModHostIsOurs`, `ee/EEModJoinTransfer.h`: this PC is the host, or the lobby join's answer carried
    our marker): a retail host does not know the kind and would leave the game over it, so a player of
    ours at a retail host sends none, logged ("civilization tags not sent"), and every player alike plays his
    civilization without its tags. A player who joined without the lobby (a test's direct join) sends none either, nor
    one whose game moved to another player's host (`EEModForgetHostIsOurs`). The saved game keeps the players' tags,
    given traits and replaced units in the mods block's section 2, only when there is any.
- **Consequences:** none without a mod that declares a tag, a trait or a category (each opening tests that first): no
  message, no section, no file block, the 37 levels. Art of Conquest's powers are its category added the registry's
  way, with the same number (after the file's 25), ids, cost, levels and 60 levels a category, applied in the same
  order (the category's own levels by the module, every other by the game): its games play as before. One difference,
  in a hand-made file only: a level 0x26..0x3c of a category other than the powers' no longer applies a power (Art of
  Conquest's text tested the level alone); no builder writes one. A civilization this builder saves with Art of
  Conquest's Spaceships, Space Fighters or powers holds those in the block: retail Art of Conquest reads the list
  alone and sees the civilization without them (its own builder's files, which hold them in the list, still read
  here: the list number of a category whose number never moves is taken as it is). A list number of a category that
  is not there (a retail Art of Conquest file read without the mod) is left out, logged, rather than sent to the host
  as an upgrade no category has.
- **Off switch:** no running mod that declares a tag, a trait or a category of civilization upgrades.

## A mod declares a premade civilization (2026-12-02)

- **Code:** `src/Empire Earth/Mods/EEModPremadeCivilizations.cpp` (new) and `include/ee/EEModCivilizations.h`; the
  script's `ee.add_civilization` and `ee.has_civilization` (`EEModScript.cpp`). The original's functions, each with
  its `DEVIATION` line:
  - `EECivilizationManager::LoadPremadeCivilizations` (0x681672): before the sort, the declared civilizations' rows get
    their checksums (`EEModMakeDeclaredCivilizations`), their upgrades then known by number.
  - `EELoadCivilization` (0x680840): a declared civilization's name and upgrades come from its declaration
    (`EEModLoadDeclaredCivilization`) before any file is looked for.
  - `EEComputerPlayer::ChooseCivilization`: the declared civilizations whose `computers` epochs hold the epoch join
    the list it picks from (`EEModAddComputerCivilizations`).
- **The original's behaviour:** a premade civilization is a row of `dbpremadecivs.dat` and a `.civ` file of its name in
  `Data\Civilizations`; the row's checksum is the file's (`MatchesPremadeCivilization`: the upgrades' count, the
  name's characters, the upgrades' ids). The computer player picks from a list per epoch in its code.
- **What we do:** a mod declares a premade civilization by its file name, its name's and era's string keys and its
  upgrades (by category name and level key, or a `.civ` file of the mod's own). The first declaration of a name stands:
  the game's own rows come first, then the mods in load order; a later one is left out, logged. The row is made by the
  script (a copy of the last of its era, its index the next); its checksum is the game's formula over the upgrades
  the running mods have, once the categories are loaded. An upgrade no running mod has is left out, logged. Art of
  Conquest's Japan and Korea are declared this way (`tools/data_mod.py`), and its mod ships no `japan.civ` or
  `korea.civ`.
- **Consequences:** none for the game's own civilizations. A declared civilization travels and saves as a made one
  does, its name and its upgrades: no new message, no save change. Art of Conquest's Japan and Korea have retail's
  rows, checksums and upgrades in retail's order (the proof of `tools/data_mod.py`), so a game with retail players is
  unchanged. A row's unused database id (`mUnusedDatabaseID`, which nothing reads) is the copied row's, not the next.
- **Off switch:** no running mod declares a premade civilization.

## The repair cursor over every land building (2026-12-03)

- **Code:** `EEUIFMainGame::GetCommandOnUnit`, both texts (`src/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`,
  Empire Earth's 0x64ec5f; `src/Art of Conquest/Empire Earth/User Interface Thread/EEUIFMainGame.cpp`, Art of
  Conquest's 0x66588c).
- **The original's behaviour:** with citizens selected, the hammer showed over a player's own unit whose kind flags
  were the building's (Art of Conquest: that had the building bit), or that was a missile base, the airport or a tower
  (Art of Conquest: its missile bases and teleporter too), when it was damaged or unbuilt. The kind flags are the
  selection's roles: an armed building is a military one, a fortress a fortress, so the pillbox never showed it, and a
  fortress only when built, damaged and enterable by the selection (unbuilt: the plain pointer).
- **What we do:** the hammer shows over a land building (`IsLandBuilding`) that is damaged or unbuilt, the test the
  click itself repairs by (`EEAMouseClick::Execute`); a fortress at full health shows the enter cursor as before.
- **Consequences:** the cursor only: the pointer picture is read by nothing that orders or simulates.
- **Off switch:** none.

## The mods' unit replacements in a game begun from a file, its units left as they are (2026-12-03)

- **Code:** `EEModApplyStandingTraits` and `EEModKeepSavedCivilizations` (`src/Empire Earth/Mods/EEModCivilizations.cpp`);
  `EEUserInterface::TestScenario` and `EEUserInterface::SaveAndTestScenario` (both texts, Empire Earth's and Art of
  Conquest's), each with its `DEVIATION` line.
- **The original's behaviour:** none of its own (the mods' traits are ours). Before this, a trait's replacement
  (`replace_unit`) was applied only when a civilization was applied, converting the player's units of the replaced
  class; a save or a scenario made before the mod ran, and the scenario editor's test (it plays the editor's world,
  whose civilizations were set while it was edited, when traits are not applied), kept the replaced unit's
  technology: an English barracks trained Grenadiers.
- **What we do:** once a save or a scenario loaded (not into the editor), and as the editor's test begins, every
  player's traits are applied without converting its units: the replacing unit is trained from then on and the
  upgrades are named for it, and the units the file holds or the designer placed stay as they are. A replacement the
  save recorded is made again as before; applying a civilization still converts.
- **Consequences:** a loaded save trains as the running mods replace; every machine of a multiplayer game loads with
  the same mods, so they agree.
- **Off switch:** none.

## A civilization's own look of a unit by age (2026-12-03)

- **Code:** `SetEventUnitModel` (`src/Empire Earth/Scenario Manager/EEEvent.cpp`, which both texts run), with its
  two `DEVIATION` lines; `EEComplexUnit::Init` (a new unit takes the player's scale of its class, not the class's:
  the same number in the original game, which never changes the player's); `EEModGetPlayerLook`,
  `EEModSetLookScale` and `EEModApplyLooks`; `EEEvent::RunEffect`'s button effect (kind 1, after `SetEventButton`:
  `EEModApplyLookButton`); `EETechTreeEpoch::Research` (both texts: the looks of the epoch the
  player reached, `EEModApplyEpochLooks`) (`src/Empire Earth/Mods/EEModCivilizations.cpp`).
- **The original's behaviour:** an age's event sets the player's model of a unit class (an effect of kind 6: the
  House drawn as the Middle Ages' House), the same model for every civilization.
- **What we do:** before the model is set, the mods are asked for the look the player's traits give that class in
  the epoch the effect belongs to (`look_of`); when there is one, its class's model is set in the effect's place,
  and the player's scale of the class is the look class's (the size the model was made for; the units it has are
  resized, the ones made later take it). A look may also be a graphic of its own (a row of the graphics table, a
  mod's new model of the building): that graphic is set in the effect's place, at the class's own scale, and the
  button stays the class's (2026-12-07). An effect that sets the button of the technology that makes the class (an
  age's own picture for it) has the look class's picture set in its place, at the button's place and under its hot
  key (the build button and the portrait, one object). An effect that replaces a look's model with one of no look
  gives the class
  its own scale again. The rest stands: only the player's latest model effect sets it, and the player's units of the
  class are redrawn.
  A player reaching an epoch sets the looks of that epoch, of a class its event does not re-skin too (the Dark
  Age's event re-skins the House alone: a Temple's look from the Dark Age on shows there); a look that ends in such
  an epoch stays until an epoch re-skins the class. A trait the player has once its age came (given later, a save
  or a scenario begun, the editor's test) sets the look at once, as the event would have.
  The epoch is asked by its stable id: the age reached (`EETechTreeEpoch::Research`) and an effect's epoch
  (`EEEvent.cpp`, `EEModApplyLookButton`) are the chain's numbers, turned into stable ids (`EEEpochStableID`;
  2026-12-10: the numbers were passed as they were, so a mod's added age, Extended Ages' Neolithic, set the next age's
  looks one age early).
- **Consequences:** none without a trait that gives a look (a retail game, its replays). With one, a model's tag
  points and its size go with it (where an armed building's shots leave, the height effects show at); the footprint
  and the collision sphere are the class's own. Every machine of a game runs the same mods, so they agree.
- **Off switch:** none.

## A unit drawn with the texture the mods give it: layers laid on it, or another texture (2026-12-09)

- **Code:** `EEROUnits::DrawUnitModel` (both texts: `src/Empire Earth/Graphics Thread/EEROUnits.cpp`, and Art of
  Conquest's in its mod), with its `DEVIATION` line: the texture it hands the model is asked of the mods first
  (`EEModUnitTexture`, `src/Empire Earth/Mods/EEModCivilizations.cpp`); `GEFindTextureFile`
  (`GEOpenFormatsFile.cpp`): a texture name with a `|` in it is a layered texture (`GETextureLayers.cpp`).
- **The original's behaviour:** a unit is drawn with its graphic's texture for the part shown, the same for every
  player of every civilization (the player's colour aside).
- **What we do:** the mods may give a unit class another texture (`retexture`) and texture layers (`texture_layers`: a
  mask per texture, `Data\Layers\<layer>\<texture>.png`, laid by recolor, multiply, paint, scale or tone, with a
  colour), by trait, for every player (`ee.texture_layer`, `ee.retexture`), or for one player by a handler
  (`p:texture_layer`, saved with the game), in the ages they name. Each player's set is worked out where its looks are
  (an age reached, its traits applied, a save loaded) and handed to the drawing; the drawing asks it per graphic, part
  and class, and the texture made (the base's bytes with the layers laid on them, as it loads) is loaded once and kept
  for the session.
- **Consequences:** none without a mod that gives one (a retail game, its replays): `EEModUnitTexture` returns the
  graphic's texture untouched. Drawing only: the simulation never asks it, so players with other masks or none still
  play the same game.
- **Off switch:** none (a mod's own setting, as Civilization Units' Historical Skin Color).

## A mod's synced files: the host's files every player of a game reads (2026-12-06)

- **Code:** the mod layer's new units `src/Empire Earth/Mods/EEModSync.cpp` (the rules, the digest, the stream),
  `EEModSyncGame.cpp` (the game's set), `EEModJoinWire.cpp` (the join package's bytes, its two sides, the test's
  channel: `include/ee/EEModJoinWire.h`) and `EEModJoinTransfer.cpp` (the package on the game's socket:
  `include/ee/EEModJoinTransfer.h`), of `include/ee/EEModSync.h`; mod.ini's `Sync` (`EEModManager::FindMods`); the
  join request's digests (`Mods/EEModJoin.cpp`); `EEModHost::mCountSyncedFiles`, `mGetSyncedFileName`,
  `mReadSyncedFile` (`ee/EEModNative.h`); the tests `tests/mods/mod_sync_test.cpp`, `mod_join_test.cpp` and the
  fuzzers `mod_sync_fuzz.cpp`, `mod_join_fuzz.cpp` (`tools/xbuild.py synctest`). The original's functions, each
  with its `DEVIATION` line:
  - `EEServer::ProcessConnectionRequest` (`Communications/EEServer.cpp`): a joining player of ours is offered the
    host's join package, its settings that apply at once and its synced files (`EEModOpenJoinTransfer`); a
    connection request he sends again keeps the package and its id.
  - `NESynchronousClient::Receive` (`Low-Level Engine/Network Engine/NESynchronousClient.cpp`): each datagram received
    is shown to a hook first (`gNEClientDatagramHook`, NULL unless a simulation mod ran as the game's classes
    were registered), which takes the join package's kinds 0xfe and 0xff; every other goes on to the factory as before.
  - `NESynchronousServer::ProcessPendingPlayerInputs` (`Low-Level Engine/Network Engine/NESynchronousServer.cpp`): the
    same, with the sender's slot (`gNEServerDatagramHook`).
  - `EELobbyGame::GetJoinGameReplyHook` and `HandleJoinGameReplyHook`
    (`WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyGame.cpp`): a host of ours puts 5 bytes after a lobby join's answer
    to one of our players (`EEModWriteJoinReply`: the marker, and whether a package comes); the joining player reads
    them when they are there (`EEModReadJoinReply`).
  - `EEDataPreLoading::LoadGame` (`Data Pre-Loading Thread/EEDataPreLoading.cpp`): before `EEGameState::Create`, the
    game's synced files are put together (`EEModSealSyncedFiles`), a joining player's after his host's package came
    whole and right; when that fails the game is not created and the error is its message (`mod_sync_failed`), the
    original's path for a game that fails to be created.
  - `EELobbyJoinGame` (`WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyInterface.cpp`) and
    `EEAJoinOrHostAGame::Virtual4` (`Actions/EEAJoinOrHostAGame.cpp`): a join on a client kept from the last join (one
    left or refused in the lobby, where the original keeps its `EEClient`) forgets what that host sent
    (`EEModEndHostSettings`, as a new client's constructor does): its settings too, which were kept before. The lobby's
    join then takes the lobby answer's word (`EEModBeginLobbyJoin`): whether the host is ours and a package comes.
  - `NESynchronousServer::ProcessCommunicationsTickResponse` (`Low-Level Engine/Network
    Engine/NESynchronousServer.cpp`): an input in a client's tick response that names the host's slot (0xfe) as its
    sender is dropped. A client's game names its own slot, which the host never gives it as 0xfe; such an input reached
    every player as the host's own, so a player could pass for the host (any input the game takes from the host alone).
  - `EEAServerMigration::Virtual4` (`Actions/EEAServerMigration.cpp`): a player whose game moves to another player's
    host forgets that his host was one of ours (`EEModForgetHostIsOurs`): the new host is not known to be ours, so he
    sends it no civilization tags (`EEModHostIsOurs`), as at a retail host. A player promoted to host is the host and
    sends them as before.
- **The original's behaviour:** a game is created from the options alone; a joining player receives the game's
  options and the players, and nothing of any file. A datagram of a kind its factory does not know is dropped
  (`NEMessage::ConvertMemoryToMessage`).
- **What we do:** a running simulation mod may name files in its mod.ini (`Sync`) that its play depends on and a player
  may change. As a game is created the game puts together their set: the host's and a player alone take their own, a
  player of ours who joined a host of ours through the lobby the host's. As he connects, the host makes his join
  package: `u32 S`, its settings section of S bytes (the host's settings, "A game with other players" above), then the
  synced files' stream (only the bytes of files whose digest his join request did not list). It goes as raw datagrams on
  the game's socket, to his slot alone, outside the communications ticks: DATA (0xfe, 26 bytes and a piece of at most
  550, so at most 0x240 bytes, the player's receive buffer) from the host, REQUEST and END (0xff, 16 bytes) from the
  player. The player asks and the host only answers. As the host's datagrams come (its ticks among them) the player's
  receive thread asks for the first piece (a REQUEST of the id 0, answered with that piece alone, so a forged sender
  gets one datagram an ask), every 500 ms until it comes; then for the pieces after it, at most 30 asked for and not
  here, asking for more once 8 are free, and again for each piece not here a wait after it was asked for (500 ms, then
  twice the time answers take within 200..2000 ms, doubled when it runs out until a new piece comes). The host sends the
  pieces asked for, at most 30 an ask and nothing unasked, and drops the package at his END, past a budget of 8 sends a
  piece and 60, or after 120 s with nothing from him (at most 16 packages at once). The player places pieces by number
  and checks the whole against its 64-bit digest. His loading thread waits for it before the game is made, at most 15 s
  with nothing new and 120 s in all, or until the join ends (the player left the game), and sends nothing (the
  connection is the receive thread's: the main thread may close and free it); the other players wait at their loading
  screens meanwhile. The files and settings stay in memory; nothing received is written, run or loaded; every datagram
  is read within its true length, every length and count against the limits (a package of at most 4 + 0x40000 + the
  stream's limit), the received stream within its bytes and every received path must be one the player's own mod.ini
  names, of an extension that is no code's. The mods read the set through `EEModHost`. TEST ONLY:
  `EE_TEST_MOD_JOIN_DIRECT` makes a join without the lobby (a test's direct join) one of ours on both sides,
  `EE_TEST_MOD_JOIN_DROP=N` drops every Nth datagram of the transfer that comes.
- **What a retail game sees:** nothing: the 5 bytes after a lobby answer go only to a player whose join was one of ours;
  the host makes a package only for such a player and sends its pieces only as a REQUEST asks, which no retail game
  sends (so a retail player who joins with the name of an earlier player of ours is sent nothing either); and a player
  asks only a host whose lobby answer was ours. The digests are after the bytes a retail host reads. Nothing of it
  enters a tick, so no other player, retail or ours, sees a byte. Neither original game has a constructor for 0xfe or
  0xff, so a stray one would be dropped.
- **Consequences:** with no running simulation mod, no package and no wait: the hooks stay unset (set but idle when
  every simulation mod was left out after the registrations), and a lobby answer to one of our players still carries
  the 5 bytes (no package said to come). With one, a joining player of ours waits as
  his game loads for his package: a few datagrams when he has the host's files, about a second for Age of AI's 154 KB of
  personalities (the test's channel, 30 ms each way: 0.8 s with no loss, 5 to 6 s at 10 % lost, about 17 s at 30 %),
  about 11 s for the 2.4 MB limit at 30 ms each way and 49 s at 250 ms there and back, 92 s with 3 % lost there. The
  host and a player alone read their files again as each game is made (a restart, a load); the host who sent them to a
  joining player plays those he sent. Every PC of a game reads the same files; a player whose host's package does not
  come whole and right leaves the game as it loads with the message, instead of playing out of step. A player who joined
  without the lobby (a test's direct join) plays his own files and settings, as one at a retail host does. Unproven
  without two machines: the transfer over a real network and through a NAT (the package goes to the address the game's
  own datagrams use).
- **Off switch:** none; a mod without `Sync` has none (its package carries its settings alone).

## Android's defaults: effects off, the isometric zoom

- **Code:** `kSwitches` in `src/Empire Earth/Empire Earth/EEGraphicsEffects.cpp`;
  the settings' defaults in `src/Empire Earth/Empire Earth/EEPreferences.cpp` (`mShadowQuality`, `mZoomStyle`).
- **The original's behaviour:** no platform defaults. The effects and the sun shadows are on by default here (the
  macOS entry above changes the anti-aliasing the same way).
- **What we do:** on Android the defaults of `[Graphics]` Anti Aliasing, Ambient Occlusion, Pixel Lighting, Fire Light
  and Shadow Quality are 0, because turning them on lost the GPU device on a Mali-G76 as a game's first frames were
  drawn. Water Reflections is on there too: the frame's terrain and models are drawn again into a picture of half the
  view's size each way, only while water is in view. `[Game]` `ZoomStyle` defaults to 2, the isometric zoom, which
  looks down 35 degrees at every zoom (see "The isometric zoom looks down 35 degrees"). config.ini lists these values,
  and a player can change each.
- **Off switch:** the settings themselves.

## The online lobby offers the game options' choices as the game's set-up screen does

- **Code:** `src/Empire Earth/Empire Earth/EEGameOptionChoices.cpp` (new, `include/ee/EEGameOptionChoices.h`), read by
  the set-up screen (`LobbyOpen`, `LobbyShowGameOptions`, `EEUIELEGameVariant`, `EEUIELEGameUnitLimit` in
  `src/Empire Earth/UI Events/EEUIELobbyEvents.cpp`) and by the online lobby (`EELobbyGameOptionsCtrl::InitComponent`,
  `UpdateOption`, `OptionChanged`; `EELobbyInitOptionTypes` in `EELobbyGame.cpp`; `GetEpochText`, `PaintDetailsHook`
  and `EELobbyInit` in `EELobbyInit.cpp`; `EELobbyFillMapTypeCombo` and the new option helpers in `EELobbyMisc.cpp`).
- **The original's behaviour:** the single player and multiplayer set-up screen fills its map types, starting
  resources, epochs, unit limits (world value #26), wonders (#77) and game variants (those that may be chosen) from the
  loaded tables. The online lobby fills only its map types so; its starting resources (5), epochs, game variants
  (Tournament, Standard) and wonders (Off, 1 to 6) are fixed lists in its layout (`GameOptionsCtrl.cfg`), its unit
  limits 50 to 1200 in its code, and each option takes no value past a fixed limit (5, 2, 1201, 7). The tables say the
  same as those lists, so nothing showed it until a mod changed them: NeoEE's Hyperion, DeathMatch and Medium variants,
  its two more starting resources, unit limits to 4000 and 30 wonders could be chosen on the set-up screen, never in
  the online lobby.
- **What we do:** one list of each, built from the tables, filled into both screens' boxes (the online lobby's replace
  its layout's items), and the online lobby's limits raised to take every value of the lists, never below the
  original's. Its game list's details name the epochs, starting resources and variant as the lists do, and so does
  its epoch filter. What travels is unchanged: each option's value is what the original sends (the variant's row less
  one, the resources' set, the limit itself, the wonders' count), so an original game reads a game of ours as before.
  With the original's tables every list is the original's; the names of the starting resources and variants are the
  game's own strings in place of the lobby layout's, the epochs' the game's too (under Empire Earth the lobby's epoch
  filter had named its last choice "Space Age" where "Random Epoch" belongs).
- **Consequences:** a mod's choices show in the online lobby. A player whose game lacks a mod's value (an original
  game, or ours without the mod) still meets it as before this change: an original lobby leaves its box unchanged for a
  value past its limit.

## The computer player drafts the first free unit of a type (2026-12-22)

- **Where:** `EECPFindFirstOfType` in `src/Empire Earth/AI Thread/EECPPersonnel.cpp`, for `EECPPersonnel::FillRequest`
  and `RemoveUnit`.
- **The original's behaviour:** both call `find` on the pool of free units, a multimap by unit type; VC6's returns the
  first of the equal keys (it calls `lower_bound`), the unit longest in the pool.
- **What we do:** the same, written out. The C++ standard lets `find` return any of the equal keys, and libc++ 22's
  returns the one highest in its tree. With several free units of a type the computer player drafted another one than
  the original's: in a game with original clients the machines went out of sync, as a rule when a computer player with
  two idle sea transports ferried its citizens. `RemoveUnit` also missed the units before the one found, so a dead unit
  could stay in the pool.
- **Lockstep:** restores the original's choice; builds of ours made with libc++ 22 before this change do not match it.
