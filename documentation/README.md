# Xenosaga Episode III — Game Architecture

*Xenosaga Episode III: Also sprach Zarathustra* is a role-playing game by
Monolith Soft, published by Namco Bandai Games for the PlayStation 2 in 2006.
It shipped on two DVDs. This source tree rebuilds the North American release,
`SLUS-21389`.

This page gives the overall structure of the game. The pages linked below go
deeper into each part.

## Contents

This page covers the programs on the two discs, the overlays, memory,
start-up, the frame, the title screen and the play session, the menus and the
optional content, the scripts and the layers of the code. The other pages are
grouped by area. The [glossary](glossary.md) lists every term used across the
pages, with a link to the place where it is explained.

**Architecture**

| Page | Topics |
| --- | --- |
| [Memory management](architecture/memory.md) | The EE memory map, static buffers, the pool and its users, the memory banks of the field, the battle pool, the fixed window, the menu pool, RgHeap, packet buffers, the scratchpad, IOP and GS memory |
| [Files and resources](architecture/files-and-resources.md) | The two discs and their archive groups, from a path to a position on the disc, the read queue and the event read ring, disc change, overlays, packed XC blocks, resource keys, loading a place, the name map |
| [Save data](architecture/save-data.md) | The save image and its blocks, the options, the story tables, the checksum, a new game and the Episode II bonus, clear data, the memory card layer, the save screen, thumbnails, the JPEG codec |
| [Runtime libraries](architecture/runtime-libraries.md) | The Sony SDK, the CRI middleware, the SNDF sound client, zlib, libpng and the C runtime linked into the executable, their versions, the IOP modules |
| [Rendering pipeline](architecture/rendering.md) | The hardware path, packets, video memory, the two display modes, the render step, the final packet callbacks, model drawing, the VU1 programs, frame pacing, textures, 2D drawing, the order of drawing in a frame |
| [Audio](architecture/audio.md) | The sound layers, sound numbers and bank slots, bank files, field banks, footsteps and reverb, cues, music, ADX streams, volume, the sound natives, sound in events, battles and the minigame |
| [From Episode II to Episode III](architecture/from-episode-ii.md) | What the code of the two games shares, what evolved from the same engine and what was replaced |

**Scripting**

| Page | Topics |
| --- | --- |
| [The SB virtual machine](scripting/sb-vm.md) | Script images, linking, script threads, the stack, the 99 opcodes, waiting, messages, the scripts of a place and of a battle, the routine stack of the main loop |
| [Natives](scripting/natives.md) | The registry, the calling convention and every native of the 22 modules, from `runtime` and `objx` to `bat` and `robo` |
| [Events, places and field messages](scripting/events.md) | The step stack, the game loop block, place numbers, the place resource file, scene kinds, loading a place, events sent to scripts, talks, flags, place changes, the intermission and the disc change |
| [Cutscenes, movies and narrated events](scripting/cutscenes.md) | The event viewer and its event files, clusters and their elements, captions, pause and skip, movies and caption scripts, the IPU movie decoder, narrated events |

**Engine libraries**

