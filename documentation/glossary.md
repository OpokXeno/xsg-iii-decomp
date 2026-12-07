# Glossary

This glossary explains the terms used across the pages of the Xenosaga Episode III architecture documentation. Each entry gives a short definition and links to the place where the term is described in full.

[← Back to the overview](README.md)

[Symbols](#symbols-and-numbers) · [A](#a) · [B](#b) · [C](#c) · [D](#d) · [E](#e) · [F](#f) · [G](#g) · [H](#h) · [I](#i) · [J](#j) · [K](#k) · [L](#l) · [M](#m) · [N](#n) · [O](#o) · [P](#p) · [Q](#q) · [R](#r) · [S](#s) · [T](#t) · [U](#u) · [V](#v) · [W](#w) · [X](#x) · [Y](#y)

## Symbols and numbers

**1000 (slot target)**: the number that stands for the player wherever a slot record expects a slot number. See [Field enemies and NPCs: The control block gStreamWriter](game/field-enemies.md).

**2D sprite**: One of 126 placed records, an image of the font texture drawn as a GS sprite for the HUD, titles and digits. See [HaKox engine: 2D sprites](game/minigames/hakox-engine.md#2d-sprites).

**3D pool**: The 277 transform entries that hold every board model that is not a character, from the cursor to the particles. See [HaKox engine: The 3D pool](game/minigames/hakox-engine.md#the-3d-pool).

## A

**A+D pair**: One GS register write in a GIF packet, a 64-bit value followed by the register number. See [Rendering pipeline: Writing into a packet](architecture/rendering.md#writing-into-a-packet).

**Abort flag**: Loop flag 0x04000000 (`LOOP_FLAG_BIT26`), set by the soft reset or the native `abort`. It shuts the place down and ends the session. See [Field: The soft reset](game/field.md#the-soft-reset).

**Accept list**: the short list of EUC-JP pairs (rows A4 and A6, and a few symbols of rows A1, A2, A3 and AD) that the font draws as one character. Every other byte from 0x80 is a single Windows-1252 character. See [Text and fonts: Two-byte pairs the font accepts](formats/text-and-fonts.md#two-byte-pairs-the-font-accepts).

**Accessory skill list**: The list of up to four skills that an accessory or a unit skill carries, drawn by `poolEntryListDraw`. See [The main menu: Skill lists of accessories and unit skills](game/main-menu.md#skill-lists-of-accessories-and-unit-skills).

**Accumulator**: The force and momentum vector of a solver body. Pull, wind, gravity, collisions and links add to it, and 40 percent of it carries into the next frame. See [Animation: One step of one node](libraries/animation.md#one-step-of-one-node).

**Action banner**: The framed text at the top of the battle screen that announces the chosen action or a script text and disappears after 60 frames. See [nj 2D layer: The action banner](libraries/nj.md#the-action-banner).

**Action session**: the run of one action from its start to its end, driven through two queues and 16 steps. It suspends the camera director while the attack's own camera works. See [Battle engine: Action sessions](game/battle-engine.md#action-sessions).

**Active light set**: the effect light set whose point lights are given to actors when effect lights are lent or taken back. See [sv: Lights lent to actors](libraries/sv.md#lights-lent-to-actors).

**Active list**: The paged list that receives the pad in a frame, set with `sceneSetActiveRecord`. See [The main menu: Lists and cursors](game/main-menu.md#lists-and-cursors).

**Active party**: The first three members of a roster, drawn on the red bar of the card column. See [The main menu: The roster column](game/main-menu.md#the-roster-column).

**Active table**: The list of pointers to the actor records in use. The update and draw passes walk it instead of the pool. See [Actors: The pool and the matrix heap](libraries/actors.md#the-pool-and-the-matrix-heap).

**Activity mode**: What a portrait does, from normal (1) and acted (2) to broken (3), leaving (4), empty (5) and new (6). See [Battle HUD: What each portrait does](game/battle-hud.md#what-each-portrait-does).

**Actor entry table**: A table of up to 24 actors that live effects refer to, rebuilt each step. Battle code reads the flag word of an entry with sefActorFlagsGet. See [sef: The actor entry table](libraries/sef.md#the-actor-entry-table). See also [Effect drawing: The actor entry table](libraries/sef-drawing.md#the-actor-entry-table).

**Actor falloff**: The fade value at +0x98 of an actor that hides actors between the camera and the player, set by the `inv` native `Rat`. See [Cameras: Actors in front of the camera](game/cameras.md#actors-in-front-of-the-camera).

**Actor matrix**: localMatrix at +0x0B0, built by XenoActorPushMatrix from the parent or the actor transform, the override matrix and the attachment slot. See [Actors: Parents, children and attachments](libraries/actors.md#parents-children-and-attachments).

**Actor matrix heap**: Heap 5 of RgHeap, `0x40000` bytes at `XenoActorHeapMemory`, from which every actor takes its local, global and blend matrices. See [Memory: The actor matrix heap](architecture/memory.md#the-actor-matrix-heap).

**Actor pool**: The static area of 128 actor records plus an active table of 128 pointers, rebuilt from scratch by XenoActorPoolInitDefault when a scene starts. See [Actors: The pool and the matrix heap](libraries/actors.md#the-pool-and-the-matrix-heap).

**Actor scan table**: gActorScanTable, 289 rows keyed 0 to 288 that describe the item pickups (category, item, quantity). See [Natives: the native code tables](scripting/natives.md#the-native-code-tables).

**Actor slot**: a place number 0 to 7 that the camera director uses for an actor, 0 to 2 party and 3 to 7 enemies. See [Battle engine: The battle mode block](game/battle-engine.md#the-battle-mode-block).

**Actor state**: The motion state 0 to 34 of a robo actor, which selects a motion slot and how it ends. See [E.S. battles: Actor states](game/es-battle.md#actor-states).

**Actor sweep**: The effect that cuts an actor model with a moving clip plane, started by the sequence that the source calls the shadow sequence. See [sdv: the actor sweep sequence](libraries/sdv.md#the-actor-sweep-sequence).

**ADC bit**: Bit 15 of the XYZF2 write that tells the GS to store a vertex without drawing the triangle it closes. The model programs use it instead of cutting triangles. See [The model library: The geometry pass](libraries/pxy.md#the-geometry-pass).

**addrOn**: The `seg` method that stores the state of a door (kind 1 to 3) and plays one of three movies, with a system sound when the state changes. See [The Database and the Segment File: seg.addrOn](game/database-and-segment-file.md#segaddron).

**Advance block**: gAdvanceBlock, the state of the turn machine with the result, the round count and the menu step. See [Battle rules and flow: The turn machine](game/battle.md#the-turn-machine).

**Advance read**: The reading of a place resource file and map before the place is entered, by `mapPreload`, by the nearest jump point or by the place change itself. See [Events: Reading a place in advance](scripting/events.md#reading-a-place-in-advance).

**Advance scale**: The float at +0x5F4 of camera 0, set to 1.0 at camera init, that multiplies every motion speed and so scales the speed of all animation. See [Animation: Advancing](libraries/animation.md#advancing).

**ADX**: The streaming audio library of CRI Middleware. The game creates one ADX player per sound slot for music, voices and other streams. See [Runtime libraries: ADX streams](architecture/runtime-libraries.md#adx-streams).

**ADX sound slot**: One of the four CRI ADXT players of the game, numbered 0 to 3. Slot 0 plays music and slot 1 event voices and tracks. See [Audio: ADX sound slots](architecture/audio.md#14-adx-sound-slots).

**ADX stream**: CRI ADX version 4, encoding 3, 18-byte frames per 32 samples per channel, end mark 80 01, looping music padded to 2048-byte sectors. See [Sound files: ADX streams](formats/sound.md#adx-streams).

**ADXF disc device**: The whole disc opened as one CRI file with `ADXF_Open("CDV:DVD-ROM", 0)`, through which the disc library reads when the handle exists. See [Runtime libraries: The ADXF disc device](architecture/runtime-libraries.md#the-adxf-disc-device).

**Affine matrix inverse**: `MMathInvertAffineMatrix` inverts the 3 x 3 block through cross products and negates the translation. See [Math and vectors: Rotations and matrices](libraries/math.md#rotations-and-matrices).

**After-action phases**: The chain of phases 1 to 7 that runs after every action: countdown, defeat sequences, end check, reinforcements and the next turn. See [E.S. battles: The after-action phases](game/es-battle.md#the-after-action-phases).

**Aged entry ring**: The 50 slot list of recently gained items of the categories 1 to 7. See [Party and growth: The inventory](game/party-and-growth.md#the-inventory).

**AgedEntryRing**: The structure name of the whole save image in `include/main/mcSaveImage.h`, named after the small ring of recent items inside it. See [Save data: Field table](architecture/save-data.md#field-table).

**Agent bits**: The word at +0x80 of a path agent: the goal kind in bits 4 to 7 plus switches for avoidance, shortcuts, validity checks and the request for a new path (0x20000). See [Field navigation and NPC behaviours: The agent bits](game/field-movement.md#the-agent-bits).

**AI flags**: the first halfword of an enemy's short entry that selects its command order, target rule and Boost chance. See [Battle rules and flow: The built-in rules](game/battle.md#the-built-in-rules).

**Aim**: The turn of the camera toward the view point with `xglVectorToAngles`, clamped to the limits of the entry. See [Cameras: The aim](game/cameras.md#the-aim).

**Aim control**: `tiMotionSolveAim`, which turns the target bone (29 by default) towards a point with clamped and smoothed yaw and pitch or roll. See [Animation: Aim control](libraries/animation.md#aim-control).

**Aim marker**: The third child actor of the player, shown at the landing point of a trap while R2 is held. See [Field: Aiming and throwing](game/field.md#aiming-and-throwing).

**Alpha scale**: The global factor, 0x80 as 1.0, used as the fade of menu text. See [Fonts and text drawing: Escape helpers and the colour scales](libraries/fonts-and-text.md#escape-helpers-and-the-colour-scales).

**Alter**: A ribbon trail that follows one or two moving points of an effect, stored in a ring of 64 samples and drawn as a Hermite strip. See [sdv: alters](libraries/sdv.md#alters-ribbon-trails).

**Alter draw gate**: The condition (scene flag 0 and the studio block state) under which trails are drawn. See [sdv: drawing an alter](libraries/sdv.md#drawing-an-alter).

**Alter row**: A 64-byte row of the alter sequence with life, mode, colour, parts, images and follow settings. See [sdv: the alter sequence](libraries/sdv.md#the-alter-sequence).

**Analysis**: Item 26, which shows the data of a target with camera 18 and waits for circle or cross. See [E.S. battle commands: Items and analysis](game/es-battle-commands.md#items-and-analysis).

**Anima Awakening**: One of three levels an E.S. can start for 100, 200 or 300 points. It cures statuses, lowers EN costs and raises the bonus attack chance for a few turns. See [E.S. battles: Anima Awakening](game/es-battle.md#anima-awakening).

**Anima bonus**: Free Anima points given at the opening of a battle with a head start, one to three levels by a random roll. See [E.S. battles: The opening and the Anima bonus](game/es-battle.md#the-opening-and-the-anima-bonus).

**Anima decision**: roboUnitTickStatusEffects, which starts the highest Anima level by chance or uses a ready special. See [E.S. battle commands: Anima decisions](game/es-battle-commands.md#anima-decisions).

**Anima menu**: Menu 3, which starts Anima level 1, 2 or 3 with commands 12 to 14. See [E.S. battle commands: The Anima menu](game/es-battle-commands.md#the-anima-menu).

**Anima points**: The points an E.S. collects from damage, 100 per level, kept in `currentPoints`. See [E.S. battles: Anima points](game/es-battle.md#anima-points).

**Animated value**: mode word 0 (none, −99999), 1 (constant) or n (table of n per-frame floats).

**Archive directory**: The list of directory and file records at the start of an archive group, kept in `xglCdArchiveTocBuffer` for the whole run. See [Files and resources: The record format](architecture/files-and-resources.md#the-record-format).

**Archive group**: A directory file and the data files after it, treated as one run of sectors. `X3.00` is shared, `X3.10` is the disc 1 story group and `X3.20` the disc 2 story group. See [Files and resources: The discs](architecture/files-and-resources.md#the-discs). See also [Scripts and archives: Groups and pieces](formats/scripts-and-archives.md#groups-and-pieces).

**Archive slot**: One of the four entries of `xglCdArchiveSlots` that hold a loaded archive directory and the position of the last file found in it. Slot 0 is `x3.00`, slot 1 the story group, slot 3 the absent `d.00`. See [Files and resources: Archive slots](architecture/files-and-resources.md#archive-slots). See also [Scripts and archives: Archive slots](formats/scripts-and-archives.md#archive-slots).

**Area ambient**: A cue record that plays a loop while the leader stands in a given area of the map and fades it in and out at the borders. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Area list, map list**: snd\dat\<AREA>.dap (slots 16, 17) and <AREA><nn>.dap or me_<NNNNNN>.dap (four empty entries, slot 20, sometimes 21), named by mapse C and mapse L. See [Sound files: Area and map lists](formats/sound.md#area-and-map-lists).

**Area sender**: One of the fourteen drawEnvSend functions that set the source and target pages of the record and send it. See [Screen effects: Area senders](libraries/screen-effects.md#area-senders).

**Argument block**: The 15-word block that is filled from the rows of a page and passed to a filter. See [The channel test program: Conventions of the argument block](game/test-menu.md#conventions-of-the-argument-block).

**Argument count**: The word a script pushes after the arguments of a native call. Natives read it with VM_PLUGIN_CNT_GET. See [The SB virtual machine: Arguments](scripting/sb-vm.md#arguments).

**Armed trigger request**: A word that makes `armedTriggerRequestPoll` call the debug camera. No function of the source sets it. See [Debug tools: The battle debug camera](game/debug-tools.md#14-the-battle-debug-camera).

**armedTriggerSetMode**: The function that selects the battle camera shot of an E.S. action. See [E.S. battle commands: The camera modes](game/es-battle-commands.md#the-camera-modes).

**Art**: What the source calls an item flag. A learned battle technique. See [Party and growth: Level learning](game/party-and-growth.md#level-learning).

**assertExit**: The common end of the assertion reporters. It prints "> Exit Program" and stops the program with a `break` instruction. See [Runtime libraries: Assertions and debug output](architecture/runtime-libraries.md#assertions-and-debug-output).

**Attachment**: The link of a child actor to a parent, optionally to a joint matrix of the parent through overrideMatrix. See [Actors: Parents, children and attachments](libraries/actors.md#parents-children-and-attachments).

**Attack roll**: roboQueueAttackRoll, which fills the queue of an ally with weapon commands by percent thresholds. See [E.S. battle commands: The attack roll](game/es-battle-commands.md#the-attack-roll).

**Attack sequence**: The state machine RoboAttackSeq (0xE8 bytes) that plays one command from approach to the end of the hits. See [E.S. battle commands: The attack sequence](game/es-battle-commands.md#the-attack-sequence).

**Attack state**: One of the seven state functions of the attack sequence, each split into numbered stages. See [E.S. battle commands: The seven states](game/es-battle-commands.md#the-seven-states).

**Attribute area**: The upper part of a packet half, where larger data referenced by REF tags is placed, including direct queue lists. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**Audio sync**: The comparison of the event frame with the position of the ADX track in sound slot 1. The picture waits when the audio is behind by more than 2 frames and catches up when it is ahead. See [Cutscenes: Time and audio sync](scripting/cutscenes.md#time-and-audio-sync).

**Auto-repeat**: The per-port repeat that makes a held direction count as pressed again after a delay and then at an interval. The default is delay 5 and interval 1. See [xgl: Auto-repeat](libraries/xgl.md#auto-repeat).

**Auto-revive**: statuses 1 and 2 of row 1, which bring a fallen unit back with half or full HP after the turn. See [Battle rules and flow: Auto-revive](game/battle.md#auto-revive).

**Autoplay run**: The menu run started with option 0x2 that opens the skill board by itself and plays its tutorial. See [The main menu: Autoplay](game/main-menu.md#autoplay).

**Aux marker slots**: gActorAuxSlots, five records of actors that carry marker texts on the battle screen, with a point, a screen position and three fading channels. See [Actors: Marker data](libraries/actors.md#marker-data).

**Avoidance block**: The 0x50-byte block at +0x54 of a path agent that holds the detour point, the contact, the sidestep direction and the moving candidate. See [Field navigation and NPC behaviours: Finding the nearest contact](game/field-movement.md#finding-the-nearest-contact).

**Avoidance word**: The word at +0x78 of a path agent that holds the state of the avoidance: round counter, candidate found, detour in use, give up. See [Field navigation and NPC behaviours: The avoidance word](game/field-movement.md#the-avoidance-word).

**axisStepToLimit**: A helper that moves a position by its velocity and snaps it to a limit, used for sliding panels. See [nj 2D layer: Tint helpers and the axis step](libraries/nj.md#tint-helpers-and-the-axis-step).

## B

**Back attack**: a hit on a unit that faces away, which skips the hit roll and adds 25 to the critical score. See [Battle rules and flow: Back attacks](game/battle.md#back-attacks).

**Backdrop picture**: wall.jpg, key 0x0900000C, the 512 by 448 picture drawn behind the model. See [The Data mode and the Database viewers: Opening](game/database-viewer.md#opening).

**Background light preset**: The three directional lights of each of the seven backgrounds, loaded into the character light set. See [HaKox engine: Lights](game/minigames/hakox-engine.md#lights).

**Background model**: The model of kind 45 to 51 placed in transform slot 5 around the board, changed with a 60-frame fade. See [HaKox: The background model](game/minigames/hakox.md#the-background-model).

**Background net**: The 22 by 22 net of points behind the board whose heights move like water. See [HaKox: The background net](game/minigames/hakox.md#the-background-net).

**Backslash escape**: `\n`, `\b`, `\m` or an octal escape in a `.txd` file, rewritten before printing. See [Text and fonts: Backslash escapes](formats/text-and-fonts.md#backslash-escapes).

**Balloon**: A short text floating over a person's head, one of 24 slots of 0xD0 bytes, visible within a hearing range set by `HearReserve`. See [Events: Balloons over people](scripting/events.md#balloons-over-people). See also [UI windows: Drawing a balloon through the work page](libraries/ui-windows.md#drawing-a-balloon-through-the-work-page).

**Balloon slot**: One of the 24 records of 0xD0 bytes at effectSlotTable that keep a balloon over a person, with hearing range, size factor and side angle. See [UI windows: Balloons over people](libraries/ui-windows.md#balloons-over-people).

**Balloon tail**: The wedge from a balloon to its speaker, built from three lines from the speaker point to the box edge. See [UI windows: The balloon frame and its tail](libraries/ui-windows.md#the-balloon-frame-and-its-tail).

**Band**: 512 by 32 pixels of 32 bits, 0x100 GS blocks, the destination of one upload record. See [Models and textures: Upload records](formats/models-and-textures.md#upload-records).

**Bank**: A run of DBF records in a Database data file, one per category, located through the odd words of the file header. See [The Database and the Segment File: Banks and DBF records](game/database-and-segment-file.md#banks-and-dbf-records).

**Bank id**: The word at +0x84 of a bank, unique to its content and grouped in ranges by family. A bank without samples links to the id whose samples it plays. See [Sound files: Bank ids](formats/sound.md#bank-ids).

**Bank list**: A bank file that holds several banks for consecutive bank slots, such as the footstep list installed at slot 7. See [Audio: Bank files and their installation](architecture/audio.md#8-bank-files-and-their-installation). See also [Sound files: Bank lists](formats/sound.md#bank-lists).

**Bank scan**: The pass of `scriptBlockRefresh` and `seScriptBankScan` that sets tier bits from the thresholds, lists unlocked entries and computes percentages. See [The Database and the Segment File: Unlocking entries: the bank scan](game/database-and-segment-file.md#unlocking-entries-the-bank-scan).

**Bank slot**: One of the ranges of sound numbers that a bank may fill. Each layout mode has its own row of slot boundaries, with 22 slots in the field row. See [Audio: Sound numbers and bank slots](architecture/audio.md#6-sound-numbers-and-bank-slots).

**Banner colour flag**: The byte gDrawFlagA that colours the action banner violet for an enemy, blue green for a party unit and amber for other texts. See [nj 2D layer: Fading in and flashing](libraries/nj.md#fading-in-and-flashing).

**Banner icon flag**: The byte gDrawFlagB that adds icon 7, 8 or 9 on the left of the action banner, derived from the phase of the battle record. See [nj 2D layer: Fading in and flashing](libraries/nj.md#fading-in-and-flashing).

**Bar palettes**: The three colour sets of the gauge bar, green teal for HP, blue for EP and dull red for break. See [nj 2D layer: The gauge bar](libraries/nj.md#the-gauge-bar).

**bat natives**: the 60 natives of the battle scripts registered by bgmInitEntry, such as thinkSet, statSet and boost. See [Battle rules and flow: The bat natives](game/battle.md#the-bat-natives). See also [Battle engine: Script natives of the battle](game/battle-engine.md#script-natives-of-the-battle).

**bat_voice stream**: a spoken line named `bat_voice\<character>_<kind>`, such as `bat_voice\kosmos2_bst3`. See [Battle engine: Battle sound](game/battle-engine.md#battle-sound).

**Batch**: A run of draw entries of one model with its depth and flags. Batches are sorted far to near. See [The model library: Batches](libraries/pxy.md#batches). See also [Models and textures: The VIF stream of a mesh](formats/models-and-textures.md#the-vif-stream-of-a-mesh).

**Batch header**: the first row unpacked to VU1 address 0, whose second word says material batch (1), vertex batch (0) or last vertex batch (3). See [Models and textures: The VIF stream of a mesh](formats/models-and-textures.md#the-vif-stream-of-a-mesh).

**Battle actor slots**: gActorSlots, a cache of eight 0x60-byte records with the actor, tracked points, radius, level and extent of each battle participant. See [Actors: Battle actor slots](libraries/actors.md#battle-actor-slots).

**Battle camera director**: the code in `src/main/battleText*.c` and `src/main/battleMode.c` that picks and plays camera shots in a battle. See [Battle engine: The battle camera director](game/battle-engine.md#the-battle-camera-director).

**Battle counters**: gBattleCounters, the saved statistics of all battles, boss battles, escapes, Boosts and command uses. See [Battle rules and flow: Battle records](game/battle.md#battle-records).

**Battle data file**: the 0x20000-byte battle data block with sections from 0x08 to 0x74 for Arts, Ether, special moves, items, enemies, formations and texts. See [Battle engine: The battle data file](game/battle-engine.md#the-battle-data-file). See also [Game data tables: The battle data file batdat.bin](formats/game-tables.md#the-battle-data-file-batdatbin).

**Battle driver**: `sbSoftResetRestart`, which runs a whole battle in the overlay and then the result screen. The name describes a restart. See [Party and growth: The result screen](game/party-and-growth.md#the-result-screen).

**Battle engine**: the machinery of the battle overlay OV02 that runs a battle frame by frame: slot tables, the step stack, units, command queues, action sessions, the virtual pad and the camera director. See [Battle engine: Where the engine sits](game/battle-engine.md#where-the-engine-sits).

**Battle face**: a 128 by 128 JPEG of `bat\bat_face\` shown with a voice line in battle. See [Movies, images and icons: 4.6 How each family is used](formats/movies-images-and-icons.md#46-how-each-family-is-used).

**Battle HUD**: The layer of the main executable that draws the battle screen for the battle overlay `OV02`. It shows the party panels, the target panel, the target reticles, the turn order lane, the boost gauges and prompts, the command lists, damage markers and the start bonus banner. See [Battle HUD: Where the HUD sits](game/battle-hud.md#where-the-hud-sits).

**Battle key**: The number that identifies a unit (1 to 12 characters, 13 to 17 E.S., 18 and up enemies). It selects the stat block and the BIC entry. See [E.S. battles: Battle keys and the BIC table](game/es-battle.md#battle-keys-and-the-bic-table).

**Battle label table**: The texts returned by sceneLinkLookupEntry that serve as captions of the HUD panels and readouts. See [nj 2D layer: The reserve member panel](libraries/nj.md#the-reserve-member-panel).

**Battle map record**: `RoboBattleState`, the record that holds the map model, its light set, position, rotation and field type. See [E.S. battles: The battle map](game/es-battle.md#the-battle-map).

**Battle message window**: The paged text box that battle scripts open with `seVoiceTextStart` and `seVoiceEnable`. See [The Database and the Segment File: The message window](game/database-and-segment-file.md#the-message-window).

**Battle mode block**: `gBattleModeActors` at 0x3E0170, with the battle mode, the two actor slots of the current shot, the camera phase and the suspend byte. See [Battle engine: The battle mode block](game/battle-engine.md#the-battle-mode-block).

**Battle request**: The block gSbThreadBlock that the place fills before a battle: enemy ids, battle flags, the resume action and the enemy record. See [The SB virtual machine: The battle request](scripting/sb-vm.md#the-battle-request). See also [sdv: how the parts fit together](libraries/sdv.md#how-the-parts-fit-together). See also [Field: A battle requested by a script](game/field.md#a-battle-requested-by-a-script).

**Battle request block**: `gSbThreadBlock` at 0x004CABA8, filled by the field before a battle and read by the battle overlay. See [Events: Battles started from the field](scripting/events.md#battles-started-from-the-field).

**Battle result**: advanceStatus, 1 victory, 2 defeat, 3 the party escaped, 4 the enemies fled, passed to the field as resumeAction. See [Battle rules and flow: How a battle ends](game/battle.md#how-a-battle-ends).

**Battle runner**: The function sbSoftResetRestart, which runs a whole normal or E.S. battle between the suspension and the resumption of the place script. See [The SB virtual machine: The battle runner](scripting/sb-vm.md#the-battle-runner).

**Battle script**: The file bat\xx\NAME.sb loaded into the 64 KB buffer 1 and run during a battle. See [The SB virtual machine: Scripts in battle](scripting/sb-vm.md#scripts-in-battle). See also [Scripts and archives: The battle scripts](formats/scripts-and-archives.md#the-battle-scripts).

**Battle sound slot**: One of eight battle entries in `src/ov02/battle_sound_slots.c` that pair a party member, an enemy, the current action or the map with a bank slot of the battle row. See [Audio: Battle sound](architecture/audio.md#20-battle-sound). See also [Battle engine: Battle sound](game/battle-engine.md#battle-sound).

**Battle stage**: a stored Xc map in mdl\map\bat\ with pxy, txy, an empty id and a sound bank dat. See [Maps and field data: Battle maps](formats/maps-and-field-data.md#battle-maps-mdlmapbat).

**Battle table**: `gRoboBattleTable`, the 0x2860-byte record of one E.S. battle with the 13 actors, the dead list, the map record and the counters. See [E.S. battles: The battle table](game/es-battle.md#the-battle-table).

**Battle task**: one of 32 slots of 0x1C bytes in `battleTaskTable`, used by the unit fades and the virtual pad task. See [Battle engine: Slot tables](game/battle-engine.md#slot-tables).

**Battle test bench (overlay 2)**: `debugMainLoop` and its twelve option menus that start the real battle with chosen options. See [Debug tools: The battle test bench of overlay 2](game/debug-tools.md#13-the-battle-test-bench-of-overlay-2).

**Battle unit**: one fighter of a battle, on side 0 (party) or side 1 (enemies). See [Battle rules and flow: Units, sides and keys](game/battle.md#units-sides-and-keys). See also [Battle engine: Battle units](game/battle-engine.md#battle-units).

**battleSceneLoop**: the frame loop of a battle in `src/ov02/mons_slot.c`. It runs scripts, slot sweeps, actors, effects and the camera director once per frame until the step chain ends or a soft reset is pressed. See [Battle engine: Where the engine sits](game/battle-engine.md#where-the-engine-sits).

**BattleStats**: The 0xE8 byte parameter block of a unit. Its first 0x38 bytes come from the battle data file. See [Party and growth: The parameter block](game/party-and-growth.md#the-parameter-block).

**bcam**: The native owner with 11 natives that write a battle shot into a buffer and control the closing view. See [Cameras: The battle camera script](game/cameras.md#the-battle-camera-script).

**Behaviour bits**: The halfword at +0x0A of a collision object that selects the slide mode and the optional steps of a probe. See [Maps and collision: Behaviour bits](game/maps-and-collision.md#behaviour-bits).

**Behaviour program**: One of the eleven state machines installed for record kinds 30 to 40 that decide what a character does next. See [Field navigation and NPC behaviours: The behaviour programs](game/field-movement.md#the-behaviour-programs).

**Behaviour record**: The section 7 record that names the behaviour program and holds its parameters: home point, area radius, speeds, noticing parameters and idle times. See [Field navigation and NPC behaviours: The behaviour record](game/field-movement.md#the-behaviour-record).

**Behaviour type**: the second argument of `enepc.setAlgoType`, 0 to 14, mapped to the behaviour records 30 to 40. See [Field enemies and NPCs: The behaviour types](game/field-enemies.md#the-behaviour-types).

**Best records**: Five times and five scores for each of the 100 stages. See [HaKox: Best records](game/minigames/hakox.md#best-records).

**Best-branch entry**: A record of models with header flag 0x10 that evaluates several branches each frame and keeps the largest value and its index. Four results are sent to VU1 at 0x37C. See [The model library: Best-branch entries](libraries/pxy.md#best-branch-entries).

**BIC table**: The table of `gameOverGetEntry`, 194 entries of 12 bytes, that gives the pool tags of the model file and of the second file of each battle key. See [E.S. battles: Battle keys and the BIC table](game/es-battle.md#battle-keys-and-the-bic-table).

**Billboard**: a sprite whose corners are turned by the inverse camera rotation so that it always faces the screen. See [sv: Matrices of a line](libraries/sv.md#matrices-of-a-line).

**Bit rows**: Nine rows of 24 bytes with one bit per item number. The global copy remembers listed items and the copy in the shop state tells which ones are new. See [Shop: Items that are new](game/shop.md#items-that-are-new).

**Bit-0 rule**: In the 0x0401 coding no copy may start on bit 0 of a flag byte, because the decoder then loses its bit counter. All 404 maps keep the rule. See [Scripts and archives: LZ with two copy forms (0x0401)](formats/scripts-and-archives.md#lz-with-two-copy-forms-0x0401).

**Black bands**: Fade block A of the main program, two black bands that slide in from the top and bottom. See [HaKox: Fades and overlays](game/minigames/hakox.md#fades-and-overlays).

**Blend array**: The third matrix array of a package. A blend freezes the last pose in it by swapping pointers and then mixes it into the new motion. See [Animation: How a blend is prepared](libraries/animation.md#how-a-blend-is-prepared).

**Blend index**: the number from 0 to 3 that selects ordinary, additive, subtractive or no-colour blending for a line or point. See [sv: Blend and test words](libraries/sv.md#blend-and-test-words).

**Blend length**: The number of frames over which a new motion is mixed with the old pose. XenoActorSetChannelValue stores it (12 frames on the field). See [Actors: Motion blending](libraries/actors.md#motion-blending).

**Blend mode**: A number from 0 to 7 that selects one of the GS blend equations (normal, additive, subtractive, copy, each by FIX or by the destination alpha). See [Screen effects: The draw environment record](libraries/screen-effects.md#the-draw-environment-record).

**BLEND, CULLING, SCIS and XST ANIM scenes**: Four two-actor test scenes that differ in map, actors and one extra feature. See [Debug tools: The test scenes](game/debug-tools.md#6-the-test-scenes).

**Block header**: The `0x40` bytes in front of every pool block: the magic `0xAAAA` (used) or `0x1111` (free), the size in 64-byte units, the previous and next block and twelve tag words. See [Memory: The block header](architecture/memory.md#the-block-header).

**Block role**: A value of the form `0xCFxxxxxx` in tag word 1 of a pool block, such as `0xCF010000` for the packed map bank and `0xCF080000` for the unpacked map. See [Files and resources: The memory banks of a scene](architecture/files-and-resources.md#the-memory-banks-of-a-scene).

**Board camera**: The orbit camera around a focus point on the board, with free stick control and snaps to four diagonal views. See [HaKox engine: The camera](game/minigames/hakox-engine.md#the-camera).

**Board editor**: The in-game editor of HaKox that places cells, sets gimmick paths, shifts the board and saves stage files. See [HaKox engine: The board editor](game/minigames/hakox-engine.md#the-board-editor).

**Board image**: The 0x17D0-byte record of one stage held in memory (cells, gimmick paths, quota, character count and further fields). The engine keeps 102 of them. See [HaKox engine: The board image](game/minigames/hakox-engine.md#the-board-image).

**Board table**: The table of 102 board images that the stage menus, the editor and play all read. See [HaKox engine: The board table](game/minigames/hakox-engine.md#the-board-table).

**Board title input**: The character grid used to name an edited board. See [HaKox: The title input](game/minigames/hakox.md#the-title-input).

**Body channel**: State A of the motion package. It plays a motion of one of the four motion tables and moves the whole skeleton. See [Actors: Motion channels and modes](libraries/actors.md#motion-channels-and-modes).

**Body collision shape**: A sphere, plane or capsule of the hierarchy attached to a bone, which pushes dynamics tips out with 0.7 of the movement added to the accumulator. See [Animation: Collision shapes of the body](libraries/animation.md#collision-shapes-of-the-body).

**Body shape**: The collision shape of an actor: an upright cylinder or a turned box with a height, read from +0x04 to +0x54 of the actor. See [Field navigation and NPC behaviours: Body shapes](game/field-movement.md#body-shapes).

**Bonus**: an entry of the pool table that an accessory, a learned skill, a disk or an enemy carries, asked for by kind and subflag through unitPoolBonusGet. See [Battle rules and flow: Equipment and skill bonuses](game/battle.md#equipment-and-skill-bonuses).

**Bonus count**: The step in which the bonus part of an amount melts into the shown number by a factor of 0.85 per frame. See [Party and growth: Paying out money and items](game/party-and-growth.md#paying-out-money-and-items).

**Boost**: The move of a unit to act next, out of turn. The lane shows it in groups 0 and 1 and then slides it into the queue. See [Battle HUD: Boosting](game/battle-hud.md#boosting). See also [Battle rules and flow: Boosting](game/battle.md#boosting).

**Boost gauge**: One of the two gauges of `src/main/slotMenu.c`, a 64-pixel bar with a stock and a maximum stock. See [Battle HUD: The two gauges](game/battle-hud.md#the-two-gauges). See also [Battle rules and flow: The Boost gauges](game/battle.md#the-boost-gauges).

**Boost grid**: the 2 by 2 cells of gBattleUnitGrid (side by Boost column) that hold units waiting to act out of turn. See [Battle rules and flow: The Boost grid](game/battle.md#the-boost-grid).

**Boost prompt**: The three rows with the square, triangle and circle symbols that open while R1 or R2 is held and pick the party member who boosts. See [Battle HUD: The boost prompt](game/battle-hud.md#the-boost-prompt).

**Boost stock**: whole units of the Boost gauge, 3 to 9 at most, earned by 100 progress each and spent on Boosts and special attacks. See [Battle rules and flow: The Boost gauges](game/battle.md#the-boost-gauges).

**Boot mode**: `gGameBootMode`, which tells the game loop whether to start a new game (0), a loaded game (1) or a place chosen by the Database viewer (2). See [Save data: Loading into the game](architecture/save-data.md#loading-into-the-game). See also [Events: Ways into the game](scripting/events.md#ways-into-the-game). See also [Field: Boot modes](game/field.md#boot-modes).

**BootDisplay**: First function of OV01. Its body is empty. See [Boot, logos and title screen: Start-up](game/title-and-boot.md#1-start-up-from-the-c-runtime-to-the-first-frame).

**Boss list**: gBossFormationIds, the 29 formation numbers that count as boss battles. See [Battle rules and flow: Battle records](game/battle.md#battle-records).

**Bounce**: The line script value in percent that scales the velocity of a point when it reaches the floor. See [Effect drawing: Motion](libraries/sef-drawing.md#motion).

**Boundary row**: A row of `soundSongRangeSet` that gives the first sound number of every bank slot for one layout mode. See [Audio: Sound numbers and bank slots](architecture/audio.md#6-sound-numbers-and-bank-slots).

**Box visibility test**: `_CurBoxVisible` transforms the eight corners of a box and rejects it against a coarse limit of ±0.125. See [Math and vectors: Projection and clipping](libraries/math.md#projection-and-clipping).

**Breadth-first path search**: The search of segmentFindPath over the triangle graph. It finds the path with the fewest triangles between the walker and the goal. See [Field navigation and NPC behaviours: Breadth-first search over triangles](game/field-movement.md#breadth-first-search-over-triangles).

**Break**: status 1 of row 0, set when the Break gauge reaches maxBreak, which skips the unit's turns and opens it to sure hits and criticals. See [Battle rules and flow: Break](game/battle.md#break).

**Break gauge**: breakAmount, filled by the Break power of each hit up to maxBreak. See [Battle rules and flow: Break](game/battle.md#break).

**Break glow**: A ring of eight red or grey planes around the break gauge, red when the gauge is full and grey from 80 percent on. See [Battle HUD: The break glow](game/battle-hud.md#the-break-glow).

**Break-up**: An effect that makes the pieces of a model drift away from a plane while they turn, driven by actor effect keys. See [The model library: The break-up](libraries/pxy.md#the-break-up).

**Break-up program**: Model program 2, which treats each triangle on its own and makes the part of a model behind a plane crumble, tumble and fall. See [The model library: The Break-up program](libraries/pxy.md#the-break-up-program).

**Breakable name code**: the seven-character name of a breakable ("ck_" or "rk_", shape letter, size, height, material) looked up in the 383 records of `gShapeNameRecordTable`. See [Map units: The name code](game/map-units.md#the-name-code).

**Breakable part**: a named crate or barrel of the map model (kind 0x10) that the player can smash, whose size and material come from its name. See [Map units: Breakable parts and objects](game/map-units.md#breakable-parts-and-objects-kinds-0x10-and-0x40).

**Busy flag**: Loop flag 0x80000000, set when a battle or a place change starts. The pause menu cannot open while it is set. See [Field: Loop flags](game/field.md#loop-flags).

**Busy flag of a wait native**: the second argument of a wait native. The native sets it while the awaited thing still runs, and the VM calls it again next frame. See [Battle engine: Script natives of the battle](game/battle-engine.md#script-natives-of-the-battle).

**Button icons in text**: Pad button and attribute pictures placed into blanks left in a laid-out string. See [nj 2D layer: Button and attribute icons](libraries/nj.md#button-and-attribute-icons).

**Button map**: Eight bytes per port that remap the eight low buttons. The game keeps the identity map. See [xgl: Start-up](libraries/xgl.md#start-up).

**Button pair**: The back and forward buttons of a list cursor, taken from an eight-entry mask table (UP and DOWN, L1 and R1 and others). See [The Data mode and the Database viewers: The buttons](game/database-viewer.md#the-buttons).

**Button picture**: An icon of a pad button drawn in a message text in place of a tag such as <L1>, kept in the 20-entry text tag table. See [UI windows: Button pictures in the text](libraries/ui-windows.md#button-pictures-in-the-text).

**Button tag**: The text `%button0` to `%button7`, rewritten into a callback code that leaves a gap for a button picture. See [Fonts and text drawing: Button tags](libraries/fonts-and-text.md#button-tags).

## C

**Callback code**: Control code 23, which calls a function with the draw cursor in the middle of a flush. See [Fonts and text drawing: Control codes](libraries/fonts-and-text.md#control-codes).

**Callback slot**: a 0x60-byte entry with a flags word and update and draw hooks. Flag 0x1 claims it, 0x2 skips the update and 0x4 skips the draw. See [Battle engine: Slot tables](game/battle-engine.md#slot-tables).

**cam**: The native owner with 26 natives that build the camera entries and the pair table and set the camera mode. See [Cameras: The cam natives](game/cameras.md#the-cam-natives).

**Camera area**: The kind of the 0x04xx mesh triangle under a camera point, read by the field camera probe. Meshes are switched with `camxid`. See [Maps and collision: Camera areas (0x400)](game/maps-and-collision.md#camera-areas-0x400).

**Camera area mesh**: group 0x600, triangles whose kind 0x300 + c selects camera c. See [Maps and field data: Camera areas](formats/maps-and-field-data.md#camera-areas-0x0600-and-their-overrides-0x0400).

**Camera block**: The state of one blend from the last pose of the old camera to the live pose of the new one. See [Cameras: Running a blend](game/cameras.md#running-a-blend).

**Camera entry**: One of 40 records of 0xD0 bytes in `gCameraBlock` that describes a field camera, written by the `cam` natives. See [Cameras: Camera entries](game/cameras.md#camera-entries).

**Camera freeze**: The skip of the whole field frame while the floor kind under the player has bit 0x100. See [Cameras: Freezing the camera](game/cameras.md#freezing-the-camera).

**Camera mesh**: The walkable mesh of record group 0x600 that the camera probe tests, whose triangle kinds are camera numbers. The native `Chgid` switches it. See [Cameras: The camera probe](game/cameras.md#the-camera-probe).

**Camera mode**: The first byte of `gCameraModeState`: 0 off, -1 the track camera, any other value the field camera. Set by the native `Cfcam`. See [Cameras: The camera modes](game/cameras.md#the-camera-modes). See also [E.S. battle commands: The camera modes](game/es-battle-commands.md#the-camera-modes).

**Camera number**: The low byte of the kind of the camera mesh triangle under the player, used as the index of the camera entry. See [Cameras: From the probe to an entry](game/cameras.md#from-the-probe-to-an-entry).

**Camera override mesh**: group 0x400, boxed meshes switched by camxid that replace the camera code. See [Maps and field data: Camera areas](formats/maps-and-field-data.md#camera-areas-0x0600-and-their-overrides-0x0400).

**Camera pad override**: `sdvSpecialBuf`, the buttons and sticks that replace the pad data of the camera updates while active. See [sdv: the sdv helpers of the camera code](libraries/sdv.md#the-sdv-helpers-of-the-camera-code).

**Camera path**: a slot of group 0xC00 with two or three spline parts (track, position, look). See [Maps and field data: Camera paths](formats/maps-and-field-data.md#camera-paths-0x0c00).

**Camera phase**: the state of the camera director, 0 idle, 1 fixed values, 2 shot, 3 actor pair record, 4 end of scene. See [Battle engine: The battle mode block](game/battle-engine.md#the-battle-mode-block).

**Camera probe**: The collision object `gCameraProbe` with behaviour bits 0x4C00 that finds the camera number under the player. See [Cameras: The camera probe](game/cameras.md#the-camera-probe).

**Camera record**: A camera animation of pose curves and a field-of-view curve read by `tiCameraReadRecord`, which has no caller in the source. See [Animation: Animated cameras](libraries/animation.md#animated-cameras).

**Camera schedule**: The block of an effect record that holds the chosen camera script and four key tracks. See [sdv: the camera schedule](libraries/sdv.md#the-camera-schedule).

**Camera screen block**: `XglCameraScreen`, the camera window, frame size, depth range and the scale and offset that map clip space to GS coordinates. See [xgl: The screen block](libraries/xgl.md#the-screen-block).

**Camera shot**: a stream of camera commands with a name such as `c03` or `r80`, picked at random from a list for a battle moment. See [Battle engine: Shots and their command stream](game/battle-engine.md#shots-and-their-command-stream).

**Camera slots**: The three pointers of `gCameraSourcePointers` to the position, the rotation and the field of view that every camera driver writes. They lead into studio camera 0 in state 4 and into private fallbacks otherwise. See [Cameras: The three camera slots](game/cameras.md#the-three-camera-slots).

**Camera snap**: A d-pad press that turns the camera to the nearest of the views at 65, 155, 245 and 335 degrees. See [HaKox engine: Snapping to a view](game/minigames/hakox-engine.md#snapping-to-a-view).

**Camera state**: `cameraState`: 0 off, 1 fixed, 2 free on the controller, 3 look-at on the controller, 4 driven by the game camera system. See [xgl: Camera states](libraries/xgl.md#camera-states).

**Camera track**: One of the four key tracks of a camera schedule (points, look-at points, two angles, camera waves). See [sdv: running the tracks](libraries/sdv.md#running-the-tracks).

**Camera waves**: Six wave slots that add a sine, half sine or random shake to the rotation or the position for a number of frames. See [Cameras: Camera waves](game/cameras.md#camera-waves).

**Capsule end centre**: `gCapsuleEndCenter`, the point (0, 0, 0, 1) that gets the capsule height in y for the two end spheres. See [Math and vectors: TiVu0 and the capsule end point](libraries/math.md#tivu0-and-the-capsule-end-point).

**Caption box**: The E.S. box that shows HUD text 49 over a dark rectangle. See [Battle HUD: The E.S. boxes](game/battle-hud.md#the-es-boxes).

**Caption file**: a text file `mov\us\NAME.txt`, `evt\us\NAME.txt` or `mov\us\bat\NAME.txt` with one timed caption per line. See [Movies, images and icons: 3. Caption files](formats/movies-images-and-icons.md#3-caption-files). See also [Text and fonts: Movie and event captions](formats/text-and-fonts.md#movie-and-event-captions).

**Caption option byte**: Byte +0x3F of the system settings (`gXglMcAgedEntries.flag3F`). Ordinary captions are drawn only when it is set, captions marked with a leading dot or space always. See [Cutscenes: Captions of events](scripting/cutscenes.md#captions-of-events).

**Caption prefix**: the text of the first caption line when its time is 0, a string of font tags printed before every caption (`$ay375,...` or `$ay390,...`). See [Movies, images and icons: 3.2 The text format](formats/movies-images-and-icons.md#32-the-text-format).

**Caption record**: the in-place converted form, a 16-bit start frame, screen line headers (1, complement of half the width) and text. See [Movies, images and icons: 3.5 From the file to the screen](formats/movies-images-and-icons.md#35-from-the-file-to-the-screen).

**Caption text format**: The plain caption script: one timed line per caption with times in minutes:seconds:frames, relative times with +, line breaks with \ and furigana with [base/ruby]. See [Cutscenes: The text format](scripting/cutscenes.md#the-text-format).

**Caption time**: a frame number written as digit groups with colons, the first colon multiplying by 60 and later ones by 30, so `m:s:f` is minutes, seconds and frames at 30 per second. See [Movies, images and icons: 3.3 Times](formats/movies-images-and-icons.md#33-times).

**Card layout**: A `StatusCardLayout` record that places the box, portrait, captions and values of a status card. See [The main menu: Status cards](game/main-menu.md#status-cards).

**Card status word**: The value of `xglMcMain`, one halfword per card slot, with 0xFF meaning busy. See [Save data: Card status](architecture/save-data.md#card-status).

**Cast table**: the table of model resources per cast id read by `gameOverGetEntry`. See [Map units: Characters from the cast table](game/map-units.md#characters-from-the-cast-table-kind-0x4).

**Category list**: The second Database state, the rows of categories with percentages (mode 0) or a plain panel (other modes). See [The Database and the Segment File: The category list](game/database-and-segment-file.md#the-category-list).

**Catmull-Rom tangents**: Tangents of half the difference between neighbouring points, built by `MMathCalcHermitePrm`. See [Math and vectors: Curves](libraries/math.md#curves).

**CD read slot**: One of four slots that read model, motion and voice files one after another. See [HaKox: The CD read slots](game/minigames/hakox.md#the-cd-read-slots).

**CdFilePosition**: The 0x30-byte record that `xglCdGetFilePos` fills for a path, with the first sector, the sizes, the medium and a host descriptor. See [Files and resources: From a path to a position](architecture/files-and-resources.md#from-a-path-to-a-position).

**CdFileRequest**: The 0x74-byte request of the channel queue with the channel, path, buffer, callbacks, parameter, key and a copy of the path. See [Files and resources: The channel read queue](architecture/files-and-resources.md#the-channel-read-queue).

**ce effect**: A common effect (kind 1) used outside the battle rules, such as ce050_010 and the screen rectangle ce100_042. See [sef: Kinds and prefixes](libraries/sef.md#kinds-and-prefixes).

**Cell marker**: A pulsing glyph 0x2A that follows the unit whose command menu is open. See [Battle HUD: The cell marker](game/battle-hud.md#the-cell-marker).

**Cell value**: The byte of a board cell, 0 to 24, that selects a block, slope, start, goal, gimmick or route model. Values 10 to 13 are never stored in a board. See [HaKox engine: Cell values](game/minigames/hakox-engine.md#cell-values).

**CF light**: The name the game messages give to a slot of the light bank ("CFライト"). There are 33. See [Actors: Binding a light set to an actor](libraries/actors.md#binding-a-light-set-to-an-actor).

**Chain**: a rolled follow-up attack of the attacker with the key table entry named by the command. See [Battle rules and flow: Reactions](game/battle.md#reactions).

**Chain area**: The lower part of a packet half, where the DMA chain of tags and VIFcodes is written. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**Channel record**: A 0xA0-byte row of a page with a label, a value word, a type, a visibility flag and four handlers. See [The channel test program: Data model](game/test-menu.md#data-model).

**Channel step functions**: The 22 `cycleStepA/B` handlers that decrement or increment the edited value of the movie cue debug table. See [Math and vectors: Steppers of the debug channel table](libraries/math.md#steppers-of-the-debug-channel-table).

**Channel table**: The generic menu engine that draws pages of rows and handles pad input for the test program. See [The channel test program: The channel table engine](game/test-menu.md#4-the-channel-table-engine).

**Channel test program**: A developer screen-effect test bench with one entry, whose code no shipped path calls. See [The channel test program: What the program is](game/test-menu.md#1-what-the-program-is).

**Character battle**: a battle fought by the party on foot, run in OV02 by battleSceneInit, the scene loop and battleSceneTeardown. See [Battle rules and flow: The battle at a glance](game/battle.md#the-battle-at-a-glance).

**Character effect group**: The effect numbers 0x1014c00n of one character, with c from 0 to 6 for the characters on foot and A to D for the E.S. See [Field: The effects of the characters](game/field.md#the-effects-of-the-characters).

**Character files**: The table gCharacterFiles of 21 model and motion pairs, one per playable cast member, in the order of the MINI voice files. See [HaKox engine: Files of a character](game/minigames/hakox-engine.md#files-of-a-character).

**Character marker**: The spinning model over each character, one per slot. See [HaKox engine: The 3D pool](game/minigames/hakox-engine.md#the-3d-pool).

**Character replacement**: The swap of `act` characters through `gKeyRollRecords` when an item is owned or worn, active during replays, most likely alternative outfits. See [Events: The place resource file](scripting/events.md#the-place-resource-file).

**Character resource table**: `gGameOverEntryTable`, 194 entries that give the model, battle motion pack and field motion pack of each party member, E.S. and enemy id. See [Files and resources: The table](architecture/files-and-resources.md#the-table).

**Character select**: The screen where four of 21 characters are chosen. See [HaKox: Character select](game/minigames/hakox.md#character-select).

**Character shape**: the circle or turned box of an actor (kind at `+0x04`, radius at `+0x10`) that other characters slide round. See [Field enemies and NPCs: Bumping into each other](game/field-enemies.md#bumping-into-each-other).

**Character slot**: One of the four character records on the board, index 0 to 3, each with its own XenoActor and marker. See [HaKox engine: The four character slots](game/minigames/hakox-engine.md#the-four-character-slots).

**Character state**: The state of a character record (spawning, appearing, walking, falling, in the goal and others), stepped once per frame. See [HaKox engine: States](game/minigames/hakox-engine.md#states).

**Character voice line**: One of ten lines of a selected character, played on appearance, goals, falls, pushes and crushes. See [HaKox: Character voices](game/minigames/hakox.md#character-voices).

**Charge**: The command that spends the turn and all EN to restore 15 percent of the maximum HP and defend until the next turn. See [E.S. battles: Charge](game/es-battle.md#charge). See also [E.S. battle commands: The command ids](game/es-battle-commands.md#the-command-ids).

**Chase**: The common reaction of the behaviour programs: run to the player through the path agent until the player leaves the leash radius. See [Field navigation and NPC behaviours: Shared pattern](game/field-movement.md#shared-pattern).

**Cheat code**: A button sequence typed on the title screen, compared with the last 32 buttons. See [HaKox: The button history and the cheat codes](game/minigames/hakox.md#the-button-history-and-the-cheat-codes).

**Check glyph**: The glyph at the end of a password whose number is the line sum modulo 256. See [HaKox: From bytes to text](game/minigames/hakox.md#from-bytes-to-text).

**CHECK_OLD request**: The memory card command 8 that searches the card for Episode II saves and reports whether they hold clear data. See [Save data: Episode II clear data](architecture/save-data.md#episode-ii-clear-data).

**Chip**: The developers' word for a board cell (チップ) in the debug texts. See [HaKox engine: Leftovers of a debug viewer](game/minigames/hakox-engine.md#leftovers-of-a-debug-viewer).

**.chr bundle**: A character file holding model, texture, hierarchy and node points in one payload. itemLinksLoadFromChr copies its sections into an actor. See [Actors: The resource set](libraries/actors.md#the-resource-set).

**chr file**: a character or object bundle with the sections pxy, txy, xhr and epf. See [Models and textures: Sections by directory](formats/models-and-textures.md#sections-by-directory).

**Chunk**: one part of an effect file with a 0x40-byte header giving its size, kind and type flags. See [sv: Chunks of an effect file](libraries/sv.md#chunks-of-an-effect-file).

**Circle shadow**: A round dark spot drawn on the ground under a model as a textured quad. See [The model library: Circle shadows](libraries/pxy.md#circle-shadows).

**Class wall**: A triangle with kind code 3 and an attribute in bits 4 to 7. Attribute 0 blocks every actor, attribute n only actors whose class byte is n. See [Maps and collision: What stops a step](game/maps-and-collision.md#what-stops-a-step).

**Clear (caption)**: a caption line with a time and no text, which removes the caption before it. See [Movies, images and icons: 3.2 The text format](formats/movies-images-and-icons.md#32-the-text-format).

**Clear colour page**: The options page of three rows that sets the renderer background colour. See [The channel test program: Clear colour](game/test-menu.md#clear-colour).

**Clear mark**: Byte 0x4B of the save image, set by the pack when loop flag 0x08000000 says the story is finished, and shown as message 642 in the save list. See [Save data: Clear data and place 7600](architecture/save-data.md#clear-data-and-place-7600).

**Clear packet**: gEnvFlags, eight sprites over the frame that clear colour and depth or depth only. See [Rendering pipeline: Clearing the frame](architecture/rendering.md#clearing-the-frame).

**Cleared-game flag**: Bit 0x08000000 of the first runtime word, or bitmap bit 0xC7, tested by `masterFlagTest`. See [The Database and the Segment File: Story progress and the cleared game](game/database-and-segment-file.md#story-progress-and-the-cleared-game).

**Clip plane**: A plane given by a point and two angles that cuts away one side of a model. A model has at most two. See [The model library: Clip planes and the break-up](libraries/pxy.md#clip-planes-and-the-break-up).

**Clip plane effect**: The pseudo effects `ee200_000` and `ee200_001`, which spawn nothing and write one or two clip planes into an actor. See [Cutscenes: Spawning and updating](scripting/cutscenes.md#spawning-and-updating).

**Clip plane fade**: The fade of vertex alpha near a clip plane, switched on by flag 0x200 of the render flags. See [The model library: Lighting](libraries/pxy.md#lighting).

**Clip sweep**: A moving clip plane that cuts an actor away or builds it up, driven by sweepPhase, sweepSpeed, shadowCount and moveState. See [Actors: The clip sweep](libraries/actors.md#the-clip-sweep).

**Clipped polygon**: an effect quad clipped against five camera planes on the EE and sent as a triangle fan. See [sv: Polygons clipped on the EE](libraries/sv.md#polygons-clipped-on-the-ee).

**Closing view**: Phase 4 of the battle camera, a 45-frame push toward a view fitted around all actors. See [Cameras: The closing view](game/cameras.md#the-closing-view).

**CLST cluster**: A cluster entry of an .xst file, tagged "CLST", with a frame range, a type (1 for objects and lights) and curve data after a 176-byte head. See [Actors: Object animation (.xst)](libraries/actors.md#object-animation-xst).

**Cluster**: A slice of an event file covering a span of frames: a 0xB0-byte header with element counts and offsets, followed by the element records of that span. See [Cutscenes: Clusters](scripting/cutscenes.md#clusters).

**Cluster (`CLST`)**: a sector-sized slice of a cutscene, normally 30 frames, with ten (count, offset) lists of element records.

**Cluster ring**: The four 256 KB buffers at 0x980000 to 0xA40000 into which the clusters of an event are read ahead while it plays. See [Cutscenes: The cluster ring](scripting/cutscenes.md#the-cluster-ring).

**Coarse step**: Larger step of the channel steppers used while bit 0x80 of `gMovieAutoSelectFlags[0]` is set. See [Math and vectors: Steppers of the debug channel table](libraries/math.md#steppers-of-the-debug-channel-table).

**Code table**: The section of an image that gives the start of the byte code, the entry position of the first thread and the highest valid position. See [The SB virtual machine: The code table and the byte code](scripting/sb-vm.md#the-code-table-and-the-byte-code). See also [Scripts and archives: Code table and code](formats/scripts-and-archives.md#code-table-and-code).

**Collision block**: Archive entry 2 of a map: a header, groups and mesh entries stored with block-relative offsets and fixed up once by `mapFixupBlockRelocate`. See [Maps and collision: The collision block](game/maps-and-collision.md#the-collision-block).

**Collision handle**: `tiGlobalCollHandle`, a pointer to a scene collision set. It is only ever cleared in the source, so it stays zero. See [Animation: The handle and its set](libraries/animation.md#the-handle-and-its-set).

**Collision object**: The 48-byte `MapCollisionObject` that every walker owns. It keeps the triangle under the owner, the behaviour bits, the radius and the last height and kind. See [Maps and collision: The collision object](game/maps-and-collision.md#the-collision-object).

**Collision triangle**: A 16-byte `MapRecord`: kind index, three neighbour numbers (-1 for an open edge), three vertex numbers and a plane number. See [Maps and collision: Triangles](game/maps-and-collision.md#triangles).

**Colour scale**: the vector of an effect record that multiplies the colour of all its points. See [sv: The colour scale](libraries/sv.md#the-colour-scale). See also [Fonts and text drawing: Escape helpers and the colour scales](libraries/fonts-and-text.md#escape-helpers-and-the-colour-scales).

**Colour set**: The tint mode 0 to 2 of the reticles, green for an enemy and blue for a party member under the cursor. See [Battle HUD: Animating and drawing](game/battle-hud.md#animating-and-drawing).

**Combat kind**: the low byte of a target's kindWord that says what a hit does (HP or EP damage, heal, drain, Break gain or loss). See [Battle rules and flow: The outcome of a command](game/battle.md#the-outcome-of-a-command).

**Combat session**: gBattleSessionState, the record of the command being played with its attacker, targets, phase and outcomes. See [Battle rules and flow: Starting a command](game/battle.md#starting-a-command).

**Combination attack**: A joint attack of two or three party E.S. after a weapon command, named bonus in the code. Its chance grows with the Anima levels and the technique values. See [E.S. battle commands: The combination attack](game/es-battle-commands.md#the-combination-attack).

**Combination round**: One extra strike of a combination. Three attackers with a running Anima give two rounds, otherwise one. See [E.S. battle commands: The combination attack](game/es-battle-commands.md#the-combination-attack).

**Combo**: Characters that reach goals within 30 frames of each other. Each combo step adds a bonus to the remaining lives. See [HaKox engine: Goals, combos and the end of a stage](game/minigames/hakox-engine.md#goals-combos-and-the-end-of-a-stage).

**Combo bonus**: The "+NN" text of a combo, n(n - 1)/2 characters added to the stock, from the table `gComboLifeBonus`. See [HaKox: Combos](game/minigames/hakox.md#combos).

**Command id**: A number from 0 to 23 that names one action of an E.S. turn: 4 Escape, 5 Charge, 6 to 11 weapons, 12 to 14 Anima levels, 15 to 17 specials, 18 item, 19 to 23 menu rows. See [E.S. battle commands: The command ids](game/es-battle-commands.md#the-command-ids).

**Command list**: the seven command numbers of a unit in section 0x14. See [Game data tables: Command lists (section 0x14)](formats/game-tables.md#command-lists-section-0x14).

**Command memory**: The remembered command and targets of a unit, shared by the manually controlled party units. See [E.S. battles: Command memory](game/es-battle.md#command-memory).

**Command panel**: the eight lines Attack, Tech, Ether, Special, Item, Defend, Change and Escape of a party member's turn. See [Battle rules and flow: The command panel](game/battle.md#the-command-panel).

**Command queue**: The list of up to 20 command ids in a battle actor that one E.S. turn executes in order. See [E.S. battle commands: The command queue](game/es-battle-commands.md#the-command-queue).

**Command record**: A record in a command section with a 16-byte head, the record kind at +0x0C and a done flag at +0x0E. See [Field navigation and NPC behaviours: Sections and records](game/field-movement.md#sections-and-records). See also [Battle rules and flow: The two kinds of command](game/battle.md#the-two-kinds-of-command).

**Command section**: One of the ten parts of a slot command buffer: goal, movement, motion, turning, eyes, noticing, contact action, behaviour, script order and waypoints. See [Field navigation and NPC behaviours: Sections and records](game/field-movement.md#sections-and-records).

**Common reaction**: the surprise, chase, give-up and return sequence that every moving behaviour runs when an enemy notices the player. See [Field enemies and NPCs: The common reaction of enemies](game/field-enemies.md#the-common-reaction-of-enemies).

**Common routines**: The nine routines that open every place script, from `runtime_M_setDoorAttr` to `EVjump`. See [Scripts and archives: The common routines](formats/scripts-and-archives.md#the-common-routines).

**Compact glyph**: A half-height glyph drawn from the top 12 rows of a proportional image, used for ruby text. See [Fonts and text drawing: Compact glyphs](libraries/fonts-and-text.md#compact-glyphs).

**Companion stream**: The file `fs_<leader>_<place stream>` loaded for the leader and the place and installed into the sound driver. See [Save data: Voice streams](architecture/save-data.md#voice-streams).

**Complete door**: A door that was reached, whose decoder is owned and whose prize is owned (condition bits equal 7). See [The Database and the Segment File: Door state](game/database-and-segment-file.md#door-state).

**Completion flag**: A bit of `completionDoneFlags` that `completionRequestStart` sets for a load and its callback clears when the file has arrived. See [Files and resources: Completion flags](architecture/files-and-resources.md#completion-flags).

**Completion flags**: A bit set in `src/main/memPool.c` where background loads started by `completionRequestStart` mark themselves as running until their callback clears the flag. See [Memory: Load completion flags](architecture/memory.md#load-completion-flags).

**Completion list**: `gCompletionCallbacks`, the list of 2D draw callbacks of the menu screens. It runs from final packet callback slot 10 and ends with a text flush. See [xgl: The completion list](libraries/xgl.md#the-completion-list).

**Cone test**: `xzDotWithinLimit` compares a dot product with `cos(angle / 2) + 1` to test a field of view on the ground plane. See [Math and vectors: Vectors on the ground plane](libraries/math.md#vectors-on-the-ground-plane).

**Constant key**: A special key with frame 0x2000. It is due at once, it stops the time of its track, and when the end marker follows it its values stay fixed until the owner releases the special. See [sdv: key tables](libraries/sdv.md#key-tables).

**Constant keys**: Bits of a line that mark tracks with one constant value, which the point step does not sample. See [Effect drawing: Line flags](libraries/sef-drawing.md#line-flags).

**Contact**: Another walker or a channel close to the line the walker is about to walk, found by pointContactProbe. See [Field navigation and NPC behaviours: Finding the nearest contact](game/field-movement.md#finding-the-nearest-contact).

**Control bits**: The menu-wide switches in `voiceControlBits` that enable L1/R1 and L2/R2, block the exit, mark targets and lock reserved members. See [The main menu: Control bits](game/main-menu.md#control-bits).

**Control code**: A byte below 0x20 with operand bytes that changes position, colour, scale or style. See [Fonts and text drawing: Control codes](libraries/fonts-and-text.md#control-codes).

**Controller mode**: The word at +0x158 of the player unit: 0 free play, 1 and 2 a field action, 3 to 5 a throw or a scripted trap action. See [Field: Modes](game/field.md#modes).

**Controller screen**: The screen of `src/main/loadingScreen.c` that draws `mnu\ctrl.xtx` with eleven captioned cards and leader lines. See [Files and resources: The controller screen](architecture/files-and-resources.md#the-controller-screen).

**Controller state**: The block at +0x150 of the player unit (`ActorSoundState`) with the character id, the mode, the movement and the chosen target. See [Field: The record](game/field.md#the-record).

**Copy-height correction**: `tiMotionApplyCopyHeight`, which raises the whole skeleton so that the lower of global matrices 5 and 9 sits at a height sampled from two curves of the motion. See [Animation: The copy-height correction](libraries/animation.md#the-copy-height-correction).

**Corner table**: the four corners of a unit quad in the XY, XZ or YZ plane that set the plane of an effect sprite. See [sv: The draw state packet](libraries/sv.md#the-draw-state-packet).

**CORRECT**: Filter 29, brightness, contrast and tint, also kept as a fixed record for cutscenes. See [Screen effects: CORRECT (29)](libraries/screen-effects.md#correct-29).

**Corridor probe**: The two-pass walk test of probeSegmentBlocked, shifted left and right by the body radius times the agent scale, so the probe is as wide as the walker. See [Field navigation and NPC behaviours: Is the way blocked](game/field-movement.md#is-the-way-blocked).

**Costume record**: `gGameOverSlotValues`, the model key worn by each of the 16 party slots, saved with the game and changed by the script native `kisekae`. See [Files and resources: Costumes](architecture/files-and-resources.md#costumes).

**Costume swap**: The replacement of a party member model in an event by an alternate costume model, enabled by loop flag 0x01000000 for scenes replayed from the database and conditioned on owning or wearing a costume item. See [Cutscenes: Costume swap](scripting/cutscenes.md#costume-swap).

**Countdown**: status 0x1000 of row 0, which adds a random bad status every turn and makes the unit vanish at count 1. See [Battle rules and flow: End-of-turn effects](game/battle.md#end-of-turn-effects).

**Countdown status**: Status 0x4000 of row 0, which in the E.S. battle takes 80 percent of the maximum HP when its count reaches 1. See [E.S. battles: The countdown status](game/es-battle.md#the-countdown-status).

**Counted table**: the `.txd` layout of `menutext.txd`, a count followed by offsets. See [Text and fonts: Counted table](formats/text-and-fonts.md#counted-table).

**Counter**: a rolled return attack of the target after a hit. See [Battle rules and flow: Reactions](game/battle.md#reactions). See also [E.S. battle commands: Evasions and counters](game/es-battle-commands.md#evasions-and-counters).

**Counter box**: The E.S. box that shows the number of remaining enemies in red digits. See [Battle HUD: The E.S. boxes](game/battle-hud.md#the-es-boxes).

**Counter line**: The HUD line with the stock of characters, the progress and the quota. See [HaKox: The counter line](game/minigames/hakox.md#the-counter-line).

**credit.bin**: The file mnu\credit.bin, a pack of JPEG pictures that logoShowSlides decodes and shows. See [Boot, logos and title screen: The credit pictures](game/title-and-boot.md#4-the-credit-pictures).

**CRI tags**: the text tag list of pack 3 (`CRITAGS` ... `CRITAGE`) with the encoder settings of the video. See [Movies, images and icons: 2.4 The CRI tag pack](formats/movies-images-and-icons.md#24-the-cri-tag-pack).

**Critical hit**: a hit that deals double damage, decided by calcCritRoll from the critical rates and bonuses. See [Battle rules and flow: Critical hits](game/battle.md#critical-hits).

**CROSS FADE**: Filter 10, which captures the old picture once and fades it out over the new one. See [Screen effects: CROSS FADE (10)](libraries/screen-effects.md#cross-fade-10).

**Crossing mode**: The value scCrossingEffectMode that decides which splash an E.S. battle spawns when a foot crosses the water level. See [sef: Crossing the water surface in E.S. battles](libraries/sef.md#crossing-the-water-surface-in-es-battles).

**Crush**: A character that still collides with the board after a push is crushed and lost. See [HaKox engine: Gimmicks as floor and wall](game/minigames/hakox-engine.md#gimmicks-as-floor-and-wall).

**Cue format (mono)**: the second caption format, magic `mono`, with positioned text cues and picture cues with fades, used only by `mov\us\s020000.txt`. See [Movies, images and icons: 3.7 The cue format](formats/movies-images-and-icons.md#37-the-cue-format).

**Cue list**: `gSoundCueStorage` in `src/main/soundCue.c`: a listener and 64 records that move volumes and pans of field sounds once per frame. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Cue record**: One of the 64 records of the cue list. Its kind decides whether it tracks a sound, fades a volume or pan, places a point or line source, plays an area ambient or keeps an ADX track. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Cue snapshot**: The copy of the cue list taken before a battle or menu and restored after it, so ambient loops and ADX tracks return. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Cue table**: Table T3 of a bank, the one the game reads, with entries of items, one sound number per item. See [Sound files: The cue table](formats/sound.md#the-cue-table).

**CULL chunk**: a chunk of 22 maps at +0x100 with no known reader. See [Models and textures: The CULL chunk](formats/models-and-textures.md#the-cull-chunk).

**Culling map**: `gCullingVolumeTable`, the up to ten culling volumes of the current stage, loaded from entry 0 of the stage scene data. See [xgl: The culling map](libraries/xgl.md#the-culling-map).

**Culling volume**: A rectangle in space of `0x160` bytes that hides models whose bounding sphere lies completely behind it as seen from the camera. See [xgl: Culling](libraries/xgl.md#culling).

**Current matrix**: A matrix kept in VU0 registers so that many points can be transformed without reloading it. See [The model library: The current matrix primitives](libraries/pxy.md#the-current-matrix-primitives).

**Current matrix (vu0)**: The matrix held in `vf26` to `vf29` between calls of the `vu0` functions. See [Math and vectors: The vu0 current matrix](libraries/math.md#the-vu0-current-matrix).

**Current matrix (xglCur)**: The matrix held in `vf27` to `vf30` by the `xglCur` and `_Cur` functions, used by joint animation and projection. See [Math and vectors: The xglCur current matrix](libraries/math.md#the-xglcur-current-matrix).

**Cursor memory**: The option at byte 0x46 that decides whether menus and battle command cursors return to their last position. See [Save data: Cursor memory](architecture/save-data.md#cursor-memory).

**Cursor memory option**: Byte 0x46 of the option block of the save image, 0 meaning on, which decides whether the remembered menu position is used. See [E.S. battles: Command memory](game/es-battle.md#command-memory).

**Curve kind**: The number from 0 to 8 that selects the progress curve of a blend or a timed channel: linear, a quick-slow-quick curve, a smooth curve, a fast-start curve, a slow-start curve, a cut, a cross fade or the smooth curve with a blur. See [Cameras: Curves](game/cameras.md#curves).

**Cut**: A shot change of an event, listed by frame in the event header. At a cut all event effects are released and the dynamics timeout of linked actors is set to 30. See [Cutscenes: Cuts](scripting/cutscenes.md#cuts). See also [Text and fonts: Script syntax](formats/text-and-fonts.md#script-syntax).

**CUT IN**: Filter 41, the battle dissolve with a slanted sweeping edge and hexagonal bubbles. See [Screen effects: CUT IN (41)](libraries/screen-effects.md#cut-in-41).

**Cutscene type**: Word 3 of a scene record (0 grey, 1 blue, 2 gold) that colours the scene row. Type 2 scenes cannot be played in the swimsuit mode. See [The Data mode and the Database viewers: Scene records](game/database-viewer.md#scene-records).

**Cyclic stepper**: A value change that stops at a limit and wraps on the next step. See [The channel test program: The wrapping rule](game/test-menu.md#the-wrapping-rule).

**Cyclic value**: An integer held in a range that stops at an end for one step and then wraps to the other end. See [Math and vectors: Cyclic values](libraries/math.md#cyclic-values).

## D

**Damage marker**: A short coloured word that rises from a hit unit, one per channel, 8 frames apart. See [Battle HUD: The two marker tables](game/battle-hud.md#the-two-marker-tables).

**Damage number**: A number drawn over a unit by the plane slots, submitted through the forwarders of `src/main/submitWrappers.c`. See [Battle HUD: Damage numbers](game/battle-hud.md#damage-numbers).

**Damage number marks**: Up to three small words shown next to a damage number, chosen from the kind word of the hit. See [nj 2D layer: Submitting a number](libraries/nj.md#submitting-a-number).

**Damage numbers (plane slots)**: The numbers that rise over a fighter when it is hurt or healed, kept in 5 groups of 32 slots. See [nj 2D layer: Damage and heal numbers](libraries/nj.md#damage-and-heal-numbers).

**damageKind**: The native that reports the kind of the current attack, from 0 to 3 or -1. See [E.S. battle commands: The robo natives](game/es-battle-commands.md#the-robo-natives).

**Danger curve**: Four keys of a strategy row that turn the HP lost by an ally into a percent chance of using a healing item. See [E.S. battle commands: Allies](game/es-battle-commands.md#allies).

**Darkened message overlay**: A full-screen half-dark rectangle with message 343 or 344 in the middle, used by the pause of the movie player and of the event viewer. See [nj 2D layer: The darkened message overlay](libraries/nj.md#the-darkened-message-overlay).

**Data menu**: The four-row menu of the Data mode. A row unlocks when the progress value of the loaded save reaches the row's threshold. See [The Data mode and the Database viewers: The Data menu](game/database-viewer.md#the-data-menu).

**Data mode**: The program behind the Data option of the title screen. It loads a save and offers the Memory Code, the model viewer and the narrated summaries of Episode I and Episode II. See [The Data mode and the Database viewers: The Data mode](game/database-viewer.md#the-data-mode).

**Data mode state block**: The 0x420-byte block gJpegSceneState at 0x5FA500 that holds the state, the cursors, the progress value and the swimsuit flags of the Data mode. See [The Data mode and the Database viewers: The state block](game/database-viewer.md#the-state-block).

**Data piece**: One file `X3.nm` (m ≥ 1) of an archive group, exactly 1 GiB except the last of its group. Files may cross from one piece into the next. See [Scripts and archives: Groups and pieces](formats/scripts-and-archives.md#groups-and-pieces).

**Database**: The main menu screen (page 8) that lists categories of entries whose texts unlock as the story advances, each category with a completion percentage. See [The Database and the Segment File: The Database screen](game/database-and-segment-file.md#the-database-screen).

**Database context**: The 0x1DC4-byte block `gSeSoundContext` at 0x5F0730 with bank records, placements, cursor words and the mode. See [The Database and the Segment File: The context block](game/database-and-segment-file.md#the-context-block).

**Database data file**: The packed file 0x09000007 (first list) or 0x09000008 (second list) loaded into a 0x80000-byte pool block. See [The Database and the Segment File: The Database data](game/database-and-segment-file.md#the-database-data).

**Database entry list**: The screen that lists the unlocked entries of one Database category, fifteen at a time, with their short texts and the percentages. See [The Data mode and the Database viewers: The Database entry list](game/database-viewer.md#the-database-entry-list).

**Database entry viewer**: The screen that shows one Database entry with its name, number, long text, picture and links. See [The Data mode and the Database viewers: The Database entry viewer](game/database-viewer.md#the-database-entry-viewer).

**Database mode**: Word +0x1DBC of the Database context, chosen on the top choice, that selects the data file and the category list layout. See [The Database and the Segment File: The top choice](game/database-and-segment-file.md#the-top-choice).

**database module**: Script native module with `setFlag` (advance an entry by one tier) and `getComplete` (0, 1 or 2). See [The Database and the Segment File: database.setFlag](game/database-and-segment-file.md#databasesetflag).

**Database notice**: The centred box shown once when the Database reaches 100%, driven by bit 0x01 of byte 0. See [The Database and the Segment File: Byte 0](game/database-and-segment-file.md#byte-0).

**Database picture**: The JPEG jpg\<language>\dtimg_NNNN.jpg of 211 by 134 pixels shown in the entry viewer, with fading upper and lower edges. See [The Data mode and the Database viewers: The picture](game/database-viewer.md#the-picture).

**Database picture (dtimg)**: a 211 by 134 JPEG `jpg\us\dtimg_NNNN.jpg` of a Database entry. See [Movies, images and icons: 4.6 How each family is used](formats/movies-images-and-icons.md#46-how-each-family-is-used).

**Database text table**: The packed file 0x09000006 with titles, key guide texts and notice texts, read with `seGetChannelHandle`. See [The Database and the Segment File: The text table](game/database-and-segment-file.md#the-text-table).

**DBF record**: A 208-byte Database entry record starting with the magic `DBF`, holding the entry number, texts and the three thresholds. See [The Database and the Segment File: Banks and DBF records](game/database-and-segment-file.md#banks-and-dbf-records).

**Dead list**: The list of units removed after their defeat in the last action, from which reserves take their places. See [E.S. battles: Retiring a fallen unit](game/es-battle.md#retiring-a-fallen-unit).

**Debris burst**: The pieces that sefSpawnBurst scatters over the volume of a map actor that breaks, one group per piece. See [sef: Debris bursts](libraries/sef.md#debris-bursts).

**Debug file stub**: The functions `xglDebFileSize`, `xglDebFileRead` and `xglDebFileWrite`, which print a warning, stop at a debug break and return -1. See [Files and resources: Debug file stubs and timer helpers](architecture/files-and-resources.md#debug-file-stubs-and-timer-helpers).

**Debug print**: The native `deb.put`, called 225,065 times, which takes a label string and up to seven values. See [Scripts and archives: Imports against the tables](formats/scripts-and-archives.md#imports-against-the-tables).

**Debug print gate**: The font flag test that keeps the debug text of the program from being drawn. See [The channel test program: The debug print gate](game/test-menu.md#the-debug-print-gate).

**Debug stage menu**: The menu of `debugStageMenuStep` with the rows Map, No., MDL and MCLOAD, compiled on Jul 12 2006. See [Events: Debug access](scripting/events.md#debug-access).

**Debug text prefix**: A text whose address `xglFontDebugPrefixSet` stores and that `xglFontDebugPrintf` includes before every debug line. The default from `xglFontDebugPrefixReset` gives a black shadow, background 3 and grey c0c0c0. See [Debug tools: Debug text prefixes](game/debug-tools.md#debug-text-prefixes).

**Debug viewer**: Six pages of Japanese debug texts (cast, gimmick, sprite, 2D sprite, window) with no reader, and seven empty functions that once drew debug lines. See [HaKox engine: Leftovers of a debug viewer](game/minigames/hakox-engine.md#leftovers-of-a-debug-viewer).

**debugCameraUpdate**: The pad override of the battle debug camera. It runs only when the armed trigger request is set. See [Debug tools: The battle debug camera](game/debug-tools.md#14-the-battle-debug-camera).

**debugMenuLoop**: The debug menu with nine pages. L1 and R1 change the page and L2 held with L3 pressed leaves. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**debugTestMenuMain**: The developer launcher with sixteen labelled actions. No function of the source calls it. See [Debug tools: The developer launcher](game/debug-tools.md#4-the-developer-launcher).

**Decode phase**: The byte at +0x418 of the Data mode state block that moves the event screen from normal input (1) to the disc request (2) and the replay start (3). See [The Data mode and the Database viewers: The disc check](game/database-viewer.md#the-disc-check).

**Decoder**: The item of category 8 with id 5 to 19 that opens a door. Owning it sets the second condition bit of the door. See [The Database and the Segment File: Door state](game/database-and-segment-file.md#door-state).

**Default behaviour (40)**: `streamRequestStep`, written by the spawners, which walks to random mesh points and to the player in turn. See [Field enemies and NPCs: The default behaviour (40)](game/field-enemies.md#the-default-behaviour-40).

**Default light set**: The standard lighting of the engine: a 0.8 key light, two 0.5 fill lights and 0.25 ambient, computed once and cached. See [xgl: The default lights](libraries/xgl.md#the-default-lights).

**Defeat bit**: the save bit of an encounter code set after a battle won, which keeps the enemy away unless its respawn flags allow it. See [Map units: Field enemies](game/map-units.md#field-enemies-selector-0x8).

**Defeat sequence**: The per-frame callback that plays the end of a unit at 0 HP, for a party E.S., an enemy or a special death. See [E.S. battles: Defeat sequences](game/es-battle.md#defeat-sequences).

**Defeated-encounter flags**: The bits of `gSaveWordTable` set when a battle is won, in two halves for normal and temporary places. See [Events: Battles started from the field](scripting/events.md#battles-started-from-the-field).

**Defend**: the panel command that sets flag 0x2000 on the unit until its next turn, making every hit on it a guard. See [Battle rules and flow: Starting a command](game/battle.md#starting-a-command).

**Deferred call queue**: The seven-entry queue of drawing callbacks (gDeferredCallQueue) run in one scratch packet after each window. See [UI windows: The deferred call queue](libraries/ui-windows.md#the-deferred-call-queue).

**Deflection**: The stick deflection of the frame (`inputMagnitude`), 0 to 1. Below 0.5 the character walks, from 0.5 it runs. See [Field: Movement from the pad](game/field.md#movement-from-the-pad).

**Delay gauge**: `BattleActor.gauge`, 1 at the start of a turn plus the delay of every queued command, 0 to 100. It orders the next round. See [E.S. battles: The delay gauge](game/es-battle.md#the-delay-gauge).

**Delta-coded name**: The name compression of the archive directories, where a count byte says how many characters of the previous name are overwritten and where. See [Files and resources: The record format](architecture/files-and-resources.md#the-record-format).

**Demo input**: Script-supplied buttons that replace the player's pad while a stage script runs. Black bands slide in at the top and bottom of the screen meanwhile. See [HaKox engine: Commands](game/minigames/hakox-engine.md#commands).

**Depth bucket**: one of the 40 ordered chains into which the sprites of a record with flag 0x800000 are sorted. See [sv: Depth sorting of sprites](libraries/sv.md#depth-sorting-of-sprites).

**Depth index**: The global `gFontColorIndex`, the Z value of every 2D primitive. See [Fonts and text drawing: Depth index and colour state](libraries/fonts-and-text.md#depth-index-and-colour-state).

**Depth order**: the scene pass order that draws all visible records far to near across image lists. See [sv: The scene pass](libraries/sv.md#the-scene-pass).

**Depth row**: A Z row whose value is shifted left by 8 bits to form argument 0. See [The channel test program: Conventions of the argument block](game/test-menu.md#conventions-of-the-argument-block).

**Destination alpha mask**: Alpha values written into the picture with FBA or a fill so that a later blend or test limits an effect to part of the screen. See [Screen effects: Rectangle fills](libraries/screen-effects.md#rectangle-fills).

**Detail view**: The Segment File view of one complete door with its long text, its large picture and a counter, paged with L1 and R1. See [The Database and the Segment File: The detail view](game/database-and-segment-file.md#the-detail-view).

**Detour point**: The point found by the sidestep search and accepted by the room check, which the walker heads for before it returns to its path. See [Field navigation and NPC behaviours: The sidestep search](game/field-movement.md#the-sidestep-search).

**devchk.txd**: Language file mnu\xx\devchk.txd with the seven texts of the memory card check. See [Boot, logos and title screen: The text table](game/title-and-boot.md#the-text-table-of-the-device-check).

**device_check_sync**: Frame helper of the card check. It runs xglMcMain, the frame and the font state string and returns the state of both card ports. See [Boot, logos and title screen: The frame of the device check](game/title-and-boot.md#the-frame-of-the-device-check).

**Dialogue band**: The full-width blended box that frames the dialogue and event windows, with slide, swing and unfold animations. See [UI windows: Drawing a screen window](libraries/ui-windows.md#drawing-a-screen-window).

**Dialogue tag**: an angle-bracket tag of the dialogue window, `<f>`, `<wN>`, `<lN>`, `<sN>`, `<k...>` or a button. See [Text and fonts: Tags](formats/text-and-fonts.md#tags).

**Dialogue window**: The three-row window of talk.Msg, drawn as a band across the whole screen width with the speaker name on a plate. See [UI windows: Kinds of message window](libraries/ui-windows.md#kinds-of-message-window).

**Digit cell**: A 13 by 17 pixel atlas picture of one digit. See [Fonts and text drawing: Digits](libraries/fonts-and-text.md#digits).

**Dimming overlay**: Fade block B of the main program, a full-screen packet with alpha up to 70 behind the menus. See [HaKox: Fades and overlays](game/minigames/hakox.md#fades-and-overlays).

**Direct entry**: A ready GS list handed to the model library with nmlModelDirectSendFull and played at a point given by its key. See [Rendering pipeline: Direct entries](architecture/rendering.md#direct-entries).

**Direct entry group**: The play point of a direct entry, 0 to 5, taken from the key as (key % 12) >> 1. See [Rendering pipeline: Direct entries](architecture/rendering.md#direct-entries).

**Direct pay out**: Option value 4 of the result screen. It pays everything without showing a frame. See [Party and growth: Starting the screen](game/party-and-growth.md#starting-the-screen).

**Direct queue**: A list of A+D pairs built in the attribute area of the current packet and sent by reference, through VU1, or as a deferred direct entry. See [Rendering pipeline: The direct queue](architecture/rendering.md#the-direct-queue). See also [The model library: The GS register queue](libraries/pxy.md#the-gs-register-queue). See also [Fonts and text drawing: The direct queue primitives](libraries/fonts-and-text.md#the-direct-queue-primitives).

**Direct send**: A queued GS register packet with a group number, sent before or after the batches of a camera. See [The model library: Direct sends](libraries/pxy.md#direct-sends).

**Direct transfer**: A DMA transfer started by `xglDmaDirectNormal` or `xglDmaDirectSrcChain` on VIF0, VIF1 or GIF, with scratchpad addresses converted for the DMA controller. See [xgl: Direct transfers](libraries/xgl.md#direct-transfers).

**DIRECTHL**: The VIFcode that passes data to the GIF on PATH2 after PATH3 is idle, used by most 2D blocks of the packet. See [Rendering pipeline: The scratchpad batch](architecture/rendering.md#the-scratchpad-batch).

**Direction slot**: One of 36 matrices that a record claims for the position kinds 59 to 65. See [Effect drawing: The request key block](libraries/sef-drawing.md#the-request-key-block).

**Direction words**: `directionHeld` and its edges, the buttons with the left stick added as the d-pad. See [xgl: The button words](libraries/xgl.md#the-button-words).

**Directional wind**: One of four wind sources of `tiWindDirTable` that pushes along a direction, globally or within a radius. See [Animation: Wind sources](libraries/animation.md#wind-sources).

**Directory cache**: `xglCdDirectoryCache`, a small table of directory hashes and offsets that lets a lookup skip the directory walk. Each slot effectively remembers the last directory it searched. See [Files and resources: Finding a file](architecture/files-and-resources.md#finding-a-file).

**Directory file**: The file `X3.n0` that starts a group. Byte 0 is its number of sectors, then come the records and a zero end byte. See [Scripts and archives: The directory file](formats/scripts-and-archives.md#the-directory-file).

**Directory hash**: The hash of a directory path used by the cache, seeded with `0x6F6E6558` (the bytes of "Xeno") and stepped as hash times 8321 plus the character. See [Files and resources: Finding a file](architecture/files-and-resources.md#finding-a-file). See also [Scripts and archives: Lookup](formats/scripts-and-archives.md#lookup).

**Directory record**: A record of an archive directory with flag bit `0x80` that opens a directory, after climbing a given number of levels. See [Files and resources: The record format](architecture/files-and-resources.md#the-record-format). See also [Scripts and archives: The directory file](formats/scripts-and-archives.md#the-directory-file).

**Disc change screen**: The screen of `movieDiscChangeScreen` that waits for disc 1 or 2, using `mnu\diskchg.bin`. See [Events: The disc change](scripting/events.md#the-disc-change).

**Disc check**: `xglCdDiskCheck`, which identifies disc 1 or disc 2 by the presence of `x3.10` or `x3.20` and accepts only discs whose `SYSTEM.CNF` names an `SLUS` executable. See [Files and resources: Disc identification and disc change](architecture/files-and-resources.md#disc-identification-and-disc-change). See also [The Data mode and the Database viewers: The disc check](game/database-viewer.md#the-disc-check).

**Disc digit**: the digit the movie text reader puts in place of every digit 0 to 7 of `discchg.txd`. See [Text and fonts: Self-sized table](formats/text-and-fonts.md#self-sized-table).

**diskchg.bin**: File mnu\diskchg.bin with the picture and the sounds of the disc change screen. See [Boot, logos and title screen: The disc change screen](game/title-and-boot.md#8-the-disc-change-screen).

**Dispatcher**: The model entry of a model program, which reads the header of each batch with XTOP and runs the setup, vertex or flush work for it. See [The model library: Batches of a part](libraries/pxy.md#batches-of-a-part).

**Display environment**: xglRenderDispEnvBlock, the PMODE, DISPFB and DISPLAY values of the two read circuits, sent every frame. See [Rendering pipeline: The display environment](architecture/rendering.md#the-display-environment).

**Display mode**: The byte at 0xCE0 of a panel. For a party panel it switches between gauges and the status line, for the target panel it is the information level 0 to 3. See [Battle HUD: What it shows](game/battle-hud.md#what-it-shows).

**Display model table**: `gRgDispModelTable`, the 255 records of `0x230` bytes that hold every map unit of Episode III. It corresponds to `uwamonoRecords` of Episode II. See [From Episode II to Episode III: Map units](architecture/from-episode-ii.md#map-units).

**Distance factor**: The float of a model key table row that scales the start distance of the viewer camera. See [The Data mode and the Database viewers: The model key table](game/database-viewer.md#the-model-key-table).

**DOF and SCR BLUR**: Filters 21 and 33, depth-of-field blurs that limit a blurred copy by a depth test or a depth mask. See [Screen effects: DOF (21)](libraries/screen-effects.md#dof-21).

**Dollar command**: an inline font command of the form `$name...,`, such as `$col404080,`. See [Text and fonts: Inline commands in the data](formats/text-and-fonts.md#inline-commands-in-the-data).

**Done flag**: the half word `+0x0E` of a section header, set by a handler when its work is finished, which the behaviours wait for. See [Field enemies and NPCs: The ten sections of a slot](game/field-enemies.md#the-ten-sections-of-a-slot).

**Door leaf**: a door unit (kind 0x100) that moves one named part of the map model, alone or paired with a second leaf. See [Map units: Doors](game/map-units.md#doors-kind-0x100).

**Door table**: The packed file 0x09000009 with twelve words per door and the Segment File texts. See [The Database and the Segment File: Data on the disc](game/database-and-segment-file.md#data-on-the-disc).

**Dormant unit**: a unit with flag 8, neither drawn nor updated until a script or a game event sets the wake flag 0x40. See [Map units: Updating one unit](game/map-units.md#updating-one-unit).

**Double buffer**: The two input buffers that VIF1 alternates on every MSCAL and MSCNT after the BASE and OFFSET codes, so one batch is unpacked while the other is drawn. See [The model library: The double buffer](libraries/pxy.md#the-double-buffer).

**Draw buffer**: The 512 x 448 32-bit page the GS draws a frame into, page 0xE0 in the scaled mode. See [Rendering pipeline: Video memory](architecture/rendering.md#video-memory).

**Draw entry**: One part of one model queued for drawing. There are 6656, the first 4096 for opaque parts and the rest for translucent parts. See [The model library: Draw entries](libraries/pxy.md#draw-entries).

**Draw environment**: The 15 A+D registers of gXglRenderDrawPacket (frame, depth, offset, scissor, test and others) sent with sceGsPutDrawEnv before every packet. See [Rendering pipeline: The draw environment](architecture/rendering.md#the-draw-environment).

**Draw environment record**: The structure gDrawArea that describes one textured rectangle copy between two pages with a blend. See [Screen effects: The draw environment record](libraries/screen-effects.md#the-draw-environment-record).

**Draw flags**: Frame-wide options of the model library (drawFlags), set again every frame by the scene code. See [The model library: Frame options](libraries/pxy.md#frame-options).

**Draw list**: the area of the packet buffer where the sv layer collects sprite records before it sends them to VU1. See [sv: The draw list](libraries/sv.md#the-draw-list).

**Draw mode**: the number from 1 to 14 that selects the record format and the VU1 program of a run. See [sv: Draw modes](libraries/sv.md#draw-modes).

**Draw pass**: One of the passes of a camera flush: water reflection, early, main and glow. Each has its own draw mode and target frame. See [The model library: One camera](libraries/pxy.md#one-camera). See also [sv: The passes of a frame](libraries/sv.md#the-passes-of-a-frame).

**Draw passes (sef)**: The four callbacks that sefInstallDrawCallbacks puts into the render state block plus the record pass that xglRenderMove calls. See [Effect drawing: The draw passes](libraries/sef-drawing.md#the-draw-passes).

**Draw state packet**: the 16 quadwords with two matrices, a corner table and the CLAMP, ZBUF and ALPHA writes that VU1 receives before the records of a line. See [sv: The draw state packet](libraries/sv.md#the-draw-state-packet).

**Draw tallies**: The 45 counters of sefEffectTallies with the number of points per image list, used to size and select the draw passes. See [Effect drawing: Draw tallies](libraries/sef-drawing.md#draw-tallies).

**_draw3D**: the variable that tells the shared draw functions which pass is running (0 sprites, 1 screen sprites, 2 models). See [sv: The passes of a frame](libraries/sv.md#the-passes-of-a-frame).

**DrawBack**: Blends the saved previous page over the screen with a given strength. See [Boot, logos and title screen: Drawing a decoded picture](game/title-and-boot.md#11-drawing-a-decoded-picture).

**drawFlags**: The draw switch word at +0x090: hidden, lit, fog, fades, clip planes and switches passed to the model library. See [Actors: Draw flags](libraries/actors.md#draw-flags).

**DrawImage**: Sends a raw 512 by 448 picture to the GS in two halves. See [Boot, logos and title screen: Drawing a decoded picture](game/title-and-boot.md#11-drawing-a-decoded-picture).

**Drift vector**: The vector stored in front of the image records of a line that is added to each point every frame. See [Effect drawing: The line record](libraries/sef-drawing.md#the-line-record).

**Drop circle**: Ground shadow kind 6: a ring volume from 0.2 above to 0.5 below the ground drawn in back and front passes that use the frame buffer alpha. See [Actors: Ground shadows](libraries/actors.md#drop-circle).

**Drop flag**: The line script option that makes gravity move points down directly instead of through their velocity. See [Effect drawing: Motion](libraries/sef-drawing.md#motion).

**DTPK bank**: a sound driver bank starting with ps2_DTPK, the dat section of a battle stage. See [Maps and field data: The sound bank section](formats/maps-and-field-data.md#the-sound-bank-section). See also [Sound files: DTPK banks](formats/sound.md#dtpk-banks).

**dummy.bin**: The space reserve file of a save folder, written with 0x42400 bytes minus the icon sizes. See [Save data: Creating a save folder](architecture/save-data.md#creating-a-save-folder).

**DVP overlay table**: The `.DVP.ovlytab` table of the executable that records the VU address of every MPG run. The game never reads it. See [The model library: Where the programs are stored](libraries/pxy.md#where-the-programs-are-stored).

**Dynamics node**: A bone whose tip is simulated by the physics step instead of animated, used for hair, cloth and other loose parts. See [Animation: What a dynamics node is](libraries/animation.md#what-a-dynamics-node-is).

**Dynamics push**: The step of the update that moves the rest positions of the dynamics nodes against the actor movement (0.15 of the step, 0.3 of the turn) so soft parts lag behind. See [Actors: The dynamics push](libraries/actors.md#the-dynamics-push).

**Dynamics weight**: The mix of a dynamics node between physics (0) and animation (1 or more), read from the motion each frame. See [Animation: Turning the parent](libraries/animation.md#turning-the-parent).

## E

**E bit**: The end flag of a VU instruction pair. Every entry point of the game's VU1 programs starts with it, so an MSCAL only parks the program at that entry until the next MSCNT. See [The model library: Entry points](libraries/pxy.md#entry-points).

**E.S. battle**: The battle mode in which the party fights inside its E.S. It is a separate program in OV02 (the `robo` files) with its own start-up, loop, flow states and turn order. See [E.S. battles](game/es-battle.md). See also [From Episode II to Episode III: The E.S. battle](architecture/from-episode-ii.md#the-es-battle).

**E.S. battle program**: Model program 4, switched on only by the E.S. battle loop in `src/ov02/robo_battle.c`. See [The model library: The E.S. battle program](libraries/pxy.md#the-es-battle-program).

**E.S. choice panel (NjSelectEntry)**: A panel where the player picks one of four settings for each of the first two E.S., likely their Anima level. See [nj 2D layer: The choice panel of the E.S.](libraries/nj.md#the-choice-panel-of-the-es).

**E.S. front end**: The HUD entry points of the E.S. battle and of the event viewer test, `sceneEnter` with the update `mainFrameUpdate` and the draw callback `sceneDispatchFrame`. See [Battle HUD: The E.S. front end](game/battle-hud.md#the-es-front-end).

**E3obj288.chr**: The 3D object of the title screen, drawn as an XenoActor with the motion obj288.xap. See [Boot, logos and title screen: The 3D object and the camera](game/title-and-boot.md#the-3d-object-and-the-camera).

**Ease mode**: High nibble of a key that selects the in-out, ease-in, ease-out or linear mapping of the time inside a segment. See [Math and vectors: Hermite key tracks](libraries/math.md#hermite-key-tracks). See also [Effect drawing: Ease curves](libraries/sef-drawing.md#ease-curves).

**Echo blur**: The glow pass that shrinks the work page, adds offset copies in passes and adds the result onto the screen. See [Screen effects: The echo blur](libraries/screen-effects.md#the-echo-blur).

**Echo pattern**: A number 0 to 5 that sets the directions of the echo copies and so the shape of the glow, set by gifStateSetTimings. See [Screen effects: The echo blur](libraries/screen-effects.md#the-echo-blur).

**Edge flags**: Bits 32 to 35 of the record flags that draw one-pixel lines along the edges of a shrinking copy. See [Screen effects: The draw environment record](libraries/screen-effects.md#the-draw-environment-record).

**Editor menu**: The menu of the board editor with test play, loading, saving, the title, the password and help. See [HaKox: The editor menus](game/minigames/hakox.md#10-the-editor-menus).

**ee effect**: An event effect (kind 2) that a cutscene plays. See [sef: Kinds and prefixes](libraries/sef.md#kinds-and-prefixes).

**ef file**: A map effect file (kind 3, extension .esp) that holds several effect lists. Its key has a four-digit number and no sub number. See [sef: Kinds and prefixes](libraries/sef.md#kinds-and-prefixes).

**effcam**: The native owner with 7 natives that drive the timed channels from scripts. See [Cameras: The effcam natives](game/cameras.md#the-effcam-natives).

**Effect**: The text decoration mode 0 to 4 (plain, shadow, outline, bold). See [Fonts and text drawing: Drawing one glyph](libraries/fonts-and-text.md#drawing-one-glyph).

**Effect buffer**: gEffectBuffer, 40 saved records that sefBufferOwnedEffects keeps over a battle and sefReplayBufferedEffects plays again. See [sef: Keeping effects across a battle](libraries/sef.md#keeping-effects-across-a-battle).

**Effect generator**: The linear congruential generator of sefRandSeed with multiplier 0xF82D and increment 0x303B. See [Effect drawing: Noise and random numbers](libraries/sef-drawing.md#noise-and-random-numbers).

**Effect group**: One of the 64 records of 0x90 bytes in the event descriptor that hold the animated values and up to 16 effect handles of one effect record. See [Cutscenes: Effect records and groups](scripting/cutscenes.md#effect-records-and-groups). See also [sef: Groups](libraries/sef.md#groups). See also [Effect drawing: The lighter effect groups](libraries/sef-drawing.md#the-lighter-effect-groups).

**Effect group id**: a category shifted left by 12 bits with an event in the low 12 bits, the key of a visual effect request. See [Battle engine: Effects of units](game/battle-engine.md#effects-of-units).

**Effect handle**: The address of an effect record or group. Word 0 is 0 for a record and 1 for a group. See [sef: Records and groups](libraries/sef.md#records-and-groups).

**Effect key**: The value `(group << 12) | part | 0x20000000` under which an event effect file such as `ee200_000` is registered and spawned. See [Cutscenes: Effect files](scripting/cutscenes.md#effect-files). See also [sef: Layout of a key](libraries/sef.md#layout-of-a-key).

**Effect kind**: The two bits 28 and 29 of an effect key. Kinds 0 to 3 select the file prefixes pe, ce, ee and ef. See [sef: Kinds and prefixes](libraries/sef.md#kinds-and-prefixes).

**Effect light block**: the light set handed to an effect model, whose ambient colours carry the colour of the point. See [sv: How light reaches an effect model](libraries/sv.md#how-light-reaches-an-effect-model).

**Effect model**: a model stored in an effect file and drawn by the model library for a point of part kind 6. See [sv: Models drawn by effects](libraries/sv.md#models-drawn-by-effects).

**Effect pack (.esp)**: chain of shared images, CLUTs and models plus one kind 10 nested .esd per script.

**Effect package**: One of the two effect files default.esp and cfdef.esp that stay in memory and are registered as image list 0 for battle and field scenes. See [sef: The effect packages](libraries/sef.md#the-effect-packages).

**Effect pause bit**: Bit 4 of a slot's control word, set for all slots while the START menu is open, which stops fades and transitions. See [Screen effects: Requesting a filter](libraries/screen-effects.md#requesting-a-filter).

**Effect pool**: The eight records of 0xE40 bytes at `gEffectPool` that hold the target reticles. See [Battle HUD: The effect pool](game/battle-hud.md#the-effect-pool).

**Effect program**: The VU1 program loaded by `svDrawSendStaticRef` that draws the sv draw list, the sdv ribbons and the sef line effects. See [The model library: The effect program](libraries/pxy.md#the-effect-program).

**Effect record**: A full running effect of 0x150 bytes with transform, actors, sdv sequences and up to 32 slots. There are 40. See [sef: Effect records](libraries/sef.md#effect-records).

**Effect reference count**: The 10-slot table of `src/ov02/robo_res.c` that loads and releases the effect resources of the units. See [E.S. battles: Effect resources](game/es-battle.md#effect-resources).

**Effect return level**: The level at which the reverb of the SPU2 comes back into the mix, set by `soundMasterVolumeSet` and stepped every frame. See [Audio: Volume ramps, the volume curve and the effect return level](architecture/audio.md#15-volume-ramps-the-volume-curve-and-the-effect-return-level).

**Effect script**: The block of tables inside an effect file that describes one effect. It is an image list item of resource kind 5 whose name starts with the stem. See [sef: Effect scripts (sc)](libraries/sef.md#effect-scripts-sc).

**Effect slot**: A timed script of an effect record that starts lines at given frames. 250 slots of 0x6C bytes exist, each with up to 32 line handles. See [Effect drawing: The object pools](libraries/sef-drawing.md#the-object-pools).

**Effect table header**: The entries around the start of an effect table that give the addresses of the six sequences. See [sdv: the effect table header](libraries/sdv.md#the-effect-table-header).

**Effect time scale**: The byte at +0x6B of an effect slot that sets the time scale of the studio camera and slows every effect down. See [Effect drawing: Time scale from slots](libraries/sef-drawing.md#time-scale-from-slots).

**Element list**: named participants of a cutscene with instance counts. Defines the actor numbers.

**Element record**: A record of a cluster with a fixed part (the identity of a camera, light, actor, effect or filter) and a variable part of keyed animated values. See [Cutscenes: Clusters](scripting/cutscenes.md#clusters).

**Element record tags**: `ECAM` camera, `ECHR` character pose, `ELGT` lights, `EEFF` effect, `EMAP` set placement, `ERGL` render globals, `EPEF` screen filters, `ECOL` collision helpers.

**Elevator**: One of eight records of the map flag table that move a bound map object to a target over a number of frames and carry the actors on it. Driven by the `elv` natives. See [Maps and collision: Map flags: elevators and moving floors](game/maps-and-collision.md#map-flags-elevators-and-moving-floors).

**Elevator box**: The rectangle of an elevator platform whose closed sides push stream-driven actors back while they ride. Sides are opened with `elvSetBox`. See [Maps and collision: The box](game/maps-and-collision.md#the-box).

**Elevator floor**: Triangles of the main mesh with kind code 0x200 + n. Their height comes from elevator n. See [Maps and collision: Riding](game/maps-and-collision.md#riding).

**ELGT element**: A light file of an event, tagged "ELGT", with blocks of animated curves for colour scale, ambient, directional, point, shadow, spot and fog lights. See [Actors: Loading the light bank](libraries/actors.md#loading-the-light-bank).

**Ellipse walk**: behaviour type 6, walking round a turned ellipse 0.1 radian per step. See [Field enemies and NPCs: Ellipse (type 6)](game/field-enemies.md#ellipse-type-6).

**Emission**: One burst of particles from an emitter (0x60 bytes, 900 in all). It holds a run of particle records. See [sef: Emitters, emissions and particle records](libraries/sef.md#emitters-emissions-and-particle-records).

**Emission interval**: The time in frames between two emissions of a line, from its seventh track. A line can emit several times in one frame. See [Effect drawing: When a line emits](libraries/sef-drawing.md#when-a-line-emits).

**Emission shape**: The volume in which a new point is placed, chosen by the header of the emission volume track (sphere, half sphere, box, circle, disc or along a direction). See [Effect drawing: Emission shapes](libraries/sef-drawing.md#emission-shapes).

**Emission volume**: The line track that gives the size of the emission shape around one of the two emission points. See [Effect drawing: Emission shapes](libraries/sef-drawing.md#emission-shapes).

**Emitter**: A running entry of a spec list in a group (0x70 bytes, 400 in all). It adds emissions with a period between a first and a last frame. See [sef: Emitters, emissions and particle records](libraries/sef.md#emitters-emissions-and-particle-records).

**Empty run**: The packing of consecutive empty cells in a password as code 0, 1 or 2 followed by the length. See [HaKox: The cell codes](game/minigames/hakox.md#the-cell-codes).

**Empty section**: A section whose size word is 0. It keeps an offset, and the loaders turn it into a null pointer. See [Scripts and archives: Section table](formats/scripts-and-archives.md#section-table).

**Empty shell**: a 76-byte field map whose three sections all have size 0 (19 maps). See [Maps and field data: Which maps the tables name](formats/maps-and-field-data.md#which-maps-the-tables-name).

**EN**: The energy of an E.S., kept in the EP fields of the stat block. It is refilled at the start of each turn of the unit and pays for its commands. See [E.S. battles: EN](game/es-battle.md#en).

**EN cost**: The price of a technique, its base cost times 100, 80 or 75 percent by the running Anima level, divided by 10. See [E.S. battles: EN](game/es-battle.md#en). See also [E.S. battle commands: Techniques and their cost](game/es-battle-commands.md#techniques-and-their-cost).

**EN gauge**: The vertical gauge of the E.S. battle that shows the EN left and the cost of the queued commands. See [nj 2D layer: The E.S. EN gauge and the HUD layer flags](libraries/nj.md#the-es-en-gauge-and-the-hud-layer-flags).

**Encounter code**: the number (101 to 1008) of a field enemy in the 193-row `gNativeMethodCodeTable`, which gives its cast id and respawn flags. See [Map units: Field enemies](game/map-units.md#field-enemies-selector-0x8).

**Encounter row**: The settings row that starts the screen-break transition. See [The channel test program: The settings page](game/test-menu.md#5-the-settings-page).

**End id**: The scene id whose end finishes a replay. valueSlotChangeRequest ends the session when the game leaves this scene in boot mode 2. See [The Data mode and the Database viewers: Starting a replay](game/database-viewer.md#starting-a-replay).

**Enemy contact**: `slotModelStateIsFour`, the test that the player touched an enemy record in state 4. See [Field: Contact with an enemy](game/field.md#contact-with-an-enemy).

**Enemy grouping**: A record with the counts and widths of the front row (z = -40) and back row (z = -60) of the enemies. See [E.S. battles: Enemy groupings](game/es-battle.md#enemy-groupings).

**enepc**: the script module of twelve natives that gives behaviours to field characters and moves, animates and talks to them. See [Field enemies and NPCs: The enepc natives](game/field-enemies.md#the-enepc-natives).

**Engine sound**: The looped effect 0x1014x003 of an E.S. whose level follows the stick. See [Field: The sounds of an E.S.](game/field.md#the-sounds-of-an-es).

**Entry**: A 32-byte item of section 9 for behaviour 34: a point, a motion, its frame count and a facing. See [Field navigation and NPC behaviours: Entries (34)](game/field-movement.md#entries-34).

**Entry flag byte**: The flag byte of one Database entry. Bit 0x01 is new, bits 0x02, 0x04 and 0x08 are tiers 1 to 3 and bit 0x10 marks an entry with an unused tier slot. See [The Database and the Segment File: Entry flag bytes](game/database-and-segment-file.md#entry-flag-bytes).

**Entry flags**: Flags that a slot script sends to the actor entry of the source or target, such as flag 1 for the hit. See [Effect drawing: Running a slot](libraries/sef-drawing.md#running-a-slot).

**Entry key**: The second number of a place change, which selects the map marker where the player appears, or 0xFFFF when an explicit position is used. See [Events: Starting the place script](scripting/events.md#starting-the-place-script).

**Entry link**: An entry number in a Database record that the entry viewer lists and can follow with CIRCLE. Each entry has up to ten per tier. See [The Data mode and the Database viewers: Links and history](game/database-viewer.md#links-and-history).

**Entry tier**: The highest unlocked stage of a Database entry (flag bits 0x02, 0x04, 0x08), which picks its short text, long text, picture and links. See [The Data mode and the Database viewers: What an entry shows](game/database-viewer.md#what-an-entry-shows).

**Entry viewer focus**: The byte that decides whether UP and DOWN scroll the text or move the link cursor. SQUARE switches it. See [The Data mode and the Database viewers: The text and the focus](game/database-viewer.md#the-text-and-the-focus).

**epf section**: "EPF " v1.1 table of attach points of a .chr/.wpn, 32-byte entries (id, bone matrix, offset, rotation).

**Episode II bonus**: Item 0x4D of category 2, given at a new game when Episode II clear data was accepted on the new game configuration. See [Save data: The Episode II bonus](architecture/save-data.md#the-episode-ii-bonus). See also [From Episode II to Episode III: The Episode II bonus](architecture/from-episode-ii.md#the-episode-ii-bonus).

**Episode script**: The `mnu/pse/*.txt` script of a narrated event with the directives `#MAXCUT`, `#MESFILE`, `#CUT`, `#ADX`, `#IMG_READ`, `#IMG_FRAME` and `#IMG_ANIM`. See [Cutscenes: The episode script](scripting/cutscenes.md#the-episode-script).

**Equipment descriptor**: A two byte record per item id with flags and a paired item. See [Party and growth: Which item goes where](game/party-and-growth.md#which-item-goes-where).

**Equipment page**: Page 4, where members change weapons, armour, accessories and E.S. parts. See [The main menu: The equipment page](game/main-menu.md#the-equipment-page).

**Equipment slot**: One of the ten slots 0 to 9 of a unit. See [Party and growth: Equipment](game/party-and-growth.md#equipment).

**Equipment slot row**: The box of one equipment slot with its icon, caption and the item worn. See [The main menu: Equipment slot rows](game/main-menu.md#equipment-slot-rows).

**Error jump**: A pending error with key 1 (division by zero) or 2 (argument count) that sbSlotJump handles before the next instruction. Unhandled, it is fatal. See [The SB virtual machine: Slots](scripting/sb-vm.md#slots).

**Escape**: Command 4. It selects camera mode 27 and the flow state state_player_escape of the E.S. battle. See [E.S. battle commands: The command ids](game/es-battle-commands.md#the-command-ids).

**Ether page**: Page 2, the list of ethers a character can cast outside battle. See [The main menu: The ether page](game/main-menu.md#the-ether-page).

**EUC-JP**: The two-byte encoding of game text, with ASCII mapped through `asciiEucTable`. See [Fonts and text drawing: Character encoding](libraries/fonts-and-text.md#character-encoding).

**Evade reaction**: a rolled dodge of a whole command, followed by a counter of the target. See [Battle rules and flow: Reactions](game/battle.md#reactions).

**Evasion**: The defender dodges a hit and may answer with a counter in state 3. See [E.S. battle commands: Evasions and counters](game/es-battle-commands.md#evasions-and-counters).

**Event**: A real-time cutscene, played from the file `evt\NAME.xev` with its resource pack `evt\NAME.xep` and an optional ADX track `snd/adx/evt\NAME.adx`. See [Cutscenes: Where events come from](scripting/cutscenes.md#where-events-come-from).

**Event block**: The memory block of an event, taken from the pool by `xenoActorEventAllocStreamPool`: captions and actor heap in the first 0x80000 bytes, the unpacked pack after them. See [Cutscenes: Memory for the event](scripting/cutscenes.md#memory-for-the-event).

**Event captions**: The spoken lines of an event, read from `evt/<lang>/NAME.txt` and drawn below the letterbox picture at y 0x13D. See [Cutscenes: Captions of events](scripting/cutscenes.md#captions-of-events).

**Event debug HUD**: The `eventViewerDebugHud` display of frame, cut, time and memory figures against 17.6875 MB. No function of the source calls it. See [Debug tools: The event viewer](game/debug-tools.md#8-the-event-viewer).

**Event descriptor (sXevDesc)**: The static block at 0x3E7300 (`gXglCdBlockStreamStorage`) that holds the header, the ring, the name buffers, the actors, the effect groups and the status words of the event being played. See [Cutscenes: The event descriptor](scripting/cutscenes.md#the-event-descriptor).

**Event file menu**: The developer menu `eventViewerFileMenu` that lists `evt\.flist` and plays any event, in pack, disc-file or host-file mode. See [Cutscenes: The event file menu](scripting/cutscenes.md#the-event-file-menu).

**Event header**: The first 0x1800 bytes of an `.xev` file: frame range, stream size, resource list, cut count and cut frames. See [Cutscenes: The header](scripting/cutscenes.md#the-header).

**Event HUD**: The developer status display `eventViewerDebugHud` with cut, frame, time, catch-up and memory lines. No code calls it. See [Cutscenes: The HUD](scripting/cutscenes.md#the-hud).

**Event kind**: The number 0 to 6 of a field event posted to the place script, such as 0 for talking to someone, 2 for a pickup and 3 for the end of a battle. See [Events: Events sent to scripts](scripting/events.md#events-sent-to-scripts).

**Event message**: A line of scripted dialogue shown by `EvtMsg` in one of two event windows, with a face picture and an optional voice. See [Events: Event messages](scripting/events.md#event-messages).

**Event pack**: A file `evt\sNNNNNN.xep` with a 16-byte Xc header and one 16-bit LZ stream, unpacked by a streaming reader when an event starts. See [Scripts and archives: Event packs (.xep)](formats/scripts-and-archives.md#event-packs-xep).

**Event picture**: A full-screen picture faded in by `EvtScr` and removed by `EvtEnd`. See [Events: Event pictures](scripting/events.md#event-pictures).

**Event player**: The code in `src/main/EventViewer.c` and `src/main/XenoActorEvent.c` that plays every real-time cutscene. Its entry is `eventViewerRunEvent`, reached through the script native `event`. See [Cutscenes: Running an event](scripting/cutscenes.md#running-an-event). See also [From Episode II to Episode III: Cutscenes](architecture/from-episode-ii.md#cutscenes).

**Event read ring**: Four 256 KiB buffers through which the blocks of a real-time event file are read in two steps, header sector first and whole block second. See [Files and resources: The event read ring](architecture/files-and-resources.md#the-event-read-ring).

**Event resource pack (`.xep`)**: lz16 `Xc` pack with one record per element: kind and four links (pxy, txy, XHR, EPF).

**Event scenery**: the 21 loose pxy/txy pairs of mdl\map\ev\. See [Maps and field data: Event scenery](formats/maps-and-field-data.md#event-scenery-mdlmapev).

**Event skip**: Leaving a place with TRIANGLE in the pause menu when a next place is stored. See [Events: The skip from the pause menu](scripting/events.md#the-skip-from-the-pause-menu). See also [Field: The pause menu](game/field.md#the-pause-menu).

**Event slot**: One of the seven words of `gSbNativeTableWords` that hold the script handler for an event kind, set by the native `message(kind, handler)`. See [Events: Events sent to scripts](scripting/events.md#events-sent-to-scripts).

**Event sound track**: The ADX file `snd/adx/<name>.adx` of a real-time event, started paused on slot 1 by `xenoActorPlayAdxSound` and released when the player plays. See [Audio: Events, movies and narrated scenes](architecture/audio.md#19-events-movies-and-narrated-scenes).

**Event stream (`XEV `)**: a cutscene file: header, element list, cut list, clusters.

**Event wind record**: A record of an event with up to eight wind entries (kind 51 directional, 52 point) read by `tiWindApplySetEntries`. See [Animation: Who sets the wind](libraries/animation.md#who-sets-the-wind).

**Event window**: One of the two text steps of talk.EvtMsg, at the top or the bottom of the screen, with a face picture and a voice. See [UI windows: Kinds of message window](libraries/ui-windows.md#kinds-of-message-window).

**eventViewerFileMenu**: The EVENT VIEWER row. It lists `evt\.flist` and starts the chosen event. See [Debug tools: The event viewer](game/debug-tools.md#8-the-event-viewer).

**eventViewerRunEvent**: The live player of a cut scene event. The script native for `event` and the lister call it. See [Debug tools: The event viewer](game/debug-tools.md#8-the-event-viewer).

**Evs_P**: The field object model of index 1 whose update starts the scene list. See [Shop: How the screens are reached](game/shop.md#how-the-screens-are-reached).

**Examine list**: the set of units in reach that the player may examine, talk to or strike, marked with flag 0x01000000. See [Map units: The examine list and the markers](game/map-units.md#the-examine-list-and-the-markers).

**Exit actions**: The bits of `gSeStartInProgress` that the menu leaves for `saveLoadMenuRun`: 0x1 refreshes the field party, 0x2 leaves the temporary scene. See [The main menu: After the menu closes](game/main-menu.md#after-the-menu-closes).

**Exit chord 0x08000100**: SELECT held and START pressed in one frame. Nearly every test scene ends on it. See [Debug tools: What can be reached](game/debug-tools.md#2-what-can-be-reached).

**Exit preload**: `sefStartCurrentEffect`, which reads the resource file of the place behind the nearest jump point in advance. See [Field: Jump points](game/field.md#jump-points).

**EXIT row**: The settings row whose value ends the test and releases its actors. See [The channel test program: Exit](game/test-menu.md#exit).

**Exit triangle**: A triangle of the collision mesh with kind code 0x100 + n. Stepping on it leaves the place through jump point n + 1. See [Field: Jump points](game/field.md#jump-points).

**Experience view**: Bit 0x80 of the control bits, which makes the character cards show experience instead of HP and EP. See [The main menu: Control bits](game/main-menu.md#control-bits).

**ExpRecord**: The 0x58 byte record with level, experience, skill points, applied growth and the learned sets. See [Party and growth: The experience record](game/party-and-growth.md#the-experience-record).

**extalk module**: The script native module that shows balloons over people in the field and waits for the player to talk to them. See [Events: The two native modules](scripting/events.md#the-two-native-modules).

**Extended motion**: The motion of a special attack, loaded from the special attack package into resource slot 5 of the model. See [E.S. battles: The special attack package](game/es-battle.md#the-special-attack-package).

**Extra motion set**: the second motion set of an actor at `+0x518`, installed by `enepc.ExMotion` and addressed by motion numbers from 50 up. See [Field enemies and NPCs: Motions](game/field-enemies.md#motions).

**Eye focus**: focusX and focusY, read from the focus joint of a hierarchy or set by hand, and passed to the model library with pxySetShadowOffset. See [Actors: Eye focus](libraries/actors.md#eye-focus).

## F

**Face channel**: State B of the motion package. It plays an entry of the face table in rsrc[9]. See [Actors: Motion channels and modes](libraries/actors.md#motion-channels-and-modes).

**Face cut-in**: a character face picture that pops in over the battle while the character speaks a line with a caption. See [Battle engine: Face cut-ins](game/battle-engine.md#face-cut-ins).

**Face joint (skip node, `TiHrcSkip`)**: a 0x70-byte joint with rotation limits, moved by face motions. 13 or 26 per face.

**Face motion**: A C3_*.fap file loaded for the 47 models listed in decodeIdList. Other models use a default face table. See [The Data mode and the Database viewers: The model key table](game/database-viewer.md#the-model-key-table).

**Face picture**: A `kao\NAME.xtx` picture shown beside an event message, held in a cache of nine rows of 0x19800 bytes from 0x00980000. See [Events: Face pictures](scripting/events.md#face-pictures). See also [UI windows: Face pictures](libraries/ui-windows.md#face-pictures).

**Face picture table**: gRoboKaoguraEntryTable, 22 face picture names of the E.S. pilots with a float each. See [E.S. battle commands: The picture table](game/es-battle-commands.md#the-picture-table).

**Face portrait**: a 160 by 160 picture of the `kao` directory shown with the dialogue. See [Models and textures: Face portraits](formats/models-and-textures.md#face-portraits).

**Face test**: The test of the geometry pass that removes triangles facing away from or towards the camera, switched on by the style level of the part. See [The model library: The geometry pass](libraries/pxy.md#the-geometry-pass).

**fade native owner**: The script owner "fade" with the methods Wipe, Cross, In, Out and Clear. See [Screen effects: Script natives](libraries/screen-effects.md#script-natives).

**fade natives**: The owner fade with Wipe, Cross, In, Out and Clear, which send full-screen fade commands. See [The SB virtual machine: The fade and filter natives](scripting/sb-vm.md#the-fade-and-filter-natives).

**Fade window**: The seven bytes at +0x65 of a text step that fade each newly revealed character in over three frames. See [UI windows: The reveal](libraries/ui-windows.md#the-reveal).

**Fading copy**: gifFadeFrameCallback, an afterimage of the previous picture that fades out by 3 steps per frame. See [Screen effects: The fading copy (gifFade.c)](libraries/screen-effects.md#the-fading-copy-giffadec).

**Fallback costume**: The second set of party models in `gGameOverFallbackValues` that a slot shows under the random roll flag or when an overlay function asks for it. See [Files and resources: Costumes](architecture/files-and-resources.md#costumes).

**Fallback entry**: The built-in camera entry of kind 3 used when the camera number has no entry: 10 units away at -25 degrees, aiming 1 unit above the player. See [Cameras: The fallback entry](game/cameras.md#the-fallback-entry).

**Far camera fade**: Draw flag 0x8000. The actor fades out beyond 25 times XenoActorFadeDistanceScale and is gone at twice that distance. See [Actors: Distance fades](libraries/actors.md#distance-fades).

**Field action**: SQUARE on the chosen target: a motion, an effect of the character, a voice and a countdown given to the target. See [Field: The field action](game/field.md#the-field-action).

**Field banks**: The banks of a place named by the `mapse` lines of its scene resource list. They are cached in IOP memory and installed when the place is entered. See [Audio: Field banks and the scene resource list](architecture/audio.md#10-field-banks-and-the-scene-resource-list).

**Field enemy (kind 4)**: a character whose display model has `modelKind` 4, which hears the player, reacts with surprise and chase and raises the warning. See [Field enemies and NPCs: Characters with a slot](game/field-enemies.md#characters-with-a-slot).

**Field frame**: The per-frame update of the field camera (`cameraUpdateMode`): probe, entry, smoothing, motion, waves, blend and focus. See [Cameras: The field frame](game/cameras.md#the-field-frame).

**Field mode**: The frame option 0x10 that the field, event and battle code set. It changes shadow and fade rules and selects VU1 program 3. See [The model library: Frame options](libraries/pxy.md#frame-options).

**Field object (interaction point)**: A map object created by the script native setNumber with the selector 0x8000. It reacts to the player standing in its range and pressing CIRCLE. See [Shop: The field object](game/shop.md#the-field-object).

**Field type**: The value of the native `mapFieldType`. Types 1 and 2 remove ground shadows and make every unit count as flying. See [E.S. battles: The battle map](game/es-battle.md#the-battle-map).

**Field-of-view scale**: A factor at VU1 0x339 that multiplies S, T and Q of every vertex to keep textures sharp when the camera's field of view is below 40 degrees. See [The model library: The geometry pass](libraries/pxy.md#the-geometry-pass).

**File key of a movie**: the string `%08x.%08x` (first sector, sectors) that `moviePlayerStartFile` gives the CRI library instead of a path. See [Movies, images and icons: 2.8 How the game plays a movie](formats/movies-images-and-icons.md#28-how-the-game-plays-a-movie).

**File record**: A record of an archive directory that names a file and gives its 24-bit sector offset, its stored size and, for a packed file, its unpacked size. See [Files and resources: The record format](architecture/files-and-resources.md#the-record-format). See also [Scripts and archives: The directory file](formats/scripts-and-archives.md#the-directory-file).

**File state**: The state of one of the 50 files in the save list: empty with room, valid, no room, damaged or not yet read. See [Save data: The file list](architecture/save-data.md#the-file-list).

**Filler text**: The 32-byte text `MONOLITHSOFT Xenosaga Episode.2` that fills the slack of the directory files and the last sector of every file, in phase with the group offset. See [Scripts and archives: File data, order and padding](formats/scripts-and-archives.md#file-data-order-and-padding).

**Filter**: One of 48 numbered full-screen effects of filter.c, named in the game's own list (BLUR, MONOTONE, CUT IN and others). See [Screen effects: Filter numbers and names](libraries/screen-effects.md#filter-numbers-and-names).

**filter native owner**: The script owner "filter" with the methods Monochrome, Negaposi, Correct, Gradation, GradFrame, Fog and Clear. See [Screen effects: Script natives](libraries/screen-effects.md#script-natives).

**filter natives**: The owner filter with seven screen filter natives such as Monochrome, Negaposi and Fog. See [The SB virtual machine: The fade and filter natives](scripting/sb-vm.md#the-fade-and-filter-natives).

**Filter program**: The VU1 program of the MONOTONE screen filter, which reads one byte of every pixel through a gray CLUT and tints the result. See [The model library: The filter program](libraries/pxy.md#the-filter-program).

**Filter slot**: A 0x54-byte record that names a filter and carries its parameters and running state. See [Screen effects: The slot record](libraries/screen-effects.md#the-slot-record).

**Filter switch**: A row of the settings page whose ON value makes the test request one screen filter every frame. See [The channel test program: Requesting the filters](game/test-menu.md#8-requesting-the-filters).

**Final packet callbacks**: The 21 function slots of `gRenderStateBlock` that the renderer calls when it closes a frame. Slot 9 belongs to the battle and slot 10 to the 2D screens. See [xgl: The completion list](libraries/xgl.md#the-completion-list). See also [Rendering pipeline: The final packet callbacks](architecture/rendering.md#the-final-packet-callbacks). See also [nj 2D layer: The layer at a glance](libraries/nj.md#the-layer-at-a-glance).

**Final-packet callback**: One of 21 function slots at +0x1C of the render state block that xglRenderFinalPacket calls at the end of every frame. See [Screen effects: Where the effects run in a frame](libraries/screen-effects.md#where-the-effects-run-in-a-frame).

**Finish Strike**: the defeat of an enemy by a special attack, which raises its experience, skill points and money by half. See [Battle rules and flow: Drops of a defeated enemy](game/battle.md#drops-of-a-defeated-enemy).

**First drop**: The one time item roll of the commands 0x3E and 0x3F. See [Party and growth: Collecting rewards](game/party-and-growth.md#collecting-rewards).

**Fixed Anima points**: A stretch of the story (save state index 0xBC to 0xBF) during which the E.S. with key 13 cannot gain or use Anima points. See [E.S. battles: Fixed Anima points](game/es-battle.md#fixed-anima-points).

**Fixed load buffer**: One of two memory blocks at 0xA1C000 and 0xA4E000 into which srsStartEffectLoad reads effect files for image lists 2 and 3. See [sef: The two fixed buffers](libraries/sef.md#the-two-fixed-buffers).

**Fixed slot**: One of five slots reserved for fades, wipes, cross fades and the battle dissolve, addressed by command numbers. See [Screen effects: The fixed-slot commands](libraries/screen-effects.md#the-fixed-slot-commands).

**Fixed window**: The 1 MiB from `0x00980000` to the overlay slot at `0x00A80000`, used by several modes at fixed addresses without an allocator. See [Memory: The fixed window](architecture/memory.md#the-fixed-window). See also [From Episode II to Episode III: The fixed window](architecture/from-episode-ii.md#the-fixed-window).

**Fixed-point vertices**: character vertices stored as signed 16-bit values with a float scale, marked by bit 0x8 of the vertex format word. See [Models and textures: Vertex batches](formats/models-and-textures.md#vertex-batches). See also [The model library: Fixed-point vertices](libraries/pxy.md#fixed-point-vertices).

**Flag byte**: The byte of an LZ stream whose eight bits, from bit 7 down, say whether a literal or a copy follows. See [Scripts and archives: The flag byte](formats/scripts-and-archives.md#the-flag-byte).

**Flare head**: One flare in progress (0x90 bytes): placement matrix, position, tint, scale, key state and image record ids. See [sdv: the tables](libraries/sdv.md#the-tables).

**Flare image record**: A 0x18-byte record of one sprite picture: two TEX0 words, weight, kind, blend, width and height. See [sdv: the tables](libraries/sdv.md#the-tables).

**Flare key run**: An array of 0x30-byte keys with a five-halfword header (parts offset, matrix kind and three flags). See [sdv: the flare owner and the key runs](libraries/sdv.md#the-flare-owner-and-the-key-runs).

**Flare mask image**: The second image pair of a flare part, drawn first into the alpha channel only. See [sdv: drawing a flare](libraries/sdv.md#drawing-a-flare).

**floatApproach**: The easing helper used everywhere in the minigame, which moves a value by one n-th of the remaining distance per call. See [HaKox engine: Geometry helpers](game/minigames/hakox-engine.md#geometry-helpers).

**Floor light mesh**: A mesh of group 0x0A00 whose vertices carry colours. Map objects read a colour from it to tint their lights. See [Maps and collision: The floor light mesh (0xA00)](game/maps-and-collision.md#the-floor-light-mesh-0xa00). See also [Maps and field data: Floor light](formats/maps-and-field-data.md#floor-light-0x0a00).

**Floor light ratio slot**: One of 16 `PointSlot` records of the game state block that say how much of the floor colour goes to light 0, light 1 and the ambient colour. See [Maps and collision: The floor light mesh (0xA00)](game/maps-and-collision.md#the-floor-light-mesh-0xa00).

**Flow state**: One of 13 states of `src/ov02/robo_state.c` (input, opening, the waits, win, lose, escape) with an enter and a leave callback. See [E.S. battles: The flow states](game/es-battle.md#the-flow-states).

**Flush**: The end-of-frame step (pxyFlush) that draws every batch for every enabled camera in a fixed set of passes. See [The model library: Flush](libraries/pxy.md#flush). See also [Fonts and text drawing: The flush](libraries/fonts-and-text.md#the-flush).

**Focus slots**: The two bands of a camera entry that send DOF filters in front of and behind a focus centre. See [Cameras: Focus](game/cameras.md#focus).

**Fog factor**: The fog shade of a model or geometry for one camera, from 0 to 4080 (the shade shifted left by 4). See [The model library: Fog factors](libraries/pxy.md#fog-factors).

**Fog override**: Two vectors and a flag set by sefSetFogOverride that replace the fog of effect model items. See [sef: The fog override](libraries/sef.md#the-fog-override).

**Fog parameters**: Four numbers (lower and upper shade, z and w) that give the fog shade of a point as z + w / depth, clamped. See [The model library: Fog parameters](libraries/pxy.md#fog-parameters).

**Follow slot**: One of the 8 records of 0x40 bytes (gFollowSlots) that draw a keyword label and pass its scene position to the speaker's display model. See [UI windows: Keywords and follow slots](libraries/ui-windows.md#keywords-and-follow-slots).

**Follow trail**: An alter whose follow mode is not 0: a ribbon that turns with the movement of one part and keeps 32 history quaternions. See [sdv: stepping an alter](libraries/sdv.md#stepping-an-alter).

**Font file**: The file `mnu\xx\font0.bin` or `font1.bin` with 1024 glyph images, a span table and the mark plane. See [Fonts and text drawing: The font texture](libraries/fonts-and-text.md#the-font-texture).

**Font module**: The text drawing code of `src/main/xgl_font.c`. It queues text records during a frame and draws them as GS sprites when the frame ends. See [Fonts and text drawing: The layers of text drawing](libraries/fonts-and-text.md#the-layers-of-text-drawing).

**Font plane**: one of the four 2-bit pictures stored in each byte of a glyph image of `font0.bin` or `font1.bin`. Plane 0 holds the Latin sheet, planes 1 to 3 the kanji. See [Text and fonts: Pixel format](formats/text-and-fonts.md#pixel-format).

**FONT_STATE_DEBUG_PRINT**: Bit 0x2 of the font flags halfword. `xglFontDebugPrintf` returns at once unless it is set, and `xglFontSetFlags` always clears it. See [Debug tools: The debug print gate](game/debug-tools.md#1-the-debug-print-gate).

**FontDrawCursor**: The pen structure in the scratchpad at 0x70000000 that holds position, depth, colour, effect and scale during a flush. See [Fonts and text drawing: Drawing one glyph](libraries/fonts-and-text.md#drawing-one-glyph).

**fontFlags**: The 16-bit flags word of the font state. Bit 0x02 enables debug printing, bit 0x10 allows the linear filter and bit 0x80 forces the mark plane upload. See [Fonts and text drawing: The font state](libraries/fonts-and-text.md#the-font-state).

**FontRect**: The rectangle type of the font helpers, already in GS units, converted from pixels with x × 16 + 0x6FF8 and y × 16 + 0x71F8. See [nj 2D layer: Screen coordinates, depth and transparency](libraries/nj.md#screen-coordinates-depth-and-transparency).

**FontStateQueue**: The static structure of 0x2580 bytes that holds the font state and the queue. See [Fonts and text drawing: The font state](libraries/fonts-and-text.md#the-font-state).

**Foot contact shadow**: Ground shadow kind 5 (DrawZeldaShadow): two small fans under joints 9 and 5, stretched away from the light and faded as the joint rises. See [Actors: Ground shadows](libraries/actors.md#foot-contact-shadows).

**Foot curves**: two blocks of two curves in an entry, read with the foot records.

**Foot effect table**: The 100 words at +0xAE4 of the game state block (`gEffectWordTable`) that map a sound area number to a footstep effect. Defaults come from `gStageNameDefault`. See [Maps and collision: The foot effect table](game/maps-and-collision.md#the-foot-effect-table).

**Foot record**: one of two 0x40-byte records at the end of a hierarchy with the rest position and rest height of a foot. Used by the foot correction (`tiMotionApplyCopyHeight`).

**Footstep bank**: A bank named `fs_<leader>_<map>` that holds the step sounds of the party leader on the ground groups of a map. It is installed at bank slot 7. See [Audio: Footsteps and area reverb](architecture/audio.md#11-footsteps-and-area-reverb).

**Footstep list**: snd\dat\fs_<who>_<AREA>.dap, installed at slot 7, bank 0 with the numbers 64 and 65, one bank of four steps per ground group after it. See [Sound files: Footstep lists](formats/sound.md#footstep-lists).

**Footstep tag table**: `gSoundBankTagTable` and `gSoundBankNameTable` in `src/main/soundCue.c`. They map 19 three-letter map codes to the six ground tags of their footstep bank. See [Audio: Footsteps and area reverb](architecture/audio.md#11-footsteps-and-area-reverb).

**Forced caption**: a caption whose text starts with a dot or a space, drawn even when the caption option is off. See [Movies, images and icons: 3.5 From the file to the screen](formats/movies-images-and-icons.md#35-from-the-file-to-the-screen).

**Formation block**: one entry of the formation table, up to five enemy ids with a lead and a rank, chosen at random by formationPickEntry. See [Battle rules and flow: The formation](game/battle.md#the-formation).

**Four-blank mode**: The pacing mode of the event player that shows one picture every four vertical blanks and runs two event frames per picture, chosen by byte +0x84 of the render state block. See [Cutscenes: Frame pacing](scripting/cutscenes.md#frame-pacing).

**Frame (SB)**: The part of a thread stack that holds the locals of one routine, above a three-word header with the return position and the caller frame. See [The SB virtual machine: Locals and frames](scripting/sb-vm.md#locals-and-frames).

**Frame alpha mask**: The full-screen passes of pxyFrameFill.c that work on the top alpha bit or the alpha byte of the frame for shadows, masked parts and glow. See [Rendering pipeline: Frame alpha masks](architecture/rendering.md#frame-alpha-masks).

**Frame list**: a list of TEX0 values at the end of a material batch that gives a material several pictures. See [Models and textures: Material batches](formats/models-and-textures.md#material-batches).

**Frame of play**: `gameMainPlayStep`, the step that runs while the player walks around and looks for the exits of a place: menu, leader change, exits, battles. See [Field: The frame of play](game/field.md#the-frame-of-play).

**Frame of the field**: The part of each frame that runs after the step while a place is active: the pause menu, the scene update and the scene display. See [Field: The frame of the field](game/field.md#the-frame-of-the-field).

**Frame page values**: gsMakeFrame and gsFramePageTexture, which return FRAME and TEX0 values for the three full-screen pages. See [Rendering pipeline: Frame page values](architecture/rendering.md#frame-page-values).

**Frame sheet**: The grid of dark boxes and lines that a menu list is drawn in (TiFrameSheet), with headings, numbers, highlights and a scroll bar. See [UI windows: Frame sheets](libraries/ui-windows.md#frame-sheets).

**Frame status word**: Word +0x3F50 of the event descriptor, cleared at each frame step and filled with what happened (event lights, end, fast step, audio ahead or behind, frame advanced). See [Cutscenes: The frame status word](scripting/cutscenes.md#the-frame-status-word).

**Frame step**: One call of `xenoActorEventFrameUpdate`: camera, render globals, lights, actors, motion links, wind, collision, cuts, effects, filters, disc reads and audio sync, in a fixed order. See [Cutscenes: The frame step](scripting/cutscenes.md#the-frame-step). See also [xgl: The frame step](libraries/xgl.md#the-frame-step).

**Frame wait**: Opcode 0x5B, which stops a thread for a number of frames with the counter in wait[0]. See [The SB virtual machine: Waiting](scripting/sb-vm.md#waiting).

**frameEndHook**: Empty function that the device check and the title loop call once per frame before xglSleep. See [Boot, logos and title screen: Files](game/title-and-boot.md#files).

**Framing fit**: `cameraNameFitOffset`, which moves a camera back along its view until a set of points fits inside the screen margins. See [Cameras: Fitting points into the view](game/cameras.md#fitting-points-into-the-view).

**Free camera**: Camera state 2, a debug camera flown with both sticks, with damping and a speed step. See [xgl: The controller modes](libraries/xgl.md#the-controller-modes). See also [The channel test program: The free camera](game/test-menu.md#11-the-free-camera).

**Front-coded name**: A name record that replaces or edits the previous name at its place. Its count byte gives the number of bytes and how far before the end they go. See [Scripts and archives: Front-coded names](formats/scripts-and-archives.md#front-coded-names).

**Frozen effect**: A record with flag 0x400000 or a group with flag 0x200 that does not advance. See [sef: Setters on a handle](libraries/sef.md#setters-on-a-handle).

**Full reset**: `gameRuntimeFullReset`, the first step of every session. It makes the memory pool, clears the field systems and picks the first place by the boot mode. See [Field: The full reset](game/field.md#the-full-reset).

**Full search**: A test of every triangle of a mesh (or of one grid cell) for the point, keeping the floor nearest the point height. See [Maps and collision: The full search and the height rule](game/maps-and-collision.md#the-full-search-and-the-height-rule).

## G

**Game flags**: The 1024 bits of `gSaveBitmapA` and the 32 bytes of `gSaveFlagBytes` read and written by `getFlag` and `setFlag`. See [Events: Flags](scripting/events.md#flags).

**Game loop block**: The 0x200-byte block `gGameLoopRuntimeStorage` at 0x003E46B0 that holds the loop flags, the current and previous place, the stored next place and the battle request numbers. See [Events: The game loop block](scripting/events.md#the-game-loop-block). See also [Field: The game loop block](game/field.md#the-game-loop-block). See also [Map units: Slots and keys](game/map-units.md#slots-and-keys).

**Game state block**: The record of the current place (`gGameStateBlock`, 0x11A0 bytes at 0x0055CC00) returned by `stateBlockGet`. It holds the resource lists, the map slots, the map model, the archive entries, markers, jump points and light slots. See [Maps and collision: The game state block](game/maps-and-collision.md#the-game-state-block).

**Game()**: The function of `src/main/gameLoop.c` that owns the play session. It runs the step stack once per frame and the frame of the field while a place is active. See [Field: Game()](game/field.md#game).

**gameBootAndScreenLoop**: The program's main function at 0x00181AF0 in src/main/control_entry.c. It starts the system, shows the device check and credit pictures, then loops over the title screen and the function it selects. See [Boot, logos and title screen: Start-up](game/title-and-boot.md#1-start-up-from-the-c-runtime-to-the-first-frame). See also [Debug tools: What can be reached](game/debug-tools.md#2-what-can-be-reached).

**gameLoopDebugPadUpdate**: A function with four debug pad combinations that opens the debug menu. No function of the source calls it. See [Debug tools: What can be reached](game/debug-tools.md#2-what-can-be-reached).

**gameOverScreen**: Shows mnu\xx\gameov1.jpg with a crossfade after the player side is defeated in a battle. See [Boot, logos and title screen: Game over](game/title-and-boot.md#10-game-over).

**gameRuntimeFullReset**: First step of a session. It resets the pool and the runtime and starts the map that the boot mode selects. See [Boot, logos and title screen: Starting a session](game/title-and-boot.md#7-starting-a-session).

**GameSynopsisCrossfadeWait**: Waits for Circle or Cross after the first scene has loaded and crossfades the two synopsis texts. See [Boot, logos and title screen: The synopsis](game/title-and-boot.md#the-synopsis).

**Gauge bar (DrawEntry)**: An 8-pixel-tall framed bar with a fill, a top line and a bottom line, used for HP, EP and break values. See [nj 2D layer: The gauge bar](libraries/nj.md#the-gauge-bar).

**gBattleSourceTable**: The state block of the E.S. menus: current actor, open menu, turn lane faces and the EN box. See [E.S. battle commands: The source table](game/es-battle-commands.md#the-source-table).

**gCullingEnabled**: The flag that suspends culling when it is 1. `xglCullingEnable` sets it and so turns culling off. See [xgl: The occlusion test](libraries/xgl.md#the-occlusion-test).

**Geometry entry**: A 0x20-byte table record with the file offset and quadword size of a block of VU1 data. A part is drawn by a DMA reference to that block. See [The model library: Entries and geometry records](libraries/pxy.md#entries-and-geometry-records).

**Geometry record**: A 0x70-byte named record of a model. The geometry count sizes the hide mask and the per-geometry fog table. See [The model library: Entries and geometry records](libraries/pxy.md#entries-and-geometry-records). See also [Models and textures: Geometry records](formats/models-and-textures.md#geometry-records).

**gGameBootMode**: 16-bit value that tells Game how the session starts: 0 New Game, 1 Load Game, 2 the third entry, -1 and -2 the debug stage menu. See [Boot, logos and title screen: New Game, Load Game and the third entry](game/title-and-boot.md#6-new-game-load-game-and-the-third-entry).

**Ghost sprite set**: One of five `SpriteDef` records of `gSdvShadowSprites` with the sizes, offsets and colours of the glow and the ghost chain. See [sdv: the ghost sprite sets](libraries/sdv.md#the-ghost-sprite-sets).

**GIF tag template**: A GIF tag with a primitive word and a register list that the VU1 program copies in front of each vertex batch. The source names them light tables. See [The model library: Constants for one camera](libraries/pxy.md#constants-for-one-camera).

**gifState mode**: One of six full-screen effects (radial blur, ring, camera quad, jitter grid, fade quad, none) installed as final callback 11. See [Screen effects: The gifState modes](libraries/screen-effects.md#the-gifstate-modes).

**gifState queue**: A 64-quadword GIF packet of A+D pairs built with gifStateAddReg and sent with gifStateFlush. See [Screen effects: The gifState register queue](libraries/screen-effects.md#the-gifstate-register-queue).

**gifStateSetMode**: Selects one of six full screen effect draws and sets the effect ratio to 1.0. Only the AMURO and AMURO 2 scenes call it. See [Debug tools: The developer launcher](game/debug-tools.md#4-the-developer-launcher).

**gifStatus**: The parameter block of the gifState modes with centre, alpha, blur, depth and a falling ratio. See [Screen effects: The status block](libraries/screen-effects.md#the-status-block).

**Gimmick**: One of up to ten moving blocks of a board, called lifts in the source. It moves along a straight path of up to five cells when its lane button is pressed. See [HaKox engine: Gimmicks in play](game/minigames/hakox-engine.md#gimmicks-in-play).

**Give-up distance**: the 3D distance at `+0x2C` of section 7 beyond which an enemy stops chasing, 10.0 by default. See [Field enemies and NPCs: Section 7: the behaviour parameters](game/field-enemies.md#section-7-the-behaviour-parameters).

**Global blend**: A blend on global matrices (state bit 0x2 without 0x4) with a plain linear progress and quaternion slerp per bone. See [Animation: The blend itself](libraries/animation.md#the-blend-itself).

**Global event frame**: The frame counter of an event at +0x3F24 of the descriptor, advanced at 30 frames per second and compared with the audio track and the cut list. See [Cutscenes: Time and audio sync](scripting/cutscenes.md#time-and-audio-sync).

**Global fade**: xglRenderGlobalFadeValue, a colour and alpha mixed over the whole frame by xglRenderGlobalFadeDraw. See [Rendering pipeline: The global fade](architecture/rendering.md#the-global-fade). See also [HaKox: Fades and overlays](game/minigames/hakox.md#fades-and-overlays).

**Global fade colour**: The packed colour the renderer draws over everything after all callbacks, set by fade modes 0 and 1. See [Screen effects: GLOBAL FADE (35), PREV FADE (39) and POST FADE (40)](libraries/screen-effects.md#global-fade-35-prev-fade-39-and-post-fade-40).

**GLOBAL FADE, PREV FADE, POST FADE**: Filters 35, 39 and 40, one fade handler in three fixed slots at different places in the frame. See [Screen effects: GLOBAL FADE (35), PREV FADE (39) and POST FADE (40)](libraries/screen-effects.md#global-fade-35-prev-fade-39-and-post-fade-40).

**Global section**: The words of an image that all its threads share as global variables. See [The SB virtual machine: The global section](scripting/sb-vm.md#the-global-section). See also [Scripts and archives: Global section](formats/scripts-and-archives.md#global-section).

**Global variable**: A word of the global section of an image, shared by all threads of that image. See [The SB virtual machine: Globals](scripting/sb-vm.md#globals).

**Glow hook**: gifStateUpdateGlowCallback, which arms the echo blur as final callback 2 when an effect asked for a glow. See [Screen effects: The glow hook](libraries/screen-effects.md#the-glow-hook).

**Glow pass**: the pass that draws the lines with mode flag 0x4000 into the work page used by the glow filter. See [sv: Scene flags](libraries/sv.md#scene-flags).

**Glow test scene**: glowRunScene, a developer program that loads a landscape and a character from host0 and moves the character with the pad. See [Screen effects: The glow test scene (glow.c)](libraries/screen-effects.md#the-glow-test-scene-glowc).

**Glyph cell**: A 20-byte entry giving the position, size and palette of one picture in the font texture. See [nj 2D layer: The glyph cell tables](libraries/nj.md#the-glyph-cell-tables).

**Glyph cell groups**: The three cell tables of the planes, one of 140 mixed cells and two of 18 large pictures used only by the sound panel. See [nj 2D layer: The glyph cell tables](libraries/nj.md#the-glyph-cell-tables).

**Glyph image**: A 20 by 24 texel, 8-bit picture of 0x1E0 bytes that is sent to GS address 0x3FE0 before its sprite is drawn. See [Fonts and text drawing: Drawing one glyph](libraries/fonts-and-text.md#drawing-one-glyph). See also [Text and fonts: File layout](formats/text-and-fonts.md#file-layout).

**gMainGlobals words**: The words of the E.S. front end from 0x5044, holding the sequence flags, the counter box number, position and fade. See [Battle HUD: The words at gMainGlobals](game/battle-hud.md#the-words-at-gmainglobals).

**Goal cell**: A cell that takes a character off the board and counts it as escaped. A board has at most twenty. See [HaKox engine: Goals, combos and the end of a stage](game/minigames/hakox-engine.md#goals-combos-and-the-end-of-a-stage).

**Goal kind**: How a path agent reads its goal: 0x10 a fixed point, 0x20 an actor, 0x30 a point with a known triangle, 0x40 another agent, 0x50 an obstacle channel. See [Field navigation and NPC behaviours: Creating an agent](game/field-movement.md#creating-an-agent).

**Grace counter**: The pending count gPendingLoadCount[0], counted down each frame, during which no character notices the player. See [Field navigation and NPC behaviours: Noticing the player](game/field-movement.md#noticing-the-player).

**Greyed entry**: A paged table entry whose key has the flag 0x100. It is drawn dimmed and the table refuses it with sound 3. See [Shop: Lists used by both screens](game/shop.md#lists-used-by-both-screens).

**Grid colour preset**: One of ten colours of the background net, chosen by stage group. See [HaKox: The background net](game/minigames/hakox.md#the-background-net).

**Grid index**: The 0x0F00 group that divides the XZ plane into cells and sub-grids listing the triangles of each cell, used to speed up the full search. See [Maps and collision: The grid index](game/maps-and-collision.md#the-grid-index). See also [Maps and field data: The grid index](formats/maps-and-field-data.md#the-grid-index-0x0f00).

**gRoboTableBlock**: The table of Anima cost factors (100, 80, 75, 75 percent), wait counts and Anima point costs (100, 200, 300). See [E.S. battle commands: Techniques and their cost](game/es-battle-commands.md#techniques-and-their-cost).

**Ground binding**: the link of a unit's actor to the collision mesh of the place with a set of probe bits and a class. See [Map units: Ground binding](game/map-units.md#ground-binding).

**Ground effect**: The dust or splash and footstep sound that scEffectObjectUpdate makes from the surface code under an actor. See [sef: Footsteps](libraries/sef.md#footsteps).

**Ground following**: the per-frame placement of a unit with flag 0x10000 on the floor under it, with gravity and bounces. See [Map units: Following the ground](game/map-units.md#following-the-ground).

**Ground group**: The part `area & 0xF8` of an area id of the map. It selects the footstep sound of a step. See [Audio: Footsteps and area reverb](architecture/audio.md#11-footsteps-and-area-reverb).

**Ground line of sight**: the test `pathGridSegmentClear`, true when the segment between two points never leaves the walk mesh. See [Field enemies and NPCs: Line of sight on the mesh](game/field-enemies.md#line-of-sight-on-the-mesh).

**Ground shadow**: A shadow drawn on the ground in a separate pass after all models, chosen by shadowKind 4 to 7. See [Actors: Ground shadows](libraries/actors.md#ground-shadows).

**Group**: a typed record of the id section listing the offsets of its entries (types 0x100 to 0xF00). See [Maps and field data: Group records](formats/maps-and-field-data.md#group-records).

**Group code**: the two-letter code of a HaKox stage group in `World.Dat` (TU, PZ, AT and so on). See [Game data tables: World.Dat](formats/game-tables.md#worlddat).

**Group timer**: One of 8 entries that keep the centre of the actors of an effect group for 600 frames. See [Effect drawing: Group timers](libraries/sef-drawing.md#group-timers).

**Group type**: The halfword that says what the entries of a collision group are, for example 0x100 floors, 0x300 markers, 0x700 sound areas, 0x0F00 the grid index. See [Maps and collision: Group types](game/maps-and-collision.md#group-types).

**groupSlot**: Array that names the picture slot shown at each title menu row. The values are 0, 1, 2 and -1. See [Boot, logos and title screen: State](game/title-and-boot.md#state).

**Growth record**: ExpRecord, the 0x58-byte record of a playable key with experience, skill points and learned ethers, techs, skills and special attacks. See [Battle rules and flow: The growth record](game/battle.md#the-growth-record).

**Growth target**: the stat value a key's growth table aims at, approached a little more at every level up by growthApply. See [Battle rules and flow: Levels](game/battle.md#levels).

**Growth value**: One of eleven per-level stat gains computed by `growthApply` from the gap to the level 100 total. See [Party and growth: The growth curves](game/party-and-growth.md#the-growth-curves).

**GS block**: A 256-byte unit of GS memory used by texture and transfer addresses. One page is 32 blocks. See [Rendering pipeline: Video memory](architecture/rendering.md#video-memory).

**GS entry**: The three-pair loop of each model program that kicks a GS register list at 0x330, or at 0x228 for the wide entry, through PATH1. See [The model library: Entry points](libraries/pxy.md#entry-points).

**GS flush**: Sending a direct queue list through VU1 with nmlPacketAddGsFlush or its wide form, so that the register writes stay in order with the model data. See [Rendering pipeline: The direct queue](architecture/rendering.md#the-direct-queue).

**GS page**: An 8 KiB unit of GS memory, the unit of frame, depth and display buffer addresses. A 512 x 448 32-bit picture fills 0x70 pages. See [Rendering pipeline: Video memory](architecture/rendering.md#video-memory).

**GS screen origin**: The visible 512 by 448 picture sits at x 1792 and y 1824 of the GS coordinate space, so a pixel x is written as (x + 1792) × 16. See [nj 2D layer: Screen coordinates, depth and transparency](libraries/nj.md#screen-coordinates-depth-and-transparency).

**gSaveAbortFlag**: The flag that records accepted Episode II clear data. It is saved and can only be gained. See [Save data: The Episode II bonus](architecture/save-data.md#the-episode-ii-bonus).

**gSaveGameHeader**: The 0x2C-byte record of the running game with the start time, a roster snapshot, the card slot and file of the last save and the menu cursors. See [Save data: Play time](architecture/save-data.md#play-time).

**gSdvCameraHold**: The word stored by `sdvStoreValue` that stops `xglCameraTravelFocus` from stepping the focus distance with the focus buttons. See [sdv: the sdv helpers of the camera code](libraries/sdv.md#the-sdv-helpers-of-the-camera-code).

**gSeScriptRecordFlags**: The 512-byte saved table at 0x402858. Byte 0 holds notice and completion bits, bytes 1 to 511 one flag byte per Database entry. See [The Database and the Segment File: The flag tables in the save](game/database-and-segment-file.md#the-flag-tables-in-the-save).

**gSeVoiceCallbackFlag**: A byte set when the shop equipment page changed equipment, so that the game loop refreshes the field after the shop. See [Shop: Opening and closing the shop](game/shop.md#opening-and-closing-the-shop).

**gSoundTableBytes**: The saved table at 0x403AF0 with one state byte per Segment Address door (15 used). See [The Database and the Segment File: The flag tables in the save](game/database-and-segment-file.md#the-flag-tables-in-the-save).

**gSoundTableRowFlags**: The saved 256-byte table at 0x402B38 whose bit 0x02 marks a model viewer record as seen. See [The Database and the Segment File: The flag tables in the save](game/database-and-segment-file.md#the-flag-tables-in-the-save).

**gStreamTrackTable**: The table of eight records of four u16 values: place and roster, entry key, story progress threshold and a zero. See [Shop: The eight entries](game/shop.md#the-eight-entries).

**gStreamWriter**: the control block of the field AI at `0x005A8180`, holding the record writer, the player's data, the work block pointer and the per-frame bits. See [Field enemies and NPCs: The control block gStreamWriter](game/field-enemies.md).

**gStudioEntrySkip**: A flag that stops the studio cameras from moving. The movie player sets it during playback. See [xgl: Reset and update](libraries/xgl.md#reset-and-update).

**gSynopsisStepTable**: Table of 79 thresholds and picture numbers that maps the story progress to a synopsis picture. See [Boot, logos and title screen: The synopsis](game/title-and-boot.md#the-synopsis).

**Gtest scenes**: The AMURO, AMURO 2 and GUNDAM rows. They load maps, collision and Zaku and Gundam models from `_prog\zaku\cf` on the disc. See [Debug tools: The test scenes](game/debug-tools.md#6-the-test-scenes).

**GtestActorStep**: The per-frame update of a Zaku test actor with a random walk state machine. It also detects the hit of the Gundam in the GUNDAM scene. See [Debug tools: The test scenes](game/debug-tools.md#6-the-test-scenes).

**Guard**: a hit that the target blocks, which halves the damage and gives no critical. Defending units always guard. See [Battle rules and flow: The hit roll](game/battle.md#the-hit-roll).

**Guard band**: The larger frustum that covers the whole 4096-unit GS coordinate space. Its six planes follow the six visible planes in the camera volume. See [xgl: Building the view](libraries/xgl.md#building-the-view).

**Guide mesh**: A mesh of record group 0x200 on which a kind 2 camera is placed where a line through the view point crosses its edges. See [Cameras: Motion kind 2: the guide mesh](game/cameras.md#motion-kind-2-the-guide-mesh).

**Guide segment**: A pair of points that the player is guided along. Pushes against it are scaled down by streamSlideDisplacementGet. See [Field navigation and NPC behaviours: The player's slide](game/field-movement.md#the-players-slide).

**gVsyncsPerFrame**: The number of vertical blanks one frame lasts. It is 2 (30 frames per second) by default and 1 during movies. See [xgl: The render step](libraries/xgl.md#the-render-step). See also [Rendering pipeline: Frame pacing](architecture/rendering.md#frame-pacing). See also [Boot, logos and title screen: Start-up](game/title-and-boot.md#1-start-up-from-the-c-runtime-to-the-first-frame).

## H

**HaKox**: The puzzle minigame of Episode III, in which the player moves lifts and gimmicks so that walking characters reach their goals. It lives in the overlay OV04. See [HaKox: Files](game/minigames/hakox.md#files). See also [From Episode II to Episode III: Optional content](architecture/from-episode-ii.md#optional-content).

**HaKox board**: The play field of the OV04 minigame, a box of 19 × 8 × 19 cells stored as one byte per cell. The cell index is row × 19 + group × 152 + column. See [HaKox engine: Board coordinates](game/minigames/hakox-engine.md#board-coordinates).

**Half-size page**: One of the spare pages at render state +0x10 and +0x14 that hold 256 by 224 copies of the picture. See [Screen effects: Pages and coordinates](libraries/screen-effects.md#pages-and-coordinates).

**Halo**: A soft outline drawn around a model after it is drawn, turned on by render status 0x80000. See [The model library: The halo of a model](libraries/pxy.md#the-halo-of-a-model).

**Handler table**: The seven words gSbNativeTableWords in which a place script stores the entry of the thread that handles each engine event kind. See [The SB virtual machine: Messages from the engine](scripting/sb-vm.md#messages-from-the-engine). See also [Field navigation and NPC behaviours: Building the handlers](game/field-movement.md#building-the-handlers). See also [E.S. battle commands: The handler table](game/es-battle-commands.md#the-handler-table).

**Handler words**: Seven words set by runtime.message that name entry points for posted messages. See [Natives: handler words and messages](scripting/natives.md#handler-words-and-messages).

**Head focus**: The turn of the head and eyes of the character on foot toward the nearest person within 5 units and 80 degrees. See [Field: The head focus](game/field.md#the-head-focus).

**Header row**: The first row of the scene list, text 10, which replays the whole event from its first to its last scene. See [The Data mode and the Database viewers: The two lists](game/database-viewer.md#the-two-lists).

**Header scramble**: A byte shuffle of a whole model file, marked by bit 31 of the header flags and undone in place when the model is first used. See [The model library: The header scramble](libraries/pxy.md#the-header-scramble).

**headerALL**: the fixed 623-byte JPEG header in the executable that the encoder copies and patches. See [Movies, images and icons: 7. The save thumbnail](formats/movies-images-and-icons.md#7-the-save-thumbnail).

**Heading**: Yaw angle of a direction, `srsAtan2(dx, dz)`, with +Z forward and Y up. See [Math and vectors: Axes, headings and pitch](libraries/math.md#axes-headings-and-pitch). See also [Field navigation and NPC behaviours: The heading](game/field-movement.md#the-heading).

**Heap 5**: The RG heap of 0x40000 bytes that holds the joint matrices, dynamics nodes and part states of all actors. See [Actors: The pool and the matrix heap](libraries/actors.md#the-pool-and-the-matrix-heap).

**Heap windows**: The overview window, the per-heap map window and the allocation position window of the heap viewer. See [Debug tools: The heap viewer](game/debug-tools.md#10-the-heap-viewer).

**Hearing**: the test that lets an enemy notice a running player (display model flag `0x8000`) without seeing him. See [Field enemies and NPCs: Sight and hearing](game/field-enemies.md#sight-and-hearing).

**Hearing range**: The distance from a speaker within which the player can read its balloon, 5.0 by default, with a fade over the last 1.5 units. See [UI windows: Balloons over people](libraries/ui-windows.md#balloons-over-people).

**Height**: One of 0, 8, 16 or 24, the flying height a unit is given at the start by a weighted roll. See [E.S. battles: Heights](game/es-battle.md#heights).

**Height floor**: `tiGlobalCollClampScale`, which keeps dynamics tips above y = 0.03 when state bit 0x80 is set. See [Animation: Pushing a tip out](libraries/animation.md#pushing-a-tip-out).

**Height tolerance**: How far above its owner a floor may be and still replace an earlier hit in the full search, 1.0 by default. See [Maps and collision: The full search and the height rule](game/maps-and-collision.md#the-full-search-and-the-height-rule).

**heldAndPressed**: The pad button halfwords from +0x28 read as one doubleword. Its low 16 bits are the held buttons and the next 16 bits the buttons pressed this frame. See [Debug tools: What can be reached](game/debug-tools.md#2-what-can-be-reached).

**Help line**: The band at the bottom of a menu screen that explains the selected item, slides in, uncovers its text and scrolls when long (sheetWindow.c). See [UI windows: The help line](libraries/ui-windows.md#the-help-line). See also [The main menu: Help bar, page tabs and scroll bar](game/main-menu.md#help-bar-page-tabs-and-scroll-bar).

**Help text sheet**: The moving text panel at the bottom of the menu that describes the entry under the cursor. See [The main menu: Key guide, help line and help text](game/main-menu.md#key-guide-help-line-and-help-text).

**Hemisphere ambient**: The two ambient colors of the lit programs, mixed by how much a normal points along the view direction. See [The model library: Lighting](libraries/pxy.md#lighting).

**Hermite key track**: An array of 16-byte keys with point, time and a curve and ease nibble, evaluated by `MMathEvalHermiteKeys`. See [Math and vectors: Hermite key tracks](libraries/math.md#hermite-key-tracks).

**Hermite segment**: A curved part of a vector track (curve kind 1) evaluated from four neighbouring keys. See [Effect drawing: Ease curves](libraries/sef-drawing.md#ease-curves).

**Hidden unit**: a dormant pickup, box or character linked to a breakable with the native `sikomi` and woken at its place when the breakable breaks. See [Map units: Hiding something inside a breakable](game/map-units.md#hiding-something-inside-a-breakable).

**Hide behaviour**: behaviour type 11, which runs to a triangle of the walk mesh that the player cannot see in a straight line. See [Field enemies and NPCs: Hide (type 11)](game/field-enemies.md#hide-type-11).

**Hierarchy (`XHR `)**: the skeleton file, version 3.0. One locator, body joints, joint2 nodes, face joints, dynamics nodes, statics, then collision shapes, link table and foot records.

**Hierarchy (XHR)**: The skeleton of a model, loaded from an `.xhr` file and read as `TiHrcData`. It lists the locator, three joint groups, skip nodes, dynamics nodes and statics, and needs version 2.3 or later. See [Animation: The hierarchy data](libraries/animation.md#the-hierarchy-data).

**Highlight pulse**: The cosine wave (64 to 128, one turn in 80 frames) that makes the cursor row of a paged table glow. See [UI windows: The highlight pulse](libraries/ui-windows.md#the-highlight-pulse).

**Hit readout**: The readout at the left edge of the battle screen with the total damage of the attack in progress and, in the E.S. battle, two extra rows. See [nj 2D layer: The hit and damage readout](libraries/nj.md#the-hit-and-damage-readout).

**Hit roll**: calcHitRate, the roll that decides between hit, guard and evade from accuracy, evasion and critical rates. See [Battle rules and flow: The hit roll](game/battle.md#the-hit-roll).

**Hit signal**: The global word `gSdvHitReceived`, raised for one effect step when an attack effect reaches its hit and used by rows with the wait bit 0x4000. See [sdv: the hit signal](libraries/sdv.md#the-hit-signal).

**Hit word**: the runtime word `+0x5C` that records the slot (plus one) a character last bumped into. See [Field enemies and NPCs: Bumping into each other](game/field-enemies.md#bumping-into-each-other).

**Hold flag**: XenoActorHoldFlag. While set, XenoActorDoit skips every skeleton update. The event viewer and the movie menu use it as a pause. See [Actors: The update each frame](libraries/actors.md#the-update-each-frame).

**Hold mode**: A test scene variable. UP toggles a freeze of the actors and DOWN steps one frame. See [Debug tools: The test scene skeleton and the file loader](game/debug-tools.md#5-the-test-scene-skeleton-and-the-file-loader).

**Hold time**: The minimum number of frames a window stays open (+0xA6), 90 for the item notice. See [UI windows: Pages, input and the end of a message](libraries/ui-windows.md#pages-input-and-the-end-of-a-message).

**Home point**: the position and facing a character had when it received its behaviour, where guards return. See [Field enemies and NPCs: Section 7: the behaviour parameters](game/field-enemies.md#section-7-the-behaviour-parameters).

**Host file**: A file read from the development PC through `sceOpen`, chosen by a leading backslash in the path. Reads use 64 KiB chunks and pad the last sector. See [Files and resources: Reading a file](architecture/files-and-resources.md#reading-a-file).

**host0**: The device name of the development kit that maps a folder of the development PC. All test assets are named under `host0:/home/xeno/work/`. See [Debug tools: The test scene skeleton and the file loader](game/debug-tools.md#5-the-test-scene-skeleton-and-the-file-loader).

**HUD flag word**: The flag word of `SceneState` that turns parts of the ordinary HUD on and off, for example 0x2000 for the boost prompt and 2 for an open sub list. See [Battle HUD: The flag word](game/battle-hud.md#the-flag-word).

**HUD forwarders**: One-line functions in planeRing.c and submitWrappers.c that pass battle values from the OV02 overlay to the HUD widgets. See [nj 2D layer: Forwarders](libraries/nj.md#forwarders).

**HUD label**: A coloured text of the battle HUD drawn by `seVoiceLabelDraw` in one of fifteen kinds. See [The Database and the Segment File: HUD labels](game/database-and-segment-file.md#hud-labels).

**HUD layer flags**: The bits of the E.S. battle HUD that switch each drawn layer on or off, set from robo_menu.c through planeRing.c. See [nj 2D layer: The layer flags](libraries/nj.md#the-layer-flags).

**HUD registry**: A 0x116B0-byte static block at 0x005D0EE0 that holds the planes, strings, list entries, reserve member lines and choice panel binding of the battle HUD. See [nj 2D layer: Static storage of the HUD scene](libraries/nj.md#static-storage-of-the-hud-scene).

**HUD text table**: The 1024-byte text table loaded with resource key 0x09000005 that holds every fixed word of the HUD. `sceneLinkLookupEntry` returns a text by key. See [Battle HUD: The HUD text table](game/battle-hud.md#the-hud-text-table).

**Hung frame recovery**: The part of xglRenderSyncWait that stops DMA, resets the GS and copies the shown picture into the draw page when a packet has not finished after 128 polls. See [Rendering pipeline: Waiting for the hardware](architecture/rendering.md#waiting-for-the-hardware).

## I

**Icon title**: The Shift-JIS title of a save: game name, save number, leader name, level and an optional clear word. See [Save data: The icon title](architecture/save-data.md#the-icon-title).

**icon.bin**: The disc file `mnu\xx\icon.bin` with the offset table, the icon description and the icon files that the CREATE request writes. See [Save data: Creating a save folder](architecture/save-data.md#creating-a-save-folder). See also [Movies, images and icons: 6. icon.bin, the save folder template](formats/movies-images-and-icons.md#6-iconbin-the-save-folder-template).

**icon.sys**: the 964-byte description of a save folder for the console browser (title, background colours, lights, icon names). See [Movies, images and icons: 6.2 icon.sys](formats/movies-images-and-icons.md#62-iconsys).

**id module**: The script native module (`idNativeTable`) with the ten natives elvActive, elvNoOut, elvMove, elvSetBox, slopeSet, slopeSpeed, slopeoff, keepoff, camxid and seid. See [Maps and collision: The id natives](game/maps-and-collision.md#the-id-natives).

**id section**: the collision and layout block of a field map: meshes, markers, camera paths and a grid index. See [Maps and field data: The id section](formats/maps-and-field-data.md#the-id-section).

**Idle motion**: Motion 0xC, played after 300 frames without input. See [Field: The idle motion](game/field.md#the-idle-motion).

**IJG quality**: the quality setting of the IJG library whose scaled standard tables equal the quantization tables of a JPEG file. See [Movies, images and icons: 4.1 The families](formats/movies-images-and-icons.md#41-the-families).

**Image animation**: The flip-book of a line that moves each point through its image packets and picks random images inside groups. See [Effect drawing: Image animation tracks](libraries/sef-drawing.md#image-animation-tracks).

**Image list**: a catalogue of 140 entries that points at the images, palettes, models and scripts of one effect file in memory. See [sv: The list table](libraries/sv.md#the-list-table). See also [sef: The image lists](libraries/sef.md#the-image-lists).

**Image packet**: A 0x20-byte record of a line with the size, texture register and start frame of one image of its animation. See [Effect drawing: Image animation tracks](libraries/sef-drawing.md#image-animation-tracks).

**Import section**: The list of natives an image uses, written as owner and method names and replaced by native ids when the image is linked. See [The SB virtual machine: The import section](scripting/sb-vm.md#the-import-section).

**Import word**: A word of the import section that holds the offsets of an owner name and a method name. The linker replaces it with a native id. See [Scripts and archives: Import section](formats/scripts-and-archives.md#import-section).

**Indexed forms**: The six wrappers that let the effect sequences pass a key type that `cameraIndexedValueTable` turns into a curve kind. See [Cameras: The indexed forms](game/cameras.md#the-indexed-forms).

**Info box**: One of the two blended 191 by 63 pixel boxes at the right of a shop list that show price or count owned, money and the quantity readouts. See [Shop: The list panel](game/shop.md#the-list-panel).

**Information level**: The display mode of the target panel, 0, 2 or 3, chosen by `OV02` from the advance entry and a party bonus of kind 0xB. See [Battle HUD: What it shows](game/battle-hud.md#what-it-shows).

**InitializeSystem**: Function at 0x00181950 that reboots the IOP with IOPRP300.IMG, loads nine IOP modules and initialises the xgl modules. See [Boot, logos and title screen: InitializeSystem](game/title-and-boot.md#initializesystem).

**Inline command**: A text command that starts with a dollar sign and ends with a semicolon, such as the colour or zoom commands. See [Fonts and text drawing: Inline commands](libraries/fonts-and-text.md#inline-commands).

**Inset flags**: Bits 40 to 43 of the record flags that pull the source rectangle in by one texel on a stretching copy. See [Screen effects: The draw environment record](libraries/screen-effects.md#the-draw-environment-record).

**Interaction target list**: The list of up to 20 people and objects the player can act on, rebuilt every frame by `rgDispModelEventFrame` and sorted by distance. See [Events: The interaction target list](scripting/events.md#the-interaction-target-list).

**Intermission**: Screen between chapters that offers a save and asks for disc 2 at story progress 240. See [Boot, logos and title screen: The intermission](game/title-and-boot.md#9-the-intermission).

**Intermission picture**: a 512 by 448 JPEG `mnu\intm\NN.jpg` of the intermission screen. See [Movies, images and icons: 4.6 How each family is used](formats/movies-images-and-icons.md#46-how-each-family-is-used).

**Intermission screen**: The chapter picture `mnu\intm\NN.jpg` queued by `setIntermis` and shown at the next place load. See [Events: The intermission screen](scripting/events.md#the-intermission-screen).

**Interrupt marker**: The VIFcode 0x91000000 (FLUSH with the interrupt bit) placed at the start and end of each packet for timing. See [Rendering pipeline: The render step](architecture/rendering.md#the-render-step).

**Inventory category**: One of nine tables of 0xC0 counts, with money as category 10. See [Party and growth: The inventory](game/party-and-growth.md#the-inventory). See also [Game data tables: Inventory categories](formats/game-tables.md#inventory-categories).

**Inventory list**: The list of items that may go into the selected equipment slot, built by category. See [The main menu: The inventory list](game/main-menu.md#the-inventory-list).

**IOP module list**: sio2man, mcman, mcserv, padman, libsd, sdrdrv, cri_adxi, sndfi and iopsub, loaded from `cdrom0:\IOP\NAME.IRX,1`. See [Boot, logos and title screen: InitializeSystem](game/title-and-boot.md#initializesystem).

**IOPRP300.IMG**: The replacement image of the IOP kernel modules on the disc, loaded by `sceSifRebootIop` at start-up. See [Runtime libraries: IOP modules on the disc](architecture/runtime-libraries.md#iop-modules-on-the-disc). See also [Boot, logos and title screen: InitializeSystem](game/title-and-boot.md#initializesystem).

**IOPSUB**: The studio module `IOPSUB.IRX` (`Monolithsoft_IOP_Driver`, 2,737 bytes) and its EE client `src/main/ioRpc.c`, reached through the SIF remote call `0x4E3C`. See [Runtime libraries: SIF and the IOPSUB client](architecture/runtime-libraries.md#sif-and-the-iopsub-client).

**IOPSUB store**: A numbered buffer in IOP memory kept by the module `IOPSUB.IRX`, filled with command `0x400 + n` and read back with `0x500 + n`. The field keeps two sound streams there while other modes run. See [Memory: IOP memory](architecture/memory.md#iop-memory).

**IPU movie decoder**: The in-memory `ipum` movie player of `src/main/xgl_1.c` that decodes with the IPU strip by strip. No code outside the file calls it. See [Cutscenes: The IPU movie decoder](scripting/cutscenes.md#the-ipu-movie-decoder).

**Item category**: The first number of an item pair (0 to 8), mapped to one of nine name getters by `commandStatByKind`. See [The Database and the Segment File: Item names by category](game/database-and-segment-file.md#item-names-by-category).

**Item kind**: the key value of a line that selects screen sprites, camera-bound frames and the part scale source. See [sv: Drawing a line](libraries/sv.md#drawing-a-line).

**Item limit**: The most of one item the player may own, 99, or 10 for item 56 of category 0. Worn items count in the equipment modes. See [Shop: Which entries are kept](game/shop.md#which-entries-are-kept).

**Item notice**: The text shown at (20, 20) for 90 frames when the inventory changes, built from message texts 20 to 24. See [Events: Item notices](scripting/events.md#item-notices).

**Item page**: Page 1, the item list and the use of items on party members. See [The main menu: The item page](game/main-menu.md#the-item-page).

**Item pickup**: a unit of kind 0x400 that adds its item to the inventory when the player reaches it. See [Map units: Item pickups](game/map-units.md#item-pickups-kind-0x400).

**Item table**: the 288 rows of `gActorScanTable` that give category, item number and quantity of every item lying in the field or in a box. See [Map units: The item table](game/map-units.md#the-item-table).

**Item threshold**: The threshold value 512 of an MVD record, which makes an owned item unlock the model instead of the story progress. See [The Data mode and the Database viewers: Which models are offered](game/database-viewer.md#which-models-are-offered).

**items.chp**: the pack of 24 small pick-up models, 24 complete Xc containers behind a table of end offsets. See [Models and textures: The item pack items.chp](formats/models-and-textures.md#the-item-pack-itemschp).

## J

**Joint base matrix**: a matrix per joint that the actor multiplies with its motion. See [Models and textures: Matrices and joints](formats/models-and-textures.md#matrices-and-joints).

**Joint list**: the joint numbers from 1 that the meshes of one geometry use, uploaded for models with more than 0x40 joints. See [Models and textures: Geometry records](formats/models-and-textures.md#geometry-records).

**Joint matrix**: A matrix of the model skeleton that vertices are bound to. Up to 64 are sent to VU1 at once, larger models send them part by part. See [The model library: Joint and part matrices](libraries/pxy.md#joint-and-part-matrices).

**Joint matrix chain**: The sequence of `xglCurMul*` calls with which `TiPartsAnim.c` builds a joint matrix. See [Math and vectors: The xglCur current matrix](libraries/math.md#the-xglcur-current-matrix).

**Joint reference**: a byte per weight that holds four times the slot of a joint matrix in VU1 memory, 0xFF when unused. See [Models and textures: Skinning data](formats/models-and-textures.md#skinning-data).

**Joint2, joint3**: extra joint groups with their own motion streams. Joint3 is empty in every file.

**JPEG codec**: The baseline JPEG encoder and decoder of `src/main/xgl_jpeg.c`, working in the scratchpad with the inverse transform and colour conversion on VU0. See [Save data: The JPEG codec](architecture/save-data.md#the-jpeg-codec).

**JPEG loader**: `src/main/jpegLoad.c`, a disc read plus decode for fixed-size pictures, used by the Database picture panel. See [Save data: The JPEG loader](architecture/save-data.md#the-jpeg-loader).

**JpegDecodeControl**: The 0x20-byte request of `xglJpegDecode`: source, destination, GS position, limits, scale mode and pixel format. See [Save data: Decoding](architecture/save-data.md#decoding).

**JpegEncodeRequest**: The request of `xglJpegEncode`: GS rectangle, output buffer, quality and sampling mode. See [Save data: Thumbnails](architecture/save-data.md#thumbnails).

**Jump key 2**: The slot key a script may handle to catch a native called with too few arguments. See [Natives: argument errors](scripting/natives.md#argument-errors).

**Jump point**: An exit registered by `jumpPos` in `gSlotIdTable` (16 records) that leads to a place and entry when the player touches it. See [Events: Jump points](scripting/events.md#jump-points). See also [Maps and collision: Jump points](game/maps-and-collision.md#jump-points).

**Jump slot**: One of eight records per thread meant to redirect an error inside a code range. No code fills them. See [The SB virtual machine: Slots](scripting/sb-vm.md#slots).

## K

**Keep id**: The number that selects one mesh of a group. Elevator and keep-off code use keep id minus one as an index. See [Maps and collision: Blocks, groups and entries](game/maps-and-collision.md#blocks-groups-and-entries). See also [Maps and field data: Mesh entries](formats/maps-and-field-data.md#mesh-entries).

**Keep-off block**: A small mesh of group 0x0Bxx whose open edges act as walls. Each has a keep-off flag that the native `keepoff` writes. See [Maps and collision: Keep-off blocks (0x0B00)](game/maps-and-collision.md#keep-off-blocks-0x0b00). See also [Maps and field data: Keep-off blocks](formats/maps-and-field-data.md#keep-off-blocks-0x0b00).

**Keep-off flag**: One of 32 bytes in `gUndulateActiveFlags`. Zero turns a keep-off block off, bit 0 adds the push out of its edges. See [Maps and collision: Keep-off blocks (0x0B00)](game/maps-and-collision.md#keep-off-blocks-0x0b00).

**Key**: lookupKey, the number of a unit's stat block. Keys 1 to 10 are characters, 13 to 16 E.S., 18 and above enemies. See [Battle rules and flow: Units, sides and keys](game/battle.md#units-sides-and-keys).

**Key block**: The 0x30-byte summary of a request (actors, key, speed, battle words) that the record machinery copies into a new record. See [sef: Spawning](libraries/sef.md#spawning).

**Key class**: The result of srsClassifyEffectKey (0 to 3). It says whether an effect has an own .esd file, lives in the scene package, in a shared file or in a map effect file. See [sef: Key classes](libraries/sef.md#key-classes).

**Key guide**: The right-aligned row of button pictures and short texts of a menu screen, up to 8 entries, cross-fading when it changes. See [UI windows: The key guide](libraries/ui-windows.md#the-key-guide). See also [The main menu: Key guide, help line and help text](game/main-menu.md#key-guide-help-line-and-help-text).

**Key guide codes**: The bit codes given to mcStateSetupRequest to show buttons at the bottom of a menu: 1 TRIANGLE, 2 CROSS, 4 CIRCLE, 8 L1 and R1, 0x10 and 0x20 L2 and R2. See [Shop: What the screens borrow](game/shop.md#what-the-screens-borrow).

**Key guide set**: One of eleven fixed combinations of button and text pairs that the Data mode shows at the bottom of the screen. See [The Data mode and the Database viewers: The key guide](game/database-viewer.md#the-key-guide).

**Key guide table**: The eleven button and text pairs of the Database screen, copied into the key guide in three subsets. See [The Database and the Segment File: The key guide](game/database-and-segment-file.md#the-key-guide).

**Key interpolation**: The cubic Hermite curve between two keys of an animated value, each key holding a time, a value and two slopes. See [The model library: Key interpolation](libraries/pxy.md#key-interpolation).

**Key item**: an item of category 8 (section 0x74): Erde Kaiser devices, decoders, reports, update files, Allen's Swimsuit and others. See [Game data tables: Key items (section 0x74)](formats/game-tables.md#key-items-section-0x74).

**Key record**: One of the 38 entries of `gXcKeyRecords` with a table id, a name table whose entry 0 is the folder, a suffix, the highest index and the language flag. See [Files and resources: Keys and key records](architecture/files-and-resources.md#keys-and-key-records).

**Key ring**: The 5000 keys at the start of gSefEffectTable that all ribbons share as a circular buffer. See [Effect drawing: The lighter effect groups](libraries/sef-drawing.md#the-lighter-effect-groups).

**Key sequence**: A table of 16-bit rows whose first value is the frame at which the row fires, ended by the value 0x1000. See [sdv: key sequences](libraries/sdv.md#key-sequences).

**Key table**: The list of all 38 key records and the files they name, from field maps to minigame motions. See [Files and resources: The key table](architecture/files-and-resources.md#the-key-table).

**Key tables**: Up to three tables of frame keys in a motion entry of version 1.6 or later. The first re-attaches the actor to a parent joint, the other two raise reset flags 0x20000 and 0x40000. See [Actors: Key tables](libraries/actors.md#key-tables).

**Key, curve, END flag, LINEAR flag, key types 0 to 6**: see the page. Only types 0 to 3 occur on the disc.

**Keyed record**: A key, size and data record at the end of a script image. Every image has one, key 1, with its source name. See [Scripts and archives: Keyed records](formats/scripts-and-archives.md#keyed-records).

**Keyframe step**: sefKeyframeStepBlock[0], the length of one effect step in thousandths of a frame, 1000 normally. See [sef: Running effects ahead of time](libraries/sef.md#running-effects-ahead-of-time).

**Keyword**: A word of a balloon text marked with <k...>, shown as a separate sliding label and used as the name a script waits for in extalk.KeyWait. See [UI windows: Keywords and follow slots](libraries/ui-windows.md#keywords-and-follow-slots).

**Keyword highlight**: an unknown angle-bracket word in nj text, drawn in red without its brackets. See [Text and fonts: Text of the menu containers](formats/text-and-fonts.md#text-of-the-menu-containers).

**Kill counter**: skillPoints of the stat block, raised by kills with some commands and used for the level of some special attacks. See [Battle rules and flow: Applying the damage](game/battle.md#applying-the-damage).

**Kind 12 line**: A line that emits from the live points of its parent line inside an age window. See [Effect drawing: Emitters on a parent line](libraries/sef-drawing.md#emitters-on-a-parent-line).

**Kind code**: The first word of a row of a mesh kind table. It decides whether a triangle blocks, has no floor, belongs to an elevator or changes movement. See [Maps and collision: Kind codes](game/maps-and-collision.md#kind-codes). See also [Maps and field data: Ground](formats/maps-and-field-data.md#ground-0x0100).

**Kind pair**: Two position kinds in one track that build a frame between two points, so that an effect stretches between two actors. See [Effect drawing: Kind pairs](libraries/sef-drawing.md#kind-pairs).

**Kind table**: the 8-byte rows of a mesh that hold the kind codes its triangles name. See [Maps and field data: The kind table](formats/maps-and-field-data.md#the-kind-table).

**Kisekae values**: The 0x44 bytes `gGameOverSlotValues` set by the script native `kisekae`, which replace resource keys of party members. See [Save data: The kisekae values](architecture/save-data.md#the-kisekae-values).

## L

**Laboratory page**: One of seven pages of 34 rows that feed the developer filters TEST to TEST7. See [The channel test program: Laboratories 1 to 7](game/test-menu.md#22-laboratories-1-to-7).

**Landing point**: The point where a trap would land, at most 3 × scale ahead and shortened by units in front. See [Field: The landing point](game/field.md#the-landing-point).

**Lane**: One of the four button groups that drive the gimmicks. Each gimmick belongs to one lane. See [HaKox engine: Lanes](game/minigames/hakox-engine.md#lanes).

**Lane mode**: The mode of the whole lane in `counterLimit`, PHASE (1), NORMAL (2), BOOST (4) or fade (8). See [Battle HUD: The lane modes](game/battle-hud.md#the-lane-modes).

**Lane split**: Mode bit `0x200000`, set when the lanes are shared between two ports, which gives each player a score. See [HaKox: Scores of two players](game/minigames/hakox.md#scores-of-two-players).

**Language code**: Two-letter directory name (jp, us, en, de, fr, it, es, zh, ko) that replaces xx in the paths of language files. See [Boot, logos and title screen: The device check](game/title-and-boot.md#3-the-device-check-and-the-memory-card-check).

**Language folder**: The folder `us\` that eight key records insert after their own folder. It comes from `xglGetLanguageCode`, which always gives `us` in this release. See [Files and resources: Language folders](architecture/files-and-resources.md#language-folders).

**Language setting**: Byte 0x3E of the save image (`option3E`, `xglLanguageSetting`), turned into a two-letter code by `xglGetLanguageCode`. Value 0 selects `us`. See [Save data: Language](architecture/save-data.md#language).

**Last row ether**: The free ether in row 7 of pages 0 and 1. See [Party and growth: Learned nodes and available rows](game/party-and-growth.md#learned-nodes-and-available-rows).

**Latch table**: The pointer table that maps the Character or Map row value to an actor. See [The channel test program: The models and maps of the scene](game/test-menu.md#10-the-models-and-maps-of-the-scene).

**Layer**: a group of parts that shares one set of the texture set. See [Models and textures: Parts](formats/models-and-textures.md#parts).

**Layout mode**: The number that decides how a mode B list is drawn, from a two-column panel to a sheet of cells or a list of reserve member panels. See [Battle HUD: Two kinds of list](game/battle-hud.md#two-kinds-of-list).

**Lead distance**: The value of the native `Front` that moves the view point ahead of or behind the player, scaled by the width of the picture. See [Cameras: The lead distance](game/cameras.md#the-lead-distance).

**Leader**: the slot or player that a follower of type 8 or 9 follows while it is inside the follower's territory. See [Field enemies and NPCs: Follow (types 8 and 9)](game/field-enemies.md#follow-types-8-and-9). See also [E.S. battles: The leader and manual control](game/es-battle.md#the-leader-and-manual-control).

**Leader change**: SELECT on the field moves the party cursor to the next character and rebuilds the player unit with its model. See [Field: The leader change](game/field.md#the-leader-change).

**Leader code**: The three-letter code of a character or E.S. in `vmStreamHandles` (`shi`, `jin` and so on) used in the names of companion stream files. See [Save data: Voice streams](architecture/save-data.md#voice-streams).

**Learn table**: the group entry of a level that gives each character an ether, tech, special attack or skill when it reaches that level. See [Battle rules and flow: Levels](game/battle.md#levels).

**Learned entry message**: The icon and text that a row shows for each level that taught something, 128 frames long. See [Party and growth: Paying out experience](game/party-and-growth.md#paying-out-experience).

**Learned sets**: The four sets a unit learns from: arts, ethers, special moves and passive skills. See [Party and growth: The experience record](game/party-and-growth.md#the-experience-record).

**Leash radius**: The distance (+0x2C of the behaviour record, 10.0 by default) beyond which a chasing character gives up. See [Field navigation and NPC behaviours: Waiting for the handlers](game/field-movement.md#waiting-for-the-handlers).

**Leftover bytes**: uncleared bytes in header fields and padding (text fragments, float patterns, pointers).

**Lens flare**: The glow and ghost sprites placed along the line from a projected light to the screen centre. See [sdv: lens flares](libraries/sdv.md).

**Letterbox band**: the camera window narrowed to y 0x45 to 0x17B of the 512 by 448 frame by `cameraWindowSetBand`. See [Battle engine: Face cut-ins](game/battle-engine.md#face-cut-ins).

**Letterbox window**: The camera window of events and movies: 512 × 320 pixels starting at line 55 (0x37) of the 448-line screen. See [Cutscenes: The run loop](scripting/cutscenes.md#the-run-loop).

**Level frame**: The frame of one list entry whose glow follows the slot byte of the entry. See [The main menu: List frames and the staggered reveal](game/main-menu.md#list-frames-and-the-staggered-reveal).

**Level gauge**: The 0 to 40 bar drawn by `xglFontQueueLevelGauge`. See [Fonts and text drawing: Gauges and bars](libraries/fonts-and-text.md#gauges-and-bars).

**Level learning**: Abilities taught when a level is reached, looked up by `groupEntryApply`. See [Party and growth: Level learning](game/party-and-growth.md#level-learning).

**levels_up**: The byte of a directory record that says how many directory levels to leave before the new directory is entered. See [Scripts and archives: Walking the tree](formats/scripts-and-archives.md#walking-the-tree).

**Library zone**: One of the six ranges of the code section that hold library code: crt0, CRI, the SNDF client, zlib and libpng, the Sony SDK and the C runtime. See [Runtime libraries: Library zones](architecture/runtime-libraries.md#library-zones).

**libsdr**: The remote sound library of the SDK that reaches `LIBSD.IRX` through `SDRDRV.IRX`. The game uses it for the master volume and the mixer settings. See [Runtime libraries: The sound library](architecture/runtime-libraries.md#the-sound-library).

**Lift pad**: The controller port assigned to each of the four lift lanes. See [HaKox: The options screen](game/minigames/hakox.md#the-options-screen).

**Light bank**: The 0x3B90-byte block of xenoActorLight.c with a global light set and 33 slot light sets, slot records and fog pairs, filled by the event player each frame. See [Actors: The light bank](libraries/actors.md#the-light-bank).

**Light binding**: a binding claimed with `slotBindingClaim` (bits `0x30000000`) that has no behaviour and only gives other characters a shape to avoid. See [Field enemies and NPCs: Characters with a slot](game/field-enemies.md#characters-with-a-slot).

**Light block**: the `XenoLight` of the battle with three directional lights, a view light, ambient colours and three shadow directions, changed by the `setLight` native. See [Battle engine: Light, fog and the map angle](game/battle-engine.md#light-fog-and-the-map-angle).

**Light index**: The number of the bank slot an actor takes its lights from, read from the word at +0x2C of its object animation entry. See [Actors: Binding a light set to an actor](libraries/actors.md#binding-a-light-set-to-an-actor).

**Light key**: `XglLightKey`, the current values of one light pack source: position, rotation, extent, colour, cone angle, penumbra and intensity. See [xgl: Light packs](libraries/xgl.md#light-packs).

**Light kind**: The first argument of bat.setLight, 0 to 7. See [Natives: the bat module](scripting/natives.md#the-bat-module).

**Light pack**: A block of light sources tagged `lxy` with animated parameters. The module can build a light set from it at a position, but no code uses it in this build. See [xgl: Light packs](libraries/xgl.md#light-packs).

**Light point**: A point of an effect that lends its colour as a light to the actors near it, up to 16 per actor. See [Effect drawing: Lights lent to actors](libraries/sef-drawing.md#lights-lent-to-actors).

**Light set**: A 0x180-byte block of six directional lights, two ambient colours, three shadow directions and three point lights that a model is lit with. See [The model library: Lights](libraries/pxy.md#lights). See also [Actors: Actor lights](libraries/actors.md#actor-lights). See also [HaKox engine: Lights](game/minigames/hakox-engine.md#lights).

**Line (sef)**: One emitter of an effect slot with its own tracks, image packets and up to 256 points. 170 line records of 0x8B0 bytes exist. See [Effect drawing: The line record](libraries/sef-drawing.md#the-line-record).

**Line API**: The string calls for short labels that are laid out and drawn line by line every frame. See [nj 2D layer: The line API](libraries/nj.md#the-line-api).

**Line effect quad**: The camera-facing textured quad that the effect program draws for each key of a sef line effect node. See [The model library: The effect program](libraries/pxy.md#the-effect-program).

**Line flags**: The word at +0x694 of a line record with the in-use bit and the options of the line. See [Effect drawing: Line flags](libraries/sef-drawing.md#line-flags).

**Line source**: A cue record whose sound is bound to a segment and heard from the nearest point of that segment. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Line table**: gRoboKaoguraNamePtrTable, 35 names of voice and caption files of the E.S. pilots. See [E.S. battle commands: The line table](game/es-battle-commands.md#the-line-table).

**Lined panel**: A framed panel with ruled rows and a title, set up by planeHost.c and drawn by seVoiceHeaderDraw. See [nj 2D layer: The lined panel](libraries/nj.md#the-lined-panel).

**Link cell**: An entry of the hierarchy link table that ties dynamics nodes together with a rest length so that cloth between strands holds its shape. See [Animation: Links between nodes](libraries/animation.md#links-between-nodes).

**Link history**: The list of up to ten entries the player came from through links, kept at +0x1D90 of the Database context and shown as a back link. See [The Data mode and the Database viewers: Links and history](game/database-viewer.md#links-and-history).

**Link table, link cell**: rest-length constraints between dynamics nodes.

**Linked group**: An effect group that belongs to an effect record and carries the record index as its key. See [sef: Records with a linked group](libraries/sef.md#records-with-a-linked-group).

**Linking**: The one-time pass of sbImageLinkImports that turns the import names of an image into native ids of the registry. See [The SB virtual machine: Linking](scripting/sb-vm.md#linking). See also [Natives: linking a script to its natives](scripting/natives.md#linking-a-script-to-its-natives).

**List 0**: the image list of the scene package (default.esp in battle, cfdef.esp in the field), with its own video memory area. See [sv: The list table](libraries/sv.md#the-list-table).

**List cursor**: The small cursor object with a visible window, a wrap mode, a button pair and a page jump source that drives every list of the Data mode and the Database. See [The Data mode and the Database viewers: The list cursor](game/database-viewer.md#the-list-cursor).

**List kind**: One of the six lists of the status page, cycled with LEFT and RIGHT from `gStatusPageListKinds`. See [The main menu: List kinds](game/main-menu.md#list-kinds).

**List order**: the scene pass order that draws the records image list by image list. See [sv: The scene pass](libraries/sv.md#the-scene-pass).

**List window frame**: The framed box with a title and one rule per row drawn by `seVoiceHeaderDraw` for the Database lists and viewers. See [The Database and the Segment File: List window frames](game/database-and-segment-file.md#list-window-frames).

**Listener**: The record of the cue list that gives the position from which point and line sources are heard. Scripts set it with the native `panPos`. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Load chain**: The sequence of model pack, face motion and motion pack loads whose callbacks set the load mode 1 to 4 of the model viewer. See [The Data mode and the Database viewers: Loading a model](game/database-viewer.md#loading-a-model).

**Load variant**: A party native whose name ends in _Load and that updates the roster on screen afterward. See [Natives: the mm module](scripting/natives.md#the-mm-module).

**Loading screen**: The routine that reads the 107 resources, the four characters and the stage files, and announces unlocks while it walks its steps 0 to 24. See [HaKox: The loading screen](game/minigames/hakox.md#4-the-loading-screen).

**Local blend**: A blend on local matrices (state bits 0x2 and 0x4) that eases with sin(progress × π/2) and treats matrices 3, 7, 16 and 23 with a linear blend. See [Animation: The blend itself](libraries/animation.md#the-blend-itself).

**Local variable**: A stack word addressed relative to the current frame. The arguments of a routine are its first locals. See [The SB virtual machine: Locals and frames](scripting/sb-vm.md#locals-and-frames).

**Locator**: Node 0 of a hierarchy, the root placement of a model, stored at +0x70 of the hierarchy. See [Animation: Node groups](libraries/animation.md#node-groups). See also [Map units: Locators](game/map-units.md#locators-kind-0x1000).

**Locator trigger**: an invisible trigger placed with `runtime.setLocator` that posts message 1 to a character's script when a kind 7 model meets one of 13 conditions. See [Field enemies and NPCs: Locator triggers](game/field-enemies.md#locator-triggers).

**Locked window**: The centred message window of the scene list that opens when the player chooses a greyed entry. See [Shop: Input and states](game/shop.md#input-and-states).

**LogoFirst**: Entry of the device check. It loads the device check texts, runs the card check and shows the credit pictures. See [Boot, logos and title screen: The device check](game/title-and-boot.md#3-the-device-check-and-the-memory-card-check).

**logoShowSlides**: Shows the credit pictures with a fade in, a hold and a fade out, and preloads seven resource buffers while they play. See [Boot, logos and title screen: The credit pictures](game/title-and-boot.md#4-the-credit-pictures).

**Long copy**: The three-byte copy of the 0x0301 and 0x0401 codings, length 2 to 256 and distance 1 to 65,536. A length byte of 0 ends the stream. See [Scripts and archives: LZ with 16-bit distances (0x0301)](formats/scripts-and-archives.md#lz-with-16-bit-distances-0x0301).

**Look-at camera**: Camera state 3, a debug camera that always faces `chase_position` and orbits or pans around it. See [xgl: The controller modes](libraries/xgl.md#the-controller-modes).

**Look-at offset**: The vector of the native `Act` (called a velocity in the source) added to the view point each frame. See [Cameras: The look-at offset](game/cameras.md#the-look-at-offset).

**Look-at phase**: Phase 3 of the battle camera, where `cameraAnimUpdate` places the camera behind one actor looking toward another and swings it in 15 frames. See [Cameras: The look-at phase](game/cameras.md#the-look-at-phase).

**Lookup key**: the number in a unit's stats that names who the unit is. Keys below 18 are party characters (1 Shion to 10 Allen in the voice table). See [Battle engine: Battle sound](game/battle-engine.md#battle-sound).

**Loop flags**: The first word of the game loop block, whose bits mark a running script, a pending place change, an open pause menu, a battle request, an abort and more. See [Events: The game loop block](scripting/events.md#the-game-loop-block). See also [Field: Loop flags](game/field.md#loop-flags).

**Loop flags (debug menu page 0)**: Thirteen flags in bits 16 to 28 of the loop block word `subFlags`, from DISPUID to PKTOVER. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**LOOP_FLAG_BIT26**: Loop flag (0x04000000) that makes Game return after the synopsis and makes the scene loader shut the scene down. See [Boot, logos and title screen: The soft reset](game/title-and-boot.md#12-the-soft-reset).

**LOOP_FLAG_SCENE_RETURN**: The game loop flag 0x200000 that marks a temporary place. The main menu offers an extra command while it is set. See [Shop: Entering the place](game/shop.md#entering-the-place).

**LOOP_SUBFLAG_ROLL_BYPASS**: Bit 0x04000000 of `subFlags`, the MIZUGI flag. It makes `keyRollRecordLookup` take the table value without a random roll. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**LOOP_SUBFLAG_SHOW_PROFILE**: Bit 0x80000 of `subFlags`, the DISPPERF flag. It makes `gameLoopDrawProfile` print seven timing lines. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**Low-level queue**: The 32-entry queue inside `LW` that holds asynchronous reads asked for while the library is busy. See [Files and resources: The low-level queue](architecture/files-and-resources.md#the-low-level-queue).

**LW**: The driver state of the file library (`CdDriverState`, 0x4040 bytes at `0x897588`) with the active read, the disc state and the low-level queue. See [Files and resources: The driver state and the per-frame service](architecture/files-and-resources.md#the-driver-state-and-the-per-frame-service).

## M

**Main list**: The command list of page 0 with up to ten entries, one per page. See [The main menu: The main list](game/main-menu.md#the-main-list).

**Main menu**: The field menu opened with TRIANGLE, run by `saveLoadMenuRun` in `src/main/saveLoadMenu.c`. It has eleven pages and runs its own frame loop while the field waits. See [The main menu: Opening the menu](game/main-menu.md#opening-the-menu).

**mainLoop thread**: The thread named "mainLoop" of a battle script. The battle sends it kind 3 when the units are placed and the E.S. battle sends it mode 3 after the start. See [The SB virtual machine: Messages from the engine](scripting/sb-vm.md#messages-from-the-engine).

**Manual control**: A party E.S. steered through the menus, true for the leader and for units whose `unk_8E` is 3. Other units are driven by the battle script. See [E.S. battles: The leader and manual control](game/es-battle.md#the-leader-and-manual-control).

**Map angle**: a random yaw between two script values that turns the battle map in each battle. See [Battle engine: Light, fog and the map angle](game/battle-engine.md#light-fog-and-the-map-angle).

**Map container**: the Xc file mdl\map\cf\<name>.map or mdl\map\bat\<name>.map with the sections pxy, txy, id and (battle only) dat. See [Maps and field data: The map container](formats/maps-and-field-data.md#the-map-container-map).

**Map effect file**: an effect file with a key of kind 3 that packs several effects, each registered into its own list from 4 to 43. See [sv: Registering a file](libraries/sv.md#registering-a-file).

**Map flag**: The name of an elevator record in the code (`mapFlag*`). See [Maps and collision: The elevator table](game/maps-and-collision.md#the-elevator-table).

**Map flag slot**: one of eight movers that carry parts of the map model such as elevators, to which units of kind 0x2000 are bound. See [Map units: Map parts on a map flag](game/map-units.md#map-parts-on-a-map-flag-kind-0x2000).

**Map model**: The actor of the actor pool that draws the scenery of a place, created by `stageSetup` with draw flag 0x40000000 and 256 part flags and weights. See [Maps and collision: The map model](game/maps-and-collision.md#the-map-model).

**Map preload**: The background read of the list and the packed map of the place nearest the player, or of the place named by the script native `mapPreload`. See [Files and resources: Reading the list ahead of time](architecture/files-and-resources.md#reading-the-list-ahead-of-time).

**Map program**: Model program 1, for models with header flag 0x1 whose light is baked into vertex colors, with fog per vertex and a triangle clipper. See [The model library: The Map program](libraries/pxy.md#the-map-program).

**Map record**: the `MonsActorRecord` that holds the 3D model of the battle map. Despite the "monster" names it never holds an enemy. See [Battle engine: The map record](game/battle-engine.md#the-map-record).

**Map slot**: One of the slots of the game state block that receive a packed map file, slot 0 in the 2 MiB bank `0xCF010000`. See [Files and resources: Reading the list ahead of time](architecture/files-and-resources.md#reading-the-list-ahead-of-time). See also [Maps and collision: Loading the map of a place](game/maps-and-collision.md#loading-the-map-of-a-place).

**Map unit**: one of the 255 records of the unit table that stand for the player, people, doors, crates, boxes, items, traps, effects and trigger areas of a place. See [Map units: The unit table](game/map-units.md#the-unit-table).

**mapCollisionInit**: The function that fixes up a collision block and resets keep-off flags, slopes, elevators, the camera area mask and the sound and light objects. See [Maps and collision: Initialising the collision state](game/maps-and-collision.md#initialising-the-collision-state).

**mapProbeTransformPoint**: The function that changes a movement vector by the kind code and unit weight of the floor under the walker before the probe. See [Maps and collision: Floor kinds and movement](game/maps-and-collision.md#floor-kinds-and-movement).

**mapse line**: A line of the scene resource list `cf\us\NNNN.t` that names a sound bank of the place. The parser is in `src/main/effectScript.c`. See [Audio: Field banks and the scene resource list](architecture/audio.md#10-field-banks-and-the-scene-resource-list).

**Mark**: An 8 by 8 pixel picture of the 1-bit plane of the font file, used for narrow ASCII and for digits. See [Fonts and text drawing: The marks and the number codes](libraries/fonts-and-text.md#the-marks-and-the-number-codes).

**Mark plane**: The 0x800-byte bit plane at offset 0x78400 of the font file that holds 256 marks. See [Fonts and text drawing: The marks and the number codes](libraries/fonts-and-text.md#the-marks-and-the-number-codes).

**Mark sheet**: the 1-bit sheet of 256 marks of 8 by 8 pixels at 0x78400 of the font file (hex digits, symbols, ASCII, half-width kana). See [Text and fonts: The mark sheet](formats/text-and-fonts.md#the-mark-sheet).

**Marker**: A 16-byte row of the marker table (group 0x300) with a position, a direction in 1/4096 of a turn and a number. Read by `markerPositionGet`. See [Maps and collision: Markers](game/maps-and-collision.md#markers). See also [Maps and field data: Markers](formats/maps-and-field-data.md#markers-0x0300).

**Marker channel**: One of the three words of a damage marker of table A, chosen by bits 4, 2 and 1 of the mask that `OV02` registers. See [Battle HUD: The two marker tables](game/battle-hud.md#the-two-marker-tables).

**Marker effect**: the effect 0x1006401E over the chosen target or 0x1006401F over a unit in reach. See [Map units: Markers, blinking and freeing](game/map-units.md#markers-blinking-and-freeing).

**Master bank**: The bank in slot 0 that holds the sounds every screen uses, such as cursor, confirm and cancel. See [Audio: Common sound numbers](architecture/audio.md#24-common-sound-numbers).

**Master code**: The option bit that shows all ten groups and extra menu entries. It is first set by a pattern drawn in the editor. See [HaKox: The button history and the cheat codes](game/minigames/hakox.md#the-button-history-and-the-cheat-codes). See also [HaKox engine: The master code](game/minigames/hakox-engine.md#the-master-code).

**Material batch**: a batch of GS register rows and shading values that sets the material for the vertex batches after it. See [Models and textures: Material batches](formats/models-and-textures.md#material-batches).

**Material kind**: The number in lane x of a setup batch header that selects the drawing routine of a part with part style 0, for example kind 10 for one diffuse layer. See [The model library: Material kinds and part styles](libraries/pxy.md#material-kinds-and-part-styles).

**Material record**: a 0x60-byte entry of the material table at 0x4F0 with a name, a shading type and a texture window. See [Models and textures: The material table](formats/models-and-textures.md#the-material-table).

**Matrix source**: A number in the main key table of an emitter that picks the frame it follows, such as the effect camera, the studio camera or the source actor. See [sef: Emitters, emissions and particle records](libraries/sef.md#emitters-emissions-and-particle-records).

**MatuzawaTest**: A debug module whose release stubs print `MatuzawaTest: NODEBUG`. See [Math and vectors: The MatuzawaTest module](libraries/math.md#the-matuzawatest-module).

**mc_check**: The memory card check of the logo code. It warns when no card is present or when no card has room for a save. See [Boot, logos and title screen: The card check](game/title-and-boot.md#the-card-check).

**McIconSys**: The 0x3C4-byte `icon.sys` record with the title of a save in the console's memory card browser. See [Save data: Writing and reading a save](architecture/save-data.md#writing-and-reading-a-save).

**McScreen**: The 0x5BB40-byte record of the save screen, taken from a 1 MB pool at 0x980000. See [Save data: The screen record](architecture/save-data.md#the-screen-record).

**McSlotState**: Union that reads the card state word as two halfwords, one per port. See [Boot, logos and title screen: The frame of the device check](game/title-and-boot.md#the-frame-of-the-device-check).

**MCU**: A group of 8 x 8 pixel blocks coded together, 8 x 8, 16 x 8 or 16 x 16 pixels for the three sampling modes. See [Save data: Encoding](architecture/save-data.md#encoding).

**Member panel**: One of the larger detail boxes of a character or E.S. drawn beside the lists. See [The main menu: Member panels](game/main-menu.md#member-panels).

**Memory bank**: A group of pool blocks of fixed sizes whose roles share the second byte, reserved by the field for its large files and selected by a bit in a mask. Banks 1, 2, 4 and 8 take 12.35 MiB together. See [Memory: The banks](architecture/memory.md#the-banks). See also [Files and resources: The memory banks of a scene](architecture/files-and-resources.md#the-memory-banks-of-a-scene). See also [Events: Scene kinds](scripting/events.md#scene-kinds). See also [From Episode II to Episode III: The pool and the banks](architecture/from-episode-ii.md#the-pool-and-the-banks).

**Memory card request**: An entry of the 16-entry queue posted with `xglMcRequest`, one of nine commands from FREE_SPACE to UNFORMAT. See [Save data: Requests](architecture/save-data.md#requests).

**Memory Code**: The cutscene replay of the Data mode, organised in chapters, events and scenes. See [The Data mode and the Database viewers: The Memory Code](game/database-viewer.md#the-memory-code).

**Memory Code chapter**: One of the ten chapter rows of the Memory Code. Rows 0 to 6 need disc 1 and rows 7 to 9 need disc 2. See [The Data mode and the Database viewers: The chapter list](game/database-viewer.md#the-chapter-list).

**Memory Code event**: A run of scene records that starts with a record carrying an event name. An event is shown once the threshold of its last scene is reached. See [The Data mode and the Database viewers: Events and how they unlock](game/database-viewer.md#events-and-how-they-unlock).

**Memory Code picture**: The JPEG jpg\mcimg_NNNN.jpg of 205 by 179 pixels shown under the event list. See [The Data mode and the Database viewers: The pictures](game/database-viewer.md#the-pictures).

**Memory Code picture (mcimg)**: a 205 by 179 JPEG `jpg\mcimg_NNNN.jpg` of an event or scene of the Memory Code. See [Movies, images and icons: 4.6 How each family is used](formats/movies-images-and-icons.md#46-how-each-family-is-used).

**Memory FIFO**: The DMA controller mode with a ring buffer between the scratchpad channel and the GIF. The library supports it but the game never enables it. See [xgl: The memory FIFO](libraries/xgl.md#the-memory-fifo).

**Menu atlas**: The 8-bit 1024 by 256 texture in `gFontBuffer` that holds the menu pictures. See [Fonts and text drawing: The menu atlas](libraries/fonts-and-text.md#the-menu-atlas).

**Menu background**: The model and texture of `mnu\umn.bin` that `src/main/shardField.c` draws behind the main menu. See [Files and resources: The menu background](architecture/files-and-resources.md#the-menu-background).

**Menu block**: The 0x10E0-byte `SaveLoadMenu` record that holds the state of the open menu, reached through `gSaveLoadMenuStorage`. See [The main menu: Memory and the menu block](game/main-menu.md#memory-and-the-menu-block).

**Menu container**: the block layout (count, offset and size pairs, 0x90 fill) of the seven `mnu\us\` table files. See [Game data tables: Container](formats/game-tables.md#container).

**Menu cursor**: The shared cursor function whose return value is the chosen entry, or a negative value for no choice and cancel. See [HaKox: The menu cursor](game/minigames/hakox.md#the-menu-cursor).

**Menu frame step**: `statusBlockFrameUpdate`, the frame step of the 2D screens: `xglSleep`, the rumble sequencer, the menu pad status and the pulse counter. See [xgl: The menu frame step](libraries/xgl.md#the-menu-frame-step).

**Menu pad snapshot**: `gSeVoiceStatus`, a masked copy of pad 0 taken once per frame for the Database, Segment File and viewer screens. See [The Database and the Segment File: The menu pad snapshot](game/database-and-segment-file.md#the-menu-pad-snapshot).

**Menu pad status**: `gPadStatus`, a filtered copy of port 0 taken once per frame for the 2D screens through two enable masks. See [xgl: The menu pad status](libraries/xgl.md#the-menu-pad-status).

**Menu page**: One of the eleven screens of the menu (main, items, ethers, skill board, equipment, status, party, Segment File, Database, options, return prompt), each with an update and a draw function. See [The main menu: Pages](game/main-menu.md#pages).

**Menu pool**: The stack-like allocator of `src/main/memPool.c` that menus set up over the fixed window with `memPoolInit(0x980000, 0x100000)` and reset when they close. It never checks the region size. See [Memory: The menu pool](architecture/memory.md#the-menu-pool). See also [The main menu: Memory and the menu block](game/main-menu.md#memory-and-the-menu-block).

**Menu step**: One of the six pad steps that `mrPackDispatchMode` passes to the current list. See [Battle HUD: Moving in a list](game/battle-hud.md#moving-in-a-list).

**Menu template table**: gEntryTemplateTable with its tail gEntryFrameTable, 24 rows of two string indices and a command id. See [E.S. battle commands: Menu texts](game/es-battle-commands.md#menu-texts).

**menuAlpha**: Alpha of the title menu and pictures. It falls while Square is held. See [Boot, logos and title screen: The frame loop](game/title-and-boot.md#the-frame-loop).

**Mersenne Twister**: The MT19937 generator behind `MMathRandomNext` with 624 state words and the default seed 5489. See [Math and vectors: Mersenne Twister](libraries/math.md#mersenne-twister).

**Mesh entry**: a 0x20-byte entry with the offset and length of one VIF stream, its material and a bounding sphere. See [Models and textures: Mesh entries](formats/models-and-textures.md#mesh-entries).

**Message**: A text window of the minigame that can follow an actor, a transform or a screen position. See [HaKox: Messages](game/minigames/hakox.md#messages).

**Message buffer**: Four consecutive globals into which `recv` copies a message. The script names it by a global that holds its index, loaded with tag 5. See [Scripts and archives: Tags in the code](formats/scripts-and-archives.md#tags-in-the-code).

**Message file**: a `.mes` file with one `#MESSAGE n` text block per cut of a narration. See [Text and fonts: Message files](formats/text-and-fonts.md#message-files).

**Message log**: Eight short line records at the lower left of the play screen, of which the newest four are shown. See [HaKox: The message log](game/minigames/hakox.md#the-message-log).

**Message markup**: The window tags inside message texts: [Name], \n, <sN>, <wN>, <f>, <lN>, <k...> and the button tags. See [UI windows: The text markup of a message](libraries/ui-windows.md#the-text-markup-of-a-message).

**Message mode**: The setting `gMovieMode`, switched with SELECT in places of scene kind 3, under which event messages advance by themselves when their voice ends. See [Events: The message mode](scripting/events.md#the-message-mode).

**Message queue**: The ring of 16 messages that each thread owns. A message to a full queue is lost. See [The SB virtual machine: Messages](scripting/sb-vm.md#messages).

**Message window**: A window over the menu that shows a fixed pair of messages and waits for CIRCLE or CROSS. See [The main menu: Message windows, the prompt and sounds](game/main-menu.md#message-windows-the-prompt-and-sounds).

**Message.Dat**: The language text table of the minigame with 1024 entries, positions and alignments. See [HaKox: The text table](game/minigames/hakox.md#the-text-table).

**Method**: One native of an owner, a 12-byte record with name, function and minimum argument count. See [Natives: the registry](scripting/natives.md#the-registry).

**Microprogram packet**: A VIF1 packet stored ready in the executable, made of MPG codes that load a VU program from address 0, with its length in quadwords in the word before it. See [The model library: Where the programs are stored](libraries/pxy.md#where-the-programs-are-stored).

**Milestone**: A special screen after a clear, with record texts and a message window of kind 33. See [HaKox: Rewards and milestones](game/minigames/hakox.md#rewards-and-milestones).

**Minigame switch**: `sceneOverlayReset`, which loads `OV04` over the battle overlay, runs the minigame and loads `OV02` again. See [Field: The minigame](game/field.md#the-minigame).

**minigameMainLoop**: The loop at `0x00AA0C30` that runs every screen of the minigame until the exit. See [HaKox: The main loop](game/minigames/hakox.md#2-the-main-loop).

**Minimum argument count**: The third word of a method record. A call with fewer arguments raises jump key 2. See [Natives: argument errors](scripting/natives.md#argument-errors).

**Mist emitter**: Filter 27, unnamed in the game, 3D refracting particles that follow a source object. See [Screen effects: The mist emitter (27)](libraries/screen-effects.md#the-mist-emitter-27).

**MMath**: The general vector library in `src/main/m_math.c` with 76 functions, mostly single VU0 blocks. See [Math and vectors: MMath](libraries/math.md#mmath).

**MMathMakeRandomInt**: Random integer from 0 to 2^31 - 1, used by the script native `random`. See [Math and vectors: Mersenne Twister](libraries/math.md#mersenne-twister).

**Mode**: The name the actor functions give to a motion number inside a motion table (XenoActorSetMode). See [Actors: Motion channels and modes](libraries/actors.md#motion-channels-and-modes).

**Mode bits**: The flag word `modeBits` of the state block, with bits for pause, test play, demo input, lane split and others. See [HaKox: Screen modes](game/minigames/hakox.md#3-screen-modes).

**Mode key**: the key value of a line that selects the plane and record form of its sprites. See [sv: Drawing a line](libraries/sv.md#drawing-a-line).

**Mode ratio**: The strength of a gifState mode, set to 1.0 when the mode is chosen and lowered by ratioStep each frame. See [Screen effects: The status block](libraries/screen-effects.md#the-status-block).

**Mode word**: Word +0x3F4C of the event descriptor that says how an event is played (game mode, loop, audio sync, pack loaded, no name check, loose files). The source calls it `gXglCdDriveStatus`. See [Cutscenes: The mode word](scripting/cutscenes.md#the-mode-word).

**Model key**: the number a script gives a display model, the first argument of every enepc native, 0 being the player. See [Field enemies and NPCs: The enepc natives](game/field-enemies.md#the-enepc-natives).

**Model key table**: The 718-row table decodeKeyTable that gives each model key its motion key, its face motion key and two framing floats. See [The Data mode and the Database viewers: The model key table](game/database-viewer.md#the-model-key-table).

**Model list**: One of the three lists of the model viewer, each holding up to 100 offered models. See [The Data mode and the Database viewers: The menus](game/database-viewer.md#the-menus).

**Model packet**: A copy of 0x37 quadwords of the next-model block made at submit time, which the draw code reads during the flush. See [The model library: The next-model block and the packet](libraries/pxy.md#the-next-model-block-and-the-packet).

**Model program**: One of the five VU1 programs that draw `.pxy` models: Plain, Map, Break-up, Scene and E.S. battle, selected by `pxyPacketSelectMode`. See [The model library: The model programs](libraries/pxy.md#the-model-programs).

**Model seen flag**: Bit 0x02 of a byte of gSoundTableRowFlags, set when a model is offered or by the script native modelviewer.setFlag. See [The Data mode and the Database viewers: Which models are offered](game/database-viewer.md#which-models-are-offered).

**Model shadow**: A shadow drawn by the model library with the model itself, chosen by shadowKind 1, 2, 3, 8 or 9. See [Actors: Model shadows](libraries/actors.md#model-shadows).

**Model sphere**: The sphere of radius (height + 0.7 times the scale) / 2 that the viewer camera may not enter. A ray and sphere test pushes it out. See [The Data mode and the Database viewers: The camera](game/database-viewer.md#the-camera).

**Model viewer**: The part of the Data mode that shows one 3D model at a time on a backdrop with fixed lights and a free camera. See [The Data mode and the Database viewers: The model viewer](game/database-viewer.md#the-model-viewer).

**modelviewer module**: Script native module whose `setFlag` marks a model viewer record as seen. See [The Database and the Segment File: modelviewer.setFlag](game/database-and-segment-file.md#modelviewersetflag).

**monitorSetupRun**: The screen position setup. It keeps x and y offsets and a level and writes them into the display register. See [Debug tools: The screen position setup](game/debug-tools.md#11-the-screen-position-setup).

**Mono caption format**: The caption script that starts with the word `mono` and holds 16-byte cues with position and fade times, for positioned text and full-screen PNG pictures. See [Cutscenes: The cue format](scripting/cutscenes.md#the-cue-format).

**MONOTONE**: Filter 9, a greyscale made with a colour lookup table and VU1 microcode, then tinted with an HSV colour. See [Screen effects: MONOTONE (9)](libraries/screen-effects.md#monotone-9).

**MOSAIC**: Filter 5, a sprite whose texture is read through a region-repeat clamp that snaps texels to blocks. See [Screen effects: MOSAIC (5)](libraries/screen-effects.md#mosaic-5).

**Motion end action**: How a motion of a robo actor ends: loop, hold its last frame, or chain into another actor state. See [E.S. battles: Motion ends](game/es-battle.md#motion-ends).

**Motion entry**: One motion (`TiOffsetEntry`) of an offset table: version, frame range and the counts and offsets of the curve streams of each node group. See [Animation: Motion tables and entries](libraries/animation.md#motion-tables-and-entries).

**Motion entry (`XAC `, `FAC `)**: one motion, versions 1.4, 1.6, 1.7. An empty entry is 16 bytes with range 100 to −100.

**Motion kind**: The first byte of a camera entry (1 to 5): path, guide mesh, fixed offset, fixed position with aim, or fixed shot. See [Cameras: Motion kinds](game/cameras.md#motion-kinds).

**Motion link**: The cluster record that binds an actor to a motion record and a frame, so its skeleton plays the event animation. See [Cutscenes: Actors](scripting/cutscenes.md#actors).

**Motion number**: The value at +0x1E0 of the player unit that names the motion the character plays: 0 stand, 1 walk, 2 run, 3 short action, 7 throw, 0xC idle. See [Field: The motion of the character](game/field.md#the-motion-of-the-character).

**Motion pack**: A `.sme` file of the records `0x03000000` (field) or `0x03010000` (battle) that holds the motions of one or more models. See [Files and resources: The name map](architecture/files-and-resources.md#the-name-map).

**Motion pack (`XAP `) and face pack (`FAP `)**: offset tables of motion entries, version 1.2.

**Motion package**: `TiMRPackage`, 0x140 bytes embedded at +0x560 of every actor. It binds the hierarchy, motions, matrix arrays and solver bodies and runs the per-frame update. See [Animation: The motion package](libraries/animation.md#the-motion-package).

**Motion package (motionPack)**: The TiMRPackage of 0x140 bytes inside the actor record at +0x560 that the Ti library animates. See [Actors: The actor record](libraries/actors.md#the-motion-package-inside-the-record).

**Motion phase**: the number of a unit motion, the motion slot of its actor plus one, started by `unitSetMotionPhase`. Phases 1 to 3 are the standing motions. See [Battle engine: Motion phases](game/battle-engine.md#motion-phases).

**Motion state**: `TiMRState`, 0x50 bytes: flag word, speed, position, blend length, integer range and aim values. State A drives the body and state B the face. See [Animation: The motion state](libraries/animation.md#the-motion-state).

**Motion table**: the 32 bytes of section 2 that map a role (stand, walk, run, surprise, idle) to a motion number of the actor. See [Field enemies and NPCs: Section 2: the motion table](game/field-enemies.md#section-2-the-motion-table).

**Move script**: a 12-byte record of `bat\robo_mvs.bin` that drives an E.S. through position, direction and motion keys during an attack. See [Game data tables: The E.S. move scripts robo_mvs.bin](formats/game-tables.md#the-es-move-scripts-robo_mvsbin).

**Move script (MVS)**: a key track of positions, directions and motions that moves an E.S. through the air during an attack. See [Battle engine: Move scripts](game/battle-engine.md#move-scripts).

**Move script buffer**: The 10,368-byte area sbBaseBlockStorage that holds bat\robo_mvs.bin for the E.S. move scripts. See [The SB virtual machine: The move script buffer](scripting/sb-vm.md#the-move-script-buffer).

**Move script category**: one of 11 kinds of move script, such as `CATE_BLOW_UP` or `CATE_SHOT_ESCAPE`. See [Battle engine: Move scripts](game/battle-engine.md#move-scripts).

**Movement edges**: Bits 0x40000 and 0x80000 of the player unit, set in the frame where the movement starts or stops. See [Field: The movement edges](game/field.md#the-movement-edges).

**Movement request**: the section 0 record that gives a character's point-segment track its target (a point, a slot, the player, a circling point). See [Field enemies and NPCs: Section 0: the movement request](game/field-enemies.md#section-0-the-movement-request).

**Movement speed**: The options row that picks the free camera move rate from float bank A. See [The channel test program: The options page](game/test-menu.md#7-the-options-page).

**moveState**: The pattern number (0 to 7) of the sweep plane of an actor. See [sdv: the actor sweep sequence](libraries/sdv.md#the-actor-sweep-sequence).

**Movie**: A pre-rendered Sofdec stream `mov\NAME.sfd` played by `moviePlayWithCaptions` at 512 × 320 with its caption script. See [Cutscenes: Movies](scripting/cutscenes.md#movies).

**movieCopyDisplayPage**: Copies the last displayed page into the work buffer so that a fade can blend it. See [Boot, logos and title screen: Drawing a decoded picture](game/title-and-boot.md#11-drawing-a-decoded-picture).

**movieDiscChangeScreen**: Asks for the disc that the story needs and waits until it is in the drive. See [Boot, logos and title screen: The disc change screen](game/title-and-boot.md#8-the-disc-change-screen).

**movieFileRequestAlt**: Fills a request block for a host file chooser and always returns -1. See [Debug tools: Motion viewer, movie viewer and the CF light menu](game/debug-tools.md#7-motion-viewer-movie-viewer-and-the-cf-light-menu).

**movieListScreen**: The MOVIE VIEWER row. It lists `mov/sfd.lst` and plays the selected line. See [Debug tools: Motion viewer, movie viewer and the CF light menu](game/debug-tools.md#7-motion-viewer-movie-viewer-and-the-cf-light-menu).

**movieMenuRun**: The MOTION VIEWER row, a four-row menu over eight actor slots. See [Debug tools: Motion viewer, movie viewer and the CF light menu](game/debug-tools.md#7-motion-viewer-movie-viewer-and-the-cf-light-menu).

**movieTestMainLoop**: The CF LIGHT row, a second copy of the motion viewer menu. See [Debug tools: Motion viewer, movie viewer and the CF light menu](game/debug-tools.md#7-motion-viewer-movie-viewer-and-the-cf-light-menu).

**Moving background**: The animated background of the menu, started with `shardFieldInit` and drawn by `shardFieldUpdate`. See [The main menu: The moving background](game/main-menu.md#the-moving-background).

**Moving bit**: Bit 30 of the binding bits, set by the writers that start a move. A moving character is pushed aside, a standing one is an obstacle. See [Field navigation and NPC behaviours: Push kinds](game/field-movement.md#push-kinds).

**Moving floor mesh**: A mesh of group 0x05xx that travels with an elevator platform and is probed in its own frame by `mapKeepOffProbe`. See [Maps and collision: Moving floor meshes (0x500)](game/maps-and-collision.md#moving-floor-meshes-0x500). See also [Maps and field data: Moving floors](formats/maps-and-field-data.md#moving-floors-0x0500).

**Moving walkway**: A floor with kind code 0x10000 + d * 0x100 + w that pushes walkers in one of eight directions. See [Maps and collision: Floor kinds and movement](game/maps-and-collision.md#floor-kinds-and-movement).

**mrPack mode A**: The list engine of the top command menu, up to 10 entries with three visible rows. See [Battle HUD: The command lists](game/battle-hud.md#the-command-lists).

**mrPack mode B**: The list engine of the sub lists, a registry of up to 128 entries drawn in one of several layout modes. See [Battle HUD: The command lists](game/battle-hud.md#the-command-lists).

**MSCAL and MSCNT**: The VIF codes that start a VU program at a given address and resume it where it stopped. The game sends MSCAL to choose an entry and MSCNT once per batch. See [The model library: Entry points](libraries/pxy.md#entry-points).

**Music key**: The word at `0x3E4860` that holds the music of the current place. Scripts set it with `setBGM` and `changeBGM`. See [Audio: Music](architecture/audio.md#13-music).

**Music queue**: The ring of 32 commands in `src/main/soundCommand.c` that controls ADX slot 0. `soundDriverUpdate` runs it once per frame so one track fades out before the next starts. See [Audio: Music](architecture/audio.md#13-music).

**MVD record**: A twelve-word model record with a seen flag index, a number, a name, a description, a threshold, a model key and an item. See [The Data mode and the Database viewers: MVtext.bin](game/database-viewer.md#mvtextbin).

**MVtext.bin**: The file with key 0x0900000B that holds the three model lists and the texts of the model viewer. See [The Data mode and the Database viewers: MVtext.bin](game/database-viewer.md#mvtextbin).

## N

**NAKAJIMA_TEST**: The banner of the battle HUD bench in `eventViewerTest.c`. See [Debug tools: NAKAJIMA_TEST, the battle HUD bench](game/debug-tools.md#12-nakajima_test-the-battle-hud-bench).

**Name map**: `gNameMapTable`, 433 pairs that give the motion pack name of a model name. See [Files and resources: The name map](architecture/files-and-resources.md#the-name-map).

**Name plate**: The gradient bar with pointed ends under the speaker name of a screen window, greyed for an inactive speaker. See [UI windows: The name plate](libraries/ui-windows.md#the-name-plate).

**Name table**: The list of named entry positions of an image. Calls, thread starts and messages address routines and threads through it. See [The SB virtual machine: The name table](scripting/sb-vm.md#the-name-table). See also [Scripts and archives: Name table](formats/scripts-and-archives.md#name-table).

**Name tag Xp**: The halfword `Xp` at +0x0E of an Xc header that announces the 48-byte area of section names and a payload at 0x40. See [Scripts and archives: Header](formats/scripts-and-archives.md#header).

**Narrated episodes**: The picture and narration summaries of Episode I and Episode II, rows 2 and 3 of the Data menu, played by narrEvPlayEpisode. See [The Data mode and the Database viewers: The narrated episodes](game/database-viewer.md#the-narrated-episodes).

**Narrated event**: A picture show with narration and line-by-line text, played by `narrEvPlayEpisode` for the story summaries of the database screen. See [Cutscenes: Narrated events](scripting/cutscenes.md#narrated-events).

**Narration script**: a `mnu\pse\*.txt` file of `#` directives that drives an episode summary. See [Text and fonts: Script syntax](formats/text-and-fonts.md#script-syntax).

**narrEvCatPictureTest**: The NARR row. It streams two JPEG cat pictures while it types sample text. See [Debug tools: The narrated synopsis test](game/debug-tools.md#9-the-narrated-synopsis-test).

**Narrow text bytes**: The three control bytes 0x12, 0x08 and 0x10 at the start of many debug lines. They are the font command `FONT_OP_SCALE` with half width and full height. See [Debug tools: Debug text prefixes](game/debug-tools.md#debug-text-prefixes).

**Native**: A C function that scripts call by owner and method name. It receives the thread and a status word. See [The SB virtual machine: Natives](scripting/sb-vm.md#natives). See also [Natives: overview](scripting/natives.md#overview).

**Native call shape**: The arguments from left to right, the argument count, then `native` with the import index, and `push.result` when the result is wanted. See [Scripts and archives: The shape of a native call](formats/scripts-and-archives.md#the-shape-of-a-native-call).

**Native id**: The number (owner << 16) + method that linking stores for an import. It is valid only for the registry it was made from. See [The SB virtual machine: The registry](scripting/sb-vm.md#the-registry).

**Native method code table**: gNativeMethodCodeTable, 434 rows mapping an encounter code of a field enemy to a character id and respawn flags, used by selector 0x8. See [Natives: the native code tables](scripting/natives.md#the-native-code-tables).

**Native owner**: A named group of natives such as runtime, objx or bat. A place registers 22 owners. See [The SB virtual machine: The registry](scripting/sb-vm.md#the-registry). See also [From Episode II to Episode III: Native owners](architecture/from-episode-ii.md#native-owners).

**Native registry**: The owner table of 128 records and the method table of 1024 records that hold every registered native. See [The SB virtual machine: The registry](scripting/sb-vm.md#the-registry).

**Navigation mesh**: The collision triangle group of type 0x100 that the player stands on, kept in gSysHandle[0]. The path agents search it as a graph of triangles. See [Field navigation and NPC behaviours: The navigation mesh](game/field-movement.md#the-navigation-mesh).

**Navigation options**: The field altPageSize of a paged table, bits for clamping, page-local movement, horizontal lists, page buttons and disabled confirm or cancel. See [UI windows: Paged tables](libraries/ui-windows.md#paged-tables).

**Near and far rotation**: `MMathCalcRotNear` gives the shorter angle difference in [-π, π], `MMathCalcRotFar` the longer one. See [Math and vectors: Angle differences](libraries/math.md#angle-differences).

**Near camera fade**: Draw flag 0x8000000. The actor is invisible inside a radius around the camera and fades in up to 1.6 times that radius. See [Actors: Distance fades](libraries/actors.md#distance-fades).

**Near fade**: Board models closer than 3 units to the camera are drawn transparent and models closer than 1 unit are skipped, so blocks never hide the board. See [HaKox engine: Drawing](game/minigames/hakox-engine.md#drawing).

**New game configuration**: Mode 2 of the save screen, which asks for Episode II clear data and shows the options before a new game. See [Save data: The new game configuration](architecture/save-data.md#the-new-game-configuration).

**New game reset**: `newGameStateReset`, which clears the party and the image regions and gives the starting weapons. See [Save data: A new game](architecture/save-data.md#a-new-game). See also [UI windows: Party rosters and the new game reset](libraries/ui-windows.md#party-rosters-and-the-new-game-reset).

**New item marker**: A text (message 122) drawn beside a buy-list entry that the shop has never listed before. It comes from the bit rows of gSeVoiceBitRowTemplate. See [Shop: Items that are new](game/shop.md#items-that-are-new).

**Next place**: The place and entry stored by `setNextMap` and used by `jumpToNext` and by the skip of the pause menu. See [Events: Script requests](scripting/events.md#script-requests).

**Next-model block**: The global block (gPxyModelRenderStateStorage) that setters fill for the next model before it is submitted. See [The model library: The next-model block and the packet](libraries/pxy.md#the-next-model-block-and-the-packet).

**Next-window settings**: The 0x14-byte block `movieAuxBlock` that holds the values of `HearReserve`, `ScaleReserve` and `PosReserve` for the next window. See [Events: The message block](scripting/events.md#the-message-block).

**Nine-piece frame**: The balloon frame drawn from a 48 by 48 pixel area of the font texture with 16-pixel corners and stretched edges. See [UI windows: The balloon frame and its tail](libraries/ui-windows.md#the-balloon-frame-and-its-tail).

**nj layer**: The small 2D library of planes and strings that the battle HUD, the database screens and the sound screens use to draw flat parts on top of the 3D scene. Its core files are called njPlane.euc.c and njString.euc.c in the game's assert strings. See [nj 2D layer](libraries/nj.md).

**nj tag**: A markup tag in angle brackets of the nj string layer that is translated into font commands. See [Fonts and text drawing: The nj string layer](libraries/fonts-and-text.md#the-nj-string-layer).

**njDataText.bin**: The file with key 0x0900000A that holds the texts, the Data menu rows, the chapter table and the scene tables of the Data mode. See [The Data mode and the Database viewers: The data file](game/database-viewer.md#the-data-file).

**Node**: One skill board ability, a halfword of type and value. See [Party and growth: Node tables](game/party-and-growth.md#node-tables).

**Node block**: per-node part of a stream: channel mask, mode, curves.

**Node table**: The attach-point table of a model, indexed or keyed by id, read by `tiMRPackageGetNodeMatrix` and `tiMRPackageGetNodePoint`. See [Animation: Node tables and attach points](libraries/animation.md#node-tables-and-attach-points).

**Noise table**: The 1027 fixed samples between -0.5 and 0.5 that sefNoiseNext reads in a ring of 1024. See [Effect drawing: Noise and random numbers](libraries/sef-drawing.md#noise-and-random-numbers).

**Not sellable flag**: Bit 0x20 of an item record (ITEM_NOT_SELLABLE) that keeps the item out of the sell lists. See [Shop: Which entries are kept](game/shop.md#which-entries-are-kept).

**Notice box**: The 0x2B0-byte `SeSoundObject` that sizes a titled text box to its text and centres it on the screen. See [The Database and the Segment File: The notice box](game/database-and-segment-file.md#the-notice-box).

**Noticed motion**: Motion 3, played in full facing the player when a character notices them, before the chase starts. See [Field navigation and NPC behaviours: Shared pattern](game/field-movement.md#shared-pattern).

**Noticing record**: The section 5 record of kind 18 whose handler tests whether the character sees the player. See [Field navigation and NPC behaviours: Noticing the player](game/field-movement.md#noticing-the-player).

**Number code**: Control code 17, a record that prints a number in radix 2, 10, 16 or as a float. See [Fonts and text drawing: The marks and the number codes](libraries/fonts-and-text.md#the-marks-and-the-number-codes).

**Number record**: A plane used as the anchor for a row of digit pictures drawn by the four number functions of njPlane.c. See [nj 2D layer: Digit rows and number records](libraries/nj.md#digit-rows-and-number-records).

## O

**Object animation**: An .xst file of clusters of animated values that places a model without hierarchy, builds its part matrices and drives its alpha, shadow and draw switches. See [Actors: Object animation (.xst)](libraries/actors.md#object-animation-xst).

**Obstacle channel**: One of the 128 records of 0x40 bytes in gStreamChannelTable that describes a body the path agents must avoid. Every bound actor and the player get one. See [Field navigation and NPC behaviours: Obstacle channels](game/field-movement.md#obstacle-channels).

**Offset table**: A counted table of byte offsets (count at +8, offsets from +0xC) used for the motion tables of the `.xap` files. See [Animation: Motion tables and entries](libraries/animation.md#motion-tables-and-entries). See also [The Database and the Segment File: Offset tables](game/database-and-segment-file.md#offset-tables).

**Older script layouts A, B, C**: three earlier record-table forms (event end time 0x400) still on the disc.

**Opcode**: One of the 99 instruction numbers 0x00 to 0x62 of the SB byte code. Its length comes from sbOpLengthTable. See [The SB virtual machine: Instruction set](scripting/sb-vm.md#instruction-set).

**Open animation**: The slide and fade with which the panels of the HUD enter the screen when a front end starts. See [Battle HUD: The open animation](game/battle-hud.md#the-open-animation).

**Open edge**: A triangle edge with neighbour -1, the border of a mesh. Movement across it is treated as hitting a wall. See [Maps and collision: Triangles](game/maps-and-collision.md#triangles).

**Opening tick**: The counter `openingTick` that grows by two per frame up to 0xFF and staggers the fade-in of the parts of the menu. See [The main menu: One frame of the menu](game/main-menu.md#one-frame-of-the-menu).

**Operand stack**: The 128 words of each thread that hold operands, locals, frame headers and native arguments. See [The SB virtual machine: The stack](scripting/sb-vm.md#the-stack).

**Option entry**: A number that selects which option a row of an options list changes, which value text and which help text it shows. See [Save data: Option entries](architecture/save-data.md#option-entries).

**Option list**: The two-column list of option names and values drawn by `optionListDraw`. See [The main menu: Option lists](game/main-menu.md#option-lists).

**Options block**: The bytes 0x28 to 0x47 of the save image that hold the sound mode, subtitles, vibration, cursor memory, language, movie mode and screen position. See [Save data: The options](architecture/save-data.md#the-options).

**Options page**: Page 9, the game options kept in the save image. See [The main menu: The options page](game/main-menu.md#the-options-page).

**OptionState**: The save image of the minigame (`0xF620` bytes) with unlock bits, best records, options and ten saved boards. See [HaKox: The option block and the save image](game/minigames/hakox.md#9-the-option-block-and-the-save-image).

**Orbit**: A position move of the timed channels that blends angle and distance around the staging point instead of a straight line. See [Cameras: One frame of the channels](game/cameras.md#one-frame-of-the-channels).

**Orbit request**: Section 0 requests 8 and 9, which circle a slot or the player by turning the pending goal offset a little every frame. See [Field navigation and NPC behaviours: Following the goal](game/field-movement.md#following-the-goal).

**Order score**: `(100 - speed) * delay + 1 to 9`, the value by which the units of a round are sorted, lowest first. See [E.S. battles: Building a round](game/es-battle.md#building-a-round).

**Ordinary front end**: The HUD entry points of the ordinary battle, `sceneSystemsInit` with the update `sceneFrameUpdate` and the draw callback `sceneDrawLayers`. See [Battle HUD: The ordinary front end](game/battle-hud.md#the-ordinary-front-end).

**Output mode**: The SNDF command pair sent by `soundDriverSetOutputMode(1)` and `(0)`, most likely a pause and resume of the SNDF voices. The pause menu, save points and shops send it. See [Audio: Pause, menus and scene changes](architecture/audio.md#17-pause-menus-and-scene-changes).

**Output row**: A row on most pages whose handler is an empty function. See [The channel test program: Defaults and the Reset row](game/test-menu.md#defaults-and-the-reset-row).

**OV01**: The overlay with the device check, the credit pictures and the title screen. It is also embedded in the main executable at 0x00A80000. See [Boot, logos and title screen: The overlays](game/title-and-boot.md#2-the-overlays-and-the-title-loop).

**OV04**: The overlay file loaded at `0x00A80000` that holds the whole minigame. See [HaKox: How the overlay is entered and left](game/minigames/hakox.md#1-how-the-overlay-is-entered-and-left).

**Overlay**: One of the program files `OV01.OVL`, `OV02.OVL` and `OV04.OVL` loaded at `0xA80000` by `xglCdLoadOverlay`. OV01 is also part of the main executable. See [Files and resources: Overlays](architecture/files-and-resources.md#overlays).

**Overlay list**: A list of up to 32 batches of large scenery models drawn apart from the sorted list. These models are also the shadow receivers. See [The model library: The batch lists](libraries/pxy.md#the-batch-lists).

**Overlay slot**: The EE memory at `0x00A80000` into which `xglCdLoadOverlay` loads one overlay file at a time. See [Memory: The EE memory map](architecture/memory.md#the-ee-memory-map). See also [Boot, logos and title screen: The overlays](game/title-and-boot.md#2-the-overlays-and-the-title-loop).

**Override camera**: Entry 4 of the camera table of an effect, taken when bits 8 or 9 of the request word at +0x28 are set. See [sdv: choosing a camera](libraries/sdv.md#choosing-a-camera).

**Override handler**: the runtime callback that replaces all section handlers of a slot while a talk, a reaction rule, a reset or script control runs. See [Field enemies and NPCs: The runtime record](game/field-enemies.md#the-runtime-record).

**Owner**: The module name of a group of natives, such as runtime, bat or mm. See [Natives: the registry](scripting/natives.md#the-registry).

**Owner group effect**: An effect that hits several targets in one step. It has one shared record and one record per target, each started one delay later. See [sef: Owner group effects](libraries/sef.md#owner-group-effects).

## P

**Pack**: `xglMcImagePack`, which copies the game state into the save image and stores the checksum before a write. See [Save data: Pack and unpack](architecture/save-data.md#pack-and-unpack).

**Pack record**: A 0x14-byte record of the unpacked pack: a kind (1 actor resource, 2 character model, 3 effect, 4 nothing) and four offsets. See [Cutscenes: Records of the pack](scripting/cutscenes.md#records-of-the-pack).

**Packet**: The per-frame list of DMA tags, VIFcodes and GS data that the game builds in main memory and sends to VIF1 at the end of the frame. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**Packet buffer**: The DMA buffer that all VIF1 data of a frame is written into. Draw passes stop when it is 85 percent full. See [The model library: Caches and packet helpers](libraries/pxy.md#caches-and-packet-helpers).

**Packet buffers**: The two halves of the DMA chain memory from `0x00B00000` to `0x00E00000` that the game writes and the hardware reads in turn, one frame each. See [Memory: Packet buffers](architecture/memory.md#packet-buffers).

**Packet half**: One of the two 1.5 MiB buffers at 0x00B00000 and 0x00C80000 that hold the packet being written and the packet being drawn. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**Packet send mode**: The debug flag xglPacketSendMode that turns on the packet overflow assertion of xglPacketMove. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**Packet table**: `gSdvPacketTable`, 16 flare heads and 64 image records with claim flags and cursors. See [sdv: the tables](libraries/sdv.md#the-tables).

**Pad menu helpers**: The update and draw functions of `src/main/debugPadMenu.c` for small debug menus over pad records. Nothing in the source calls them. See [Debug tools: The pad menu helpers](game/debug-tools.md#the-pad-menu-helpers).

**Pad override**: `sdvSpecialBuf`, a synthetic controller state that replaces the controllers for one frame of camera control. See [xgl: The controller modes](libraries/xgl.md#the-controller-modes).

**PAD_SOFT_RESET**: L1, R1 and SELECT held with START pressed. The game loop, the movie player, the event player and the screen position setup use it. See [Debug tools: What can be reached](game/debug-tools.md#2-what-can-be-reached).

**PadData**: The two `PadRecord`s of `0x80` bytes at `0x004B3470` that hold the decoded state of controller ports 0 and 1. See [xgl: Controllers](libraries/xgl.md#controllers).

**PadRecord**: The record of one controller port: raw packet, set-up state, four button words with edges, sticks, pressures, repeat settings and motor bytes. See [xgl: The pad record](libraries/xgl.md#the-pad-record).

**Page (message)**: A run of whole lines of a message text shown at once, three rows in the dialogue window and two in a field balloon. See [UI windows: Setting up and laying out a window](libraries/ui-windows.md#setting-up-and-laying-out-a-window).

**Page cursor**: The small bobbing marker after the last character of a page while the window waits. See [UI windows: The page cursor](libraries/ui-windows.md#the-page-cursor).

**Page jump source**: The setting of a list cursor that lets LEFT and RIGHT or the right stick move the window by a whole page. See [The Data mode and the Database viewers: One step](game/database-viewer.md#one-step).

**Page mark**: One of the full-width characters ●, ■ or ▲ (EUC 0xA1FC, 0xA2A3, 0xA2A5) that ends a page of the battle message window. See [The Database and the Segment File: The message window](game/database-and-segment-file.md#the-message-window).

**Page record**: The 0xB0-byte `SaveLoadPage` record of one menu page with its step, lists, fades and cursors. See [The main menu: The page record](game/main-menu.md#the-page-record).

**Page stack**: The ten-entry stack of table roots that lets Circle enter a child page and Cross go back. See [The channel test program: Data model](game/test-menu.md#data-model).

**Page step**: The numbered state of a page that decides which list is active and how the pad is read. See [The main menu: Entering a page](game/main-menu.md#entering-a-page).

**Page swap**: xglRenderSwapBase, which rotates the frame pages after the wait in the page swap mode or adds the stretch pass in the scaled mode. See [Rendering pipeline: The page swap](architecture/rendering.md#the-page-swap).

**Page swap mode**: The display mode with two 512 x 448 32-bit buffers that change roles every frame, used by the event viewer. See [Rendering pipeline: The page swap](architecture/rendering.md#the-page-swap).

**Page switch**: L2 and R2 stepping the main list cursor and opening the page of the new entry with `func_00227450`. See [The main menu: Switching pages with L2 and R2](game/main-menu.md#switching-pages-with-l2-and-r2).

**Page tabs**: The row of page markers in the menu header that shows the current page and where L2 and R2 lead. See [The main menu: Help bar, page tabs and scroll bar](game/main-menu.md#help-bar-page-tabs-and-scroll-bar).

**Paged table**: The 0x3C-byte list record of the menus (PagedTable) with entries, cursor, pages, navigation options, sounds and highlight pulse. See [UI windows: Paged tables](libraries/ui-windows.md#paged-tables).

**Pair code**: The shared caption line played when the strategy of two E.S. changes at once. See [E.S. battle commands: Which line plays](game/es-battle-commands.md#which-line-plays).

**Pair list**: A list in `soundSongPairLists` with one size pair per bank slot for a layout mode. The sums of its columns equal the SNDF work size and work address, so it most likely divides driver and sound memory. See [Audio: Sound layout modes](architecture/audio.md#7-sound-layout-modes).

**Pair table**: The 2-byte records of curve and frames for each pair of camera entries, plus the default pair, after the entries in `gCameraBlock`. See [Cameras: The pair table](game/cameras.md#the-pair-table).

**Paired item**: A weapon that occupies both E.S. weapon slots. See [Party and growth: Putting an item on](game/party-and-growth.md#putting-an-item-on).

**Paired record**: two records per sprite where the first writes a mask image into frame alpha and the second blends by that alpha. See [sv: Paired records](libraries/sv.md#paired-records).

**Palette offset**: The value added to the colour table base for each picture group of the atlas. See [Fonts and text drawing: Palettes](libraries/fonts-and-text.md#palettes).

**PAM chunk**: the parts animation of a map, records with a part matrix index, a time range and curves. See [Models and textures: The PAM chunk](formats/models-and-textures.md#the-pam-chunk).

**Panel ring**: The wrap-around arrangement of the scene list panels when three or more entries are listed. See [Shop: Scrolling](game/shop.md#scrolling).

**Parameter block**: The words from 0x250 to 0x2DC of the scratchpad that hold the tracks and flags of the line being stepped. See [Effect drawing: The parameter block](libraries/sef-drawing.md#the-parameter-block).

**Part**: One drawable piece of a model with its own flags, matrix index, layer, style level and bounding sphere. See [The model library: Parts](libraries/pxy.md#parts). See also [Models and textures: Parts](formats/models-and-textures.md#parts).

**Part distance fade**: Draw flag 0x40000000. Parts of the map model that come close to the camera fade out through partAlpha. See [Actors: Distance fades](libraries/actors.md#distance-fades).

**Part matrix**: The matrix that places one geometry record in the model. Parts with part flag 0x8 are lit in the space of their part matrix. See [The model library: Joint and part matrices](libraries/pxy.md#joint-and-part-matrices). See also [Models and textures: Matrices and joints](formats/models-and-textures.md#matrices-and-joints).

**Part range**: one of the two records at 0x4B0 that split the parts into opaque and translucent ones. See [Models and textures: Part ranges](formats/models-and-textures.md#part-ranges).

**Part scale**: the scale taken from the height of an actor that makes effect sprites grow with the actor. See [sv: The part scale](libraries/sv.md#the-part-scale).

**Part state**: `XrgPartsState`, 12 bytes per animated part: flag bits (0x1 holds at the end), time and weight (playback speed). See [Animation: Part states](libraries/animation.md#part-states).

**Part style**: A quadword sent to VU1 for each part that tells the program how to draw it, for example as a shadow receiver or a Z-write part. See [The model library: Flags for one part](libraries/pxy.md#flags-for-one-part).

**Particle**: A small falling and shrinking copy of a character marker, one of 32 pool entries, used for landings, appearances, pushes and removals. See [HaKox engine: Particles](game/minigames/hakox-engine.md#particles).

**Particle record**: The 32-byte random start values of one particle (5000 in all), taken in runs from a ring. See [sef: Emitters, emissions and particle records](libraries/sef.md#emitters-emissions-and-particle-records).

**Parts animation (PAM)**: Animation of model sub-parts without a skeleton: records of 24 curves per part with start and end times, played by `xrgPartsAdvance`. See [Animation: Parts animation](libraries/animation.md#parts-animation).

**Parts model**: A model without skeleton whose sub-pack has a parts animation block. Its part matrices are moved by the parts animation instead of a hierarchy. See [Actors: Parts models](libraries/actors.md#parts-models).

**Party page**: Page 6, where the player sets the leader with SQUARE and swaps two members of a roster. See [The main menu: The party page](game/main-menu.md#the-party-page).

**Party panel**: One of the three panels at the lower right that show a party member's name, HP, EP and break gauge, or the E.S. points in the E.S. battle. See [Battle HUD: The party panels](game/battle-hud.md#the-party-panels).

**Party roster**: One of the two lists of gBattleRosterTable, roster 0 for characters (at most 7) and roster 1 for the E.S. (at most 4). See [UI windows: Party rosters and the new game reset](libraries/ui-windows.md#party-rosters-and-the-new-game-reset).

**Party row**: The line at z = +40 where the party E.S. are placed at the start. See [E.S. battles: The layout of a battle](game/es-battle.md#the-layout-of-a-battle).

**Party update**: `gameLoopFrameUpdate`, which loads the resource files of the party and the leader's streams after a party change. See [Save data: The party update](architecture/save-data.md#the-party-update).

**Password**: A text that encodes a board as a bit stream, written as glyphs with one check glyph per line and a count glyph. See [HaKox: Passwords](game/minigames/hakox.md#12-passwords).

**Path agent**: One of the 32 records of 0xB0 bytes in gPointSegmentTable that walks one character to a goal across the map collision triangles. The source calls it a point segment or a track actor. See [Field navigation and NPC behaviours: The agent record](game/field-movement.md#the-agent-record).

**Path block**: A list of two or three path tables in record group 0xC00, chosen by the record id of a kind 1 entry: key path, camera path and optional aim path. See [Cameras: Motion kind 1: the path](game/cameras.md#motion-kind-1-the-path).

**Path buffer**: The 0x900-byte buffer of each path agent: 128 path points, the avoidance block and the triangle index of each point. See [Field navigation and NPC behaviours: The path buffer](game/field-movement.md#the-path-buffer).

**Path-end ghost**: The half-transparent copy of a gimmick drawn at the far end of its path. See [HaKox engine: The 3D pool](game/minigames/hakox-engine.md#the-3d-pool).

**Patrol**: The behaviour program of kind 33 that walks between the waypoints of section 9 in a loop or back and forth. See [Field navigation and NPC behaviours: Patrol (33)](game/field-movement.md#patrol-33).

**Pause (behaviour)**: the stop after a number of legs, playing motion entry 0 or, for enemies at random, entry 4 for a given number of frames. See [Field enemies and NPCs: Pauses and the two idle motions](game/field-enemies.md#pauses-and-the-two-idle-motions).

**Pause menu**: `gameLoopStartMenuUpdate`, the START pause of the field. It stops the scene update and the sound and keeps the pause out of the play time. See [Field: The pause menu](game/field.md#the-pause-menu).

**Payload sections**: The model and texture that the logo overlay loads into `gXcPayloadBuffer` at boot and that the shard field draws. See [Party and growth: Setting up](game/party-and-growth.md#setting-up).

**pe effect**: A battle effect (kind 0). Battle code builds its key from a unit category and an event number. See [sef: Kinds and prefixes](libraries/sef.md#kinds-and-prefixes).

**Pending goal offset**: An offset added to the position of a followed actor, agent or channel to form the goal, optionally turned by its facing (bits 0x400 and 0x800). See [Field navigation and NPC behaviours: Following the goal](game/field-movement.md#following-the-goal).

**Pending save**: The clean pose kept so that the waves do not accumulate from frame to frame. See [Cameras: The pending save](game/cameras.md#the-pending-save).

**Phase**: The wait, pay out and finish steps that every result screen mode goes through. See [Party and growth: The pages and modes](game/party-and-growth.md#the-pages-and-modes).

**Pick cursor**: The second cursor on the roster cards that holds the first member of a swap or the caster of an ether. See [The main menu: The roster lists](game/main-menu.md#the-roster-lists).

**Pick kind**: The target choice of bat.tgtGet, 0 to 7. See [Natives: the bat module](scripting/natives.md#the-bat-module).

**Pick mode**: The choice of robo.search, 0 to 17. See [Natives: the robo module](scripting/natives.md#the-robo-module).

**Pickup bitmap**: the save bits, one per item key, that mark an item in the field as collected forever. See [Map units: Collecting an item](game/map-units.md#collecting-an-item).

**Pickup flags**: The 1024 bits of `gSaveBitmapB` set when an item object of the field is collected. See [Events: Flags](scripting/events.md#flags).

**Picture cue**: a cue at x 0 and y 0 whose text names a PNG of 512 by 320 drawn over the movie. See [Movies, images and icons: 3.7 The cue format](formats/movies-images-and-icons.md#37-the-cue-format).

**Picture pack**: the table-plus-pieces layout of `credit.bin`, `diskchg.bin`, `monitor.bin` and `icon.bin`. See [Game data tables: Picture packs](formats/game-tables.md#picture-packs).

**Pilot link**: The one or two characters of roster 0 bound to an E.S. of roster 1. The result screen of an E.S. battle pays them. See [Party and growth: Pilots and the E.S.](game/party-and-growth.md#pilots-and-the-es).

**Pitch**: Elevation angle of a direction, `srsAtan2(-dy, horizontal length)`. See [Math and vectors: Axes, headings and pitch](libraries/math.md#axes-headings-and-pitch).

**Place**: A numbered area of the game world from 0 to 9999, with a resource file and a script of its own. The current place number is at +0x8 of the game loop block. See [Events: Places](scripting/events.md#places). See also [Maps and field data: Place lists](formats/maps-and-field-data.md#place-lists-cfnnnnt).

**Place 7600**: A save place whose saves are counted separately and are loaded at place 1440 with story progress 366. See [Save data: Clear data and place 7600](architecture/save-data.md#clear-data-and-place-7600).

**Place change request**: `valueSlotChangeRequest` or `valueSlotChangeToPosition`, which store the new place and start leaving the old one. See [Field: The requests](game/field.md#the-requests).

**Place list**: the CRLF text file cf\NNNN.t naming the map, models, enemies, motion packs, effects and sound banks of a place. See [Maps and field data: Place lists](formats/maps-and-field-data.md#place-lists-cfnnnnt).

**Place mode**: the character after "map" in a place list, 0 to 6 or one of the letters TDBERMG. See [Maps and field data: The map line](formats/maps-and-field-data.md#the-map-line).

**Place number**: The value that names the place script, kept in the field resetCombo of the game loop block. The default is 7000. See [The SB virtual machine: Where scripts come from](scripting/sb-vm.md#where-scripts-come-from).

**Place resource file**: The text file `cf\xx\NNNN.t` (or `cf\NNNN.t`) that names the map, characters, enemies, models, motions, effects, event and map sounds of a place. It is parsed by `effectScriptParse`. See [Events: The place resource file](scripting/events.md#the-place-resource-file).

**Place script**: The file cf\xx\NNNN.sb loaded into the 80 KB buffer 0 for the current place. Its first thread sets the place up. See [The SB virtual machine: Scripts of a place](scripting/sb-vm.md#scripts-of-a-place). See also [Events: Starting the place script](scripting/events.md#starting-the-place-script). See also [Scripts and archives: The place scripts](formats/scripts-and-archives.md#the-place-scripts).

**Placed record**: an effect record with flag 0x1000000 that has its own rotation, position and scale matrix. See [sv: The effect record as the layer sees it](libraries/sv.md#the-effect-record-as-the-layer-sees-it). See also [HaKox: Placed records](game/minigames/hakox.md#placed-records).

**Placeholder bank**: A 2,048-byte bank without samples or link whose cues are silent, 33 on the disc. See [Sound files: DTPK banks](formats/sound.md#dtpk-banks).

**Placement matrix**: The matrix a special key table finds for its position kind, used as a local frame by effects with keys in a fixed range. See [sdv: key tables](libraries/sdv.md#key-tables).

**Placement record**: The cluster record that shows an actor and sets its position, rotation, scale, node matrices and opacity for the frame. See [Cutscenes: Actors](scripting/cutscenes.md#actors).

**Plain box**: The frame of text flag 0x80 windows (system box, item notice, debug selector), a blended box in the window rectangle. See [UI windows: Drawing a screen window](libraries/ui-windows.md#drawing-a-screen-window).

**Plain program**: Model program 0, used for lit models when no other mode applies and for the VU1 setup of each camera. See [The model library: The model programs](libraries/pxy.md#the-model-programs).

**Planar shadow**: A shadow made by flattening the model onto a horizontal plane at a given height. See [The model library: Planar shadows](libraries/pxy.md#planar-shadows).

**PLANE**: Filter 36, one full-screen colour sprite, called Fog by the scripts. See [Screen effects: PLANE (36)](libraries/screen-effects.md#plane-36). See also [Maps and field data: Vertices and planes](formats/maps-and-field-data.md#vertices-and-planes).

**Plane (NjPlane)**: One screen rectangle with position, size, RGB tint, opacity level, depth and mode bits, drawn as a filled rectangle or as a picture of the font texture. See [nj 2D layer: The plane record](libraries/nj.md#the-plane-record).

**Plane group**: The 0x370-byte record of one portrait of the turn order lane, with its planes, position, target and activity mode. See [Battle HUD: The plane group](game/battle-hud.md#the-plane-group).

**Plane level**: The opacity of a plane, 0 to 127, scaled by the global font alpha scale before it reaches the GS. See [nj 2D layer: Screen coordinates, depth and transparency](libraries/nj.md#screen-coordinates-depth-and-transparency).

**Plane mode bits**: Bits of a plane that choose the cell size, mirroring, cutting to bounds and the additive blend. See [nj 2D layer: Mode bits](libraries/nj.md#mode-bits).

**Play session**: The call of `Game()` that runs from the title to the return to the title, with every place, battle, menu and minigame inside it. See [Field: The play session](game/field.md#the-play-session).

**Play state**: The word at offset 0x24 of a request block. 0 attaches the effect to its actors and any other value places it with the vectors of the request. See [sef: The request block](libraries/sef.md#the-request-block).

**Play time**: Real time since the new game started, kept as a start time in seconds and moved forward by every pause. See [Save data: Play time](architecture/save-data.md#play-time).

**Player unit**: The map unit with key 0 and kind 1 that the player controls. Its update function is `playerFrameUpdate`. See [Field: The player unit](game/field.md#the-player-unit).

**Playlist**: A list of ADX files that a sound slot plays one after the other without a gap, as on the intermission screen. See [Audio: ADX sound slots](architecture/audio.md#14-adx-sound-slots).

**PNG reader**: The three functions `pngContextInit`, `pngContextReadInfo` and `pngContextReadImage` at the end of the zlib zone, which decode a PNG file already in memory with a caller-provided work area. See [Runtime libraries: zlib and libpng](architecture/runtime-libraries.md#zlib-and-libpng).

**Point (sef)**: One particle of a line, a sprite or a small model with its own motion, orientation, colour and life. 1100 point records of 0x270 bytes exist. See [Effect drawing: Points](libraries/sef-drawing.md#points).

**Point allocator**: The ring of free point numbers in sefPtFreeSlots that sevAllocPtAllocator takes from and sevFreePtAllocator gives back to. See [Effect drawing: The point allocator](libraries/sef-drawing.md#the-point-allocator).

**Point source**: A cue record whose volume falls from a level at its position to a level at the edge of its radius as the listener moves away. See [Audio: The cue list](architecture/audio.md#12-the-cue-list).

**Point wind**: One of four wind sources of `tiWindPointTable` that pushes away from a position. See [Animation: Wind sources](libraries/animation.md#wind-sources).

**Pointer ring**: The ring of twelve 40 x 40 pieces turning 3 degrees per frame around a point set by a battle script. See [The Database and the Segment File: The pointer ring](game/database-and-segment-file.md#the-pointer-ring).

**Pool**: The general allocator of `src/main/poolBlock.c` over one large region, normally `0x00E00000` to `0x02000000`. Blocks, used or free, form one doubly linked list in address order and sizes are counted in 64-byte units. Only one pool exists at a time and `poolInit` drops the old content. See [Memory: The pool](architecture/memory.md#the-pool).

**Pool block**: a block of the model pool allocated for a unit's models and textures. See [Battle engine: Model loading and pool blocks](game/battle-engine.md#model-loading-and-pool-blocks).

**Pool tag word**: A word in the 0x40-byte header of a pool block. Word 0 holds the resource key of the file in the block and word 1 the role of the block. See [Files and resources: The load command](architecture/files-and-resources.md#the-load-command).

**Portal**: A triangle edge shared with a neighbour triangle. Path waypoints are placed at portal midpoints. See [Field navigation and NPC behaviours: The navigation mesh](game/field-movement.md#the-navigation-mesh).

**Portrait cell**: A 32-pixel-wide character face cut from the atlas by the functions of `fontGlyph.c`. See [Fonts and text drawing: Portrait cells](libraries/fonts-and-text.md#portrait-cells).

**Pose route**: the route of type 7 whose 32-byte entries add a pose (frames, motion entry, facing) at each point. See [Field enemies and NPCs: Routes (types 4, 5 and 7)](game/field-enemies.md#routes-types-4-5-and-7).

**POSITION command**: Control code 8, which sets x, y, depth or offsets according to a flag byte. See [Fonts and text drawing: Control codes](libraries/fonts-and-text.md#control-codes).

**Position kind**: A number in a track header that names the point an effect position is relative to, such as the camera, the source, the target or a model point. See [Effect drawing: Position kinds](libraries/sef-drawing.md#position-kinds).

**Preview picture**: The 128 by 112 JPEG mnu\umn\N.jpg of a scene list entry, decoded to 4 bytes per pixel and drawn at 80 by 70 pixels. See [Shop: The panels](game/shop.md#the-panels).

**Print queue**: A 0x244C-byte buffer of text records that `xglFontPrint` fills and `xglFontFlush` empties. See [Fonts and text drawing: The print queue](libraries/fonts-and-text.md#the-print-queue).

**Private pool (0x980000)**: The 1 MiB memory pool at 0x980000 that the shop, the scene list and the main menu create for the time they are open. See [Shop: Opening and closing the shop](game/shop.md#opening-and-closing-the-shop).

**Probe points**: The 51 points of an actor model that effects read as positions of the source, target and other actors. See [Effect drawing: The actor entry table](libraries/sef-drawing.md#the-actor-entry-table).

**Profile**: The milliseconds of seven parts of the field frame kept in the game loop block, printed by an uncalled function. See [Field: The profile](game/field.md#the-profile).

**Profile slot**: One of 32 named timers of pxyProfile.c that measure frame sections with EE timer 1. See [Rendering pipeline: Profiling](architecture/rendering.md#profiling).

**Program counter (SB)**: The byte offset of the next instruction inside the byte code of an image, stored at +0x00 of a thread. See [The SB virtual machine: The code table and the byte code](scripting/sb-vm.md#the-code-table-and-the-byte-code).

**Progress curve A and B**: Camera curves of kinds 4 and 5, an ease-out and an ease-in built by three-level integer interpolation. See [Math and vectors: Progress curves](libraries/math.md#progress-curves).

**Progress value**: The number every threshold of the Data mode is compared with. It is the story progress of the loaded save, or 393 when the save counts as a cleared game. See [The Data mode and the Database viewers: The state machine](game/database-viewer.md#the-state-machine).

**Progress variant**: The swap of Dinah pictures and lines by the story progress tier from saveProgressTierGet. See [E.S. battle commands: Variants by story progress](game/es-battle-commands.md#variants-by-story-progress).

**Projected shadow**: A shadow made by drawing a model into a texture from the light and projecting it onto the receiver models. See [The model library: Projected shadows](libraries/pxy.md#projected-shadows).

**Projection with clip flags**: `_CurRotTransPersClipScreen` transforms, clips against w, divides and returns the clip bits. See [Math and vectors: Projection and clipping](libraries/math.md#projection-and-clipping).

**Proportional copy**: images 576 to 959 of plane 0, the second picture of glyphs 0 to 383 used for proportional spacing. See [Text and fonts: The proportional copy](formats/text-and-fonts.md#the-proportional-copy).

**Proportional glyph**: A glyph drawn from the image set that lies 0x240 images further on, with the width of its span. See [Fonts and text drawing: Proportional widths](libraries/fonts-and-text.md#proportional-widths).

**Provoke**: status 2 of row 0, which makes an enemy attack the unit that inflicted it. See [Battle rules and flow: Two rows of 32](game/battle.md#two-rows-of-32).

**Pulse counter**: `gBlockStatusBits`, a 16-bit menu frame counter with three derived sine waves from 0 to 128 used for blinking cursors and highlights. See [xgl: The pulse counter](libraries/xgl.md#the-pulse-counter).

**Push**: A moving gimmick that meets a character pushes it out of its way, with a sound, a voice and particles. A gimmick moving up launches the character. See [HaKox engine: Moving a gimmick](game/minigames/hakox-engine.md#moving-a-gimmick).

**Push curve**: A `VectorRows` key track that moves an actor along a direction over time, used for knockback and the escape. See [E.S. battles: Push curves](game/es-battle.md#push-curves).

**Push kind**: How a body reacts when a mover runs into it: solid, standing, pushed both ways, or giving way completely. See [Field navigation and NPC behaviours: Push kinds](game/field-movement.md#push-kinds).

**Push out of walls**: The optional step (bit 0x100) that moves a walker away from walls closer than its radius, using a flood fill over nearby triangles. See [Maps and collision: Pushing out of walls](game/maps-and-collision.md#pushing-out-of-walls).

**Push weight**: The w of the push vector of a character, which decides how a push from the player is shared between the two bodies. See [Field navigation and NPC behaviours: The player's slide](game/field-movement.md#the-players-slide).

**pxy header**: The block at the start of a .pxy model with its flags, counts, bounding sphere and the offsets of all tables. See [The model library: The pxy header](libraries/pxy.md#the-pxy-header).

**pxy model**: A model file of the game. It holds a header, parts, geometry records with VU1 geometry entries, joint matrices, animated value tracks and an optional txy texture block. See [The model library: Model data](libraries/pxy.md#model-data). See also [Models and textures: PXY models](formats/models-and-textures.md#pxy-models).

## Q

**Q15 progress**: Fixed point progress where 0 to 32767 stands for 0 to nearly 1. See [Math and vectors: Progress curves](libraries/math.md#progress-curves).

**Quadword copy macros**: Macros in `include/quadword.h` that copy or clear 128-bit vectors and matrices with `lq` and `sq`. See [Math and vectors: Quadword copies](libraries/math.md#quadword-copies).

**Quantity step**: The sub state of a shop list where the player chooses how many items to buy or sell with UP, DOWN, LEFT and RIGHT. See [Shop: Buying and selling](game/shop.md#buying-and-selling).

**Quaternion**: A `Vector4` with the vector part in x, y, z and the scalar part in w. See [Math and vectors: Quaternions](libraries/math.md#quaternions).

**Quaternion matrix rows**: The three rows 1 - 2(y² + z²) and so on that `vu0QuatToMatrix` stores. See [Math and vectors: Quaternion to matrix and back](libraries/math.md#quaternion-to-matrix-and-back).

**Queued command**: BattleCommand, a command in the unit command queue with its kind, record, entry and target. See [Battle rules and flow: The two kinds of command](game/battle.md#the-two-kinds-of-command).

**queuePush**: Adds a command to the queue when it has a technique and the EN covers it together with the queued commands. See [E.S. battle commands: The command queue](game/es-battle-commands.md#the-command-queue).

**Quota**: The number of characters that must reach a goal to clear a stage. See [HaKox engine: Goals, combos and the end of a stage](game/minigames/hakox-engine.md#goals-combos-and-the-end-of-a-stage).

## R

**Rain effect**: the SRS effect group 0x1003200A loaded to 0xA7C000 by the `rainLoad` and `rain` natives in 12 save states. See [Battle engine: Effects of units](game/battle-engine.md#effects-of-units).

**Range indicator**: The row of ten lights in the bottom right of the field screen that shows how many of item 0x38 the player holds while a field mode is on. See [nj 2D layer: The range indicator](libraries/nj.md#the-range-indicator).

**RCMD_NUM**: The number of command ids, 24, given by an assert of the menu template code. See [E.S. battle commands: The command ids](game/es-battle-commands.md#the-command-ids).

**Reaction rules**: up to five entries of section 6 that make a character look at or stop and watch a slot or the player that comes within range. See [Field enemies and NPCs: Reaction rules](game/field-enemies.md#reaction-rules).

**Read channel**: One of the three queues of `gXglCdReadQueue` with 64 requests each. Channel 2 is served first, then 0, then 1. See [Files and resources: The channel read queue](architecture/files-and-resources.md#the-channel-read-queue).

**Read delay**: `LW.queuedReadDelay`, a number of frames during which every asynchronous read is held in the low-level queue. The script native `waitRead` sets it. See [Files and resources: The read delay](architecture/files-and-resources.md#the-read-delay).

**Read event**: A number passed to a read callback: 0 lookup, 1 size, 2 and 3 progress, 4 done, -2 read error. See [Files and resources: Reading a file](architecture/files-and-resources.md#reading-a-file).

**Read tag**: A word that the file library passes to every callback of a read. The channel queue stores the channel and queue slot in it. See [Files and resources: Starting and finishing reads](architecture/files-and-resources.md#starting-and-finishing-reads).

**Readout pop animation**: The way each total digit appears one frame after the previous at 84 pixels and shrinks to 36 pixels. See [nj 2D layer: Animation](libraries/nj.md#animation).

**Readout total row**: The row of up to six large digits with the running total, green when the total is a heal. See [nj 2D layer: The hit and damage readout](libraries/nj.md#the-hit-and-damage-readout).

**readyFlags**: Item record bits that decide where an item may be used and whether it can be sold. See [Party and growth: Who can use what](game/party-and-growth.md#who-can-use-what).

**Recent items ring**: The 50 two-byte entries at offset 0x1408 of the save image that list the most recently obtained items, newest first. See [Save data: Recently obtained items](architecture/save-data.md#recently-obtained-items).

**Record image**: One of the 79 entries of gRecordImages that give a 2D sprite its rectangle and CLUT in the font texture. See [HaKox engine: 2D sprites](game/minigames/hakox-engine.md#2d-sprites).

**Record number**: the half word `+0x0C` of a section header that selects the handler of that section. See [Field enemies and NPCs: The ten sections of a slot](game/field-enemies.md#the-ten-sections-of-a-slot).

**Record set**: The 0x1A0-byte work state of a probe (`MapRecordSet`), in the scratchpad at 0x70000000 by default. See [Maps and collision: The probe state](game/maps-and-collision.md#the-probe-state).

**Record table**: The table of a script that an effect record is built from. It holds the sequence offsets and the slot list. See [sef: Record tables and spec lists](libraries/sef.md#record-tables-and-spec-lists).

**Record text**: A word or number written as a row of placed records, one glyph per record. See [HaKox: Words made of records](game/minigames/hakox.md#words-made-of-records).

**Record writer**: One of the ten functions that write a full set of command records for one step of a behaviour. See [Field navigation and NPC behaviours: The record writers](game/field-movement.md#the-record-writers).

**Reinforcements**: The extra enemies of a formation, copies of its enemies, that enter one by one as reserves. See [E.S. battles: The enemy list](game/es-battle.md#the-enemy-list).

**Release flag**: the byte of an image list that tells the effect code to release the records of the file when its user count falls to 0. See [sv: The list header](libraries/sv.md#the-list-header). See also [sef: Releasing files](libraries/sef.md#releasing-files).

**Remaining enemies**: The count of enemies still to defeat, reserves included, shown in the enemy counter of the screen. See [E.S. battles: Releasing the place](game/es-battle.md#releasing-the-place).

**Render flags**: The VU1 quadword 0x3c5 that holds the flag word, fog value, model alpha and color scale of the current model. See [The model library: VU1 memory of the model programs](libraries/pxy.md#vu1-memory-of-the-model-programs).

**Render globals**: The cluster records that set the clip range, the texture-drop and model-flag bits and the screen-filter timings. See [Cutscenes: Render globals](scripting/cutscenes.md#render-globals).

**Render hold**: The flag xglRenderHeld that skips the page swap so the same picture stays on screen. See [Rendering pipeline: Clearing the frame](architecture/rendering.md#clearing-the-frame).

**Render level**: A second flag word of a model (renderLevel) with depth test, priority and special drawing bits. See [The model library: Render level bits](libraries/pxy.md#render-level-bits).

**Render lock**: The flag xglRenderLocked that leaves out the clear, set during movies and in the event viewer. See [Rendering pipeline: Clearing the frame](architecture/rendering.md#clearing-the-frame).

**Render state**: gRenderStateBlock at 0x004C8390, the 0x88-byte block with the frame pages, the final packet callbacks, the frame counters and the display mode flags. See [Rendering pipeline: The render state](architecture/rendering.md#the-render-state).

**Render status**: The main flag word of a model (renderStatus) with fog, translucency, clip plane, break-up and pass bits. See [The model library: Render status bits](libraries/pxy.md#render-status-bits).

**Render step**: xglRenderMove, the end of every frame, which completes and sends the packet and prepares the display. See [Rendering pipeline: The render step](architecture/rendering.md#the-render-step).

**Repeat request**: The flag that makes the routine stack run the next routine in the same frame. See [The SB virtual machine: The routine stack of the main loop](scripting/sb-vm.md#the-routine-stack-of-the-main-loop).

**Replay**: Boot mode 2, which plays the places between a start and an end place chosen on a screen of `src/main/decodeScreen.c`. See [Events: Ways into the game](scripting/events.md#ways-into-the-game).

**Replay request**: The three halfwords at 0x3E46A8 (swimsuit flag, start id, end id) that the Memory Code writes before it starts the game with boot mode 2. See [The Data mode and the Database viewers: Starting a replay](game/database-viewer.md#starting-a-replay).

**Request block**: The 0x80-byte SefSpawnRequest that a caller fills to start an effect: actors, name or key, speed, play state and four vectors. See [sef: The request block](libraries/sef.md#the-request-block).

**Request handler**: The primary slot handler chosen from the section 0 record by slotSelectActorRequest. It gives the path agent its goal. See [Field navigation and NPC behaviours: Who sets a goal](game/field-movement.md#who-sets-a-goal).

**Request key**: The number 200 plus the filter number that the test passes to slotSetupMode0. See [The channel test program: Requesting the filters](game/test-menu.md#8-requesting-the-filters).

**Request key block**: The block sefRequestKeyBlock with the source, target and other actors of the effect being stepped and their matrices. See [Effect drawing: The request key block](libraries/sef-drawing.md#the-request-key-block).

**Reserve**: The roster places after the first three (or the pilots of the fourth E.S.). They get 80 percent of the experience and skill points of a battle. See [Party and growth: Starting the screen](game/party-and-growth.md#starting-the-screen). See also [E.S. battles: Reinforcements and the reserve](game/es-battle.md#reinforcements-and-the-reserve).

**Reserve member panel (DrawObject)**: A 0x190-byte line of the panel that lists the reserve party members with name, break bar, HP bar and EP bar. See [nj 2D layer: The reserve member panel](libraries/nj.md#the-reserve-member-panel).

**Reset row**: A page row whose Circle handler writes the default of every row of the page. See [The channel test program: Defaults and the Reset row](game/test-menu.md#defaults-and-the-reset-row).

**resetFlags**: The motion switch word at +0x4EC: freezes, no-wrap playback, blend reset, joint shift, culling skip and key hit bits. See [Actors: Motion flags](libraries/actors.md#motion-flags).

**Resident menu file**: A file loaded once by the boot code into a fixed buffer for the whole game, such as `mnu\umn.bin` and `mnu\skillbg.bin`. See [Files and resources: Resident menu files](architecture/files-and-resources.md#resident-menu-files).

**Resident VU0 microprogram**: `xglVu0ResidentMicroprogram`, the VU0 code sent at start-up that provides sine, cosine, frustum and matrix stack operations. See [xgl: The VU0 matrix stack](libraries/xgl.md#the-vu0-matrix-stack).

**Resistance cells**: The five cells under the target that show one shade glyph per attribute from the five resistance bytes of the panel. See [Battle HUD: Drawing it](game/battle-hud.md#drawing-it).

**Resource key**: A 32-bit file name whose bits `0x7FFF0000` select a key record and whose low 16 bits select a name in its table. Loaded files are found in the pool by their key. See [Files and resources: Keys and key records](architecture/files-and-resources.md#keys-and-key-records).

**Resource pack (.xep)**: The LZSS-packed file that holds all models, textures and effect data of an event, unpacked into the event block at +0x80000. See [Cutscenes: Event resources](scripting/cutscenes.md#event-resources).

**Resource set**: The array rsrc[] at +0x504 with the addresses of an actor's files: model, texture, hierarchy, motion tables, face table, node table and the object animation at +0x53C. See [Actors: The resource set](libraries/actors.md#the-resource-set).

**Result record**: gBattleSceneState, the experience, skill points, money and items a battle has dropped so far. See [Battle rules and flow: Drops of a defeated enemy](game/battle.md#drops-of-a-defeated-enemy).

**Result screen**: The page after a battle that pays experience, skill points, items and money. See [Party and growth: The result screen](game/party-and-growth.md#the-result-screen).

**Result screen mode**: One of the five pages and bonus steps of the result screen (0 experience, 1 roster cards, 2 money, 3 and 4 bonus counts). See [Party and growth: The pages and modes](game/party-and-growth.md#the-pages-and-modes).

**Result word**: Thread word at +0x0C where the native result is stored until sbOpPushIndirect pushes it. See [Natives: return values](scripting/natives.md#return-values).

**Resume action**: The word at +0x1C of the battle request that tells the place what to do after the battle. It is sent to the place script with event kind 3. See [The SB virtual machine: Around the battle](scripting/sb-vm.md#around-the-battle). See also [E.S. battles: Resume actions](game/es-battle.md#resume-actions).

**Ret_P**: The field object model of index 2. The update code has no action for it. See [Shop: How the screens are reached](game/shop.md#how-the-screens-are-reached).

**Retarget**: The switch to the next living target when the current one is defeated during an attack. See [E.S. battle commands: Retargeting](game/es-battle-commands.md#retargeting).

**Return point**: `SceneReturnPoint` at offset 0x1310 of the save image: position, place and roster of the point where a temporary place was entered. See [Save data: Temporary places](architecture/save-data.md#temporary-places).

**Return prompt**: Page 10, the Yes/No prompt that leaves a temporary scene. See [The main menu: The return prompt](game/main-menu.md#the-return-prompt).

**Reveal**: The character-by-character display of a page, driven by a budget of 20 units per frame (60 while CIRCLE is held) and a cost per character set by the speed. See [UI windows: The reveal](libraries/ui-windows.md#the-reveal).

**Reveal speed**: The value set by the tag <sN>, default 4, that picks the cost per character from gPacketWindowStepTable. Speed 0 shows the page at once. See [UI windows: The reveal](libraries/ui-windows.md#the-reveal).

**Reverb preset**: The part `area & 3` of an area id of the map. It selects one of four effect return levels (15, 40, 100 and 0). See [Audio: Footsteps and area reverb](architecture/audio.md#11-footsteps-and-area-reverb).

**Rewind**: The return of a thread to its entry position. Opcode 0x59 ends a thread this way instead of freeing it. See [The SB virtual machine: One thread](scripting/sb-vm.md#one-thread). See also [Scripts and archives: Threads](formats/scripts-and-archives.md#threads).

**RgHeap**: The heap with block stamps and dumps of `src/main/heap_test.c`. The game keeps up to six heaps by id, and heap 5 holds the bone matrices of the actors. See [Memory: RgHeap](architecture/memory.md#rgheap). See also [Debug tools: The heap viewer](game/debug-tools.md#10-the-heap-viewer).

**RgHeapBlock**: The 0x40-byte header before every heap payload. It holds the chain links, size, mark, line, file name and a stamp. See [Debug tools: The heap viewer](game/debug-tools.md#10-the-heap-viewer).

**Ribbon**: A trail of nodes and keys drawn as a textured triangle strip by a vector unit 1 microprogram. See [Effect drawing: Drawing a ribbon](libraries/sef-drawing.md#drawing-a-ribbon).

**Ribbon bands**: The three strips into which the effect program splits a wide sdv ribbon to limit texture distortion. See [The model library: The effect program](libraries/pxy.md#the-effect-program).

**Ring cursor**: A cursor that wraps at both ends, moved by `ringCursorMove` in the debug menus of `src/ov02/test.c`. See [Battle HUD: A shared ring cursor](game/battle-hud.md#a-shared-ring-cursor).

**Ring source**: `tiRingSourceUpdate` of `src/main/tiRingSource.c`, the battle camera framing that rings the combatants and follows their mean centre. See [Animation: Battle camera framing](libraries/animation.md).

**robo actor**: The 0x2F0-byte record (`BattleActor`) of one unit of an E.S. battle, on top of its unit of the unit table. See [E.S. battles: The robo actor](game/es-battle.md#the-robo-actor).

**robo natives**: The 31 script functions of the owner robo for commands, targets, Anima, face cut-ins, messages and tutorials. See [E.S. battle commands: The robo natives](game/es-battle-commands.md#the-robo-natives).

**RoboAttackSeq**: The 0xE8-byte record of the running attack with its attackers, defender, technique, state function and stage. See [E.S. battle commands: The attack sequence](game/es-battle-commands.md#the-attack-sequence).

**Role**: A 32-bit value written into tag word 1 of a pool block that says what the block holds, such as `0xCF010000` for the map file of scene slot 0. Blocks are found and released by role. See [Memory: Memory banks of the field](architecture/memory.md#memory-banks-of-the-field).

**rollHitAny**: The test whether the party owns an item, in the inventory or worn by one of the characters 1 to 7 and 13 to 16. See [The Data mode and the Database viewers: Small helpers of decodeCounter.c](game/database-viewer.md).

**Room check**: The flood test of probeFloodReachesEdge that rejects a detour when a wall comes within one body radius of the way to it. See [Field navigation and NPC behaviours: The room check](game/field-movement.md#the-room-check).

**Root offset**: vector70 at +0x070, the translation of global joint matrix 1 after each update, the offset of the body from the actor position. See [Actors: XenoActorUpdateTree](libraries/actors.md#xenoactorupdatetree).

**Roster**: One of two entry id lists of the party table, roster 0 up to 7 entries and roster 1 up to 4. See [Natives: the mm module](scripting/natives.md#the-mm-module). See also [Party and growth: The two rosters](game/party-and-growth.md#the-two-rosters).

**Roster column**: The column of status cards drawn by `rosterCardsDraw`, with the red bar of the active party and the blue bar of the rest. See [The main menu: The roster column](game/main-menu.md#the-roster-column).

**Roster lists**: The four lists `rosterTable` and `rosterPickTable` that walk over the cards of roster 0 and roster 1. See [The main menu: The roster lists](game/main-menu.md#the-roster-lists).

**Roster table**: The 0x2B0 byte record `gBattleRosterTable` with both rosters, their cursors, the pilot links, two guest ids and the unlock flags. See [Party and growth: The roster table](game/party-and-growth.md#the-roster-table).

**Rotation limits**: Lock and clamp bits 0x1 to 0x200 of `solverFlags` that keep a dynamics bone inside its allowed Euler angles. See [Animation: Rotation limits](libraries/animation.md#rotation-limits).

**Rotation speed**: The options row that picks the free camera turn rate from float bank B. See [The channel test program: The options page](game/test-menu.md#7-the-options-page).

**Round**: one pass through the turn order. A new order with new wait counts is built at the start of every round. See [Battle rules and flow: Rounds and the first round](game/battle.md#rounds-and-the-first-round).

**Round counter**: `serial` of the battle table, raised at each end of a round. See [E.S. battles: Closing a round](game/es-battle.md#closing-a-round).

**Round trip**: The default behaviour (kind 40) written by the spawners: walk to a random triangle centre, then back to the player, repeatedly. See [Field navigation and NPC behaviours: Round trip (40)](game/field-movement.md#round-trip-40).

**Route**: the list of points in section 9 that the behaviours of types 4, 5 and 7 walk, in a loop or back and forth. See [Field enemies and NPCs: Routes (types 4, 5 and 7)](game/field-enemies.md#routes-types-4-5-and-7).

**Route cell**: Cell value 24, the cells of a gimmick path, drawn with six route models per gimmick. See [HaKox engine: Setting the path of a gimmick](game/minigames/hakox-engine.md#setting-the-path-of-a-gimmick).

**Routine stack**: The stack of up to eight main-loop routines in src/main/sbValueSlots.c that drives the whole game loop one routine call per frame. See [The SB virtual machine: The routine stack of the main loop](scripting/sb-vm.md#the-routine-stack-of-the-main-loop).

**Row bar pulse**: The opacity 42 to 74 that follows a 32-frame sine and makes the cursor bar of the HUD panels pulse. See [nj 2D layer: The choice panel of the E.S.](libraries/nj.md#the-choice-panel-of-the-es).

**Row change**: The animated change of the number of rows of a window asked for by an <lN> tag. See [UI windows: Changing the number of rows](libraries/ui-windows.md#changing-the-number-of-rows).

**Row vector convention**: Points are rows and a matrix is four rows of four floats, with the translation in row 3. The operand named first is applied to the vertex first. See [Math and vectors: Order of multiplication](libraries/math.md#order-of-multiplication).

**RTPS**: The VU0 routine that rotates, translates, divides, scales and offsets a point into a ready GS screen vector. See [The model library: Inverse, frustum and screen projection](libraries/pxy.md#inverse-frustum-and-screen-projection).

**Ruby text**: A small annotation centred above a run of base text, written with the three ruby commands. See [Fonts and text drawing: Ruby annotations](libraries/fonts-and-text.md#ruby-annotations).

**Run**: a group of records of one draw mode sent to VU1 with one UNPACK and one start of the microprogram. See [sv: Runs](libraries/sv.md#runs).

**runGuardedStep**: The function behind the third title entry, which steps the state machine of src/main/decodeScreen.c. See [Boot, logos and title screen: The third entry](game/title-and-boot.md#the-third-entry).

## S

**Save checksum**: The complement of the position-weighted sum of the inverted bytes of the image, with the checksum field counted as 1. See [Save data: The checksum](architecture/save-data.md#the-checksum).

**Save folder**: The card folder `/BASLUS-21389Xeno3NN` of save number NN, holding the save file of the same name, `icon.sys`, three icon files and `dummy.bin`. See [Save data: Paths](architecture/save-data.md#paths).

**Save image**: The 0x130B0-byte block `gXglMcAgedEntries` (0x004B3740) that is written to the memory card as one file. It also holds the live options, the thumbnail and the ring of recent items while the game runs. See [Save data: The save image](architecture/save-data.md#the-save-image).

**Save point family**: The units of kind 0x8000 with the models `Save_P`, `Evs_P`, `Ret_P` and `Shop_P`, created by `focusDebugSlotCreate`. See [Field: Save points and service points](game/field.md#save-points-and-service-points).

**Save point healing**: Walking into the range of a save point restores the HP and EP of every party unit through `battleEntriesResetToMax` of `OV02`. See [Field: Save points and service points](game/field.md#save-points-and-service-points).

**Save point object**: The field object of `src/main/emitterSound.c` whose row 0 opens the save screen on CIRCLE. See [Save data: The save screen](architecture/save-data.md#the-save-screen). See also [Audio: Save points and other terminals](architecture/audio.md#22-save-points-and-other-terminals).

**Save screen**: The screen of `src/main/res_get_path.c` used to save, to load and to configure a new game, selected by a mode from 0 to 4. See [Save data: The save screen](architecture/save-data.md#the-save-screen).

**Save state editors**: The debug menu pages 1 to 6. They edit the save state index, the two bitmaps, the flag bytes, the word table, the inventory counts and the money. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**Save thumbnail**: The 128 x 112 JPEG picture of at most 0x1000 bytes at offset 0x58 of the save image. See [Save data: Thumbnails](architecture/save-data.md#thumbnails). See also [Movies, images and icons: 7. The save thumbnail](formats/movies-images-and-icons.md#7-the-save-thumbnail).

**Save_P**: The field object model of index 0 whose update opens the save screen. See [Shop: How the screens are reached](game/shop.md#how-the-screens-are-reached).

**SaveBattleState**: The 0x1754-byte block at offset 0x2298 with unit statistics, experience records, Boost values, formation records and the battle status block. See [Save data: The battle and party blocks](architecture/save-data.md#the-battle-and-party-blocks).

**saveScreenRun**: Runs the save screen in a mode. The title uses mode 2 for New Game and mode 1 for Load Game, and the intermission uses mode 4. See [Boot, logos and title screen: New Game](game/title-and-boot.md#new-game).

**SB image**: A compiled script file with the magic "SB  " and a 0x2C-byte header that points to its code table, globals, strings, names and imports. See [The SB virtual machine: The image](scripting/sb-vm.md#the-image).

**SB message**: A 16-byte record with a kind, the sender entry and two words, sent to a thread queue. See [The SB virtual machine: Messages](scripting/sb-vm.md#messages).

**SB VM**: The byte-code machine in the main executable that runs the scripts of places and battles. It runs up to 32 threads once per frame. See [The SB virtual machine: The parts of the machine](scripting/sb-vm.md#the-parts-of-the-machine).

**sbFatal**: The single error exit of the VM. It calls an empty report function and loops forever. See [The SB virtual machine: Fatal errors](scripting/sb-vm.md#fatal-errors).

**sbFindNative**: Turns an owner and method name into the number (owner << 16) + method, or -1. See [Natives: the registry](scripting/natives.md#the-registry).

**SBL library**: A second image kind with the magic "SBL ". The game has code to attach one to an image but no caller does it. See [The SB virtual machine: The attached library](scripting/sb-vm.md#the-attached-library).

**SbNativeMethod**: The 12-byte method record. See [Natives: the registry](scripting/natives.md#the-registry).

**sbNativeMethodTable**: The global array of 1024 method records. See [Natives: the registry](scripting/natives.md#the-registry).

**SbNativeOwner**: The 12-byte owner record with name, method list pointer and method count. See [Natives: the registry](scripting/natives.md#the-registry).

**sbNativeOwnerAdd**: Copies a method table into the global method array and adds the owner record, refusing at 128 owners or 1024 methods. See [Natives: the registry](scripting/natives.md#the-registry).

**sbSoftResetRestart**: the battle driver of the main executable in src/main/sb_vm.c that runs a character or an E.S. battle and then the result screen. See [Battle rules and flow: The battle at a glance](game/battle.md#the-battle-at-a-glance).

**Scale of the place**: `scale16C` of the game loop block, 5.0 when the leader is an E.S. and 1.0 otherwise. Sizes, speeds and ranges of the field are multiplied by it. See [Field: The E.S. and the scale](game/field.md#the-es-and-the-scale).

**Scale record label**: A label drawn by `scaleRecordDrawLabel` with a mode and pulse chosen from flag bits of the record. See [Math and vectors: Sine waves for the UI](libraries/math.md#sine-waves-for-the-ui).

**Scaled mode**: The normal display mode (movieMode = 1), in which the 512 x 448 frame is stretched each frame into a 640 x 448 16-bit display buffer. See [Rendering pipeline: The scaled mode](architecture/rendering.md#the-scaled-mode).

**Scan line interpolation**: The use of both read circuits one line apart with a half blend, which softens interlace flicker. Mode 1 is always used. See [Rendering pipeline: Scan line interpolation](architecture/rendering.md#scan-line-interpolation).

**Scene collision table**: `gTiGlobalCollState`, up to 10 spheres, 10 planes and 12 cylinders built from event collision records (kinds 54, 55 and 56). See [Animation: The static tables](libraries/animation.md#the-static-tables).

**Scene display**: `gameLoopSceneDisplay`, which prepares the drawing of a frame of the field. See [Field: The scene display](game/field.md#the-scene-display).

**Scene flags**: the word whose mask 1 selects depth order for effect records. See [sv: Scene flags](libraries/sv.md#scene-flags).

**Scene kind**: The mode 0 to 6 of the `map` line of a place resource file, written as a digit or one of the letters `TDBERMG`. It selects memory banks, enemy loading and music rules. See [Events: Scene kinds](scripting/events.md#scene-kinds).

**Scene layout line**: a message line shown by `battleSetEventFlag` through `sceneStateSetup` and cleared by `sceneStateClear`. See [Battle engine: Messages and small glue](game/battle-engine.md#messages-and-small-glue).

**Scene list**: The screen of streamPlayer.c with up to eight panels, each with a preview picture, two texts and an unlock condition, that sends the player to a special place. See [Shop: The scene list](game/shop.md#the-scene-list).

**Scene mode**: The value given to sefSetSceneMode: 0 battle, 1 field, 2 viewers. It selects the effect package of list 0. See [sef: Scene modes](libraries/sef.md#scene-modes).

**Scene package**: ef\esp\us\default.esp (battle) or cfdef.esp (field), list 0.

**Scene program**: Model program 3, switched on by `pxySetHeaderScanEnabled(1)` in the main game loop and most other loops, so it draws most lit models of the game. See [The model library: The Scene program](libraries/pxy.md#the-scene-program).

**Scene record**: An eight-word EVE record of njDataText.bin with an event name, a scene name, a cutscene type, a start id, an end id, a threshold and a picture number. See [The Data mode and the Database viewers: Scene records](game/database-viewer.md#scene-records).

**Scene resource list**: The text file `cf\us\NNNN.t` of a place, with `map`, `act`, `ene`, `mdl`, `mot`, `effect`, `event` and `mapse` lines naming everything the place needs. See [Files and resources: The scene resource list](architecture/files-and-resources.md#the-scene-resource-list).

**Scene state**: The 0x6C byte record of the rewards of a battle: experience, skill points, money, their bonus parts and the dropped items. See [Party and growth: Collecting rewards](game/party-and-growth.md#collecting-rewards).

**Scene update**: `gameLoopSceneUpdate`, which runs the scripts, the elevators, the field characters, the map units, the actors, the camera, the target list and the effects in a fixed order. See [Field: The scene update](game/field.md#the-scene-update).

**sceneEnterWithReturn**: The function that enters a place temporarily, storing the player position, place and roster, setting the flag 0x200000 and requesting the place change. See [Shop: Entering the place](game/shop.md#entering-the-place).

**Scissoring page**: The options page of four rows that sets the active camera window. See [The channel test program: Scissoring](game/test-menu.md#scissoring).

**Scratchpad**: The 16 KiB of fast memory of the EE at `0x70000000`, shared by convention between 37 source files with fixed offsets. See [Memory: The scratchpad](architecture/memory.md#the-scratchpad).

**Scratchpad (sef)**: The on-chip memory at 0x70000000 that the effect code uses as the work area of one line. See [Effect drawing: The parameter block](libraries/sef-drawing.md#the-parameter-block).

**Scratchpad batch**: The xglPacketScratch functions that build A+D pairs in the scratchpad and copy them into the packet as one DIRECTHL block. See [Rendering pipeline: The scratchpad batch](architecture/rendering.md#the-scratchpad-batch).

**Scratchpad packet**: The words at 0x70000000 that fade and filter natives fill and send as a command. See [Natives: the fade and filter modules](scripting/natives.md#the-fade-and-filter-modules).

**Scratchpad work area**: The search lists, depths, visited bits and path points of the path search and walk tests, kept in the scratchpad from 0x70000000 to 0x70004000. See [Field navigation and NPC behaviours: The scratchpad work area](game/field-movement.md#the-scratchpad-work-area).

**Screen adjustment**: The screen position and brightness editor of `monitorSetupRun`, whose values are kept in the save image. See [Save data: Screen position and brightness](architecture/save-data.md#screen-position-and-brightness).

**Screen brightness**: The fade_level byte set by the screen adjust menu, applied as the colour of the stretch sprites or as a multiply pass. See [Rendering pipeline: Screen brightness](architecture/rendering.md#screen-brightness).

**Screen effect**: A pass that reads the finished picture back as a texture and draws it again with a blend, a shift or a tint. See [Screen effects: Where the effects run in a frame](libraries/screen-effects.md#where-the-effects-run-in-a-frame).

**Screen filter element**: An entry of a screen-filter record of a cluster, with kind 0x29 to 0x30, sent to filter slot 0xA0 plus its index (blur, colour correction, soft focus, monotone, cross-fade, depth blur). See [Cutscenes: Screen filters](scripting/cutscenes.md#screen-filters).

**Screen mode**: The value of `screenMode` (0 to 38) that selects the screen function run each frame. See [HaKox: Screen modes](game/minigames/hakox.md#3-screen-modes).

**Screen origin**: The GS position (1792, 1824) of the top-left pixel, giving the corners 0x71F76FF8 and 0x8DF78FF8 of the full-screen sprite. See [Screen effects: GS coordinates](libraries/screen-effects.md#gs-coordinates).

**Screen rectangle effect**: The effect ce100_042 placed over a rectangle of the 512 by 448 screen by sefSpawnLinkedEffect. See [sef: The screen rectangle effect](libraries/sef.md#the-screen-rectangle-effect).

**Screen sampling**: Part style 6, which uses the frame buffer as texture, shifted by the normal, for a refraction look. See [The model library: Screen sampling](libraries/pxy.md#screen-sampling).

**Screen sprite**: a sprite of item kind 8 drawn with a fixed screen transform in the screen sprite pass. See [sv: Drawing a line](libraries/sv.md#drawing-a-line).

**Screen vector**: `ScreenVector4`, integer x, y and z for the GS with 4 fraction bits in x and y, plus a float w. See [Math and vectors: Screen coordinates](libraries/math.md#screen-coordinates).

**ScreenModeControl**: The state block at `0x00AA9320` shared by all screens and the board engine. See [HaKox: The screen state block](game/minigames/hakox.md#the-screen-state-block).

**Script image**: A file with the magic `SB  ` that holds bytecode and tables for the SB virtual machine. See [Scripts and archives: SB script images](formats/scripts-and-archives.md#sb-script-images).

**Script kind**: The short at offset 0x10 of a script (0x3C to 0x49). It decides whether the effect becomes a record, a record with a group, an owner group effect or a group only. See [sef: Script kinds](libraries/sef.md#script-kinds).

**Script math natives**: The script functions `sin`, `cos`, `atan` and `random` in `find_native_method.c`. See [Math and vectors: Script math natives](libraries/math.md#script-math-natives).

**Script point light**: A bank slot set by the native sbNativeSetPointLight with a colour, a position and a radius, cleared by sbNativeLightClear. See [Actors: Script point lights](libraries/actors.md#script-point-lights).

**Script request**: A four-word message sent to a named script thread, with modes 1 to 5 for think, hit, start, turn and death. See [E.S. battle commands: Battle scripts](game/es-battle-commands.md#battle-scripts).

**Script slot**: A pair of picture and line indices per E.S. for its combination and defeat lines. See [E.S. battle commands: Which line plays](game/es-battle-commands.md#which-line-plays).

**Script thread**: One of 32 records of 0x48 bytes that run code of an image with their own stack, tags, jump slots and message queue. See [The SB virtual machine: Threads](scripting/sb-vm.md#threads).

**Script-only tier**: A tier whose threshold is 0x200, unlocked only through `database.setFlag`. See [The Database and the Segment File: The scan of one bank](game/database-and-segment-file.md#the-scan-of-one-bank).

**Scripted control**: the state set by `enepc.pause` in which a character only follows `enepc.move` and `enepc.lookat`. See [Field enemies and NPCs: Scripted control](game/field-enemies.md#scripted-control).

**Scripted move flags**: the half word `+0x08` of section 8 that chooses how `enepc.move` moves a character and which walking motions it plays. See [Field enemies and NPCs: lookat and move](game/field-enemies.md#lookat-and-move).

**sdv**: The effect sequence driver. It steps the six timelines of an effect record (actor sweep, wind, camera, special slot effects, ribbon trails, lens flares) and draws the trails and flares. See [sdv: overview](libraries/sdv.md#how-the-parts-fit-together).

**sdvProjectEffectPoint**: The function that turns an effect point into a screen position, size and depth. See [sdv: projecting effect points](libraries/sdv.md#projecting-effect-points).

**SdvSequence**: The common head of a key sequence block: elapsed time as a float, the key pointer, the row position and the row size. See [sdv: the sequence block](libraries/sdv.md#the-sequence-block).

**SE tester**: Debug menu page 7. It plays sound effects by bank and index. See [Debug tools: The debug menu](game/debug-tools.md#3-the-debug-menu).

**Search counter**: Word 12 of sStreamSched, advanced each frame and wrapped at 32, that lets at most one path agent search a new path per frame. See [Field navigation and NPC behaviours: Spreading the searches](game/field-movement.md#spreading-the-searches).

**search native**: The native that picks one unit of a side by HP, Anima level, rank, hit rate or attack. See [E.S. battle commands: The robo natives](game/es-battle-commands.md#the-robo-natives).

**Second model**: a complete model inside the file of a map model, found through +0xD0, never skinned. See [Models and textures: The second model of a file](formats/models-and-textures.md#the-second-model-of-a-file).

**Section (slot)**: one of the ten parts of a slot buffer, sized by `gSectionOffsetBytes` and each driven by one handler chosen by a record number. See [Field enemies and NPCs: The ten sections of a slot](game/field-enemies.md#the-ten-sections-of-a-slot).

**Section id**: the byte offset of a section's entry in the header of the battle data file (0x08 to 0x74), which `battleDataSectionGet` takes as its argument. See [Game data tables: Header](formats/game-tables.md#header).

**Section table**: The pairs of offset and presence words at the start of the data of an XC block, read by the loaders through `xcLocatePayload`. See [Files and resources: Packed XC blocks](architecture/files-and-resources.md#packed-xc-blocks). See also [Models and textures: The section table](formats/models-and-textures.md#the-section-table). See also [Maps and field data: The section table](formats/maps-and-field-data.md#the-section-table). See also [Scripts and archives: Section table](formats/scripts-and-archives.md#section-table).

**Sector mask**: the word at +0x13C of a unit that selects from which of eight sectors around it the player may interact. See [Map units: The examine list and the markers](game/map-units.md#the-examine-list-and-the-markers).

**Seek error screen**: The text shown when a movie cannot be read, offering CIRCLE to replay and TRIANGLE to skip. See [Cutscenes: Controls during a movie](scripting/cutscenes.md#controls-during-a-movie).

**sef**: The visual effect system of the game. It plays particle effects described by effect files, as effect records and effect groups that run once per frame. See [sef: How the parts fit together](libraries/sef.md#how-the-parts-fit-together).

**sefKeyframeStepBlock**: The block of step values (thousandths, frames, scaled step) that the executors read their time step from. See [sdv: stepping a sequence](libraries/sdv.md#stepping-a-sequence).

**seg module**: Script native module with the methods `addrOn`, `getAddrOn` and `getComplete` for the Segment Address doors. See [The Database and the Segment File: The script modules seg, database and modelviewer](game/database-and-segment-file.md#the-script-modules-seg-database-and-modelviewer).

**Segment Address**: One of the fifteen red doors of the game world. A script records a visit with `seg.addrOn` and the door opens with its own decoder item. See [The Database and the Segment File: Door state](game/database-and-segment-file.md#door-state).

**Segment File**: The main menu screen (page 7) that lists the fifteen Segment Address doors with their found, decoder and prize state, a picture and a description. See [The Database and the Segment File: The Segment File screen](game/database-and-segment-file.md#the-segment-file-screen).

**Segment notice**: The box shown once when all fifteen doors are complete, driven by bits 0x08 and 0x10 of byte 0. See [The Database and the Segment File: The completion notice](game/database-and-segment-file.md#the-completion-notice).

**Segment pick**: The searches of `src/main/segmentPick.c` that find where a sphere meets probe segments, or the best point ahead along an axis. See [xgl: Points and segments](libraries/xgl.md#points-and-segments).

**Segment subdivision count**: The number (1, 3, 6 or 8) of Hermite sub steps of a trail segment, chosen from the turn between neighbouring samples. See [sdv: stepping an alter](libraries/sdv.md#stepping-an-alter).

**Segment table**: a 32-byte header plus Vector4 points with the key in w, one spline part of a camera path. See [Maps and field data: Camera paths](formats/maps-and-field-data.md#camera-paths-0x0c00).

**Selected studio**: The studio whose cameras take controller input. It is always studio 0 in this build. See [xgl: Current and selected studio](libraries/xgl.md#current-and-selected-studio).

**Selection box**: The list of choices opened by `Sel` and read by `SelResult`, with at most five visible rows of 27 pixels. See [Events: The selection box](scripting/events.md#the-selection-box).

**Selection word**: The 32-bit value that Title returns, with an overlay number in the top byte and an entry address in the low 24 bits. See [Boot, logos and title screen: The title loop](game/title-and-boot.md#the-title-loop-and-the-selection-word).

**Selector**: The bit mask argument of runtime.setNumber that picks which kind of slot to create. See [Natives: creating slots](scripting/natives.md#creating-slots).

**Self-sized table**: the `.txd` layout whose first offset gives the table size. See [Text and fonts: Self-sized table](formats/text-and-fonts.md#self-sized-table).

**Sell price**: Half of the buy price of an item, rounded down, paid per item sold. See [Shop: Buying and selling](game/shop.md#buying-and-selling).

**Separate batch**: A batch of the separate list, drawn by pxyDrawSeparateBatches when the flush draws only separate batches (draw flag 0x100). See [The model library: Separate batches](libraries/pxy.md#separate-batches).

**Sequence cue**: A kind-8 cue item that points to a MIDI-like event stream inside the bank, or to nothing. See [Sound files: Tone cues and sequence cues](formats/sound.md#tone-cues-and-sequence-cues).

**Service point**: one of four field objects (kind 0x8000) that open the save screen, the scene list or the shop. See [Map units: Save points and service points](game/map-units.md#save-points-and-service-points-kind-0x8000).

**Set-up machine**: The per-port state machine in `xglPadRead` that switches a controller to analog mode, aligns its motors and enables its pressure sensors. See [xgl: The set-up machine](libraries/xgl.md#the-set-up-machine).

**SeTableBlock**: The 0x214-byte block that holds the shop file in memory: the entry bytes, the counts and offsets per category and two flag bytes. See [Shop: The shop table](game/shop.md#the-shop-table).

**setIntermis**: Script native that stores the number of the intermission picture and can show the screen at once. See [Boot, logos and title screen: The intermission](game/title-and-boot.md#9-the-intermission).

**setNumber**: the script native that creates a unit of a given kind from a key and up to two arguments. See [Map units: From the place script](game/map-units.md#from-the-place-script).

**Settings page**: The base page with 28 filter switches and the Character, Map, Options, SP enumeration, Encounter and EXIT rows. See [The channel test program: The settings page](game/test-menu.md#5-the-settings-page).

**Setup batch**: The batch that carries a material: GS registers, animated UV scroll, material values, and the choice of drawing routine and strip tag. See [The model library: The setup batch and the material](libraries/pxy.md#the-setup-batch-and-the-material).

**Shading type**: the number at +0x24 of a material record and in word 0 of a material batch. See [Models and textures: The material table](formats/models-and-textures.md#the-material-table).

**Shadow fade**: The factor at +0x13C, written by XenoActorUpdateCameraFade, that removes the shadow of a far actor. See [Actors: Distance fades](libraries/actors.md#distance-fades).

**Shadow modulation**: The shadow pass that fills alpha with 0x80, draws casters into alpha only and multiplies the frame colour by its alpha. See [Rendering pipeline: Frame alpha masks](architecture/rendering.md#frame-alpha-masks).

**Shadow planes**: shadowPlaneA and shadowPlaneB, the bounds of the model shadow, written into every actor each frame by XenoActorSetShadowPlanes. See [Actors: Model shadows](libraries/actors.md#model-shadows).

**Shadow receiver**: A model that projected shadows fall on, drawn again with the shadow texture. See [The model library: Projected shadows](libraries/pxy.md#projected-shadows).

**Shape name record**: A record of gShapeNameRecordTable that gives the footprint of an actor by model name. See [Natives: the native code tables](scripting/natives.md#the-native-code-tables).

**Shard**: One of four fading glass pieces of the backdrop, drawn as three textured quads. See [Party and growth: The frame](game/party-and-growth.md#the-frame).

**Shard field**: The animated backdrop shared by six full screen pages, kept in a 0x340 byte block of its owner. See [Party and growth: The shard field](game/party-and-growth.md#the-shard-field).

**Shatter transition**: The battle start transition in which the screen breaks into 29 by 14 hexagonal shards that spin, fly apart and fade. See [sef: The screen shatter transition](libraries/sef.md#the-screen-shatter-transition). See also [From Episode II to Episode III: Screen filters and transitions](architecture/from-episode-ii.md#screen-filters-and-transitions).

**Sheet**: the whole texture area as one picture that TEX0 declares, 1,024 by 512 for 8-bit textures. See [Models and textures: How a model finds its texels](formats/models-and-textures.md#how-a-model-finds-its-texels).

**SHIMMER**: Filter 25, particles drawn as nine-spoke fans that bend the picture like heat haze. See [Screen effects: SHIMMER (25)](libraries/screen-effects.md#shimmer-25).

**Shop**: The full-screen menu opened by the field object Shop_P or by the native OpenShop. It buys and sells items and equipment for money and has an equipment page. See [Shop: Opening and closing the shop](game/shop.md#opening-and-closing-the-shop).

**Shop equipment page**: Scene 7 of the shop, a copy of the equipment page of the main menu, with modes 2, 3, 4, 7, 8 and 12. See [Shop: The equipment page](game/shop.md#the-equipment-page).

**Shop fade level**: The 16-bit value at +0x9C8 of the shop state. It starts at 48 and counts up by 2 per frame, and thresholds in it make the parts of the screen appear one after another. See [Shop: Fade in](game/shop.md#fade-in).

**Shop file (.shp)**: The file mnu\shop\NN.shp, at most 0x214 bytes, that lists the item numbers a shop sells in each item category. See [Shop: The shop table](game/shop.md#the-shop-table).

**Shop number**: The argument of OpenShop and of the Shop_P object. It is the NN of the shop file, and 0 reads no file. See [Shop: The shop table](game/shop.md#the-shop-table).

**Shop scene**: The state byte at +0x9C0 of the shop state. 0 is the top menu, 1 to 3 buy lists, 4 to 6 sell lists and 7 the equipment page. See [Shop: Scenes](game/shop.md#scenes).

**Shop table**: a 532-byte `.shp` file listing the item numbers a shop sells per category. See [Game data tables: Shop tables](formats/game-tables.md#shop-tables).

**Shop_P**: The field object model of index 3 whose update starts the shop. See [Shop: How the screens are reached](game/shop.md#how-the-screens-are-reached).

**Short copy**: The two-byte copy of the 0x0401 coding, length 3 to 18 and distance 1 to 4,096, chosen by a set type bit. See [Scripts and archives: LZ with two copy forms (0x0401)](formats/scripts-and-archives.md#lz-with-two-copy-forms-0x0401).

**Shortcut check**: The tests of trackActorTick that drop waypoints when the walker can reach a later one, or the goal, in a straight line. See [Field navigation and NPC behaviours: The shortcut check](game/field-movement.md#the-shortcut-check).

**Shortest-arc quaternion**: The rotation (from × to / s, s / 2) with s = sqrt(2 (1 + from · to)) that carries one unit vector onto another. See [Math and vectors: Shortest arc between two directions](libraries/math.md#shortest-arc-between-two-directions).

**Shot command**: one of six codes in a shot stream: wait, start with flags, look-at point, eye point, move and roll angle. See [Battle engine: Shots and their command stream](game/battle-engine.md#shots-and-their-command-stream).

**Shot flags**: the bits given to the start command of a shot that choose mirroring, framing and how the points follow the actors. See [Battle engine: Shots and their command stream](game/battle-engine.md#shots-and-their-command-stream).

**Shot list**: a null-terminated array of shots for one battle moment, such as the start of an action or a target view. See [Battle engine: Shot lists](game/battle-engine.md#shot-lists).

**Shown stat**: The stat in `gStatusCardShownStat` that the character cards show in place of HP and EP while an item that raises it is selected. See [The main menu: Status cards](game/main-menu.md#status-cards).

**Sidestep search**: The three-mode search of trackProbeActorStep for a point beside an obstacle that the walker can reach on the ground. See [Field navigation and NPC behaviours: The sidestep search](game/field-movement.md#the-sidestep-search).

**Sight cone**: the half-angle (default 45 degrees) and distance (default 5.0) within which a character sees the player, provided the ground between them is one walkable area. See [Field enemies and NPCs: Sight and hearing](game/field-enemies.md#sight-and-hearing).

**Sine waves**: Three byte values with amplitudes 16, 32 and 64 advanced by `sineWavesAdvance` and used for pulsing colours. See [Math and vectors: Sine waves for the UI](libraries/math.md#sine-waves-for-the-ui).

**Six strongest lights**: The rule of `xglLightSlotsInsert` that keeps the six candidate lights with the largest colour component. See [xgl: Light packs](libraries/xgl.md#light-packs).

**Size fade**: The fade of small or distant models by their projected size, measured as screen depth times radius over the tangent of half the field of view. See [The model library: Fading by distance](libraries/pxy.md#fading-by-distance).

**Skeleton debug view**: `tiDrawJointDrawActor`, which would draw a spike mesh per bone but packs no vertices because `tiDrawJointPackPoints` is empty. See [Animation: The skeleton](libraries/animation.md#the-skeleton).

**Skew matrix**: `gTiVu0Vec3Matrix`, an identity with three cells below the diagonal, used for the joint shear. See [Math and vectors: TiVu0 and the capsule end point](libraries/math.md#tivu0-and-the-capsule-end-point).

**Skill board**: The perspective grid of skill cells of the main menu, drawn by `src/main/fontDraw.c`. See [Fonts and text drawing: The skill board](libraries/fonts-and-text.md#the-skill-board). See also [Party and growth: The skill board](game/party-and-growth.md#the-skill-board).

**Skill board background**: The model and texture of `mnu\skillbg.bin` drawn by `optionalBlocksDraw` while a sub-screen of the main menu is open. See [Files and resources: The skill board background](architecture/files-and-resources.md#the-skill-board-background).

**Skill board camera**: Studio camera 1, placed 16 units in front of a cell of the skill board by `cameraActorAttach`. See [Cameras: The skill board camera](game/cameras.md#the-skill-board-camera).

**Skill board cell**: One cell of the skill board view with its four node marks and its row label. See [The main menu: Skill board cells](game/main-menu.md#skill-board-cells).

**Skill board page**: Page 3, where skill points buy the nodes of a character's skill board. See [The main menu: The skill board page](game/main-menu.md#the-skill-board-page).

**Skill board view**: The 3D view of the skill board behind the menu, kept in the `cameraActor` field of the menu block. See [The main menu: The skill board view](game/main-menu.md#the-skill-board-view).

**Skill points**: The currency of the skill board, kept in `expPoints` and capped at 99999. See [Party and growth: Learning a node](game/party-and-growth.md#learning-a-node).

**Skip node**: A hierarchy node with angle limits that is animated by the face motion (state B). The source also calls these face nodes. See [Animation: Face nodes](libraries/animation.md#face-nodes).

**Slerp**: Spherical interpolation of `vu0QuaternionSlerp` and `vu0VectorSlerp` with sine weights. See [Math and vectors: Spherical interpolation](libraries/math.md#spherical-interpolation).

**Slide mode**: The low three behaviour bits that say what happens at a wall: stop, stop but leave the mesh, slide along the wall, or stop at the wall. See [Maps and collision: Slide modes](game/maps-and-collision.md#slide-modes).

**Slope**: A cell value that lets a character walk up or down one row. Its floor height is found by testing the edges of the slope. See [HaKox engine: Slopes](game/minigames/hakox-engine.md#slopes).

**Slope record**: One of 16 records (`gUndulatePointSet`) with a direction, a speed and a weight that push walkers on slope triangles. Set by `slopeSet` and `slopeSpeed`. See [Maps and collision: Slopes](game/maps-and-collision.md#slopes).

**Slot**: the behaviour of one field character, a 1280-byte buffer of ten record sections plus a runtime record with handler functions, one of 20 on the field. See [Field enemies and NPCs: The slot table](game/field-enemies.md#the-slot-table). See also [E.S. battles: The thirteen slots](game/es-battle.md#the-thirteen-slots).

**Slot / event / line script / key table / line table / image list**: the chain from a slot to the data of one line of particles.

**Slot AI**: the shared behaviour system of enemies and people in Episode III, 20 slots driven by the `enepc` natives. It replaced the `Enemy_*` functions of Episode II. See [From Episode II to Episode III: Enemies and people](architecture/from-episode-ii.md#enemies-and-people).

**Slot binding**: one of the 128 16-byte records of `gSlotBindingTable` that ties an actor to a slot, a track and its state bits. See [Field enemies and NPCs: Binding records](game/field-enemies.md#binding-records).

**Slot directory**: The table of 32 slots whose filters run once per request, used by cutscenes, cameras and menus. See [Screen effects: The four tables of slots](libraries/screen-effects.md#the-four-tables-of-slots).

**Slot event**: A 14-byte entry of a slot script that starts one line at a given frame. See [Effect drawing: Events](libraries/sef-drawing.md#events).

**Slot kind**: One of the eleven values 0 to 10 in the voiceKind list. It is an equipment slot number and selects an item category. See [Shop: Scenes](game/shop.md#scenes).

**Slot opcode**: The low byte of a special key table header, which selects the hook of the slot system and the layout of the setup words. See [sdv: sending a special to the slot system](libraries/sdv.md#sending-a-special-to-the-slot-system).

**Slot pool**: The table of 8 slots whose filters run every frame until released, used by the script natives. See [Screen effects: The four tables of slots](libraries/screen-effects.md#the-four-tables-of-slots).

**Slot ring**: The ring of 256 packet slots of one frame, which also lets a model refer to its parent model. See [The model library: Parent models and the slot ring](libraries/pxy.md#parent-models-and-the-slot-ring).

**Slot scanner**: behaviour type 13, which walks to other characters in its territory and starts their talk handler. See [Field enemies and NPCs: Talk to others (type 13)](game/field-enemies.md#talk-to-others-type-13).

**Slot status**: The ADXT status of a sound slot. The game waits for 3 (playing) and treats 5 as the end of a track. See [Audio: ADX sound slots](architecture/audio.md#14-adx-sound-slots).

**Slot word**: Row 30 of a laboratory page, which holds the filter number that the page requests. See [The channel test program: Laboratories 1 to 7](game/test-menu.md#22-laboratories-1-to-7).

**SlotRecord**: The 0xCF0-byte record of one party panel or of the target panel, holding the copied stats, the gauges, the planes and the strings. See [Battle HUD: The SlotRecord](game/battle-hud.md#the-slotrecord).

**slotRunCallbacks**: the per-frame pass of the field AI, timed under the profile label "AI". See [Field enemies and NPCs: The frame](game/field-enemies.md#the-frame).

**slotSendFrame**: The per-frame dispatcher of the filters, installed as final callback 7. See [Screen effects: One frame of the dispatcher](libraries/screen-effects.md#one-frame-of-the-dispatcher).

**Slow ground**: A floor with kind code 0x10000 + c (c below 4) that shortens movement by the steepness of the step. See [Maps and collision: Floor kinds and movement](game/maps-and-collision.md#floor-kinds-and-movement).

**SNDF**: The sound driver of the game, `SNDFI.IRX` version 2.27k on the IOP, with an EE client of 84 functions from `0x0017CE40`. It plays sound banks and sound effects. See [Runtime libraries: The SNDF sound client](architecture/runtime-libraries.md#the-sndf-sound-client). See also [Audio: The layers](architecture/audio.md#2-the-layers). See also [From Episode II to Episode III: 10. Sound and movies](architecture/from-episode-ii.md#10-sound-and-movies).

**SNDF client**: The 84 library functions on the EE that talk to `SNDFI.IRX`. The game calls 22 of them to install banks, start voices and send commands. See [Audio: The SNDF client](architecture/audio.md#5-the-sndf-client).

**Sofdec**: The movie player of CRI Middleware (`MWSFD` 3.65), driven by `src/main/moviePlayer.c` through the `mwPly` functions. See [Runtime libraries: Sofdec movies](architecture/runtime-libraries.md#sofdec-movies).

**Sofdec header**: the 2,030-byte private stream 2 body of pack 2 with the format name `SofdecStream`, the multiplexer version, the playing times, the frame count and three stream records. See [Movies, images and icons: 2.3 The Sofdec header pack](formats/movies-images-and-icons.md#23-the-sofdec-header-pack).

**Sofdec layer**: The functions of `src/main/moviePlayer.c` that create, start, step, pause and release the CRI Sofdec player. See [Cutscenes: The Sofdec layer](scripting/cutscenes.md#the-sofdec-layer).

**Sofdec movie (.sfd)**: a CRI movie file, an MPEG-1 program stream of 2,048-byte packs with MPEG-1 video and ADX sound. See [Movies, images and icons: 2. Sofdec movies](formats/movies-images-and-icons.md#2-sofdec-movies).

**Soft circle shadow**: Ground shadow kind 4: a flat octagon under the actor, dark in the middle and transparent at the rim. See [Actors: Ground shadows](libraries/actors.md#soft-circle).

**Soft reset**: START pressed while L1, R1 and SELECT are held. It sets the abort flag. See [Field: The soft reset](game/field.md#the-soft-reset). See also [Party and growth: Starting the screen](game/party-and-growth.md#starting-the-screen).

**Soft reset bit**: `LOOP_FLAG_BIT26` (0x04000000) of the game loop flags, set by `sefFlagSetBit26` when L1, R1 and SELECT are held and START is pressed. Events, movies and other screens leave when it is set. See [Cutscenes: Pause, skip and end](scripting/cutscenes.md#pause-skip-and-end).

**Soft reset combination**: L1, R1 and SELECT held with a fresh press of START (`PAD_SOFT_RESET`). See [xgl: The pad record](libraries/xgl.md#the-pad-record).

**Soft reset in battle**: L1, R1 and SELECT held with START pressed, which ends the E.S. battle with resume action 3 while it is allowed. See [E.S. battles: The main loop](game/es-battle.md#the-main-loop).

**Soft reset keys**: L1, R1 and Select held with START pressed. During the screens of the session start they set LOOP_FLAG_BIT26 and return to the title. See [Boot, logos and title screen: The soft reset](game/title-and-boot.md#12-the-soft-reset).

**Solver body**: `TiSolverState`, the 64-byte moving point of a dynamics node with previous position, position, accumulator, node pointer and gust factor. See [Animation: What a dynamics node is](libraries/animation.md#what-a-dynamics-node-is).

**Sort key**: the signed byte of a line that sets the order of the lines inside one effect record. See [sv: Lines in sort-key order](libraries/sv.md#lines-in-sort-key-order).

**Sound area**: The number (kind low byte plus one) of the 0x700 mesh triangle under a point. It selects footstep sounds and effects and the area of the sound cues. See [Maps and collision: The sound area mesh (0x700)](game/maps-and-collision.md#the-sound-area-mesh-0x700).

**Sound area mesh**: group 0x700, triangles whose kind 0x400 + n gives sound area n + 1. See [Maps and field data: Sound areas](formats/maps-and-field-data.md#sound-areas-0x0700).

**Sound bank**: A file of sound effect programs installed into SNDF with `seBankInstall`. Installing it assigns sound numbers to its entries inside a bank slot. See [Audio: Bank files and their installation](architecture/audio.md#8-bank-files-and-their-installation).

**Sound driver setup**: `soundDriverSetup` in `src/main/sound_driver.c`, run once after the IOP modules are loaded. It starts the ADX server, the SNDF driver, the mixer settings and the music queue. See [Audio: Start-up](architecture/audio.md#3-start-up).

**Sound layout mode**: The value chosen by `soundSongSelect` (0 field, 1 battle, 2 and 4 battle variants, 3 minigame). It selects a boundary row and the division of SNDF memory between bank slots. See [Audio: Sound layout modes](architecture/audio.md#7-sound-layout-modes).

**Sound natives**: The 16 natives of the script module `sound` (`se`, `sePos`, `adxLoad`, `roboFoot` and the others) in `src/main/sbSoundNatives.c` and `src/main/scriptStoredValue.c`. See [Audio: The sound natives of scripts](architecture/audio.md#18-the-sound-natives-of-scripts).

**Sound number**: The number by which the game starts a sound effect. It is assigned to a bank, program, key and index when a bank is installed and indexes the channel assignment table. See [Audio: Sound numbers and bank slots](architecture/audio.md#6-sound-numbers-and-bank-slots).

**Sound record block**: `gSoundRecordBlock`, the central state of the sound code. It holds the 63 voice channel states, the four ADX slots, the layout mode, the ramps and the bank assignment table. See [Audio: The sound record block](architecture/audio.md#4-the-sound-record-block).

**Sound slot**: one of the four CRI ADX players of Episode III. Slot 0 plays the field music, slot 1 the event tracks and voices. See [From Episode II to Episode III: 10. Sound and movies](architecture/from-episode-ii.md#10-sound-and-movies).

**Sound step**: `soundApplySettings`, called by `xglRenderFrame` every frame. It steps the ramps, the channel states and the effect return level. See [Audio: Sound in one frame](architecture/audio.md#16-sound-in-one-frame).

**Sound test**: A title screen mode that plays the voices and sounds of a fixed list. See [HaKox: The sound test](game/minigames/hakox.md#the-sound-test).

**Sound work buffers**: The 1 MiB pool block tagged 0xCF800000 that the field splits between sound work sources 0 and 1. See [Field: Sound work buffers](game/field.md#sound-work-buffers).

**Span table**: The table at offset 0x78000 of the font file that gives the first and last used column of each glyph. See [Fonts and text drawing: Proportional widths](libraries/fonts-and-text.md#proportional-widths). See also [Text and fonts: The span table](formats/text-and-fonts.md#the-span-table).

**Spawn**: The arrival of a character. Its marker spirals down to a start cell for 240 frames, or 10 when hurried, then the character appears. See [HaKox engine: Spawning characters](game/minigames/hakox-engine.md#spawning-characters).

**Speaker name**: the name in square brackets at the start of a dialogue string. See [Text and fonts: Speaker names](formats/text-and-fonts.md#speaker-names).

**Spec list**: The table of a script that a group is built from. It is a list of 10-byte emitter entries with frames, period, emitter table and kind. See [sef: Record tables and spec lists](libraries/sef.md#record-tables-and-spec-lists).

**Spec list / emitter table**: the particle emitters of kinds 0x40, 0x42, 0x49.

**Special**: A key-tracked slot effect of the screen filter system, started from the special sequence of an effect. See [sdv: specials](libraries/sdv.md#specials-slot-effects-with-key-tracks).

**Special attack**: a command of record kind 4 that costs Boost stock and gains a level with every use. See [Battle rules and flow: Special attacks](game/battle.md#special-attacks). See also [E.S. battle commands: Special attacks](game/es-battle-commands.md#special-attacks).

**Special attack package**: The packed file at 0x00980000 with the extended motion, the effect and the sound of a special attack. See [E.S. battles: The special attack package](game/es-battle.md#the-special-attack-package).

**Special death**: The death scene of a unit with `motionFlags` 0x80, with its own motion and effect, skipped when another runs. See [E.S. battles: A special death](game/es-battle.md#a-special-death).

**Special flag word**: A word of the battle table set by the script native `specialFlag` that fixes heights, moves the map and fixes the layout. See [E.S. battles: The special flag word](game/es-battle.md#the-special-flag-word).

**Special key table, alter row, flare run, camera script**: the four timed sequences beside the slots.

**Special menu**: Menu 4, which lists the specials of the E.S. and enables only the one of the running Anima level. See [E.S. battle commands: The special attack menu](game/es-battle-commands.md#the-special-attack-menu).

**Special record**: One of 32 records of 0x80 bytes of `gSdvSpecialRecords` that holds the time, key and placement of a special. See [sdv: the special records](libraries/sdv.md#the-special-records).

**Specular highlight**: The reflection term of lights 0 to 2, raised to a power of two chosen by the material and weighted by the specular color. See [The model library: Lighting](libraries/pxy.md#lighting).

**Speed factor**: a factor between 0.4 and 0.9 that slows a character down while it bumps into others. See [Field enemies and NPCs: Section 1: the steering](game/field-enemies.md#section-1-the-steering).

**Speed level**: The game speed that selects the walk speed and the motion rate of the characters. See [HaKox engine: Walking](game/minigames/hakox-engine.md#walking).

**Speed track**: The point track named sizeKeys in the source. Its value is the base speed that multiplies every motion step. See [Effect drawing: The line record](libraries/sef-drawing.md#the-line-record).

**Sphere test**: The test of a bounding sphere against the six planes of a camera volume. See [The model library: Sphere tests against the camera](libraries/pxy.md#sphere-tests-against-the-camera).

**Spinning point layers**: The animated cursor flare of ten rotated squares. See [Fonts and text drawing: Cell and icon drawers](libraries/fonts-and-text.md#cell-and-icon-drawers).

**Spring**: A value that eases toward a random target and tilts or moves the backdrop. See [Party and growth: The frame](game/party-and-growth.md#the-frame).

**Spring step**: The damped spring that moves the skill board camera. See [Fonts and text drawing: The skill board](libraries/fonts-and-text.md#the-skill-board).

**Sprite packet builder**: the `ksprite` code that builds GS packets of A+D register writes for lines, strips and textured quads. See [Battle engine: The sprite packet builder](game/battle-engine.md#the-sprite-packet-builder).

**Sprite record**: the 14 quadwords that describe one effect sprite to the microprogram. See [sv: Record builders](libraries/sv.md#record-builders).

**Square step**: The larger step used for a numeric row while Square is held. See [The channel test program: Numeric steppers](game/test-menu.md#numeric-steppers).

**srs**: The layer of sef that turns effect keys into file names and disc paths and registers loaded effect files in the image lists. Its code is src/main/srs.c. See [sef: Effect files](libraries/sef.md#effect-files).

**srsAtan2**: A two-argument arctangent that reads a table of 1025 values of atan(n/1024). See [Effect drawing: The atan table](libraries/sef-drawing.md#the-atan-table).

**Stacked block**: The second block model used for a block that has another block on the cell above it. See [HaKox engine: The models of the cells](game/minigames/hakox-engine.md#the-models-of-the-cells).

**Stage clear reward**: The movie and items given when a whole world is cleared for the first time. See [HaKox: Rewards and milestones](game/minigames/hakox.md#rewards-and-milestones).

**Stage file**: A bitmap preview followed by a board image, named `Stage_0000.BMP` to `Stage_0909.BMP`. See [HaKox: The stage section](game/minigames/hakox.md#the-stage-section). See also [HaKox engine: Stage files](game/minigames/hakox-engine.md#stage-files). See also [Game data tables: Stage files](formats/game-tables.md#stage-files).

**Stage group**: A block of ten stages. Groups 0 to 5 are the six worlds. See [HaKox: Stage numbers and groups](game/minigames/hakox.md#stage-numbers-and-groups).

**Stage menu**: The ten stages of a group with their best times and scores. See [HaKox: The stage menu](game/minigames/hakox.md#the-stage-menu).

**Stage number**: The index of a board, made of a world and a stage within it. Boards 90 to 98 are demo boards. See [HaKox engine: Stage numbers](game/minigames/hakox-engine.md#stage-numbers).

**Stage ready screen**: The screen before play where the lift lanes are given to the two controller ports. See [HaKox: The stage ready screen](game/minigames/hakox.md#the-stage-ready-screen).

**Stage script**: The table gBoardScript of 3072 words with ten sections that drive the tutorial stages with camera moves, texts, waits and demo input. See [HaKox engine: Stage scripts](game/minigames/hakox-engine.md#stage-scripts).

**stageSetup**: The function that builds a place from the unpacked map: light set, foot effect table, archive entries, collision init, markers, record tables and the map model. See [Maps and collision: stageSetup step by step](game/maps-and-collision.md#stagesetup-step-by-step).

**Staggered reveal**: The way `pagedTableDrawPage` fades the entries of a list in one after another outward from the cursor. See [The main menu: List frames and the staggered reveal](game/main-menu.md#list-frames-and-the-staggered-reveal).

**Staging point**: `cameraStagingVector`, the point the look-at channel moves and the camera aims at while bit 1 of the channel flags is set. See [Cameras: One frame of the channels](game/cameras.md#one-frame-of-the-channels).

**Start bonus banner**: A banner that slides in at the start of a battle with an icon for the start boost award or the E.S. bonus level, shown for 31 frames. See [Battle HUD: The start bonus banner](game/battle-hud.md#the-start-bonus-banner).

**Start cell**: A cell where characters appear. A board has at most four. See [HaKox engine: Spawning characters](game/minigames/hakox-engine.md#spawning-characters).

**Start id**: The scene id where a replay starts, word 4 of a scene record. See [The Data mode and the Database viewers: Starting a replay](game/database-viewer.md#starting-a-replay).

**Start mode**: the value of battleStartModeGet (0, 1, 2 or 4) that decides the first round and the facing of both sides. See [Battle rules and flow: Start modes](game/battle.md#start-modes). See also [E.S. battles: The start mode](game/es-battle.md#the-start-mode).

**Start options**: The bit set passed to `saveLoadMenuRun`. Bit 0x1 opens on the E.S. roster, 0x2 starts the autoplay run, 0x4 and 0x8 put the cursor on the Segment File or Database entry. See [The main menu: Opening the menu](game/main-menu.md#opening-the-menu).

**Stat block**: BattleStats, the 0xE8-byte record of one unit with its stats, equipment, statuses and Break gauge. See [Battle rules and flow: The stat block](game/battle.md#the-stat-block).

**Stat comparison**: The box that shows the old and new values of up to eight stats of a character if the item in the list were equipped. It equips the item for a moment and restores the old state. See [Shop: The stat comparison](game/shop.md#the-stat-comparison).

**Stat node**: A type 0 node whose value 0x59 to 0x66 hands out a consumable that most likely raises a parameter. See [Party and growth: Stat nodes](game/party-and-growth.md#stat-nodes).

**Stat table**: The two-column table of twelve stats (ten for an E.S.) with values coloured against a second set of stats. See [The main menu: Stat tables](game/main-menu.md#stat-tables).

**State block**: The 0x470 byte working record of the result screen, allocated from its own 64 KB pool. See [Party and growth: The result screen](game/party-and-growth.md#the-result-screen).

**StateSaveImage**: The 0xA40-byte copy of the place, player position, story progress, flags, inventory, money and kisekae values made by `stateSave`. See [Save data: The story tables](architecture/save-data.md#the-story-tables).

**Static attach point**: a fixed 0x40-byte node with an id at +0x38, used to attach child actors (weapons).

**Status bits (text step)**: The state word at +0x00 of a text step, with bits for opening, closing, page change, waiting, finished and done (0x800). See [UI windows: Status bits](libraries/ui-windows.md#status-bits).

**Status card**: The box of one roster member in the card column, drawn by `characterStatusCardDraw` or `unitStatusCardDraw`. See [The main menu: Status cards](game/main-menu.md#status-cards).

**Status effect overlay**: a lasting visual effect of category 0x136 that runs while a status bit of a unit is set. See [Battle engine: Effects of units](game/battle-engine.md#effects-of-units).

**Status line**: A line of status names that fades in on a party panel while L1 or L2 is held, and below the target at information level 3. See [Battle HUD: Updating a panel](game/battle-hud.md#updating-a-panel).

**Status page**: Page 5, which shows the equipment, ethers, tech attacks, skills, special attacks or unit skills of a member one list at a time. See [The main menu: The status page](game/main-menu.md#the-status-page).

**Status row**: one of the two rows of 32 statuses, row 0 for bad and row 1 for good effects, stored as turn counts in byBit. See [Battle rules and flow: Two rows of 32](game/battle.md#two-rows-of-32).

**Steal**: the ethers 0x3E and 0x3F that take the steal item of an enemy with 50 or 75 percent, once per enemy. See [Battle rules and flow: Special actions](game/battle.md#special-actions).

**Steering**: The per-frame movement of an actor towards its target position (30 percent per frame) and yaw (at most 20 degrees per frame). See [E.S. battles: Moving and turning](game/es-battle.md#moving-and-turning).

**Steering flags**: The word at +0xA4 of a path agent, valid for one frame: arrived (0x200), no path (0x800), too long (0x1000), passed the goal (0x2000), waiting (0x4000). See [Field navigation and NPC behaviours: The steering flags](game/field-movement.md#the-steering-flags).

**Steering output**: The unit direction at +0x90 of a path agent that the movement handlers of section 1 follow. See [Field navigation and NPC behaviours: Steering output](game/field-movement.md#steering-output).

**Steering record**: the section 1 record that moves the position each frame (stand, follow the track, walk straight, ellipse). See [Field enemies and NPCs: Section 1: the steering](game/field-enemies.md#section-1-the-steering).

**Stem**: The text form of an effect key, for example pe310_020. File names and script items start with it. See [sef: Stems and names](libraries/sef.md#stems-and-names).

**Step block**: The 16 bytes of sefKeyframeStepBlock that hold the step in thousandths of a frame, the scaled frame step, the record step and the point step. See [Effect drawing: Time and the step block](libraries/sef-drawing.md#time-and-the-step-block).

**Step chain**: the stack of step functions that loads a battle, runs it through advanceUpdate and ends it. See [Battle rules and flow: The step chain](game/battle.md#the-step-chain).

**Step counter**: gSefExecSteps, increased by one at the start of every effect step. Records of one owner group effect share its value. See [sef: Owner group effects](libraries/sef.md#owner-group-effects).

**Step stack**: The state machine of the whole game in `src/main/sbValueSlots.c`, eight step routines that are set, pushed, popped and run once per frame by `Game`. See [Events: The step stack](scripting/events.md#the-step-stack). See also [From Episode II to Episode III: The game loop](architecture/from-episode-ii.md#the-game-loop).

**Step stack (SaveStack)**: a four-level stack of step functions held in a callback slot. A step can push a sub-step and resume when it returns. See [Battle engine: The step stack](game/battle-engine.md#the-step-stack).

**Step thump**: Effect 0x10064033, started every 30 moving frames of an E.S. See [Field: The sounds of an E.S.](game/field.md#the-sounds-of-an-es).

**Stepped value**: A current level and a target level that `stepValueTowardTarget` moves together by `gVsyncsPerFrame * 16` per frame. See [xgl: Stepped values](libraries/xgl.md#stepped-values).

**Stick word**: A button word built from the sticks: the left stick as the d-pad bits, the right stick as the face button bits. See [xgl: The pad record](libraries/xgl.md#the-pad-record).

**Stock of characters**: The value `remainingCharacters`, which falls by one per appearing character and rises by the combo length minus one per goal. See [HaKox: The counter line](game/minigames/hakox.md#the-counter-line).

**Story progress**: The single number `gSaveStateIndex` read and written by `getSceneFlag` and `setSceneFlag`, which reaches 240 at the change to the second disc. See [Events: Flags](scripting/events.md#flags).

**Story progress value**: The number returned by `masterFlagValueGet`, the save state index or 393 once the game is cleared, compared with every threshold. See [The Database and the Segment File: Story progress and the cleared game](game/database-and-segment-file.md#story-progress-and-the-cleared-game).

**Story progress word**: `gSaveStateIndex`, the single number that measures how far the story has gone. See [Save data: Story progress](architecture/save-data.md#story-progress).

**Strategy**: The value unk_8E of a party E.S.: 0 to 2 select an automatic thinking row and 3 gives manual control. See [E.S. battle commands: The strategy menu](game/es-battle-commands.md#the-strategy-menu).

**Stream pool**: The 12 MiB pool block of the event pack reader, with the output at +0x80000 and the first chunk at its end. See [Scripts and archives: The streaming reader](formats/scripts-and-archives.md#the-streaming-reader).

**Stretch pass**: The GS list built by xglRenderBuildMovieFrame that copies the finished frame into the display buffer in eight bilinear strips, with dithering and the brightness colour. See [Rendering pipeline: The scaled mode](architecture/rendering.md#the-scaled-mode).

**Stride**: The row size of a key sequence in halfwords (10, 11, 2 and 32 for the sweep, wind, special and alter tables). See [sdv: the effect table header](libraries/sdv.md#the-effect-table-header).

**String (NjString)**: A 0x108-byte record holding markup text, colour, zoom and style that the library turns into font codes. See [nj 2D layer: The string record](libraries/nj.md#the-string-record).

**String markup**: The tag language inside game texts for colour, size, ruby and icons, converted by the layout into font codes. See [nj 2D layer: The markup language](libraries/nj.md#the-markup-language).

**String pulling**: The removal of waypoints that a straight line can skip, testing that the line crosses each portal inside its middle 60 percent. See [Field navigation and NPC behaviours: String pulling](game/field-movement.md#string-pulling).

**String style flags**: Bits of a string that pick the font effect, proportional spacing, alignment and blend. See [nj 2D layer: Style flags](libraries/nj.md#style-flags).

**String table**: A section of an image with an index array and the text it points to. Natives receive string indices and look them up here. See [The SB virtual machine: The string table](scripting/sb-vm.md#the-string-table). See also [Scripts and archives: String table](formats/scripts-and-archives.md#string-table).

**Strip header**: The three-quadword block in front of each strip with the UNPACK code, primitive count and GIF tag. See [sdv: drawing an alter](libraries/sdv.md#drawing-an-alter).

**Strip restart flag**: the lowest bit of the v texture coordinate, which starts a new strip in the float forms. See [Models and textures: Vertex batches](formats/models-and-textures.md#vertex-batches).

**Studio**: A 3D view of `0xD80` bytes made of a light block and two cameras. There are four of them in `gStudioRecords`. See [xgl: Studios](libraries/xgl.md#studios).

**Stun**: the state of a person or cast character after a trap, with flag 0x2000, a stun effect and its path paused. See [Map units: The stages of a trap](game/map-units.md#the-stages-of-a-trap).

**Sub host**: A record of one plane and one string used for the boxed texts of the battle HUD. See [nj 2D layer: The sub host](libraries/nj.md#the-sub-host).

**Submit**: The step that turns the next-model block into a packet, tests visibility, computes fog and fade and enters the parts into draw entries. See [The model library: Submitting a model](libraries/pxy.md#submitting-a-model).

**Surprise motion**: the motion table entry 3, played once when an enemy notices the player. See [Field enemies and NPCs: The common reaction of enemies](game/field-enemies.md#the-common-reaction-of-enemies).

**Suspended thread**: A thread with bit 31 of its status word set. The frame loop skips it. Place threads are suspended during a battle. See [The SB virtual machine: Starting and ending](scripting/sb-vm.md#starting-and-ending).

**sv layer**: the drawing back end of the effect system that turns effect points into VU1 sprite packets and effect models. See [sv: Files](libraries/sv.md#files).

**sv microprogram**: the VU1 program of 594 quadwords uploaded at the start of every draw list pass. See [sv: The microprogram](libraries/sv.md#the-microprogram).

**svResourceTypeLists**: the table of the 44 image lists at 0x475600. See [sv: The list table](libraries/sv.md#the-list-table).

**Swimsuit mode**: The Memory Code option, offered for cleared saves, that replays a scene with the party in their costume models. See [The Data mode and the Database viewers: The swimsuit mode](game/database-viewer.md#the-swimsuit-mode).

**Switch**: Opcode 0x62, the only instruction of variable length, with a count byte, a default displacement and sorted (value, displacement) pairs. See [Scripts and archives: The switch](formats/scripts-and-archives.md#the-switch).

**Switch instruction**: Opcode 0x62, a jump by a sorted table of key and displacement pairs searched by binary search. See [The SB virtual machine: The switch](scripting/sb-vm.md#the-switch).

**Synopsis**: The story-so-far picture and text shown for a loaded game while the scene loads. See [Boot, logos and title screen: The synopsis](game/title-and-boot.md#the-synopsis).

**Synopsis picture**: a 512 by 448 JPEG `mnu\syno\NNN.jpg` chosen by the story progress when a save is loaded. See [Movies, images and icons: 4.6 How each family is used](formats/movies-images-and-icons.md#46-how-each-family-is-used).

**synopsisViewer**: Viewer of the synopsis opened from the main menu with L2 or R2. See [Boot, logos and title screen: The synopsis](game/title-and-boot.md#the-synopsis).

**System window**: The talk window opened by `Sys`, centred on the screen. See [Events: The talk window](scripting/events.md#the-talk-window).

**system.ico**: the 3D icon of the save, a box-shaped card with a 128 by 128 run-length coded texture of the logo. See [Movies, images and icons: 6.3 system.ico, the 3D icon](formats/movies-images-and-icons.md#63-systemico-the-3d-icon).

## T

**Table pool**: The 0x4000-byte block from the memory pool that paged tables take their arrays from with a bump pointer. See [UI windows: Paged tables](libraries/ui-windows.md#paged-tables).

**Table root**: The 8-word header of a page with its title, record array, cursor and count. See [The channel test program: Data model](game/test-menu.md#data-model).

**Tag**: The byte stored next to each stack word that tells what kind of value it is: empty, number, string index, tag 3, entry position or tag 5. See [The SB virtual machine: Tags](scripting/sb-vm.md#tags).

**Tag byte**: One byte per stack word. 0 means omitted, 2 means a library key. See [Natives: the calling convention](scripting/natives.md#the-calling-convention).

**Tag words**: The twelve words of a pool block header after the links. Allocation clears words 0 to 2, the only ones the game uses, and word 1 holds the role of the block. See [Memory: The block header](architecture/memory.md#the-block-header).

**Tagged pool block**: A memory pool block identified by a tag word, filled with the file of a given key by `poolBlockQueueWordWrite`. See [Save data: Tagged pool blocks](architecture/save-data.md#tagged-pool-blocks).

**Tagged record**: a record of a menu container that starts with a three-letter tag (`DBF`, `SEG`, `TOP`, `CHA`, `EVE`, `MVD`). See [Game data tables: Container](formats/game-tables.md#container).

**Talk flags**: the half word written by `enepc.talkAlgoType` that chooses the greeting, talk motion, turning and looking of a character during a talk. See [Field enemies and NPCs: Talks](game/field-enemies.md#talks).

**Talk handler**: `actorSlotBindingUpdate`, the override handler that runs a character during a talk with the player or another character. See [Field enemies and NPCs: Talks](game/field-enemies.md#talks).

**talk module**: The script native module that opens the talk, thought and system windows, the selection box, event messages and event pictures. See [Events: The two native modules](scripting/events.md#the-two-native-modules).

**Talk partner**: The current kind-2 target of the interaction target list, kept in `gMovieCurrentIndex` and used by the native `KeyWait`. See [Events: Balloons over people](scripting/events.md#balloons-over-people).

**Talk window**: The large text window opened by `talk.Msg`, by default from (11, 340) to (499, 433), which darkens the rest of the frame on channel 0. See [Events: The talk window](scripting/events.md#the-talk-window).

**Target flags**: the byte at +0x06 of a command record that selects the side, the user, defeated units, all units or a pair. See [Battle rules and flow: Target flags](game/battle.md#target-flags).

**Target mode**: HPMAX, HPMIN, RANDOM, LEADER or LAST, the rule by which a thinking E.S. picks its target. See [E.S. battle commands: Target modes](game/es-battle-commands.md#target-modes).

**Target panel**: The panel `gFallbackSlotRecord` that floats over the current target with its name plate, gauges, status line and resistance cells. See [Battle HUD: The target panel](game/battle-hud.md#the-target-panel). See also [The Database and the Segment File: The target panel](game/database-and-segment-file.md#the-target-panel).

**Target pick by direction**: battleTargetPickByDirection, which moves a target cursor to the nearest unit on screen in a pad direction. See [E.S. battle commands: Target selection by direction](game/es-battle-commands.md#target-selection-by-direction).

**Target reticle**: A spinning marker of corner pieces, two counter-rotating rings and a crosshair drawn over a unit that `OV02` points at. See [Battle HUD: Target reticles](game/battle-hud.md#target-reticles).

**Temporary place**: A place entered with `sceneEnterWithReturn`, which stores a return point in the save image and resets the second half of the encounter flags. See [Save data: Temporary places](architecture/save-data.md#temporary-places). See also [Events: Temporary places](scripting/events.md#temporary-places).

**Temporary scene**: A scene entered with `sceneEnterWithReturn` that keeps the place to return to, shown by `LOOP_FLAG_SCENE_RETURN`. See [The main menu: The return prompt](game/main-menu.md#the-return-prompt).

**Territory**: the circle around the home point of a character with the radius given to `enepc.setAlgoType`, inside which it wanders, scans or follows. See [Field enemies and NPCs: Section 7: the behaviour parameters](game/field-enemies.md#section-7-the-behaviour-parameters).

**Test file loader**: The routine that reads a host file at a growing cursor starting at 0x00E00000. See [The channel test program: Loading](game/test-menu.md#loading).

**Test loop**: battleSceneMain, a self-contained loop that runs battles back to back, reached only through the unused matuzawaTestEntry. See [Battle rules and flow: The test loop](game/battle.md#the-test-loop).

**TEST MENU**: The full-width Japanese title of the test program, with the single row "1. Screen effect test". See [The channel test program: The TEST MENU](game/test-menu.md#3-the-test-menu).

**Test play dump**: a development feature that writes the battle counters as Japanese CSV files to `host0:`. It never runs in the released game. See [Battle engine: The test play dump](game/battle-engine.md#the-test-play-dump).

**Test scene skeleton**: The common steps of the launcher scenes: actor pool, studio and camera, loads with asserts, hold mode, frame loop and the exit chord. See [Debug tools: The test scene skeleton and the file loader](game/debug-tools.md#5-the-test-scene-skeleton-and-the-file-loader).

**testLoadFile**: The loader of the test scenes. It asks `xglDebFileSize` for the size and reads with `xglDebFileRead`, both stubs that trap. See [Debug tools: The test scene skeleton and the file loader](game/debug-tools.md#5-the-test-scene-skeleton-and-the-file-loader).

**TEXFLUSH packet**: the three quadwords sent after every list upload so that the GS drops its texture cache. See [sv: Uploading a list](libraries/sv.md#uploading-a-list).

**Text flags**: The word at +0x44 of a text step that selects the window kind and its input handling, for example 0x1 balloon, 0x8 wait for CIRCLE, 0x10 CROSS skips. See [UI windows: Text flags](libraries/ui-windows.md#text-flags).

**Text function**: The row handler that writes the displayed word for a value into the page text buffer. See [The channel test program: Text functions](game/test-menu.md#text-functions).

**Text record (NjTextRecord)**: A small label drawn letter by letter with the letter cells of the font texture instead of the font. See [nj 2D layer: Text records](libraries/nj.md#text-records).

**Text record table**: A list of up to 64 menu rows with name, help text, value, enabled flag and command id that the HUD draws. See [E.S. battle commands: Menu texts](game/es-battle-commands.md#menu-texts).

**Text step**: The 0xB0-byte record (`TextStep`) behind every message window of the field, the event scenes and the minigame. It holds the rectangle, the colours, the page pointers and the reveal state. See [UI windows: The text step record](libraries/ui-windows.md#the-text-step-record).

**Text tag table**: gTextTagTable, 20 entries of 0x20 bytes that place button pictures in windows as fractions of the window size. See [UI windows: Button pictures in the text](libraries/ui-windows.md#button-pictures-in-the-text).

**Text template**: A text of the minigame text table with fixed digit positions, filled every frame for the best times, best scores, the editor status line and the cursor line. See [HaKox engine: Text templates](game/minigames/hakox-engine.md#text-templates).

**Text unit**: One character with its leading codes, the piece that string cutting never splits. See [Fonts and text drawing: Text units](libraries/fonts-and-text.md#text-units).

**Texture area**: The 512 KiB of GS memory from page 0x1C0 (block 0x3800) where textures and images are uploaded. See [Rendering pipeline: Video memory](architecture/rendering.md#video-memory). See also [Models and textures: How a model finds its texels](formats/models-and-textures.md#how-a-model-finds-its-texels).

**Texture offset counter**: `gQuadDepthCounter`, which slides the T coordinate of the shard quads over time. It is not a depth. See [Party and growth: The frame](game/party-and-growth.md#the-frame).

**Texture record**: a 0x60-byte named description of one texture in the uploaded area, not read by the game. See [Models and textures: Texture records](formats/models-and-textures.md#texture-records).

**Texture set**: A block with a count and a table of 20-byte entries whose images xglPacketTextureTrans uploads into the texture area. See [Rendering pipeline: Texture sets](architecture/rendering.md#texture-sets).

**Texture window**: four floats that scale and offset the texture coordinates of a material. See [Models and textures: The material table](formats/models-and-textures.md#the-material-table).

**Think row**: One of four rows of gRoboThinkWeightRows with control words, a danger curve and ten target modes. See [E.S. battle commands: Allies](game/es-battle-commands.md#allies).

**think thread**: The thread named "think" of a battle script, which receives turn starts, action requests and hits of scripted units. See [The SB virtual machine: Messages from the engine](scripting/sb-vm.md#messages-from-the-engine). See also [Battle rules and flow: Script turns](game/battle.md#script-turns).

**Thought window**: The talk window opened by `Think`, centred horizontally with its top at Y 50. See [Events: The talk window](scripting/events.md#the-talk-window). See also [UI windows: Drawing a screen window](libraries/ui-windows.md#drawing-a-screen-window).

**Thread block**: gSbThreadBlock, the record the field fills before a battle with the lead enemy, the encounter list, the contact direction and the battle flags, and that receives the result. See [Battle rules and flow: The thread block from the field](game/battle.md#the-thread-block-from-the-field).

**Thread entry**: The code position where a thread started. Together with its image it identifies the thread for messages, kills and suspension. See [The SB virtual machine: Identity](scripting/sb-vm.md#identity).

**Thread ring**: The list of 32 thread pointers that sbRunThreads rebuilds in table order and then runs each frame. See [The SB virtual machine: Once per frame](scripting/sb-vm.md#once-per-frame).

**Three-column frame**: Three boxed columns with six ruled rows used for a seven-row scrolling list of the battle HUD. See [nj 2D layer: The three-column frame](libraries/nj.md#the-three-column-frame).

**Threshold**: Record words 15 to 17 of a Database entry. A story progress value at or above it unlocks the tier, a negative value means no tier and 0x200 means only a script unlocks it. See [The Database and the Segment File: Banks and DBF records](game/database-and-segment-file.md#banks-and-dbf-records).

**Thumbnail slot**: One of the five 0xE000-byte buffers of the save screen that hold decoded thumbnails around the cursor. See [Save data: Thumbnails in the list](architecture/save-data.md#thumbnails-in-the-list).

**Ti animation library**: The library of `src/main/Ti*.c` that turns skeletons, XAC curves and XST streams into bone matrices every frame, with hair and cloth physics, wind, parts animation and water. See [Animation: Files](libraries/animation.md#files).

**Tier**: One of up to three text levels of a Database entry, each unlocked by its own threshold. See [The Database and the Segment File: Entry flag bytes](game/database-and-segment-file.md#entry-flag-bytes).

**TIM2 picture**: a standard Sony picture file, used for the logos of the episode summaries. See [Models and textures: TIM2 pictures](formats/models-and-textures.md#tim2-pictures).

**Timed channels**: Five channels in `cameraTable` that move the field of view, the roll, the aim, the position or an orbit from a start to an end over a length in frames. See [Cameras: The timed channels](game/cameras.md#the-timed-channels).

**Timed move**: a linear change of position, rotation, scale or transparency over a number of frames, run by `src/main/stepMove.c`. See [Map units: Timed moves](game/map-units.md#timed-moves).

**Title**: The title screen function at 0x00A81718 in OV01. It loads the screen, runs the menu and returns the selection word. See [Boot, logos and title screen: The title screen](game/title-and-boot.md#5-the-title-screen).

**Title clips**: `titlebg1.sfd` to `titlebg3.sfd`, the 40-second silent background movies of the title screen, played in a random rotation. See [Movies, images and icons: 2.9 The title clips](formats/movies-images-and-icons.md#29-the-title-clips).

**TITLE_ENTRY**: The macro that builds a selection word from an overlay number and a function. See [Boot, logos and title screen: The title loop](game/title-and-boot.md#the-title-loop-and-the-selection-word).

**titlebg1.sfd**: The first of the looping Sofdec background movies of the title. The digit in the name is rewritten for each clip. See [Boot, logos and title screen: The background movie](game/title-and-boot.md#the-background-movie).

**titleFadeTransition**: Fades the title screen out when an entry is accepted. See [Boot, logos and title screen: The fade out](game/title-and-boot.md#the-fade-out).

**titleobj.xtx**: Texture set mnu\xx\titleobj.xtx with the menu labels, the menu bars and the disc pictures. See [Boot, logos and title screen: Loading](game/title-and-boot.md#loading).

**titlePictureDraw**: Font draw callback that draws one of two 20 by 24 button-like pictures inside a text. See [Boot, logos and title screen: The text table](game/title-and-boot.md#the-text-table-of-the-device-check).

**Tone cue**: A kind-9 cue item that plays one or more key records at a level, or nothing. See [Sound files: Tone cues and sequence cues](formats/sound.md#tone-cues-and-sequence-cues).

**Top choice**: The first Database state, a two-line choice between the two lists. See [The Database and the Segment File: Four states](game/database-and-segment-file.md#four-states).

**Top menu**: Menu 1 of an E.S. turn with the rows Attack, Anima or Special, Item, Charge and Escape. See [E.S. battle commands: The top menu](game/es-battle-commands.md#the-top-menu).

**Top menu (shop)**: The list of commands 100 to 107 and 118 shown in scene 0 of the shop. Each entry is a message number. See [Shop: The top menu](game/shop.md#the-top-menu).

**Track**: An array of keys in an effect script that gives a value over time, ended by a key time of 0x1000. See [Effect drawing: Key formats](libraries/sef-drawing.md#key-formats). See also [Models and textures: Tracks](formats/models-and-textures.md#tracks).

**Track cursor**: The state that walks a track in time: key index, time in frames and the sampled value. See [Effect drawing: Cursors](libraries/sef-drawing.md#cursors).

**Track frame**: The per-frame update of camera mode -1 (`cameraUpdateAll`), where only the timed channels, the waves and a blend move the camera. See [Cameras: The track frame](game/cameras.md#the-track-frame).

**Track tag**: The header word in front of a track that selects a position kind, an angle kind or a direction kind. See [Effect drawing: Key formats](libraries/sef-drawing.md#key-formats).

**Track value**: An animated value of a model, interpolated from keys at submit time and sent to VU1 at address 0x370. See [The model library: Animated values](libraries/pxy.md#animated-values).

**Tracked point**: One of up to 16 points of a place whose record carries the id of a place. The nearest one decides which place is preloaded. See [Files and resources: Reading the list ahead of time](architecture/files-and-resources.md#reading-the-list-ahead-of-time).

**Trail drift**: The downward movement of every sample of an alter per step, from the float at +0x38 of the alter row. See [sdv: the alter sequence](libraries/sdv.md#the-alter-sequence).

**Transform header**: The 4-byte header of a node stream: a nine-bit channel mask and a mode word whose bit 0x1 turns on parent-scale compensation. See [Animation: Curve streams and transform headers](libraries/animation.md#curve-streams-and-transform-headers).

**Transform order**: the line value that decides whether the scale or the offset vector of a point is applied first. See [sv: Matrices of a line](libraries/sv.md#matrices-of-a-line).

**Transform record**: The position, scale, colour and key of a group (0x40 bytes, 40 in gSefEffectTransforms). See [sef: The transform records](libraries/sef.md#the-transform-records).

**Trap**: Item 56 of the inventory, thrown with R2 and SQUARE and set off by a field action. It stuns people and enemies near it for 300 frames. See [Field: Traps](game/field.md#traps). See also [Map units: Traps](game/map-units.md#traps-kind-0x10000).

**Trap gauge**: The row of markers near the lower right corner of the screen that shows the number of trap items. See [Field: The trap lights](game/field.md#the-trap-lights).

**Travel block**: `CameraTravel`, the camera position, rotation, lens, controller inputs and the camera matrices. See [xgl: The travel block](libraries/xgl.md#the-travel-block).

**Treasure box**: a unit of kind 0x200 that holds one item of the item table and opens from the front with the action button. See [Map units: Treasure boxes](game/map-units.md#treasure-boxes-kind-0x200).

**Triangle clipper**: The routine of the Map program that cuts triangles against five guard band planes instead of removing them. See [The model library: The Map program](libraries/pxy.md#the-map-program).

**Triangle walk**: `UnduCheckSubCrossCheck`, which follows a movement from triangle to neighbour triangle in up to 4 passes of up to 200 steps. See [Maps and collision: Slide modes](game/maps-and-collision.md#slide-modes).

**Trigger kind**: the condition of a locator trigger, such as crossing a line, entering or leaving a circle or square, or pressing the button inside it. See [Field enemies and NPCs: Locator triggers](game/field-enemies.md#locator-triggers).

**Turn order**: The sorted list of slots of one round in `gRoboOrderTable`. See [E.S. battles: Turn order](game/es-battle.md#turn-order).

**Turn order lane**: The row of up to twelve portraits along the top of the screen that shows the order in which the units act. Its state is `gSceneStateBlock`. See [Battle HUD: The turn order lane](game/battle-hud.md#the-turn-order-lane).

**Two-layer kind**: A material kind that writes five quadwords per vertex and kicks the same strip twice with different GIF tags, the second time in GS context 2. See [The model library: Two layers](libraries/pxy.md#two-layers).

**Two-panel frame**: Two boxed columns with five ruled rows used as the frame of the reserve member panel. See [nj 2D layer: The two-panel frame](libraries/nj.md#the-two-panel-frame).

**txy texture block**: The texture part of a model: texture sets of image records that are loaded into GS memory per layer. See [The model library: The txy texture block](libraries/pxy.md#the-txy-texture-block).

**txy texture set**: the textures of a model as 32-bit uploads into the texture area, one set per layer. See [Models and textures: TXY texture sets](formats/models-and-textures.md#txy-texture-sets).

**Type 8 entry**: A Database entry whose type word is 8. The viewer shows it with a taller text box, without links and without a picture. See [The Data mode and the Database viewers: The text and the focus](game/database-viewer.md#the-text-and-the-focus).

**Type bit**: The bit after a copy marker in the 0x0401 coding, taken from the same flag byte, that chooses the short or the long copy. See [Scripts and archives: LZ with two copy forms (0x0401)](formats/scripts-and-archives.md#lz-with-two-copy-forms-0x0401).

**Type code**: byte +0x0E of an equipment record, 8 to 17, naming the kind of equipment. See [Game data tables: Equipment records (sections 0x3C to 0x54)](formats/game-tables.md#equipment-records-sections-0x3c-to-0x54).

## U

**UnduCheck**: The movement and height probe of the game. It moves a position across the collision mesh, handles walls and returns the floor height, or -1000 for none. See [Maps and collision: The probe: UnduCheck](game/maps-and-collision.md#the-probe-unducheck).

**Undulation data**: The name of the collision data in the code (`Undu`, `undulate`). See [Maps and collision: Maps and collision](game/maps-and-collision.md#maps-and-collision).

**Unit command**: one of 29 commands a unit queue can run, from movement to the end of an action session. See [Battle engine: The 29 unit commands](game/battle-engine.md#the-29-unit-commands).

**Unit command queue**: a per-unit queue of up to 32 commands of 0x14 bytes that run one after another (move, motion, wait, effect, fade). See [Battle engine: Unit command queues](game/battle-engine.md#unit-command-queues).

**Unit fade**: a battle task that fades a unit's actors in or out over time. See [Battle engine: The unit fade](game/battle-engine.md#the-unit-fade).

**Unit id**: Number of a unit. 1 to 7 are the playable characters, 8 to 10 further characters (Miyuki, Canaan, Allen), 13 to 16 E.S. units and 18 up enemies. See [Party and growth: The cast and its ids](game/party-and-growth.md#the-cast-and-its-ids).

**Unit key**: the number a place script gives a unit. Key 0 is always the player. Generated keys (traps) start at 0x10000. See [Map units: Slots and keys](game/map-units.md#slots-and-keys). See also [Game data tables: Unit numbers](formats/game-tables.md#unit-numbers).

**Unit kind**: the one-bit type word of a unit (0x1 player, 0x2 person, 0x4 cast character, 0x10 breakable part, 0x40 breakable object, 0x80 invisible actor, 0x100 door, 0x200 treasure box, 0x400 pickup, 0x1000 locator, 0x2000 part on a map flag, 0x4000 effect, 0x8000 service point, 0x10000 trap, 0x20000 child part). See [Map units: Kinds of unit](game/map-units.md#kinds-of-unit). See also [Battle HUD: Filling the queue](game/battle-hud.md#filling-the-queue).

**Unit light**: the colours a unit gets from the floor under it, the ambient colour and the nearest point light. See [Map units: The light of a unit](game/map-units.md#the-light-of-a-unit).

**Unit marker**: One of five short text bursts shown over a unit in battle, with a white centre and a yellow glow. See [The Database and the Segment File: Unit markers](game/database-and-segment-file.md#unit-markers).

**Unit skill**: A disk of category 7 installed in an E.S. slot 10 to 19, limited by CPU capacity. See [Party and growth: Unit skills of the E.S.](game/party-and-growth.md#unit-skills-of-the-es).

**Unit snapshot**: A 0x40-byte copy of the panel data of one E.S. that the menus send to the HUD. See [E.S. battle commands: Panels and other HUD output](game/es-battle-commands.md#panels-and-other-hud-output).

**Unit table**: the 255 records of 0x230 bytes at 0x0055E5C0 (`gRgDispModelTable`), found by key with probing from `key % 255` in steps of 2. See [Map units: Slots and keys](game/map-units.md#slots-and-keys). See also [Battle engine: The unit table](game/battle-engine.md#the-unit-table).

**Unit type**: the low two bits of motionFlags, a category of unit that selects type bonuses and kill bonuses. See [Battle rules and flow: Unit traits](game/battle.md#unit-traits).

**Unit weight**: The movement factor at +0x28 of a collision object, computed from the steepness of the last step and used to shorten the next movement. See [Maps and collision: The result](game/maps-and-collision.md#the-result).

**Unlock flags**: Roster bits 0x04, 0x08 and 0x10 opened by the consumables 0x39 to 0x3B. Bit 0 (script native `EnSeg`) and bit 1 open main menu entries. See [Party and growth: The roster table](game/party-and-growth.md#the-roster-table).

**Unlock group**: One of five flags that open characters and worlds by the story progress of the main game. See [HaKox: Unlocks](game/minigames/hakox.md#unlocks).

**Unpack**: `xglMcImageUnpack`, which copies the image back into the game tables after a load, except the story tables. See [Save data: Pack and unpack](architecture/save-data.md#pack-and-unpack).

**Unpacked map**: The archive of four (offset, size) entries that `slotZeroLoadDecode` unpacks into the block with the role 0xCF080000. Entry 0 is the scene data, 1 the model data, 2 the collision block. See [Maps and collision: stageSetup step by step](game/maps-and-collision.md#stagesetup-step-by-step).

**Upload chain**: The DMA chain built by `makeGstransChain` that copies a decoded frame into GS memory one 16 × 16 macroblock at a time. See [Cutscenes: The Sofdec layer](scripting/cutscenes.md#the-sofdec-layer).

**Upload record**: a 0x20-byte record of a texture set that sends one band of 32-bit pixels to the texture area. See [Models and textures: Upload records](formats/models-and-textures.md#upload-records).

## V

**Validity check**: The per-frame probe of trackActorAdvancePhase that requests a new path when the way to the waypoint or the goal is blocked. See [Field navigation and NPC behaviours: The validity check](game/field-movement.md#the-validity-check).

**Value stream**: The XST data form read by `tiMotionReadAnimatedValues`: per value a mode word (0 absent, 1 constant, n a table of n frames) followed by its floats. See [Animation: The XST element and value streams](libraries/animation.md#the-xst-element-and-value-streams).

**Vanish**: the defeat animation of an enemy unit, run as unit commands. See [Battle engine: The vanish of an enemy](game/battle-engine.md#the-vanish-of-an-enemy).

**Variant key**: A battle effect key from pe300 to pe340. Sixteen neighbouring sub numbers share one script that picks a variant from the sub number. See [sef: Variant keys](libraries/sef.md#variant-keys).

**Vector debug font**: The line-strip glyphs of debugDraw.c used by developer displays and the profile list. See [Rendering pipeline: Vector debug text](architecture/rendering.md#vector-debug-text).

**Vertex batch**: up to 30 vertices of triangle strips with their arrays at multiples of the vertex count. See [Models and textures: Vertex batches](formats/models-and-textures.md#vertex-batches). See also [The model library: A vertex batch](libraries/pxy.md#a-vertex-batch).

**Vertex type**: header word 3 of a vertex batch, bit 0 for per-vertex colors and a skin code above it. See [Models and textures: Vertex batches](formats/models-and-textures.md#vertex-batches).

**Vibration option**: Byte `0x42` of the options block (`gPadLatchBlocked[0]`), which blocks all rumble requests when set. See [xgl: Vibration](libraries/xgl.md#vibration).

**VibrationEngine**: The rumble sequencer that runs the small motor for a number of frames and fades the large motor between two strengths on port 0. See [xgl: Vibration](libraries/xgl.md#vibration).

**Video memory cursor**: the word address in GS memory where the next image or palette of a list is placed. See [sv: Images and palettes in video memory](libraries/sv.md#images-and-palettes-in-video-memory).

**View frame**: the GS registers and the screen scale and offset sent to VU1 for the active camera. See [sv: The view frame](libraries/sv.md#the-view-frame).

**View point**: The point at +0x40 of an entry that the camera aims at. It starts each frame as the player position. See [Cameras: The view point](game/cameras.md#the-view-point).

**View volume**: `CameraVolume`, the camera view matrix, 16 corner points, 12 planes and the planes transposed in groups of three for fast sphere tests. See [xgl: Building the view](libraries/xgl.md#building-the-view).

**Viewer camera**: The orbit camera of the model viewer, scaled by the model height, turned with the left stick, zoomed with the right stick and raised with the d-pad pressure. See [The Data mode and the Database viewers: The camera](game/database-viewer.md#the-camera).

**Viewer light set**: One of two fixed sets of grey directional lights. List 0 uses the second set, lists 1 and 2 the first. See [The Data mode and the Database viewers: Lights](game/database-viewer.md#lights).

**VIF1 interval timer**: A stopwatch in the VIF1 interrupt handler that sums timer 1 counts between two interrupt marks in the drawing packet. Its sum is never read. See [xgl: The VIF1 interval timer](libraries/xgl.md#the-vif1-interval-timer).

**Virtual pad**: the pad state the battle menus read, which a battle script can take over to press buttons by itself, as the tutorial battles do. See [Battle engine: The virtual pad](game/battle-engine.md#the-virtual-pad).

**Visibility table**: A list of frame and value pairs per model part in a motion entry that hides or shows the part over time. See [Animation: Visibility](libraries/animation.md#visibility).

**Visible list**: the list of effect records and effect groups that passed the view test, sorted far to near once per frame. See [sv: Culling and ordering the records](libraries/sv.md#culling-and-ordering-the-records).

**Visit generation**: A counter of 8 bits used as visited marks by the walk tests, so the visited array is cleared only every eighth test. See [Field navigation and NPC behaviours: The scratchpad work area](game/field-movement.md#the-scratchpad-work-area).

**vmArgGet**: Reads argument k of a native, counted from 1. See [Natives: reading arguments](scripting/natives.md#reading-arguments).

**vmKeyedEntryGet**: Turns a library key argument into a pointer to the library entry. See [Natives: reading arguments](scripting/natives.md#reading-arguments).

**Voice bank**: One of the sound groups of `voicePlay`, each with its own base voice number and start limit. See [HaKox: Sound banks of voicePlay](game/minigames/hakox.md#sound-banks-of-voiceplay).

**Voice channel**: One of 63 entries of the channel table that follow a sound started on SNDF, with its handle, number, volume and pan. See [Audio: Playing a sound](architecture/audio.md#9-playing-a-sound).

**voiceFlags**: The mode byte of the shop. Bit 0 sells, bit 1 works on equipment of a party and bit 2 selects the second party (the E.S.). See [Shop: Which source list is used](game/shop.md#which-source-list-is-used).

**Volume curve**: `seVolumeCurve`, the table that turns a level from 0 to 127 into a CRI output volume in tenths of a decibel. See [Audio: Volume ramps, the volume curve and the effect return level](architecture/audio.md#15-volume-ramps-the-volume-curve-and-the-effect-return-level).

**Volume ramp**: A `VolumeRamp` of `src/main/se_volume.c` that moves the level of an ADX slot toward a target by a fixed step each frame. See [Audio: Volume ramps, the volume curve and the effect return level](architecture/audio.md#15-volume-ramps-the-volume-curve-and-the-effect-return-level).

**Vsync callback**: xglRenderVSyncCallback, which counts vertical syncs, records a busy path and calls the ADX vsync hook. See [Rendering pipeline: The vsync callback](architecture/rendering.md#the-vsync-callback).

**VU instruction pair**: An 8-byte unit of vector unit code that holds an upper instruction for the vector units and a lower instruction for loads, stores, branches and integer work, both run in the same cycle. VU1 program memory holds 2048 pairs. See [The model library: VU1 microcode](libraries/pxy.md#vu1-microcode).

**VU0 macro mode**: Use of the vector unit as a coprocessor of the CPU through `lqc2`, `sqc2`, `qmtc2` and the `v*` instructions inside ordinary functions. See [Math and vectors: Macro mode](libraries/math.md#macro-mode).

**VU0 macros**: Macros in `include/vu0_macro.h` for the repeated vector operations of the effect and field code. See [Math and vectors: VU0 macros](libraries/math.md#vu0-macros).

**VU0 matrix stack**: A stack of matrices kept in VU0 with its top in `vf28` to `vf31`, driven by small resident VU0 programs. See [xgl: The VU0 matrix stack](libraries/xgl.md#the-vu0-matrix-stack). See also [The model library: The matrix stack](libraries/pxy.md#the-matrix-stack).

**VU0 micro mode**: Calls of the resident microprogram with `vcallms`. Entry 0x20 returns the sine and entry 0xE8 the cosine of the angle in `vf4.x`. See [Math and vectors: Micro mode](libraries/math.md#micro-mode-and-the-resident-microprogram).

**VU0 resident microprogram**: The VU0 program loaded once at start-up by `xglGeometryInit`, with routines for sine, cosine and a matrix stack. See [The model library: The resident microprogram](libraries/pxy.md#the-resident-microprogram).

**VU1 double buffer**: The two halves of the VU1 input area selected by the VIF TOPS register, so VIF1 can unpack while VU1 works. See [Rendering pipeline: VU1 programs](architecture/rendering.md#vu1-programs).

**VU1 program**: One of five vector unit 1 microprograms that draw model geometry, chosen per model. See [The model library: VU1 programs](libraries/pxy.md#vu1-programs).

## W

**Wait bit (0x4000)**: A bit in the frame of a key row that makes the row wait for the hit signal. See [sdv: the hit signal](libraries/sdv.md#the-hit-signal).

**Wait count**: calcWct, (100 - speed) times the wait weight plus 1 to 9, the sort key of the turn order. See [Battle rules and flow: The wait count](game/battle.md#the-wait-count).

**Wait weight**: waitWeight, raised during a round by the commands a unit uses and by a Break, reset to 1 at each new order. See [Battle rules and flow: The wait count](game/battle.md#the-wait-count).

**Waiting native**: A native that sets its status word to 1, which makes the VM repeat the call in the next frame. See [The SB virtual machine: The call](scripting/sb-vm.md#the-call). See also [Natives: natives that wait](scripting/natives.md#natives-that-wait).

**Walk clamp**: The value 0.2842 to which the d-pad and L2 limit the deflection, which makes the character walk. See [Field: Movement from the pad](game/field.md#movement-from-the-pad).

**Walk mesh**: the triangle mesh with neighbour links that marks the walkable ground of a map, read by `src/main/pathGrid.c`. See [Field enemies and NPCs: The walk mesh](game/field-enemies.md#the-walk-mesh).

**Walk speed and run speed**: the per-frame steps at `+0x30` (0.02) and `+0x34` (0.11) of section 7, given to setParams in hundredths per second. See [Field enemies and NPCs: Behaviour parameters](game/field-enemies.md#behaviour-parameters).

**Walk test**: The choice of the next cell. A character tries straight on, right, left and back, and never steps off an edge or climbs a block. See [HaKox engine: Choosing the next cell](game/minigames/hakox-engine.md#choosing-the-next-cell).

**Wall edge**: A triangle edge whose neighbour is -1. A walk that crosses it leaves the walkable area. See [Field navigation and NPC behaviours: The navigation mesh](game/field-movement.md#the-navigation-mesh).

**Warning**: the effect `0x10064024` that the game loop shows while any enemy chases the player (bit 8 of `flags34`). See [Field enemies and NPCs: The warning](game/field-enemies.md#the-warning).

**Warning counter**: the word after `gStreamWriter` (labelled `gPendingLoadCount`), set by `runtime.warningOff`, during which no enemy notices the player and chases end. See [Field enemies and NPCs: The warning](game/field-enemies.md#the-warning).

**Warning effect**: Effect 0x10064024, kept alive while the enemies are alert (bit 8 of the enemy control flags). See [Field: The warning effect](game/field.md#the-warning-effect).

**WAT chunk**: an optional chunk at +0xC0 of a model that starts the water update. See [Models and textures: The WAT chunk](formats/models-and-textures.md#the-wat-chunk).

**Water packets**: The VU1 constants and grid strips that waterPacketSend.c writes for the water surface program. See [Rendering pipeline: Water packets](architecture/rendering.md#water-packets).

**Water program**: The VU1 program that draws the water sheets, with a surface pass that bends the screen copy and a grazing-light second pass. See [The model library: The water program](libraries/pxy.md#the-water-program).

**Water table**: A "WAT " block of a model pack with items of 0x110 bytes, each a rippling height field drawn with VU1 programs. See [Animation: Water tables](libraries/animation.md#water-tables).

**Water test scene**: `tiWaterSceneLoop`, the WATER entry of the debug test menu, with a steerable actor and a panel of twelve screen effect parameters. See [Animation: The water test scene](libraries/animation.md#the-water-test-scene).

**Wave step**: `tiWatSimAdvance`, the two-buffer discrete wave equation with Courant factor wave_speed × 0.111 and a per-cell mask. See [Animation: The wave step](libraries/animation.md#the-wave-step).

**Weapon command**: Commands 6 to 11. A party E.S. uses 6, 7 and 8, where 8 is its own technique. See [E.S. battle commands: The command ids](game/es-battle-commands.md#the-command-ids).

**Weapon menu**: Menu 2, where the player queues weapon commands until the EN runs out or R1 ends the input. See [E.S. battle commands: The weapon menu](game/es-battle-commands.md#the-weapon-menu).

**Weapon slot**: One of the four weapon models of an E.S. hung on joints of its model. Slot 3 holds the weapon of a special attack. See [E.S. battles: Weapons](game/es-battle.md#weapons).

**Weapon table**: `gGameOverSlotTable`, 174 weapon model keys reached by number with `gameOverSlotAt`. See [Files and resources: Weapons](architecture/files-and-resources.md#weapons).

**White fog**: Render status 0x400, which fogs a model to full white for a flash. See [The model library: Fog parameters](libraries/pxy.md#fog-parameters).

**Wide ASCII**: the font style that draws ASCII from the full-width glyph images instead of the mark sheet. See [Text and fonts: Bytes below 0x80](formats/text-and-fonts.md#bytes-below-0x80).

**Wind gust**: A per-body factor redrawn as ((rand % 50) × 0.01 + 0.1)² when the phase of a source reaches its smaller bound. See [Animation: The push on a body](libraries/animation.md#the-push-on-a-body).

**Wind key**: A row of eleven halfwords of the wind sequence with position, ranges, radius and direction. See [sdv: wind keys](libraries/sdv.md#wind-keys).

**Wind slot**: One of four entries of `tiWindSlots` that ties an effect (key and sub key) to a directional or point wind source of the animation library. See [sdv: wind slots](libraries/sdv.md#wind-slots).

**Window API**: The string calls for long texts shown a few lines at a time with scrolling, laid out into a shared buffer. See [nj 2D layer: The window API](libraries/nj.md#the-window-api).

**Window header**: the control codes and commands the dialogue window puts before every string. See [Text and fonts: The window header](formats/text-and-fonts.md#the-window-header).

**Window setter**: A drawEnvSet function that fills the rectangles of the record for a full, half or field copy. See [Screen effects: Window setters](libraries/screen-effects.md#window-setters).

**WIPE**: Filter 31, a hard-edged change from the old picture to the new one in eleven shapes. See [Screen effects: WIPE (31)](libraries/screen-effects.md#wipe-31).

**Work block**: the scratchpad block at `0x70003F10` that `slotCacheFill` fills for each slot and every slot handler reads. See [Field enemies and NPCs: The work block](game/field-enemies.md#the-work-block).

**Work buffer**: The memory given to an ADX slot with `soundWorkSource`. Its size comes from `soundWorkBufferSize(n)`. See [Audio: ADX sound slots](architecture/audio.md#14-adx-sound-slots).

**Work page**: Page 0x150, a third full-screen buffer used by filters, frame copies and the movie backdrop. See [Rendering pipeline: Video memory](architecture/rendering.md#video-memory). See also [Screen effects: Pages and coordinates](libraries/screen-effects.md#pages-and-coordinates). See also [UI windows: Drawing a balloon through the work page](libraries/ui-windows.md#drawing-a-balloon-through-the-work-page).

**Work source**: One of the four buffer and size pairs of the sound driver that back a stream voice. The size of a work buffer for `n` buffered units is `(n * 0xD511 + 0xDD11)` rounded down to `0x800` plus `0x8200`. See [Memory: Sound work buffers](architecture/memory.md#sound-work-buffers).

**World.Dat**: The table of the ten stage groups with their sizes and names. See [HaKox: The loading screen](game/minigames/hakox.md#4-the-loading-screen).

**wpn file**: a weapon bundle with the sections pxy, txy, xhr, epf and xap. See [Models and textures: Sections by directory](formats/models-and-textures.md#sections-by-directory).

**Wrap mode**: The rule a list cursor follows at the ends of its list. Mode 2 wraps only on a fresh press. See [The Data mode and the Database viewers: One step](game/database-viewer.md#one-step).

**Wrap width**: The pixel width at which a space becomes a line break. See [Fonts and text drawing: Wrapping](libraries/fonts-and-text.md#wrapping).

## X

**X3 archive**: One of the large data files `X3.00` to `X3.23` on the two discs. Each group starts with a directory file (`X3.00`, `X3.10`, `X3.20`) and continues with data files that the code never names. See [Files and resources: The discs](architecture/files-and-resources.md#the-discs).

**XAC curve**: An animation curve made of typed keys (types 0, 1, 2, 3, 5 and 6) with value and tangent angles, evaluated as a cubic or linear segment at 30 frames per second. See [Animation: Keys](libraries/animation.md#keys).

**XC block**: The envelope at the start of most data files, with the magic `0x6358` ("Xc"), a version, the unpacked size and the start of the data at `0x10` or `0x40`. See [Files and resources: Packed XC blocks](architecture/files-and-resources.md#packed-xc-blocks).

**Xc container**: a file or block with a 0x40-byte `Xc` header and a payload of named sections, used for `.chr`, `.wpn`, `.map` and two menu `.bin` files. See [Models and textures: Model containers](formats/models-and-textures.md#model-containers). See also [Scripts and archives: Header](formats/scripts-and-archives.md#header). See also [From Episode II to Episode III: From ARX to Xc](architecture/from-episode-ii.md#from-arx-to-xc).

**XC LZ coding**: The three flag-byte LZ codings unpacked by `xcBlockDecode`, where a set flag bit copies one byte and a clear one copies earlier output. See [Files and resources: Unpacking](architecture/files-and-resources.md#unpacking).

**XC version**: The coding word of an XC block: `0x0001` stored, `0x0101` and `0x0201` LZ with 12-bit distances, `0x0301` LZ with 16-bit distances, `0x0401` mixed. See [Files and resources: Packed XC blocks](architecture/files-and-resources.md#packed-xc-blocks). See also [Scripts and archives: Where Xc is used](formats/scripts-and-archives.md#where-xc-is-used).

**XcLoadCommand**: The 0x18-byte command passed to `xcLoadFile` and `xcLoadToPool` with the channel, key, buffer, callback, parameter and flags. See [Files and resources: The load command](architecture/files-and-resources.md#the-load-command).

**XenoActor**: The engine record (0x6D0 bytes) for one animated or placed 3D model: transform, resource set, motion package, joint matrices, light set and draw switches. See [Actors: What an actor is](libraries/actors.md#what-an-actor-is).

**XglCamera**: A camera of `0x600` bytes with a screen block, a travel block and a view volume. See [xgl: Cameras](libraries/xgl.md#cameras).

**xglCdControlThread**: The once-per-frame service of the file library, called from `xglSleep`. It advances the active read, releases delayed reads and counts down the clock refresh. See [Files and resources: One step of the service](architecture/files-and-resources.md#one-step-of-the-service).

**xglCdDiskCheck**: Identifies the disc by the files x3.10 and x3.20 and by system.cnf. It returns 1 for disc 1, 2 for disc 2 and negative values for a tray, a drive or a disc problem. See [Boot, logos and title screen: The game ships on two discs](game/title-and-boot.md#the-game-ships-on-two-discs).

**xglCdLoadOverlay**: Loads `cdrom0:\OVnn.OVL,1` into the overlay slot unless that overlay is already in memory. See [Boot, logos and title screen: The overlays](game/title-and-boot.md#2-the-overlays-and-the-title-loop).

**XglClock**: The eight-byte calendar record (second, minute, hour, day, month, year) returned by the clock reader and used for the new game clock and the play time. See [Save data: The XglClock record](architecture/save-data.md#the-xglclock-record).

**xglDebFileSize**: A stub that prints "Don't use xglDebFileSize()", executes `DEBUG_BREAK` and returns -1. See [Debug tools: The test scene skeleton and the file loader](game/debug-tools.md#5-the-test-scene-skeleton-and-the-file-loader).

**XglDmaBuffer**: A builder for a DMA source chain in memory with cnt, ref, call and end tags. The game never uses it. See [xgl: Chain buffers](libraries/xgl.md#chain-buffers).

**xglFontDebugPrintf**: The debug text printer. It queues text on a half resolution grid and does nothing while the debug bit is clear. See [Debug tools: The debug print gate](game/debug-tools.md#1-the-debug-print-gate).

**XglIntrRecord**: The record of one interrupt handler: kernel handle, event count, cause or channel and handler function. See [xgl: Interrupts](libraries/xgl.md#interrupts).

**XglLightSet**: The `0x180`-byte light block of a model: six directional lights, a two-colour ambient along an axis, shadow directions and three point lights. See [xgl: The light set](libraries/xgl.md#the-light-set).

**xglMc layer**: The memory card request layer of `src/main/xgl_mc_request.c`, which runs card operations one step per call of `xglMcMain`. See [Save data: The memory card layer](architecture/save-data.md#the-memory-card-layer).

**XglPacket**: The 0x30-byte record of one packet half, shared with the Sony sceVif1Pk functions, with the chain cursor, the attribute cursor and the half's bounds. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**xglPacketMove**: The function that closes the current packet, checks its fill in debug mode and switches to the other half. See [Rendering pipeline: Packets](architecture/rendering.md#packets).

**xglSleep**: The call that ends a frame: `xglRenderFrame`, then one disc step, then the studio cameras. Every loop of the game calls it once per frame. See [xgl: The frame step](libraries/xgl.md#the-frame-step). See also [Rendering pipeline: The frame on the main thread](architecture/rendering.md#the-frame-on-the-main-thread). See also [Boot, logos and title screen: Start-up](game/title-and-boot.md#1-start-up-from-the-c-runtime-to-the-first-frame).

**xglSRand**: The 15-bit linear congruential random generator of the engine, seeded with `0x12345678` at start-up. See [xgl: Random numbers](libraries/xgl.md#random-numbers).

**XST**: a stand-alone baked animation file read by engine and test code. None on the disc.

**XST cluster**: A "CLST" block of an XST file that covers a frame range and holds flag and offset pairs for a camera, a character ("ECHR") and an object element. See [Animation: File layout](libraries/animation.md#file-layout).

**XST file**: Baked animation with per-frame values, tag "XST ", split into clusters by frame range. It drives characters, cameras and placed objects in event scenes. See [Animation: Baked animation: XST files](libraries/animation.md#baked-animation-xst-files).

**XTX sheet**: a file of plain 32-bit image uploads for 2D screens, always one image on this disc. See [Models and textures: XTX picture sheets](formats/models-and-textures.md#xtx-picture-sheets).

## Y

**Yes/No prompt**: The two-answer question box of the menu screens (McGauge), answered with messages 0x74 and 0x75. See [UI windows: The Yes/No prompt](libraries/ui-windows.md#the-yesno-prompt).

**Yield**: Opcode 0x5A, which stops a thread for the rest of the frame. See [The SB virtual machine: Waiting](scripting/sb-vm.md#waiting).