| Page | Topics |
| --- | --- |
| [xgl, the system library](libraries/xgl.md) | Start-up, the frame step, interrupts, DMA, controllers and vibration, studios, cameras, lights, culling, geometry helpers |
| [Math helpers](libraries/math.md) | The VU0 unit, quadword copies, MMath, the current matrices, quaternions, projection and clipping, progress curves, cyclic values, sine waves of the UI |
| [The model library](libraries/pxy.md) | Model data, the next-model block, submitting a model, draw entries and batches, the flush, shadows, fog, lights, clip planes, the VU1 microcode and the VU0 microprograms |
| [sef, the visual effect system](libraries/sef.md) | Effect keys and files, effect scripts, the effect objects and their life, linked objects, debris, ground effects, the screen shatter transition |
| [sef effects: simulation and drawing](libraries/sef-drawing.md) | The object pools, tracks and keys, line records, slot scripts, emission, points, positions and shapes, noise, the draw passes |
| [sdv, the effect sequence driver](libraries/sdv.md) | Key sequences, the executors of a frame, wind, the camera schedule, specials, alters, lens flares |
| [The sv layer](libraries/sv.md) | The passes of a frame, image lists, the draw list, depth sorting of sprites, models drawn by effects, the lights of effects |
| [Screen effects](libraries/screen-effects.md) | Pages and coordinates, the filter slots and the filters, the `gifState` modes, the glow, the fading copy |
| [Actors](libraries/actors.md) | The actor pool and the matrix heap, the resource set, the actor record, motion channels, parents and attachments, the update and the drawing of a frame, lights, ground shadows |
| [Animation](libraries/animation.md) | Hierarchies, motion data and the motion package, blending, aim control, hair and cloth dynamics, collision shapes, wind, parts animation, animated cameras, water |
| [Fonts and text drawing](libraries/fonts-and-text.md) | Character encoding, the font texture, the print queue, control codes and inline commands, the flush, the menu atlas, gauges, cells and icons, the skill board drawing |
| [The nj 2D layer](libraries/nj.md) | Planes, strings, plane hosts, damage and heal numbers, the E.S. EN gauge, gauge bars, the action banner, select panels |
| [Windows, balloons and menu widgets](libraries/ui-windows.md) | Message windows and their text steps, the text markup, the reveal, balloons over people, face pictures, paged tables, the help line, the key guide, the Yes/No prompt |

**Game systems**

| Page | Topics |
| --- | --- |
| [Boot, logos and title screen](game/title-and-boot.md) | Start-up, the overlays and the title loop, the device check, the credit pictures, the title screen and its three entries, the disc change, the intermission, game over, the soft reset |
| [The field](game/field.md) | The play session, the game loop block, the frame of the field, the pause menu, the player unit, targets and the field action, traps, save points, battles and place changes |
| [Maps and collision](game/maps-and-collision.md) | The stage state, the collision block, the probe, floor kinds, elevators and moving floors, area meshes |
| [Map units](game/map-units.md) | The unit table and the kinds of unit: the player, people, doors, breakable objects, treasure boxes, pickups, locators, save points and traps |
| [Field enemies and NPCs](game/field-enemies.md) | The slot table, the `enepc` natives, behaviour types, sight and hearing, talks, reaction rules, the warning, starting a battle or a talk |
| [Field navigation and NPC behaviours](game/field-movement.md) | The navigation mesh, path agents, path search, walk tests, avoiding other walkers, bodies and pushes, the behaviour programs |
| [The cameras](game/cameras.md) | The three camera slots, camera modes, zones and entries, motion kinds, timed channels, waves, focus, the `cam` natives, the battle and skill board cameras |
| [The main menu](game/main-menu.md) | Opening the menu, its memory, the pages (items, ethers, skill board, equipment, status, party, options), lists and cursors, the status windows |
| [Party and growth](game/party-and-growth.md) | The cast, the party and the reserve, equipment, items and ethers, money, levels, the skill board, awards after battle |
| [The shop screen and the U.M.N. scene list](game/shop.md) | The shop table, buying and selling, the equipment page and its comparison, the scene list |
| [The Database and the Segment File](game/database-and-segment-file.md) | The flag tables in the save, the Database data and how entries unlock, the Database screen, the Segment File screen |
| [The Data mode and the Database viewers](game/database-viewer.md) | The Data option of the title screen, the Memory Code, the narrated episodes, the model viewer, the Database entry viewer |
| [Battle rules and flow](game/battle.md) | How a battle starts and ends, the turn machine, turn order, targets, hit and damage, Break, Boost, status effects, enemy thinking, drops, experience |
| [Battle engine](game/battle-engine.md) | Slot tables, the step stack of the battle, units and their command queues, motions, model loading, the battle data file, move scripts, the battle natives, the camera director |
| [Battle HUD](game/battle-hud.md) | The party panels, the target panel and reticles, damage numbers, the turn order lane, the Boost gauges, the command lists, the E.S. front end |
| [E.S. battles](game/es-battle.md) | Who takes part, the robo actor, start-up, the main loop and its flow states, EN and Anima, charge, positions, motions, defeat sequences |
| [E.S. battle commands](game/es-battle-commands.md) | Command ids, the command queue, the attack sequence, the camera modes, the battle menus, thinking, battle scripts |
| [HaKox, the OV04 minigame](game/minigames/hakox.md) | How the overlay is entered and left, the main loop, the screens and menus, text and messages, passwords, the HUD, voices and sounds |
| [The HaKox board engine](game/minigames/hakox-engine.md) | Board coordinates and cell values, stage files, the characters, gimmicks, goals and combos, the board editor, stage scripts, the camera |
| [Debug tools and test programs](game/debug-tools.md) | The debug print gate, the debug menu, the test scenes, the viewers, the battle test bench, and what remains reachable |
| [The channel test program](game/test-menu.md) | The TEST MENU, its channel table engine, the settings and filter pages, the free camera |

**File formats**

| Page | Topics |
| --- | --- |
| [Scripts and archives](formats/scripts-and-archives.md) | The `X3.nn` archive groups, the Xc container, event packs, SB script images, the bytecode as the scripts use it |
| [Models and textures](formats/models-and-textures.md) | Model containers, PXY models, TXY texture sets, XTX picture sheets, TIM2 pictures |
| [Skeletons and motion](formats/skeletons-and-motion.md) | XHR hierarchies, XAP motion packs and XAC entries, curves and keys, face packs, event streams, baked animation |
| [Maps and field data](formats/maps-and-field-data.md) | The map directories, the map container, place lists, the id section, battle maps, event scenery |
| [Effect files](formats/effects.md) | The chunk container, loose effect files and effect packs, images, the effect script, records, slots, key tracks |
| [Sound files](formats/sound.md) | Bank lists, DTPK banks, cues, tones and samples, bank families and slots, ADX streams |
| [Game data tables](formats/game-tables.md) | The battle data file, the E.S. move scripts, shop tables, menu table containers, picture packs, the HaKox data |
| [Movies, images and icons](formats/movies-images-and-icons.md) | Sofdec movies, caption files, JPEG and PNG pictures, the save folder template `icon.bin` with its icon, the save thumbnail |
| [Text and fonts](formats/text-and-fonts.md) | The two font files, the `.txd` text tables, narration scripts and message files, dialogue text in the scripts, the text of the menu containers and of the minigame, captions |

## 1. Programs on the discs

The game ships as several programs. They run on the two processors of the
PlayStation 2: the main CPU (the EE) and the I/O processor (the IOP).

| File | Processor | Role | Source |
| --- | --- | --- | --- |
| `SLUS_213.89` | EE | The main executable (4,513,232 bytes). It holds the system library, the engine libraries, the script machine, the field, the menus and the linked middleware | `src/main/` |
| `OV01.OVL` | EE | Overlay 1: the device check, the credit pictures and the title screen (26,120 bytes) | `src/ov01/` |
| `OV02.OVL` | EE | Overlay 2: the battles of the characters and of the E.S., and the script natives of battle (303,468 bytes) | `src/ov02/` |
| `OV04.OVL` | EE | Overlay 4: the puzzle minigame HaKox (263,996 bytes) | `src/ov04/` |
| `IOP/*.IRX` and `IOPRP300.IMG` | IOP | The IOP kernel image and nine modules: Sony's drivers for the controllers, the memory cards and the sound chip, the CRI audio driver, the SNDF sound driver and the helper `IOPSUB` | none (libraries) |

Disc 2 boots `SLUS_214.17`, a file with the same contents as
`SLUS_213.89`. The overlays and the IOP modules are the same on both
discs too. There is no overlay 3.

The game's own code counts 7,286 functions: 5,594 in the main executable, 21
in OV01, 1,364 in OV02 and 307 in OV04. The main executable also contains
about 4,300 library functions (the Sony SDK, the CRI middleware, the sound
client, zlib, libpng and the C runtime), which are not part of the game's own
source. They are listed in
[Runtime libraries](architecture/runtime-libraries.md).

Everything else on the discs is data, packed into three archive groups. The
group `X3.00` to `X3.02` is on both discs and holds what the whole game
needs. `X3.10` to `X3.13` exist only on disc 1 and `X3.20` to `X3.23` only
on disc 2: they hold the events and movies of each half of the story.
The first file of a group is its directory. The game finds a file by its path
in that directory and reads it straight from its sector, as described in
[Files and resources](architecture/files-and-resources.md) and
[Scripts and archives](formats/scripts-and-archives.md).

## 2. Overlays

An overlay is a block of code and data that is loaded at run time into a
fixed place in memory. The three overlays are linked for the same address,
`0x00A80000`, so only one of them is in memory at a time. Loading one
replaces the one before.

| Number | File | Loaded | Contents |
| --- | --- | --- | --- |
| 1 | `OV01.OVL` | At boot and whenever the game returns to the title screen | `LogoFirst()` (device check and credit pictures) and `Title()` |
| 2 | `OV02.OVL` | Before every play session, and again after the minigame | The battle engine, the battle rules, the E.S. battles, the battle test bench and the script modules `bat` and `robo` |
| 4 | `OV04.OVL` | When a script starts the minigame | HaKox: its screens, its board engine and its editor |

OV01 has one peculiarity. A copy of it is part of the main executable, at
the address of the overlay slot, so it is already in memory when the program
starts. The first call of the program, `BootDisplay()`, is a function of
OV01 and works without any load. Later returns to the title screen read
`OV01.OVL` from the disc.

OV02 is more than the battle. It stays in the slot for a whole play session,
and the field calls several of its functions at fixed addresses: the reset of
the battle data at the start of a session, the healing of the party at a save
point, the battles themselves. The scripts of a place link against the two
script modules of OV02, so the overlay must be present when a place is set
up. Only the minigame pushes it out: the script native `minigame` loads
OV04, runs the minigame to its end and loads OV02 again.

`xglCdLoadOverlay()` in `src/main/xgl_cd.c` loads an overlay. It clears
the `0x80000` bytes of the slot first and remembers the number of the
overlay that is loaded, so asking for the same one twice does nothing. The
diagram shows which overlay occupies the slot during the life of the program.

```mermaid
stateDiagram-v2
    [*] --> OV01: boot (copy inside the executable)
    OV01 --> OV02: an entry of the title screen is accepted
    OV02 --> OV04: script native minigame
    OV04 --> OV02: the minigame ends
    OV02 --> OV01: the session ends, back to the title
```

## 3. Memory map

The EE has 32 MiB of memory. The game divides it into fixed ranges, and no
range ever moves.

| Range | Size | Use |
| --- | --- | --- |
| `0x00120000` – `0x009109C8` | 7.9 MiB | The main executable: code, data and its static buffers (the effect system, the actor pool, the font, the disc directories, the save image) |
| `0x009109C8` – `0x00980000` | 445 KiB | Not assigned by game code. Most likely the stack |
| `0x00980000` – `0x00A80000` | 1 MiB | The fixed window: the menu pool, the stream buffers of events, the model buffers of the battle engine and several viewers, each at fixed addresses |
| `0x00A80000` – `0x00B00000` | 512 KiB | The overlay slot |
| `0x00B00000` – `0x00E00000` | 3 MiB | The two packet buffers of the renderer, 1.5 MiB each |
| `0x00E00000` – `0x02000000` | 18 MiB | The pool, the one large allocator of the game. The field, the battle and the minigame each start it anew |

The pool is a list of tagged blocks. The field fills it with **memory
banks**, groups of blocks for the map, the files of the party members, the
effects and the sound buffers, which together take about 12 MiB. A place
change frees whole banks at once. A battle restarts the pool and
takes fixed blocks for each unit. The main menu does not touch the pool at
all: it runs a small allocator of its own over the fixed window, which is
why the field can stay in memory while the menu is open. A third allocator,
RgHeap, serves small engine objects such as the bone matrices of the actors.

The game creates no threads, so none of the allocators needs a lock. The
details, including the memory of the IOP and of the graphics chip, are in
[Memory management](architecture/memory.md).

```mermaid
flowchart TB
    A["0x00120000<br/>main executable<br/>code, data, static buffers"]
    B["0x009109C8<br/>unassigned (stack)"]
    C["0x00980000<br/>fixed window<br/>menu pool, stream buffers, battle model buffers"]
    D["0x00A80000<br/>overlay slot<br/>OV01, OV02 or OV04"]
    E["0x00B00000<br/>packet buffers<br/>2 x 1.5 MiB"]
    F["0x00E00000<br/>pool, 18 MiB<br/>field banks, battle blocks, minigame"]
    G["0x02000000<br/>end of memory"]
    A --> B --> C --> D --> E --> F --> G
```

## 4. Start-up

The C runtime calls one game function, `gameBootAndScreenLoop()` in
`src/main/control_entry.c`. It is the `main` of the program and never
returns.

1. It calls `BootDisplay()`, the first function of OV01, whose body is
   empty.
2. `InitializeSystem()` restarts the IOP with `IOPRP300.IMG` and loads the
   IOP modules in a fixed order: `SIO2MAN`, `MCMAN`, `MCSERV`, `PADMAN`,
   `LIBSD`, `SDRDRV`, `CRI_ADXI`, `SNDFI` and `IOPSUB`. It then
   initialises every part of the system library `xgl`: the disc, the
   sound, the controllers, the memory cards, the packets and the renderer.
3. The disc device of the CRI file layer is opened. From here on every read
   of the game goes through it.
4. The display is started and one frame is run by hand.
5. `seLoadMasterBank()` loads the sounds that every screen shares (cursor,
   confirm, cancel).
6. `LogoFirst()` of OV01 checks the disc and the memory cards and shows the
   credit pictures.
7. The endless title loop starts.

Each step is described in more detail in
[Boot, logos and title screen](game/title-and-boot.md).

```mermaid
sequenceDiagram
    participant M as gameBootAndScreenLoop
    participant I as InitializeSystem
    participant P as IOP
    participant O as OV01
    M->>O: BootDisplay() (empty)
    M->>I: call
    I->>P: restart with IOPRP300.IMG
    I->>P: load SIO2MAN, MCMAN, MCSERV, PADMAN, LIBSD, SDRDRV
    I->>P: load CRI_ADXI, SNDFI, IOPSUB
    I->>I: initialise xgl (disc, sound, pad, memory card,<br/>packets, renderer, font)
    M->>M: open the disc device, start the display,<br/>first frame, load the master sound bank
    M->>O: LogoFirst()
    M->>O: Title(), again after every session
```

## 5. One thread and the frame

The whole game runs on one thread, the one that enters
`gameBootAndScreenLoop()`. There are no other threads and no scheduler.
Every screen of the game (the title, the field, a battle, a menu, a movie)
is an ordinary loop, and each pass of the loop ends with a call to
`xglSleep()`. That call is the frame boundary. It is three plain function
calls:

| Step | Function | Work |
| --- | --- | --- |
| 1 | `xglRenderFrame()` | Finish the packet of the frame, wait for the vertical sync, flip the buffers and send the packet. Then apply the sound settings and read the controllers |
| 2 | `xglCdControlThread()` | Advance the queued disc reads by one step. In spite of its name it is a function, not a thread |
| 3 | `xglStudioUpdate()` | Update the cameras of every studio |

Inside a game loop, `xglSleep()` simply means "finish this frame and wait
for the next one". The field and the battles run at 30 frames per second,
because the render step waits for two vertical syncs. The
main menu, the save screen, the shop and the movies run at one sync per
frame.

The render step works one frame behind the game. During its loop pass the
game runs its logic, registers the models it wants drawn and writes draw
commands into the current packet buffer. `xglRenderFrame()` then draws the
visual effects, turns the registered models into commands for the graphics
chip, runs a table of 21 final packet callbacks (screen filters, the battle's
own drawing, the 2D lists of the menus), flushes the text, adds the global
fade and sends the finished packet while the game already fills the other
buffer. The picture is drawn at 512 by 448 pixels and stretched to the 640 by
448 display buffer by the first commands of every packet.

Because the controllers are read at the end of the render step, a game loop
always sees the buttons as they were at the end of the previous frame. The
frame step is described in [xgl](libraries/xgl.md) and the path of the packet
to the graphics chip in [Rendering pipeline](architecture/rendering.md).

```mermaid
sequenceDiagram
    participant G as Game loop
    participant R as xglRenderFrame
    participant C as xglCdControlThread
    participant S as xglStudioUpdate
    Note over G: scripts, game logic, register models,<br/>queue reads and sounds
    G->>R: xglSleep()
    Note over R: effects and models into the packet,<br/>final packet callbacks, text, fade,<br/>wait for vsync, flip, send, sound settings, read pads
    R->>C: next call
    Note over C: continue disc reads
    C->>S: next call
    Note over S: move cameras
    S->>G: return, next frame
```

## 6. From the title screen to the game

After the credit pictures the program loops forever on the title screen.
Each pass makes sure OV01 is loaded and calls `Title()`. The title screen
plays a movie and a 3D object behind its menu and offers three entries: New
Game, Load Game and Data. Data opens a viewer for a loaded save: it replays
the scenes that the save has reached and shows the models of the game (see
[The Data mode](game/database-viewer.md)).

`Title()` returns one 32-bit value that encodes where to go next:

- bits 0–23 hold the address of the function of the next screen,
- bits 24–31 hold the overlay that screen needs.

Starting or loading a game returns the address of `Game()` with overlay
number 2, which means "load OV02, then call `Game()`". The Data entry
returns another function with the same overlay. A result of 0 keeps the
player on the title screen. When the called function returns, the loop loads
OV01 again and the title screen reappears. A new game first opens a
configuration screen, which also looks for clear data of Episode II on the
memory cards and rewards it with a bonus item (see
[Save data](architecture/save-data.md)).

```mermaid
flowchart TD
    A["gameBootAndScreenLoop()"] --> B["LogoFirst() in OV01<br/>device check, credit pictures"]
    B --> D["load OV01 if needed, run Title()"]
    D --> E{result}
    E -->|0| D
    E -->|"overlay 2, Game"| F[load OV02]
    E -->|"overlay 2, Data mode"| H["load OV02, run the Data screens"]
    F --> G["Game()"]
    G --> D
    H --> D
```

### The play session

`Game()` in `src/main/gameLoop.c` is the play session. It is a short
function: it shows the synopsis screen when one is due, then loops on
`xglSleep()` and on a small **step stack**. The step at the top of the
stack is a function that runs once per frame and can replace itself, push
another step or pop. The steps live in `src/main/gameScene.c` and form the
state machine of the session: reset, load a place, start its script, play,
run a battle, change place, shut down. All of them share one record, the
**game loop block**, whose flag word tells the rest of the code what is
going on.

The session is a sequence of **places**. A place is a four-digit number that
names two files: a place list `cf\NNNN.t`, a short text file that lists
what to load (the map, the actors, the enemies, models, motions, effects, the
event and the sound banks), and a script image `cf\us\NNNN.sb`. The game
has no separate list of events. The script of a place decides whether it is
a map to walk on, a cutscene, or both. A new game starts at place 7000, and
a loaded game resumes at its saved place.

While a place is active, each frame runs the step at the top of the stack
and then the frame of the field:

1. The pause menu, when it is open, stops everything below.
2. Every thread of the place script runs (`sbRunThreads`).
3. The elevators and moving floors of the map move.
4. The field characters and enemies run their behaviours.
5. Every map unit runs its update function. One of the units is the player,
   whose update reads the pad and moves the leading character over the
   collision mesh.
6. The actors advance their motions (`XenoActorDoit`), then the camera and
   the visual effects.
7. The scene display registers the map, the units and the actors for
   drawing, and `xglSleep()` ends the frame.

The place ends when something stores a new place number, for example a
script native or the player walking into an exit triangle of the collision
mesh. Cutscenes run inside the same loop. A place of the event kind hands
the frame to the **event viewer**, which plays an event file with its own
actors, cameras, voices and captions and then returns to the script (see
[Cutscenes](scripting/cutscenes.md)).

Battles start inside the loop too. When the player touches an enemy, or
when a script asks for a battle, a step suspends the threads of the place
script and calls into OV02, which runs a battle of the characters or of
the E.S. to its end. The result screen of the main executable then pays out
experience, skill points, money and items, and the place resumes. A lost
battle leads to the game over screen. See [The field](game/field.md),
[Field enemies and NPCs](game/field-enemies.md),
[Battle rules and flow](game/battle.md) and [E.S. battles](game/es-battle.md).

A session ends on a game over, on the end of the story or on the soft reset
button combination. `Game()` then returns and the title screen comes
back.

```mermaid
flowchart TD
    S["Game(): synopsis, clear the step stack,<br/>first step = full reset"] --> P
    P["place NNNN:<br/>read cf\NNNN.t, load its resources,<br/>link and start NNNN.sb"] --> L
    L[frame start: step at the top of the stack] --> R1[script threads]
    R1 --> R2[moving floors, field characters, map units, player]
    R2 --> R3[actors, camera, effects]
    R3 --> R4["scene display, xglSleep()"]
    R4 --> Q{what did the step find?}
    Q -->|nothing| L
    Q -->|battle requested| B["OV02 battle, result screen"]
    B --> L
    Q -->|new place stored| P
    Q -->|session end| E["game over, ending or reset:<br/>return to the title loop"]
```

## 7. Menus and optional content

The main menu opens from the field with the triangle button. It is a loop of
its own, `mainMenuRun()` in `src/main/mainMenu.c`. Its pages are the
items, the ethers, the skill board, the equipment, the status, the party
order, the Segment File, the Database and the options. The menu has two
forms, one for the party on foot and one for the party in its E.S. Opening
it keeps the field in memory, stops the scripts and takes the fixed window
for its own data. Closing it puts the field back. See
[The main menu](game/main-menu.md), and
[Party and growth](game/party-and-growth.md) for the party, the numbers of
the characters and how they grow.

Saving happens at save points on the map. A save point is a map unit.
Walking into its range restores the party, and the circle button opens the
save screen, which is shared with Load Game of the title screen. Two more
units of the same family open the shop and the U.M.N. scene list, a list of
places that the player can return to. See
[Save data](architecture/save-data.md) and [The shop screen](game/shop.md).

The optional content of the game is spread over several systems:

| System | What it is | Code |
| --- | --- | --- |
| The Segment File | The list of the fifteen Segment Addresses, locked red doors that open with decoders and hold treasure | `src/main/segmentFile.c` and the script module `seg`, see [The Database and the Segment File](game/database-and-segment-file.md) |
| The Database | An encyclopedia of the story whose entries unlock as the story advances | See [The Database and the Segment File](game/database-and-segment-file.md) and [the Database viewers](game/database-viewer.md) |
| The Data mode | Replay of the scenes of a save, narrated episodes and a model viewer, reached from the title screen | See [The Data mode](game/database-viewer.md) |
| HaKox | A puzzle minigame with its own overlay, a hundred stages, a board editor and passwords for edited boards | `src/ov04/`, see [HaKox](game/minigames/hakox.md) and [its board engine](game/minigames/hakox-engine.md) |

## 8. Game logic in scripts

Most story and event logic is not written in C. Every place has a script,
compiled to a compact bytecode called **SB**, and the game contains a small
virtual machine that runs it. The same machine runs the scripts of a battle,
which place the units and let the enemies think.

| File | Role |
| --- | --- |
| `src/main/sb_vm.c` | The machine: images, linking, script threads, the interpreter and its 99 opcodes, and the driver that hands a battle to OV02 |
| `src/main/gameScene.c` | The steps that load the script of a place, register the native modules and start the script |
| `src/main/sbRuntimeNatives.c`, `src/main/scriptCommandNatives.c` and others | The native functions themselves |
| `src/ov02/formation_records.c`, `src/ov02/robo_think.c` | The tables of the battle modules `bat` and `robo` |

A script image (`.sb`) holds the code, the strings and the names of the
natives it calls. Linking an image resolves those names against the registry
of natives.

Scripts run as **script threads** inside the machine. These are not
operating-system threads. They are records with a small stack, and the
machine runs each of them once per frame. A script that waits (for a number
of frames, a message window, a movement) simply gives up control and resumes
on a later frame. The machine holds 32 threads, shared by the script of the
place and the script of a battle.

Scripts reach the engine through **native functions**. Natives are grouped
in **modules** (the code calls them owners), which are the names scripts
use, such as `runtime` or `cam`. Every place registers the same 22
modules with 327 natives, the two battle modules of OV02 included.

| Modules | Natives | Used for |
| --- | --- | --- |
| `runtime` | 52 | Game flow: place changes, flags, battles, the minigame, effects, units |
| `objx`, `cfmap`, `id` | 48 | Map units, the map and its collision |
| `cam`, `effcam`, `bcam`, `inv` | 45 | The field, effect and battle cameras |
| `talk`, `extalk` | 18 | Message windows and balloons |
| `enepc` | 12 | Field enemies and people |
| `mm` | 22 | Party, items, menus, the shop |
| `sound`, `fade`, `filter`, `math`, `deb` | 33 | Sound, fades, screen filters, math and debugging |
| `seg`, `database`, `modelviewer` | 6 | The Segment File, the Database and the model viewer |
| `bat`, `robo` | 91 | Battle scripts of the characters and of the E.S. |

A native is a thin bridge. It reads its arguments from the stack of the
script, calls ordinary engine code and pushes one result. A native that
cannot finish in one frame asks to be called again on the next frame, which
is how a script waits for a window to close or a movement to end. The
machine is described in [The SB virtual machine](scripting/sb-vm.md), every
native in [Natives](scripting/natives.md), and the way places, events and
talks use them in [Events, places and field messages](scripting/events.md).

```mermaid
flowchart TB
    J["SB scripts<br/>(place scripts NNNN.sb, battle scripts)"] --> VM["SB virtual machine<br/>src/main/sb_vm.c"]
    VM -->|native calls| N["Native functions<br/>runtime, objx, cam, talk, enepc, mm, bat, robo ..."]
    N --> E["Engine: map units, actors, cameras, events,<br/>windows, battle, sound"]
    E --> X["xgl system library"]
    X --> HW["Sony SDK, CRI middleware, SNDF client, PS2 hardware"]
```

## 9. Layers

The code is organised in layers. Each layer uses the layers below it and is
not called by them.

| Layer | Examples | Notes |
| --- | --- | --- |
| Sony SDK and middleware | `sceCd*`, `sceGs*`, `sceMc*`, `ADXT_*`, `ADXF_*`, `mwPly*` | Sony's libraries, the CRI ADX and Sofdec middleware, the SNDF sound client, zlib, libpng, the C library and the runtime of the compiler, all linked into the executable. They are not part of the game's own source. See [Runtime libraries](architecture/runtime-libraries.md) |
| System library | `xgl*` | The frame step, file reads, rendering, controllers, memory cards, cameras, lights. See [xgl](libraries/xgl.md) |
| Engine libraries | `pxy*` (models), `sef*`, `sdv*` and `sv*` (effects), `XenoActor*` (actors), `Ti*` and `xac*` (animation), `nj*` (2D layer), `MMath*` | Built on top of `xgl`. See [pxy](libraries/pxy.md), [sef](libraries/sef.md), [sdv](libraries/sdv.md), [sv](libraries/sv.md), [actors](libraries/actors.md), [animation](libraries/animation.md), [nj](libraries/nj.md), [windows](libraries/ui-windows.md), [text](libraries/fonts-and-text.md) and [math](libraries/math.md) |
| Game code | `Game`, the steps of `gameScene.c`, map units, field characters, menus, the event viewer, the script machine and its natives | Uses every layer below it. See [The field](game/field.md), [Map units](game/map-units.md), [The main menu](game/main-menu.md) and [Events](scripting/events.md) |
| Overlays | title (OV01), battle (OV02), minigame (OV04) | Same layers, loaded on demand. See [section 2](#2-overlays) |

```mermaid
flowchart TB
    OVL["Overlays<br/>title, battle, minigame"]
    GAME["Game code<br/>Game, steps, map units, field characters, menus, events, script machine, natives"]
    ENG["Engine libraries<br/>pxy models, sef, sdv and sv effects, XenoActor, Ti animation, nj, windows, text"]
    XGL["xgl system library<br/>frame step, files, rendering, pad, memory card, cameras"]
    SDK["Sony SDK, CRI ADX and Sofdec, SNDF client, C runtime"]
    OVL --> GAME
    OVL --> ENG
    GAME --> ENG
    GAME --> XGL
    ENG --> XGL
    XGL --> SDK
```

## Conventions

- File references are paths from the repository root, such as
  `src/main/xgl_cd.c`.
- Function and variable names are the ones used in the source tree. A few of
  them do not say what the code does, and the pages say so where it matters.
- When a statement is a likely reading of the code rather than a certainty,
  the text says so.
- The giant machines that the party pilots are called E.S. throughout, and
  their energy is EN.
