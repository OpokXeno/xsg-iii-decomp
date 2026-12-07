# Save data

A saved game of Xenosaga Episode III is one block of 0x130B0 bytes (78,000 bytes) that lives in the main executable at all times as the global `gSaveImage` (0x004B3740). The game does not build this block from scratch when the player saves. It keeps the options, the play time, the thumbnail picture, the list of recently obtained items and a few counters in it while the game runs, and copies the rest of the game state into it just before a write. Loading a game is the opposite: the block is read from the card into the same address, checked, and then copied back out into the tables the game uses.

The block is written to a PlayStation 2 memory card through a small request layer of the game's own library, `xglMc`. That layer turns requests such as "list the saves", "create the save folder" or "write this file" into calls to the Sony memory card library and runs them one step per frame, so the screen keeps drawing while the card works. On top of it sits the save screen, which shows 50 numbered files with a picture, the leader's name and level, the play time, the money and the place, and which is also used to load a game and to set the options before a new game. The picture of each save is a 128 x 112 screen shot compressed with the game's own baseline JPEG encoder. The same codec decodes every JPEG picture of the game, from the save thumbnails to the pictures of the Database.

This page describes the save image and its parts, the flags, counters and tables kept in it, what happens at a new game and after a load, the memory card layer, the save screen, the thumbnails and the JPEG codec. It also covers the parts of `src/main/gameLoopRuntime.c` that do not concern saving, because that file holds the save tables together with the per-frame party resource update and the voice stream loading.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/mcSaveImage.c` | The save image `gSaveImage` and the data around it, the ring of recently obtained items, the money helper, the checksum, the pack before a write and the unpack after a read |
| `src/main/gameLoopRuntime.c` | The story tables saved with the game (story progress word, two flag bitmaps, flag bytes, the encounter word table, the inventory and the money), `stateSave` and `stateRestore`, the font chosen by story progress, the key roll table, the per-frame party resource update and the loading of voice streams |
| `src/main/xgl_mc_request.c` | The memory card request queue and its state machine (`xglMcMain`), paths and folder names, the creation of a save folder, list and existence scans, the icon title of the save, the check for Episode II clear data, and two blocking helpers |
| `src/main/optionsSceneReturn.c` | The defaults of the options, the cycling of the language option, the temporary scene with its return point, and the two functions that keep paused time out of the play time |
| `src/main/saveScreen.c` | The save screen: save, load and the new game configuration with its options list |
| `src/main/xgl_jpeg.c` | The baseline JPEG encoder used for the save thumbnail and the JPEG decoder used for every JPEG picture of the game, with the inverse transform and the colour conversion on the vector unit |
| `src/main/jpegLoad.c` | A small loader that reads a JPEG file from the disc into a buffer and decodes it, used by the Database picture panel. It also defines the 512 Database entry flag bytes that are saved with the game |
| `include/main/mcSaveImage.h` | `SaveImage` (the save image layout), `AgedEntry`, `SceneReturnPoint`, `SaveBattleState` |
| `include/main/gameLoopRuntime.h` | `StateSaveImage`, the 0xA40-byte copy of the story tables |
| `include/main/xgl_mc_request.h`, `include/main/saveScreen.h`, `include/main/xgl_jpeg.h`, `include/main/optionsSceneReturn.h` | Request record, save screen record, JPEG control record and the option and clock prototypes |
| `src/main/partyRoster.c` | `newGameStateReset`, the reset of the save image when a new game begins (owned by the [party page](../game/party-and-growth.md)) |
| `src/main/xgl_cd.c` | The real-time clock reader and the conversion between a calendar date and a count of seconds (see the [xgl page](../libraries/xgl.md)) |
| `src/main/xgl_1.c` | `xglMcInitial`, which starts the memory card library at boot |

## The parts of the save system

Five groups of code take part in a save. The screen in `src/main/saveScreen.c` talks to the player and decides what to do. The request layer in `src/main/xgl_mc_request.c` owns the cards. The image code in `src/main/mcSaveImage.c` fills and empties the 0x130B0-byte block. The story tables of `src/main/gameLoopRuntime.c` are one of the things copied into it. The JPEG encoder makes the picture that is stored with it.

The screen never calls the Sony library itself. It posts a request with `xglMcRequest`, names a callback or a result word, and polls `xglMcMain` once per frame until the result arrives. The image code never talks to the card either: it only copies memory and computes the checksum. That split keeps every card operation in one place and lets the same requests serve the logo screen, the title screen, the save screen and two debug helpers.

The diagram shows who calls whom when the player saves at a save point. The arrows to the right are calls, the dotted arrows are data copies.

```mermaid
flowchart LR
    SP["save point object<br/>terminalObject.c"] --> SCR["save screen<br/>saveScreenRun(0)"]
    SCR -->|"xglMcRequest"| REQ["request queue<br/>16 entries"]
    REQ -->|"xglMcMain each frame"| SM["card state machine"]
    SM -->|"sceMc calls"| CARD[("memory card")]
    SCR -->|"saveThumbnailEncode"| JPG["JPEG encoder<br/>xglJpegEncode"]
    JPG -.->|"0x1000 bytes"| IMG["save image<br/>gSaveImage"]
    SCR -->|"xglMcImagePack"| PACK["pack"]
    TAB["story tables<br/>stateSave"] -.-> PACK
    BAT["battle tables"] -.-> PACK
    PACK -.-> IMG
    IMG -.->|"SAVE request<br/>0x130B0 bytes"| REQ
```

## The save image

The save image is declared as `SaveImage` in `include/main/mcSaveImage.h` and defined as `gSaveImage`. The structure is the whole saved game. The definition in `src/main/mcSaveImage.c` splits the 0x130B0 bytes into several labelled pieces (`gSavePlayTimeLabel`, `gSaveThumbnailEncoded`, `gShopSeenItems`, `gSaveRecentItems`, `gSaveStoryTables`, `gSaveBattleTables`), and other files reach single bytes of it through their own labels. Every one of these labels is an address inside the image, so writing to any of them changes the next save.

Because the image is a permanent global, it is also the store of the live options. The sound mode, the subtitles, the vibration setting, the screen position and the language are read from the image by the systems that use them, at all times. The thumbnail of the last save, the ring of recent items, the return point of a temporary place and a few bytes of Database and Segment File state also stay in the image between saves. Only the story tables, the party and battle tables and the play time are copied in at the moment of the save.

The memory map below gives the large parts. Offsets are from the start of the image. Regions marked "not used" are written to the card with the rest of the image, but no code of the main executable or the overlays reads or writes them on its own. `xglMcInitial` in `src/main/xgl_1.c` clears the whole image once at boot, so these bytes are 0 in every save the game writes.

```
gSaveImage (0x004B3740), 0x130B0 bytes
+0x00000 +---------------------------------------+
         | header: format mark, checksum,        |
         | save counters, new game clock         |
+0x00028 | options and settings bytes            |
+0x00050 | play time (XglClock)                  |
+0x00058 +---------------------------------------+
         | thumbnail, encoded JPEG, 0x1000 bytes |
+0x01058 +---------------------------------------+
         | party roster table, 0x2B0 bytes       |
+0x01310 | return point of a temporary place     |
+0x01330 | shop bit rows, 0xD8 bytes             |
+0x01408 | ring of recent items, 50 x 2 bytes    |
+0x0146C | bonus flag, Segment File door bytes,  |
         | model viewer flags, Database flags    |
+0x01838 +---------------------------------------+
         | StateSaveImage, 0xA40 bytes:          |
         | place, position, story progress,      |
         | flags, inventory, money               |
+0x02298 +---------------------------------------+
         | SaveBattleState, 0x1754 bytes:        |
         | unit stats, experience, Boost,        |
         | formations, battle status block       |
+0x039EC +---------------------------------------+
         | not used, cleared at a new game       |
         | (0x3A0C..0x1302C)                     |
+0x130AA | ring write index, ring cursor         |
+0x130B0 +---------------------------------------+
```

### Field table

The table lists every field of `SaveImage` that the code uses, in address order. The label column gives the second name under which other files reach the same byte, where there is one.

| Offset | Type | Field | Other label | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | u64 | `formatMark` | | Set to 1 by every pack. No code tests it after a load |
| 0x08 | u64 | `checksum` | | Checksum of the whole image, see [The checksum](#the-checksum) |
| 0x10 | u32 | `saveCount` | | Number of saves made in this game. Raised by one at every pack and held at 0xFFFFFFFF |
| 0x14 | u32 | `map1DB0SaveCount` | | Number of saves made while the current place was 7600 (0x1DB0) |
| 0x18 | XglClock | `newGameClock` | `gSaveNewGameClock` | Real-time clock reading taken when the new game began |
| 0x20 | 8 bytes | | | Not used |
| 0x28 | u8 | `soundMode` | `gSaveSoundModeBlock` | Audio output: 0 mono, 1 stereo. Passed to `soundDriverSetStreamMode`. Default 1 |
| 0x29 | u8 | | | Not used. The story movie player of `src/main/game_movie.c` passes it as an extra argument to `movieRenderBufferBaseSize` and `moviePlayerSetupObject` of `src/main/moviePlayer.c`, which take no such argument. No code writes it |
| 0x2A | 8 bytes | | | Not used |
| 0x32 | s16 | `screenOffsetX` | | Horizontal screen position, in steps of 5 |
| 0x34 | s16 | `screenOffsetY` | | Vertical screen position, in lines |
| 0x36 | 4 bytes | | | Not used |
| 0x3A | s16 | `screenLevel` | | Brightness level of the screen setup, -64 to 63 |
| 0x3C | 2 bytes | | | Not used |
| 0x3E | u8 | `language` | `xglLanguageSetting` | Language setting. 0 selects the default language |
| 0x3F | u8 | `subtitlesOn` | `gSubtitlesOption` | Subtitles in movies. Default 1 |
| 0x40 | 2 bytes | | | Not used |
| 0x42 | u8 | `vibrationOff` | `gVibrationOff` | Vibration. 1 turns the vibration off. Default 0 |
| 0x43 | 3 bytes | | | Not used |
| 0x46 | u8 | `cursorMemoryOff` | `gCursorMemoryOff` | Cursor memory. 1 turns it off. Default 1 |
| 0x47 | u8 | `messageSkip` | `gMessageMode` | Message mode of the event windows: 0 "Normal Mode", 1 "Auto Mode". Default 0 |
| 0x48 | 2 bytes | | | Not used |
| 0x4A | u8 | `newGameClearedFlag4A` | | Cleared at a new game. No other code uses it |
| 0x4B | u8 | `clearMark` | `gSaveClearMark` | Clear mark. Set by the pack when loop flag 0x08000000 is set |
| 0x4C | 4 bytes | | | Not used |
| 0x50 | XglClock | `playTime` | `gSavePlayTimeLabel` | Play time at the moment of the save, stored as a calendar record |
| 0x58 | 0x1000 bytes | | `gSaveThumbnailEncoded` | The thumbnail picture as a JPEG file |
| 0x1058 | BattleRosterTable | `rosterTable` | | Copy of the party roster table `gBattleRosterTable`, 0x2B0 bytes |
| 0x1308 | 8 bytes | | | Not used |
| 0x1310 | SceneReturnPoint | `sceneReturn` | | Way back from a temporary place, 0x18 bytes |
| 0x1328 | 8 bytes | | | Not used |
| 0x1330 | 0xD8 bytes | `newGameClearedRegion1330` | `gShopSeenItems` | Bit rows of the shop screen |
| 0x1408 | AgedEntry[50] | `agedEntries` | `gSaveRecentItems` | Ring of recently obtained items |
| 0x146C | u8 | `episodeTwoBonusFlag` | | Copy of `gEpisodeTwoBonusFlag`, the Episode II clear data flag |
| 0x146D | 0xF bytes | `newGameClearedRegion146D` | | Copy of `gSegmentDoorStates`, the Segment File door states |
| 0x147C | 0x100 bytes | `newGameClearedRegion147C` | | Copy of `gModelViewerSeenFlags`, the model viewer flags |
| 0x157C | 0x200 bytes | `newGameClearedRegion157C` | | Copy of `gDatabaseEntryFlags`, the Database entry flags |
| 0x177C | 0xBC bytes | | | Not used |
| 0x1838 | StateSaveImage | `savedState` | `gSaveStoryTables` | The story tables, 0xA40 bytes |
| 0x2278 | 0x20 bytes | | | Not used |
| 0x2298 | SaveBattleState | `battle` | `gSaveBattleTables` | The battle tables, 0x1754 bytes |
| 0x39EC | 0x20 bytes | | | Not used |
| 0x3A0C | 0xF620 bytes | `newGameClearedRegion3A0C` | | Cleared at a new game. No code reads it |
| 0x1302C | 0x7E bytes | | | Not used |
| 0x130AA | u8 | `ringWriteIndex` | | Slot the next recent item goes to |
| 0x130AB | u8 | `ringCursor` | | Slot of the newest recent item |
| 0x130AC | 4 bytes | | | Not used. The four bytes round the image up to a multiple of eight bytes, the alignment of its 64-bit fields |

The largest region of the image, 0xF620 bytes starting at 0x3A0C, is more than three quarters of the file. `newGameStateReset` clears it, the pack and the unpack leave it alone, and no other code of the main executable or the overlays reads or writes an address inside it. The file format reserves this space and the game does not use it, so it is 0 in every save.

Several labels are bytes of the options block that the code of other systems reads directly. `gSubtitlesOption` is the subtitle flag at 0x3F, and its name comes from the battle test loop of `src/ov02/battle_scene.c`, the event viewer `src/main/EventViewer.c` and the movie list `src/main/movieList.c`, which all set it to 1 when they start so that test runs show subtitles. `gVibrationOff` at 0x42 is tested by every vibration request in `src/main/vibration.c`, which does nothing while the byte is set. `gCursorMemoryOff` at 0x46 is tested by the battle cursor code of `src/ov02/cursor_memory.c` and by the main menu `src/main/mainMenu.c`: while it is set, the cursors do not remember their last position.

### The XglClock record

Two fields of the image are `XglClock` records (`include/main/xgl_cd.h`), the format in which `xglClockRead` in `src/main/xgl_cd.c` returns the console clock. A record is eight bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x0 | u8 | `status` | Always 0 after a read |
| 0x1 | u8 | `second` | 0 to 59 |
| 0x2 | u8 | `minute` | 0 to 59 |
| 0x3 | u8 | `hour` | 0 to 23 |
| 0x4 | u8 | `day` | Day of the month |
| 0x5 | u8 | `month` | 1 to 12 |
| 0x6 | u16 | `year` | Full year, for example 2006 |

`xglClockDayTime2UInt` turns a record into a count of seconds since 2000-01-01 00:00:00, and `xglClockUInt2DayTime` turns a count back into a record. The game stores the play time with the second function: a play time of 100 hours is stored as the date that lies 100 hours after the start of the year 2000. The clock reader keeps a countdown of 10 calls between two real reads of the clock and returns the converted fields of the last read in between. `xglClockRead` retries up to 20 times, waiting for a vertical blank after each failure.

## The options

The options of the game are bytes of the save image. They are therefore written with every save, restored with every load, and reset when a new game starts from the title screen. Three functions change them: `xglMcOptionsReset` in `src/main/optionsSceneReturn.c` gives the defaults, the options list of the new game configuration in `src/main/saveScreen.c` lets the player change them before a new game, and the options page of the main menu (`src/main/mainMenu.c`, see [The main menu](../game/main-menu.md)) lets the player change them during play. Both lists draw their values with `optionListDraw` of `src/main/menuStatusWindows.c`.

`xglMcOptionsReset` writes these values. It also calls `soundDriverSetStreamMode(1)` so that the sound driver follows the new default at once, and clears the five used entries of the language table `gLanguageChoices`.

| Offset | Field | Default | Option |
| --- | --- | --- | --- |
| 0x28 | `soundMode` | 1 | Audio output (stereo) |
| 0x3E | `language` | 0 | Language |
| 0x3F | `subtitlesOn` | 1 | Subtitles in movies (on) |
| 0x42 | `vibrationOff` | 0 | Vibration (on) |
| 0x46 | `cursorMemoryOff` | 1 | Cursor memory (off) |
| 0x47 | `messageSkip` | 0 | Message mode (Normal Mode) |

The screen position (`screenOffsetX`, `screenOffsetY`) and the brightness level (`screenLevel`) are not touched by this function. They are changed by the screen adjustment of `monitorSetupRun` in `src/main/screenMonitor.c` (see [Debug tools](../game/debug-tools.md) for that file). The main menu resets them separately with `monitorSetupRun(1)` when the player chooses to reset the options. `sceneReset` in `src/main/mainMenu.c` also calls `xglMcOptionsReset`.

### Option entries

Each options list is a list of entry numbers. The entry number selects what the list row changes, which value text it shows and which help text it shows. The help text of an entry is message 0x1A4 plus the entry number. The value text is computed from the option byte. The row label is message 0x19A plus the entry number. All three come from `menutext.txd` (see [Text and fonts](../formats/text-and-fonts.md#menutexttxd)). Messages 0x1AE and 0x1AF are "ON" and "OFF", the code shows 0x1AE when the setting is active and 0x1AF when it is not. Messages 0x1B0 and 0x1B1 are "Mono" and "Stereo", and messages 0x1B3 to 0x1B8 are the language names.

| Entry | Label | Option byte | Value text | Change with LEFT or RIGHT | In the new game list | In the main menu list |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | Audio Output | `soundMode` | 0x1B0 + `soundMode`, "Mono" or "Stereo" | Toggles the byte and calls `soundDriverSetStreamMode` | yes | yes |
| 1 | Subtitles | `subtitlesOn` | 0x1AF - `subtitlesOn`, "ON" for 1 | Toggles the byte | yes | yes |
| 2 | Vibration Function | `vibrationOff` | `vibrationOff` + 0x1AE, "ON" for 0 | Toggles the byte. Turning vibration back on plays a short strong pulse | yes | yes |
| 3 | Cursor Memory | `cursorMemoryOff` | `cursorMemoryOff` + 0x1AE, "ON" for 0 | Toggles the byte (main menu only) | no | yes |
| 4 | Display Adjustment | screen position | none | CIRCLE opens the screen adjustment | yes | yes |
| 5 | Language Select | `language` | 0x1B1 + language (0 shown as 2), a language name | Steps through the language table | no | no |
| 6 | Default | none | none | Resets all options (main menu only) | no | yes |
| 8 | Message Skip | `messageSkip` | 0x1AF - `messageSkip`, "ON" for 1 | Toggles the byte | no | no |

The new game configuration uses entries 0, 1, 2 and 4. The main menu uses entries 0, 1, 2, 3, 4 and 6. Entries 5 and 8 have working code in the new game list but no list contains them, so the player cannot reach the language and message skip options in this release.

The test pulse of entry 2 is `Vibration_Set_Strong(0x80, 0x10, 0x3C)`. The vibration functions of `src/main/vibration.c` check `vibrationOff` under its label `gVibrationOff`, so the pulse is only felt when the byte has just been cleared. The [main menu page](../game/main-menu.md) describes the options page of the menu itself.

### Sound output mode

`soundMode` is the argument of `soundDriverSetStreamMode`, a function of the sound client. It is the "Audio Output" option, whose help text is "Set audio output to stereo or mono." The value 0 shows message 0x1B0, "Mono", and the value 1 shows message 0x1B1, "Stereo", so the default 1 is stereo. The sound driver side is described on the [audio page](audio.md). The unpack after a load calls `soundDriverSetStreamMode(soundMode)` as well, so a loaded game sounds as it did when it was saved.

### Subtitles

`subtitlesOn` is read by the caption code of the movie player (`captionStepText` and `captionDrawCues`). While it is 0, captions are not drawn, except captions whose text begins with a dot or a space, which are always drawn. The caption system is described on the [cutscenes page](../scripting/cutscenes.md).

### Cursor memory

`cursorMemoryOff` decides whether menus and the battle command cursors remember their last position. The battle side is `cursorMemoryIsEnabled` in `src/ov02/cursor_memory.c`, which returns 1 only when the byte is 0. The main menu tests the same byte before it restores a cursor. `roboCursorMemoryOn` in `src/ov02/robo_history.c` reads it too. The default value 1 turns the memory off.

### Language

`language` is the byte that `xglGetLanguageCode` in `src/main/xglDebugFile.c` reads as `xglLanguageSetting`. That function turns the byte into a two-letter code with a ten-entry table: `jp`, `jp`, `us`, `en`, `de`, `fr`, `it`, `es`, `zh` and `ko` for the values 0 to 9, and replaces the value 0 with 2. With the default value 0 the game therefore uses `us`. The code is used to build language-dependent file names such as the icon file of the save, `mnu\xx\icon.bin`.

`xglMcLanguageCycle(direction)` moves the setting one step forward or back in `gLanguageChoices`, a static table of eight bytes of which five are used, wrapping modulo 5. It then reloads everything that depends on the language:

1. `xglFontLoad(1, 0)` reloads the font.
2. Four files are queued on read channel 2: key 0x09000001 into `gMenuAtlasBuffer`, key 0x04000002 into `gFieldEffectPackage`, key 0x04000001 into `gSceneMode0File` and key 0x09000004 into `gSystemMessageTable`.
3. `xglCdWaitQueueDrain(3, 1, 0)` waits until the reads are done.

The language table is cleared by `xglMcOptionsReset` and no code ever fills it, so every step of the cycle lands on value 0. Together with the missing list entry this leaves the North American release with one language, `us`. The US `menutext.txd` still holds the label "Language Select" (message 0x19F), the help text "????????" (message 0x1A9) and the value texts 0x1B3 to 0x1B8: "English", "English", "German", "French", "Italian" and "Spanish". With the value text 0x1B1 plus the setting, they name the codes `us`, `en`, `de`, `fr`, `it` and `es` of the values 2 to 7. The code and these texts are a choice between English, German, French, Italian and Spanish that this release does not offer.

### Message mode

`messageSkip` is the byte that `messageModeGet` and `messageModeSet` of `src/main/messageRuntime.c` read and write as `gMessageMode`. It is the message mode of the event windows. During the movie state phase 3, the SELECT button (pad bit 0x100) flips it between 0 and 1 and starts a short fade of an on-screen notice, message 25 plus the mode: "Normal Mode" for 0 and "Auto Mode" for 1. In Auto Mode, `eventMessageStart` sets bit 4 at +0x44 of an event window when the line has no voice or its voice on sound slot 1 has finished (status 5), and that bit makes the window advance by itself, so each message closes when its voice ends. The script side is described in [Events: The message mode](../scripting/events.md#the-message-mode) and the window bit in [Windows, balloons and menu widgets](../libraries/ui-windows.md). The options list can toggle the byte through entry 8, whose label is "Message Skip" and whose help text is "Set message skip function.", but no list shows that entry.

### Screen position and brightness

`monitorSetupRun(buffer)` in `src/main/screenMonitor.c` is the screen adjustment that entry 4 opens. With a NULL argument it only applies the stored values: the display origin is moved by `screenOffsetX` times 5 pixels and `screenOffsetY` lines. With the value 1 it resets the three values. With a buffer it loads `mnu\monitor.bin` into the buffer and runs an interactive loop. The directional buttons move the picture within plus or minus 20 steps on both axes, the level changes within -64 to 63, SQUARE resets the values, CIRCLE keeps them and CROSS restores the values the loop started with. The level is handed to `monitorBrightnessStore`. The load code calls `monitorSetupRun(0)` right after a game is read so that the saved screen position takes effect before the game resumes.

## Play time

The play time is the real time that passed since the new game began, without the time spent in pauses. The game does not count frames for it. It stores the moment the game started as a count of seconds in `gSaveGameHeader.startTime`, and the play time is always "now minus start". The console clock gives "now".

`gSaveGameHeader` (0x003E6E30) is a 0x2C-byte record that belongs to the running game and is not part of the image.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | u32 | `startTime` | Seconds since 2000-01-01 at which the current game started, moved forward by every pause |
| 0x04 | BattleRosterPair | `roster` | A snapshot of the two party rosters, taken by `scriptPartySnapshotSave` (the script side calls it `ptSaveUMNParty`) |
| 0x24 | u8 | `snapshotFlags` | Non-zero while a snapshot is held. Value bit 0x02 means both rosters were saved |
| 0x25 | u8 | `port` | Card port of the last save or load |
| 0x26 | u8 | `fileIndex` | File number of the last save or load, 0xFF (-1) after a new game |
| 0x27 | u8[3] | `menuCursors` | Cursor positions of the main menu: the main list, roster 0 and roster 1 |
| 0x2A | 2 bytes | | Not used. The two bytes round the record up to a multiple of four bytes |

At a new game `newGameStateReset` reads the clock into `newGameClock` of the image and stores its value in seconds as `startTime`. From then on the game computes the play time in three places:

- The save screen shows it every frame as `now - startTime`.
- The pack stores `now - startTime` into `playTime` with `xglClockUInt2DayTime`.
- The unpack sets `startTime` to `now - playTime`, so the count goes on from the saved value.

Pauses are taken out by moving the start forward. `xglClockSampleDayTime` reads the clock and remembers the reading in `xglClockLastDayTime`. `xglClockShiftStartTime` reads the clock again and adds the time since that reading both to `startTime` and to `xglClockLastDayTime`. Any code that stops the game for the player calls the first function when it stops and the second when it resumes. The callers are the pause menu of `src/main/gameLoop.c` (one sample when it opens, shifts at its three ways out), the pause of the movie player and its error screen in `src/main/game_movie.c`, the scene start of `src/main/gameScene.c` and the event viewer `src/main/EventViewer.c`.

```mermaid
sequenceDiagram
    participant G as game code
    participant C as optionsSceneReturn.c
    participant K as console clock
    participant H as gSaveGameHeader
    Note over G,H: new game
    G->>K: xglClockRead
    G->>H: startTime = seconds(now)
    Note over G,H: pause menu opens
    G->>C: xglClockSampleDayTime
    C->>K: read
    C->>C: xglClockLastDayTime = now
    Note over G,H: pause menu closes
    G->>C: xglClockShiftStartTime
    C->>K: read
    C->>H: startTime += now - xglClockLastDayTime
    Note over G,H: save
    G->>H: playTime = now - startTime
```

The save list clamps the shown time to 0x36EE7F seconds, which is 999 hours 59 minutes 59 seconds. The stored value is not clamped.

## The story tables

The story state of the game is a set of small tables in the main executable. Scripts change them through the natives of the [events page](../scripting/events.md#flags), and the rest of the game reads them through accessors in `src/main/gameLoopRuntime.c`. At a save, `stateSave` copies them all into one `StateSaveImage` record of 0xA40 bytes at offset 0x1838 of the image. After a load, `stateRestore` copies them back.

| Offset | Size | Field | Source table | Contents |
| --- | --- | --- | --- | --- |
| 0x000 | 4 | `saveTag` | game loop block | Number of the place where the save was made (`placeNumber`) |
| 0x004 | 16 | `position` | display model 0 | Player position: x, y and z of the model (its +0x40, +0x44 and +0x48) and its yaw, the word at +0x54 of its sub-object |
| 0x014 | 4 | `storyProgress` | `gStoryProgress` | Story progress word |
| 0x018 | 0x80 | `bitmapA` | `gSaveBitmapA` | 1024 story flags |
| 0x098 | 0x20 | `saveFlagBytes` | `gSaveFlagBytes` | 32 small counters |
| 0x0B8 | 0x200 | `saveWordTable` | `gSaveWordTable` | 4096 encounter flags in two halves |
| 0x2B8 | 0x80 | `bitmapB` | `gSaveBitmapB` | 1024 pickup flags |
| 0x338 | 0x6C0 | `inventoryTable` | `gInventoryTable` | Item counts, nine categories of 0xC0 items |
| 0x9F8 | 4 | `money` | `gInventoryMoney` | Money |
| 0x9FC | 0x44 | tail | `gPartyCostumes` | Values set by the script native `kisekae` |

`clearSaveTables` zeroes every table of the list. It is called by `gameRuntimeFullReset` of the game loop at the start of a game and by `src/main/dataMode.c`.

### Story progress

`storyProgressGet` and `storyProgressSet` read and write `gStoryProgress` (0x00550960). The word is the single number that measures how far the story has gone. Scripts set it as the story advances. Other code compares it with fixed values: the synopsis of the main menu and the disc change compare it with 0xF0, and `menuAtlasLoadForStoryProgress` uses it to pick the menu atlas, the picture with the frames and icons of the menus that is kept in `gMenuAtlasBuffer` (see [Fonts and text](../libraries/fonts-and-text.md)).

| Story progress | Menu atlas key |
| --- | --- |
| below 0x74 | 0x09000001 |
| 0x74 to 0x15A | 0x09000002 |
| 0x15B to 0x177 | 0x09000003 |
| 0x178 and above | 0x09000002 |

`menuAtlasLoadForStoryProgress` remembers the last key and only queues a read when the key changes. The three keys are the files `mnu\us\window0.xtx`, `window1.xtx` and `window2.xtx`, three versions of the menu atlas described on the [fonts and text page](../libraries/fonts-and-text.md#the-menu-atlas). The change of file at fixed points of the story means that the menus change their look with the story. The three files are 512 by 128 pixel sheets of the same size, and they are byte for byte the same except in one column of the sheet, pixels 128 to 159 across, where 1,277 pixels of `window1.xtx` and 1,279 pixels of `window2.xtx` differ from `window0.xtx`. The story therefore changes one part of the atlas and leaves the rest of the frames and icons as they are. Which pictures of the menus lie in that column is not identified.

The main menu and the new game configuration also write a word of the image directly. When the player opens the synopsis from the main menu, `src/main/mainMenu.c` copies the current progress into `savedState.storyProgress` of the image (through the label `gSavedStoryProgress`, which is that word), because the synopsis loader reads the progress from the image. `saveScreenConfirmNewGame` of the new game configuration clears the same word.

### Flags and counters

The accessors of the flag tables are plain bit operations. `bitmapTestBit(n)` and `bitmapSetBit(n, value)` use bit `n & 7` of byte `n >> 3` of `gSaveBitmapA`. `bitmapSecondTestBit` and `bitmapSecondSetBit` do the same on `gSaveBitmapB`. `saveFlagByteGet(n)` and `saveFlagByteSet(n, value)` read and write byte `n & 0x1F` of `gSaveFlagBytes`. `saveWordTestBit(n, useSecondHalf)` and `saveWordSetBit` use the word table, with 0x100 bytes added to the address when the second half is asked for. `clearSaveWordTable` zeroes the second half (words 64 to 127).

The meaning of each table comes from its users. The first bitmap holds the story flags of the scripts. The second bitmap holds the pickup flags of field items, so a collected item stays gone after a load. The word table holds the flags of defeated encounters. Its first half is permanent and its second half belongs to temporary places and is cleared whenever one is entered. The flag bytes are counters that a script can raise up to 255. All of this is described from the script side on the [events page](../scripting/events.md#flags).

Bitmap flag 0xC7 (199) is tested after a load. When it is set, the load sets loop flag 0x08000000 as well, which marks a game whose story has been finished. The pack uses the same loop flag to set the clear mark of the save, see [Clear data](#clear-data-and-place-7600).

### Inventory and money

`gInventoryTable` (0x003E4BD0) holds one signed byte per item: the count of item `id` of category `c` is at index `c * 0xC0 + id`. The 0x6C0 bytes give nine categories, 0 to 8. Category 10 does not exist in the table and stands for the money, a separate word `gInventoryMoney` (0x00550964).

`itemCountGet(category, id)` returns a count, or the money for category 10. `itemCountSet(category, id, count)` stores a count clamped to 0 to 99, or the money clamped to 0 to 99,999,999. When a new count is higher than the old one, `itemCountSet` also calls `xglMcAgedEntriesPush(category, id)`, which records the item as recently obtained. `inventoryMoneyAdd(amount)` in `src/main/mcSaveImage.c` adds an amount to the money through `itemCountSet` with the same clamp. The item categories themselves are described on the [main menu page](../game/main-menu.md) and the [Database page](../game/database-and-segment-file.md).

### Item checks for random events

Two functions of `src/main/gameLoopRuntime.c` test the inventory for other systems. `itemHeldOrWornTest(kind)` answers whether a check of a given kind passes:

| Kind | Passes when |
| --- | --- |
| 1 to 9 | Item `kind + 0x40` of category 2 is held, or is worn by a character (`equipItemIsWorn`) |
| 10 | Item 0x31 of category 8 is held |
| other | Never |

`resourceKeyReplace(key)` searches `gResourceKeyReplacements`, a table of 28 records of three words (key, value, roll kind) ended by a zero key. All keys have the form 0x020000xx. When the key is found and `itemHeldOrWornTest` passes for the record's kind, or when the game loop's sub-flag `LOOP_SUBFLAG_ROLL_BYPASS` is set, the function returns the record's value. The callers are the effect scripts of `src/main/sceneResourceList.c` and the spawner `src/main/playerSpawner.c`. Category 2 is the armour. The items 0x41 to 0x49 that the kinds 1 to 9 test are the swimsuits of Shion, Jin, MOMO, Ziggy, KOS-MOS, chaos, Jr., Miyuki and Canaan (armour records 65 to 73 of `batdat.bin`, whose help texts call them special armour that changes the character model), and item 0x31 of category 8 is the key item "Allen's Swimsuit". These records let an owned or worn swimsuit change which files a scene spawns or shows. The tables are described on [Game tables](../formats/game-tables.md).

### The kisekae values

The last 0x44 bytes of the saved story tables are `gPartyCostumes` (0x0031A560). They are written by `partyCostumeSet`, the handler of the script native `kisekae`. *Kisekae* is the Japanese word for a change of clothes. `characterResourceGet` in `src/main/characterResourceTable.c` replaces the resource key of its low entries with these values, so they select alternate models of the party. The scripts set them in the shared routine `pt_change` that every place script holds, under the debug label 着せ替え処理 ("change of clothes"), with model keys of the form 0x020000xx. At the start of the story, for example, it calls `kisekae(1, 0x02000006)` and `kisekae(8, 0x0200002B)`. The party resource update described in [Party resources](#party-resources-and-voice-streams) uses the same entries.

## Recently obtained items

The image keeps a ring of the last 50 items the player received, `agedEntries` at offset 0x1408. Each slot is an `AgedEntry` of two bytes, an inventory category and an item number. The main menu reads the ring to build its list of recent items (`inventoryTableBuild` in `src/main/mainMenu.c`, see [The main menu](../game/main-menu.md)), so the newest items appear first. Two bytes at the end of the image steer the ring: `ringCursor` (0x130AB) is the slot of the newest entry and `ringWriteIndex` (0x130AA) is the slot the next entry goes to.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x0 | u8 | `category` | Inventory category, 1 to 7. 0 marks an empty slot |
| 0x1 | u8 | `itemId` | Item number in the category, never 0 in a used slot |

`xglMcAgedEntriesPush(category, itemId)` is called by `itemCountSet` whenever a count grows. It ignores categories outside 1 to 7 and item number 0, so items of category 8 and the money never enter the ring. For an accepted item it works in three cases:

1. The item is already the newest entry. Nothing changes.
2. The item is somewhere else in the ring, and not in the slot that is about to be written. The ring is rebuilt without it. The entries are taken from the newest to the oldest and placed from slot 49 downwards, the slots that remain at the start (at least slot 0) are cleared, `ringCursor` becomes 49 and `ringWriteIndex` becomes 0. The ring is now in order with a gap at its start.
3. In every case except the first, the item is then written at `ringWriteIndex`, `ringCursor` moves to that slot and `ringWriteIndex` moves one slot on, wrapping from 50 to 0.

The rebuild in case 2 makes sure an item appears once only, so receiving the same item again moves it to the front of the list instead of adding a second line. When the ring is full, the write of case 3 overwrites the oldest entry. An item found in exactly that oldest slot needs no rebuild, because it is overwritten by its own new entry.

`xglMcTableGetAgedEntry(age)` returns slot `(ringCursor - age + 50) % 50`, where age 0 is the newest entry and age 49 the oldest. `xglMcAgedEntriesFind` searches all 50 slots for a pair and returns the slot or -1. `xglMcAgedEntriesReset` clears the ring and both indices. It is called at a new game.

```mermaid
flowchart TD
    A["itemCountSet raises a count"] --> B["xglMcAgedEntriesPush(category, itemId)"]
    B --> C{"category 1 to 7<br/>and itemId != 0?"}
    C -->|no| Z["ignored"]
    C -->|yes| D["xglMcAgedEntriesFind"]
    D --> E{"found?"}
    E -->|"no"| W["write at ringWriteIndex"]
    E -->|"at ringCursor"| Z2["already newest, done"]
    E -->|"at ringWriteIndex"| W
    E -->|"elsewhere"| F["rebuild ring without it<br/>ringCursor = 49<br/>ringWriteIndex = 0"]
    F --> W
    W --> G["ringCursor = written slot<br/>ringWriteIndex + 1, wrap at 50"]
```

## The battle and party blocks

The pack copies the state of the party and of the battle system into `battle`, a `SaveBattleState` record of 0x1754 bytes at offset 0x2298. The tables it copies belong to the main executable, because the battle overlay `OV02` is not always loaded but its results must survive between battles.

| Offset | Type | Field | Source | Contents |
| --- | --- | --- | --- | --- |
| 0x0000 | BattleStats[18] | `keySlots` | `gBattleKeySlots` | The statistics of the 18 units (characters and E.S.), 0xE8 bytes each: level, points, equipment, skills |
| 0x1050 | ExpRecord[18] | `expRecords` | `gExpRecords` | Experience and growth records of the same units, 0x58 bytes each |
| 0x1680 | s32 | `savedBoostStock` | `gSavedBoostStock` | Boost stock kept between battles |
| 0x1684 | s32 | `savedBoostProgress` | `gSavedBoostProgress` | Boost gauge progress kept between battles |
| 0x1688 | s32[16] | `partyRecords` | `partyRecordTable` | Formation records of the party |
| 0x16C8 | s32[24] | `enemyRecords` | `enemyRecordTable` | Formation records of the enemies |
| 0x1728 | BattleStatusBlock | `statusBlock` | `gBattleStatusBlock` | Eleven status words of the battle system |

The meaning of the unit statistics, the experience records and the Boost values is described on the [battle engine page](../game/battle-engine.md) and the [party and growth page](../game/party-and-growth.md). The formation records are reset at the start of every battle (see [Battle](../game/battle.md)), so saving them has no visible effect. The two Boost words are defined in `src/main/mcSaveImage.c` itself.

The battle statistics block `gBattleCounters` (0x004CC350, 0x56C bytes), which `src/ov02/battle_counters.c` fills after every battle, is not copied by the pack or the unpack. No other code moves it into the image either. Its counts are therefore lost when the game is switched off.

The party roster table `gBattleRosterTable` (0x003E6B80) is copied whole into `rosterTable` at offset 0x1058. It holds the two party rosters, the cursor of each roster and a record per character with its weapon slots, unlock flags and other values, see [Party and growth](../game/party-and-growth.md). The pack copies it before anything else, and the unpack copies it back before the battle tables.

## Database and Segment File bytes

Three tables of the Database and Segment File screens are also saved. The pack copies them into the image and the unpack copies them back. They live in other files of the main executable while the game runs.

| Offset | Size | Table | Address | Contents |
| --- | --- | --- | --- | --- |
| 0x146D | 0xF | `gSegmentDoorStates` | 0x00403AF0 | One state byte per Segment Address door |
| 0x147C | 0x100 | `gModelViewerSeenFlags` | 0x00402B38 | One flag byte per model viewer record |
| 0x157C | 0x200 | `gDatabaseEntryFlags` | 0x00402858 | Byte 0 holds the completion bits, bytes 1 to 511 one flag byte per Database entry |

The roles of the three tables are described on the [Database and Segment File page](../game/database-and-segment-file.md). `gDatabaseEntryFlags` is defined in `src/main/jpegLoad.c`. All three are cleared in the image by `newGameStateReset`.

The shop bit rows at offset 0x1330 (`gShopSeenItems`, 0xD8 bytes) are not copied at all, because the shop code works on the image directly. `shopItemMarkSeen(row, bit)` in `src/main/shopScreen.c` sets bits in it, and the shop screen copies the whole block into its own state when it opens. The shop screen is described on the [shop page](../game/shop.md).

## The checksum

`xglMcImageChecksum(image, store)` computes a 64-bit checksum over all 0x130B0 bytes of an image. It works on a copy of the image in which the checksum field is replaced by the value 1, so the stored checksum does not take part in its own sum. Every byte is inverted and multiplied by its position counted from 1, and the products are added:

```c
sum = 0;
for (i = 0; i < 0x130B0; i++)
    sum += (u64)(unsigned char)~work[i] * (i + 1);
sum = ~sum;
```

The final value is the bitwise complement of the sum. With `store` set, the function writes the value into `checksum` at offset 0x08 and returns 1. Without it, the function compares the value with the stored checksum and returns 1 when they agree and 0 when they do not.

The weight by position catches bytes that were swapped as well as bytes that were changed. The inversion makes an image full of zero bytes produce a large sum, so an erased or never written file does not pass. The save screen calls the check on every file it reads, and a file that fails is shown as damaged.

## Pack and unpack

`xglMcImagePack` prepares the image for a write. The save screen calls it right before it sends the SAVE request. It runs these steps:

1. Read the clock and store `now - startTime` into `playTime` as a calendar record.
2. Copy `gBattleRosterTable` into `rosterTable`.
3. Call `stateSave(&savedState)`, which copies the place, the player position and the story tables.
4. Copy the unit statistics, the experience records, the two Boost words, the party and enemy formation records and the battle status block into `battle`.
5. Copy the Database flags, the Segment File door bytes and the model viewer flags.
6. Store `gEpisodeTwoBonusFlag` into `episodeTwoBonusFlag`.
7. Set the clear mark `clearMark` when loop flag 0x08000000 of the game loop is set. The mark is never cleared by a pack.
8. Add one to `map1DB0SaveCount` when the current place is 7600 (0x1DB0).
9. Set `formatMark` to 1 and add one to `saveCount` unless it is 0xFFFFFFFF.
10. Compute and store the checksum.

`xglMcImageUnpack` is its counterpart after a read. It does not restore the story tables: the caller does that with `stateRestore`, because the caller also has to decide where to put the player. The unpack runs these steps:

1. Read the clock and set `startTime` to `now - playTime`.
2. Copy `rosterTable` back into `gBattleRosterTable`.
3. Copy the battle block back into the battle tables.
4. Copy the three Database and Segment File tables back.
5. Call `soundDriverSetStreamMode(soundMode)` so that the sound mode of the save takes effect.
6. Merge the Episode II flag. When `gEpisodeTwoBonusFlag` is 0, it takes the value of the image. When it is already set and the image's flag is 0, the image's flag is set to 1 instead.

The merge in step 6 means the flag can only be gained, never lost: a game that found Episode II clear data keeps the flag, and an old save loaded in such a session is marked as well. The flag is described in [The Episode II bonus](#the-episode-ii-bonus).

```mermaid
flowchart LR
    subgraph RUN["running game"]
        RT["gBattleRosterTable"]
        ST["story tables<br/>place, flags,<br/>inventory, money"]
        BT["battle tables<br/>stats, exp, Boost,<br/>formations, status"]
        DB["Database and<br/>Segment File bytes"]
        AB["gEpisodeTwoBonusFlag"]
        HD["gSaveGameHeader.startTime"]
    end
    subgraph IMG["gSaveImage"]
        IR["rosterTable"]
        IS["savedState"]
        IB["battle"]
        ID["0x146D..0x177C"]
        IA["saveAbortFlag"]
        IP["playTime"]
    end
    RT -->|"pack"| IR
    ST -->|"stateSave"| IS
    BT -->|"pack"| IB
    DB -->|"pack"| ID
    AB -->|"pack"| IA
    HD -->|"now - start"| IP
    IR -.->|"unpack"| RT
    IS -.->|"stateRestore"| ST
    IB -.->|"unpack"| BT
    ID -.->|"unpack"| DB
    IA -.->|"merge"| AB
    IP -.->|"now - playTime"| HD
```

### stateSave and stateRestore

`stateSave(image)` in `src/main/gameLoopRuntime.c` fills a `StateSaveImage`. It first clears the whole record. It stores the current place number of the game loop block as `saveTag`. When display model 0 (the player) exists, it stores its x, y and z and a fourth word taken from +0x54 of the model's sub-object, the yaw of the player. A load copies the four words into `entryPosition` of the game loop block, and the next place puts the player at that position and turns it by the yaw (see [Events](../scripting/events.md)). Then it copies the story progress word, both bitmaps, the flag bytes, the encounter word table, the inventory, the money and the 0x44 bytes of kisekae values.

`stateRestore(image)` copies the same tables back. It does not move the player and does not change place by itself. The callers read `saveTag` and `position` from the image and start the place themselves, see [Loading into the game](#loading-into-the-game).

## A new game

`newGameStateReset` in `src/main/partyRoster.c` puts the save image and the party into the state of a new game. It has two callers. `systemStateInit` in `src/main/padStatus.c` runs once at boot and calls it together with `sceneReset` and `xglMcOptionsReset`, so the image holds a clean game and the default options from the start. The script native `ptInit` (handler `sbNativePartyInit` in `src/main/pagedTable.c`) calls it from a script. Every place script holds a shared routine `pt_change` that its event setup routine `RtEv_M_setUp` calls with the number of the event. Its case for event 0, the start of the story, calls `ptInit`, then adds units 1, 8 and 9 (Shion, Miyuki and Canaan) with `ptIn` and sets two kisekae values. The steps are:

1. Clear `gBattleRosterTable` and `gSaveGameHeader`.
2. Read the clock into `newGameClock` of the image and store it in seconds as `startTime`.
3. Give every character its starting weapon, see the table below.
4. Clear the unused region at 0x3A0C, the Database flags, the Segment File door bytes and the model viewer flags of the image.
5. Clear the ring of recent items.
6. When `gEpisodeTwoBonusFlag` is set, give item 0x4D of category 2 with `itemCountSet(2, 0x4D, 1)`.
7. Set `fileIndex` of the save header to -1 and clear `saveCount`, `map1DB0SaveCount`, `newGameClearedFlag4A` and the clear mark `clearMark`.
8. Clear the shop bit rows at 0x1330.

The options bytes, the thumbnail and the battle block of the image are not touched. The story tables are cleared by `clearSaveTables` through the full reset of the game loop, which every start of the game loop runs.

The per-character values written in step 3 are the two `newGameDefaults` words of each character record in the roster table. `equipSlotGet` in `src/main/equipSkill.c` shows what they are: the first word is equipment slot 0 of a character, and the two words are equipment slots 5 and 6 of an E.S. These are the weapon slots, so step 3 gives the starting weapons. Units 11 and 12 get no value. The item numbers are those of the weapon tables of the [party and growth page](../game/party-and-growth.md).

| Unit | Slot 0 or 5 | Slot 6 |
| --- | --- | --- |
| 1 | 0x01 | |
| 2 | 0x0C | |
| 3 | 0x1B | |
| 4 | 0x25 | |
| 5 | 0x34 | |
| 6 | 0x41 | |
| 7 | 0x51 | |
| 8 | 0x61 | |
| 9 | 0x62 | |
| 10 | 0x63 | |
| 13 | 0x6E | 0x6C |
| 14 | 0x7E | 0x80 |
| 15 | 0x8E | 0x8F |
| 16 | 0x9E | 0 |

Units 1 to 10 are the characters and units 13 to 16 are the E.S. The order of the characters matches the three-letter codes of the voice stream table described in [Voice streams](#voice-streams): Shion, Jin, MOMO, Ziggy, KOS-MOS, chaos, Jr., Miyuki, Canaan and Allen. Units 13 to 16 match the codes of Asher, Zebulun, Dinah and Reuben, which are E.S. names.

## The Episode II bonus

`gEpisodeTwoBonusFlag` (0x00550BA8, defined in `src/main/partyRoster.c`) is set when the player has clear data of Xenosaga Episode II on a memory card. The flag is set in the new game configuration of the save screen, which searches the cards for an Episode II save and asks the player whether to use it. The search is described in [Episode II clear data](#episode-ii-clear-data), and the screen in [The new game configuration](#the-new-game-configuration).

At a new game the flag gives the player item 0x4D of category 2. The pack writes the flag into the image, and the unpack merges it back so that a game started with the bonus keeps the flag through every later save and load. The save screen clears the flag each time it is opened (`saveScreenSession`), and the new game configuration then sets it again when the player accepts the Episode II data. Between the title screen and the start of the game, the flag therefore says whether this new game gets the bonus. Item 0x4D of category 2 is the armour "Vector Uniform" of `batdat.bin`. Only Shion may wear it (character mask 0x1), it cannot be sold, its price is 0 and its help text calls it a special armour that changes the character model. `entryArmorModelGet` in `src/ov02/battle_unit_equip.c` gives Shion (unit 1) the model key 0x02000008 while she wears it. The Episode II bonus is therefore an alternate outfit for Shion.

## Loading into the game

The title screen in `src/ov01/title.c` offers three ways into the game. All three run the game loop `Game`, and the boot mode `gGameBootMode` (0x0055095C) tells the loop how to start. The title screen is described on the [title and boot page](../game/title-and-boot.md).

| Title entry | Boot mode | Save screen | Start function |
| --- | --- | --- | --- |
| New game (slot 0) | 0 | `saveScreenRun(2)`, the new game configuration | `gameStartDefaultMap` |
| Load Game (slot 1) | 1 | `saveScreenRun(1)`, load | `gameStartSavedPlacement` |
| Slot 2 | 2 | none here. The title runs `dataModeRun` of `src/main/dataMode.c`, the Data mode of the title screen, which loads a save itself | `gameStartRequestedMap` |

When the save screen returns 0 (the player backed out), the title screen stays. When it returns 1, the title screen starts the game loop. Before it starts, `gameRuntimeFullReset` of `src/main/gameLoop.c` resets the runtime, calls `menuAtlasLoadForStoryProgress(1)` and then selects the start function by boot mode.

`gameStartSavedPlacement` in `src/main/gameScene.c` starts a loaded game:

1. Take the place number from `savedState.saveTag` of the image, set the entry to -1 and copy the four saved position words into the placement fields of the game loop block.
2. Set loop flag 0x800000, which makes the new place put the player at the stored position instead of an entry marker.
3. `stateRestore(&savedState)` and `xglMcImageUnpack()`.
4. When story flag 0xC7 is set, set loop flag 0x08000000, the finished-story flag.
5. When the place is 7600 (0x1DB0), replace it with place 1440 (0x5A0) at position (8.2, 1.2, 4.31) and set the story progress to 0x16E (366).
6. Continue with `gameLoadMapStep`, which loads the place.

`gameStartRequestedMap` is used by boot mode 2. It takes a place number from `gReplayRequest`, filled by the Memory Code of the Data mode in `src/main/dataMode.c`, restores the story tables and unpacks the image like a load, but then resets the party to a single member (unit 1 in roster 0) and turns two request bits into loop flags 0x01000000 and 0x02000000. The viewer itself loads a save with `saveScreenRun(1)` after clearing the story tables, and uses its progress to decide what may be shown. That screen is described on the [Database viewer page](../game/database-viewer.md).

```mermaid
flowchart TD
    T["title screen"] -->|"slot 0"| N["gGameBootMode = 0<br/>saveScreenRun(2)"]
    T -->|"slot 1"| L["gGameBootMode = 1<br/>saveScreenRun(1)"]
    T -->|"slot 2"| V["gGameBootMode = 2<br/>Data mode"]
    N -->|"returns 1"| G["Game<br/>gameRuntimeFullReset"]
    L -->|"returns 1"| G
    V --> G
    N -->|"returns 0"| T
    L -->|"returns 0"| T
    G -->|"mode 0"| S0["gameStartDefaultMap"]
    G -->|"mode 1"| S1["gameStartSavedPlacement<br/>stateRestore + unpack"]
    G -->|"mode 2"| S2["gameStartRequestedMap<br/>stateRestore + unpack"]
    S1 --> P{"place 7600?"}
    P -->|"yes"| R["place 1440<br/>progress 0x16E"]
    P -->|"no"| M["gameLoadMapStep"]
    R --> M
    S0 --> M
    S2 --> M
```

Two other readers use the image without restoring it. The synopsis loader of `src/main/game_movie.c` reads `savedState.storyProgress` and an item count of `savedState.inventoryTable` to choose a synopsis picture, and `synopsisShow` compares the same progress word with 0xF0 to choose between two disc change screens. Both are described on the [cutscenes page](../scripting/cutscenes.md).

## Clear data and place 7600

Three pieces of the code deal with a finished story. Story flag 0xC7 is one of the script flags of the first bitmap. When a save with that flag is loaded, loop flag 0x08000000 is set, and the pack then sets the clear mark `clearMark` of every later save. The save list shows the clear mark as message 642, "Cleared Data", next to the file. The icon title of a save also gets an extra word (message 641) when the place is 7600, when the loop flag is set or when the clear mark is set.

Place 7600 (0x1DB0) is treated as a special save place. Every save made there is counted in `map1DB0SaveCount`, and loading such a save never returns to place 7600: the game starts in place 1440 at a fixed position with the story progress set to 366. The scripts show what the two places are. `cf\us\7600.sb` plays the story movie `s100900`, 12 minutes 17 seconds long and one of the last of the story ([Movies, images and icons](../formats/movies-images-and-icons.md)). `cf\us\1440.sb` is the Elsa, the ship of the party (its strings include the ship directory and the cabins), and holds the message "CONGRATULATIONS! Game Clear Bonus / Acquired Allen's Swimsuit and Flawless!". A save made at place 7600, which the icon title already marks with the clear star, therefore resumes on the Elsa, at story progress 366, with the finished-story flag set. Progress 366 lies shortly before the end value 393 that `storyProgressOrClearGet` reports for a finished story.

While loop flag 0x08000000 or story flag 0xC7 is set, `storyProgressOrClearGet` in `src/main/itemNameLookup.c` returns 393 (0x189) instead of the real progress, which makes the sound code and the Database viewer behave as after the end of the story. This is described on the [events page](../scripting/events.md#flags).

## Temporary places

A temporary place is a place the player enters with a guaranteed way back to the point where the player stood. `src/main/optionsSceneReturn.c` holds the two functions, and the return point lives in the image (`sceneReturn` at offset 0x1310), so it is saved with the game.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | DoublewordVector4 | `position` | Position of the player model when the place was left |
| 0x10 | s16 | `placeNumber` | Number of the place that was left |
| 0x12 | u16 | `rosterIndex` | Party roster that was active |

`sceneEnterWithReturn(place, entry, selectSecondRoster)` enters such a place:

1. When loop flag 0x200000 (`LOOP_FLAG_SCENE_RETURN`) is already set, do nothing, so temporary places do not nest.
2. When the save header holds a roster snapshot, refresh roster 0 of the snapshot from the current party.
3. Store the position of display model 0, the current place and the current roster number in `sceneReturn`.
4. Select roster 1 when `selectSecondRoster` is set.
5. Set loop flag 0x200000.
6. Clear the second half of the encounter flags with `clearSaveWordTable`.
7. Request the change with `placeChangeRequest(place, entry)`.

`sceneReturnRestore` goes back. It does nothing while flag 0x200000 is clear. Otherwise it puts the roster snapshot back (both rosters when value bit 0x02 of `snapshotFlags` is set, otherwise roster 0) and drops it, clears the flag, selects the saved roster and returns to the saved place and position with `placeChangeToPosition`. Then it resets the scene effects with `sefResetSceneEffects`.

The only caller of `sceneEnterWithReturn` is the stream player of `src/main/sceneList.c`, and the only caller of `sceneReturnRestore` is the main menu (`src/main/mainMenu.c`). The fresh second half of the encounter flags means every encounter of the temporary place can be fought again on each visit. The roster switch lets the temporary place use a different party. Both pages describe the player side: [Shop](../game/shop.md) for `sceneList.c` and [The main menu](../game/main-menu.md).

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Temporary: sceneEnterWithReturn<br/>store sceneReturn<br/>flag 0x200000 set
    Temporary --> Temporary: sceneEnterWithReturn<br/>ignored
    Temporary --> Normal: sceneReturnRestore<br/>roster snapshot back<br/>placeChangeToPosition
    Temporary --> Saved: save
    Saved --> Temporary: load<br/>sceneReturn and flag<br/>come back with the image
```

The flag 0x200000 itself is part of the game loop block and not of the image. A save made in a temporary place keeps `sceneReturn`, but whether the flag is set again after such a load depends on the place's own scripts. The code of the load does not set it.

## The memory card layer

`src/main/xgl_mc_request.c` is the game's interface to the memory cards. It is part of the `xgl` library of the game (see [xgl](../libraries/xgl.md)) and uses the Sony memory card library (`sceMcGetInfo`, `sceMcOpen`, `sceMcRead`, `sceMcWrite`, `sceMcClose`, `sceMcSync` and the directory, delete, make-directory and format calls). Every Sony call starts an operation and returns at once, and `sceMcSync` reports later whether the operation has finished and with which result. The layer uses this to run every request as a chain of single operations, one link per call of `xglMcMain`.

`xglMcInitial` in `src/main/xgl_1.c` starts the layer at boot. It calls `xglMcSdkInit` (the start of the Sony library), `xglMcReset` (empty queue, idle state) and clears the save image with `memset`. `xglMcReset` is also called after errors, for example by the logo screen and the save screen.

### Requests

A caller posts a request with `xglMcRequest(port, command, fileRequest, result)`. `port` is the memory card slot (0 or 1). `result` points to a word that the layer writes when it has something to say, and `xglMcRequest` sets it to 0 first. `fileRequest` points to an `McFileRequest` record, which only the file commands use:

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x0 | s32 | `file` | Save number (0 to 99), or -1 for "all saves" |
| 0x4 | void * | `bufferAddress` | Data to write, place to read to, or the work area of a scan |
| 0x8 | s32 | `contentsSize` | Number of bytes to read or write |
| 0xC | function | `callback` | Called by the scans with a code and a pointer to data |

`xglMcRequest` copies the request into the next free `McQueueEntry` of `xglMcQueue`, a ring of 16 entries of 0x20 bytes, advances the end index modulo 16 and calls `xglMcMain` once, so an idle layer starts the request at once. There is no check for a full queue: a caller that posts more than 16 requests before they are taken would overwrite the oldest.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | s16 | `port` | Card slot |
| 0x02 | s16 | `command` | Command number |
| 0x04 | s32 * | `callerResult` | Result word of the caller |
| 0x08 | s32 | `file` | Save number |
| 0x0C | s32 | `bufferAddress` | Buffer |
| 0x10 | s32 | `contentsSize` | Size |
| 0x14 | function | `callback` | Callback |
| 0x18 | 8 bytes | | Unused |

The commands are:

| Command | Name | What it does | What the result word receives |
| --- | --- | --- | --- |
| 1 | FREE_SPACE | `sceMcGetInfo` for the free space of the card | The free space, filled in by the Sony library |
| 2 | EXIST | With `file` -1: lists the save folders and marks the used save numbers in the buffer. Otherwise opens the save file and closes it again | The number of folders, or the open result |
| 3 | LIST | Lists the save folders, then opens and reads saves one after another and reports each to the callback, or counts complete saves | The number of folders, then the number of complete saves when counting |
| 4 | LOAD | Opens, reads and closes the save file, then checks the folder for its icon file | A negative error code on failure |
| 5 | SAVE | Opens or creates, writes and closes the save file, writes the icon file, then checks the folder | A negative error code on failure |
| 6 | CREATE | Makes the save folder and writes its icon files and its space reserve | The number of the step reached, or a negative error code |
| 7 | FORMAT | Formats the card | |
| 8 | CHECK_OLD | Searches the card for Episode II clear data | Through the callback |
| 9 | UNFORMAT | Removes the format of the card | |

### Card status

`xglMcMain` returns a status word with one halfword per card, card 0 in the low half. While anything is in progress it returns 0x00FF00FF for both cards, which the callers read as "busy". When the layer is idle and the queue is empty, it uses the free time to poll the cards: it calls `sceMcGetInfo` for one card, alternating between the two at every poll, and turns the reply into a status for that card.

| Status | Name | Meaning |
| --- | --- | --- |
| 0x00 | NONE | No card in the slot |
| 0x01 | READY | A formatted PlayStation 2 memory card |
| 0x02 | UNFORMATTED | A PlayStation 2 memory card without format |
| 0x80 | ERROR | The card did not answer correctly (results -1 or -2) |
| 0x81 | PS1 | A PlayStation memory card, which the game cannot use |
| 0x82 | POCKETSTATION | A PocketStation, which the game cannot use |
| 0xFF | BUSY | The layer is busy |

`xglMcGetState` returns the last status word without doing any work. When a read, a write or a create fails, the layer sets the status word to busy for both cards, so the callers see an unclear state until the next poll has asked both cards again. The logo screen and the title screen use this: they call `xglMcMain` in a loop until neither card reports busy or error.

### The state machine

The current work of the layer is a state number (`requestPhase` of `xglMcCardState` at 0x0089BE44) and a step number inside the state (`substate`). Every call of `xglMcMain` begins with `sceMcSync(1, ...)`, which does not wait. While the last Sony operation is still running, the function returns at once. When the operation has ended, it takes the result and advances the state.

| State | Name | Entered by | Work |
| --- | --- | --- | --- |
| 0 | IDLE | start, end of every request | Start the next queued request, or start a card poll |
| 1 | POLL_INFO | the card poll | Turn the `sceMcGetInfo` reply into a card status |
| 2 | OPEN_CLOSE | EXIST with a save number | Store the open result and close the file |
| 3 | WRITE | SAVE | Write the file, then the icon file, then check the folder |
| 4 | READ | LOAD | Read the file, then check the folder |
| 5 | CREATE | CREATE | Run the creation steps |
| 6 | EXIST_SCAN | EXIST with -1 | Mark the used save numbers |
| 7 | LIST | LIST | Scan saves one by one |
| 8 | CHECK_OLD | CHECK_OLD | Scan Episode II saves |

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> POLL_INFO: queue empty<br/>sceMcGetInfo(next card)
    POLL_INFO --> IDLE: card status stored
    IDLE --> OPEN_CLOSE: EXIST(file)
    IDLE --> EXIST_SCAN: EXIST(-1)
    IDLE --> LIST: LIST
    IDLE --> CHECK_OLD: CHECK_OLD
    IDLE --> CREATE: CREATE
    IDLE --> WRITE: SAVE
    IDLE --> READ: LOAD
    IDLE --> IDLE: FREE_SPACE, FORMAT,<br/>UNFORMAT
    OPEN_CLOSE --> IDLE: result stored, file closed
    EXIST_SCAN --> IDLE: used numbers marked
    LIST --> IDLE: all saves reported
    CHECK_OLD --> IDLE: all Episode II saves reported
    CREATE --> IDLE: last step or error
    WRITE --> IDLE: folder checked or error
    READ --> IDLE: folder checked or error
```

FREE_SPACE, FORMAT and UNFORMAT start a single Sony call and leave the state at IDLE. The Sony library writes the free space straight into the caller's result word. The next call of `xglMcMain` only finds the operation done and goes on with the queue.

### Paths

All saves of the game live in folders named `/BASLUS-21389Xeno3NN`, where `NN` is the save number in two digits. `BASLUS-21389` follows the usual naming of PlayStation 2 saves: `BA` for the American region and the product code of the game. `xglMcBuildPath(base, number, selector)` writes a path into `full_path` of the card state (0x60 bytes), and `xglMcSetFullPath(number, selector)` calls it with this base.

| Number | Added after the base |
| --- | --- |
| -2 | nothing |
| -1 | `*`, a wildcard for every folder |
| 0 to 99 | the two digits |

| Selector | Added at the end | Example |
| --- | --- | --- |
| 0 | the path so far once more, without its slash | `/BASLUS-21389Xeno307/BASLUS-21389Xeno307`, the save file |
| 1 | `/icon.sys` | the icon description |
| 2 | `/system.ico` | the list icon |
| 3 | `/copy.ico` | the copy icon |
| 4 | `/delete.ico` | the delete icon |
| 5 | `/dummy.bin` | the space reserve |
| -1 | nothing | a folder name, or a wildcard pattern |
| a string pointer | `/` and the string | `/BASLUS-21389Xeno307/*` |

The save file has the same name as its folder, which is the usual rule for PlayStation 2 saves. The game uses save numbers 0 to 49 on its save screen, and the scans handle numbers up to 99.

### Creating a save folder

The CREATE request prepares a folder before the first write. Its buffer is the contents of `mnu\xx\icon.bin`, which the save screen reads from the disc. That file begins with a table of 16 offsets, followed by an `McIconSys` record of 0x3C4 bytes, followed by the icon files. `xglMcStartQueuedRequest` makes the folder with the Sony make-directory call and sets `create_index`, a byte count, to 0. Then `xglMcAdvanceCreateRequest` runs one step per finished operation:

| Step | Work |
| --- | --- |
| 0 | Delete the save file of the folder |
| 1 | Delete `dummy.bin` |
| 2 | Copy the `McIconSys` record of the buffer into the layer's own icon record |
| 3 | Nothing |
| 4, 5, 6 | Open, write and close `system.ico` |
| 7, 8, 9 | Open, write and close `copy.ico` |
| 10, 11, 12 | Open, write and close `delete.ico` |
| 13, 14, 15 | Open, write and close `dummy.bin` |

Steps 0 and 1 accept the result -4, which means "no such file", so a new folder passes them. Every other negative result ends the request with the error in the result word and the status set to busy. After each successful step the step number is written to the result word, so the caller can watch the progress.

The icon files are taken from the buffer by the offset table. The data of the files starts at offset 0 of the table rounded up to 64. File `k` (1 for `system.ico`, 2 for `copy.ico`, 3 for `delete.ico`) starts at offset `k` rounded up to 64 and ends at offset `k + 1`. When offset 3 is 0, the request ends after `system.ico`: a file set with one icon gets no copy and delete icons and no reserve.

Each write adds its size, rounded up to 1024, to `create_index`. The reserve file `dummy.bin` is then written with `0x42400 - create_index` bytes taken from the start of the buffer. The folder thus takes the same space on the card whatever the size of the icons. The delete of `dummy.bin` in step 1 makes room for the new one when a folder is created again over an old save.

```mermaid
flowchart TD
    A["CREATE request<br/>buffer = icon.bin"] --> B["sceMcMkdir folder"]
    B --> C["0: delete save file"]
    C --> D["1: delete dummy.bin"]
    D --> E["2: copy McIconSys"]
    E --> F["3: no operation"]
    F --> G["4-6: system.ico"]
    G --> H{"offset 3 == 0?"}
    H -->|"yes"| Z["done, result 1"]
    H -->|"no"| I["7-9: copy.ico"]
    I --> J["10-12: delete.ico"]
    J --> K["13-15: dummy.bin<br/>0x42400 - icon bytes"]
    K --> Z
    C -.->|"error other than -4"| X["error, status busy"]
    G -.->|"error"| X
```

### Writing and reading a save

SAVE and LOAD both open the save file with the selector-0 path, SAVE with the create flag (mode 0x202) and LOAD for reading (mode 1). The steps after the open are:

1. Store the file handle and start the write or read of `contentsSize` bytes.
2. Close the file.
3. For a SAVE only: open `icon.sys` with the create flag, clear the 0x200 reserved bytes at the end of the layer's icon record and write the record (0x3C4 bytes), then close.
4. List the folder (`/BASLUS-21389Xeno3NN/*`, up to 6 entries).
5. Look for an entry named `icon.sys` with a size of 0x3C4. When none is found, clear the buffer of the request (`contentsSize` bytes).

Step 5 protects the game against half-written folders. A load from a folder without a valid icon file returns a buffer of zero bytes, which fails the checksum and is shown as damaged. After a save the same rule clears the data that was just written from memory. Any negative result on the way ends the request, stores the error in the result word and sets the status to busy.

The icon record written in step 3 is the one copied from `icon.bin` by the last CREATE, with the title set by the save screen. `McIconSys` follows the layout of the Sony `icon.sys` file:

| Offset | Size | Field | Meaning |
| --- | --- | --- | --- |
| 0x000 | 0xC0 | `header` | The fields of the Sony icon description before the title (colours, light directions and so on), taken unchanged from `icon.bin` |
| 0x0C0 | 0x44 | `titleName` | The title, 34 two-byte Shift-JIS characters |
| 0x104 | 3 x 0x40 | `iconFileNames` | Names of the list, copy and delete icon files |
| 0x1C4 | 0x200 | `reserved` | Cleared before every write |

### The save title

The title shown in the console's memory card browser is set by `xglMcSetIconTitle(table, number, text)`. It writes into the title of the icon record in the `icon.bin` buffer:

1. Characters 14 and 15 of the title become the save number as two full-width digits. Only the second byte of each character is written, 0x4F plus the digit, so the first byte (0x82 for the full-width digits of Shift-JIS) comes from `icon.bin`. When the number is 0 or less, the function returns without writing anything.
2. From character 16 on, up to 16 characters of `text` are converted to Shift-JIS. Single-byte characters are first turned into two-byte EUC codes by `xglFontCharToEuc`, two-byte EUC characters are taken as they are, and each is converted by `xglMcEUC2SJIS`.
3. The rest of the title, up to character 32, is filled with zero.

The first 14 characters come from `icon.bin` and are the name of the game in full-width letters, "XenosagaEPIII" and a dash (the template is laid out on [Movies, images and icons](../formats/movies-images-and-icons.md)). `xglMcEUC2SJIS` is the standard EUC-JP to Shift-JIS conversion. It has one exception: the code 0x8754, the Roman numeral one of the NEC extension, is replaced by 0x8250, the full-width digit one. The memory card browser of the console most likely lacks the extension characters. The text itself is built by the save screen, see [The icon title](#the-icon-title).

### Scanning the saves

The EXIST request with file -1 and the LIST request both begin by reading the directory `/BASLUS-21389Xeno3*`, at most 100 entries. The directory table is placed in the request buffer at the first 64-byte boundary after the first 100 bytes. For each folder found, the last two characters of the name are read as a number, byte `number` of the first 100 bytes of the buffer is set to 1, and the folder's time stamp is converted to seconds. The number with the newest time stamp is kept as `latest`. EXIST ends here: the caller now has a table of used numbers.

| Offset | Size | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | 100 | `folderState` | Per save number: 0 unused, 1 found, 2 already reported |
| 0x64 | 1 | `latest` | Number of the newest save |
| 0x65 | 1 | `scanStatus` | 1 when folders were found, 2 when the scan failed |
| | | `saveCount`, `iconFlags` | Count of complete saves, and the result of the folder check of the current save |
| | | `saveContents` | The data of the save being read |

LIST goes on. It calls the callback with code -1 and the work area, and the callback answers with the number to start from (a negative answer means the newest save). Then, for one save at a time:

1. `xglMcFindNearestSlot` looks for the found save closest to the current number. It looks at the number itself, then one above, one below, two above, two below and so on, and gives up when both directions have left the range 0 to 99.
2. The folder of that save is listed (up to 16 entries). `iconFlags` gets bit 1 when `icon.sys` with size 0x3C4 is present and bit 2 when a file whose name begins with `BASLUS-21389Xeno3` has the size 0x130B0.
3. The save file is opened. When the request's file is negative, the request only counts: a save with both bits is counted in `saveCount` and reported to the callback with a NULL data pointer. Otherwise the file is read (`contentsSize` bytes) into `saveContents`.
4. The save is marked as reported, its data is cleared when the folder check found nothing, and the callback is called with the save number and the data. A non-negative answer of the callback becomes the next number to look near.

When no save is left, the callback receives -2 (no more data) and, in counting mode, the caller's result word receives the count. A failure of the directory read reports -3 (error). Errors below -9 are treated as hard failures, while small negative results during the read of one save only skip that save.

The logo screen (`src/ov01/logo.c`) uses FREE_SPACE and a counting LIST on both cards at boot. It shows a warning when neither slot holds a usable card, and another one for each ready card that holds no save of the game and has less than 95 units of free space. An unformatted card suppresses the second warning. Its callback `logoMcStatusCheck` resets the layer and always answers -1. The title screen (`src/ov01/title.c`) sends EXIST with -1 to both cards and selects "Continue" as the first title entry when either card holds at least one save.

```mermaid
sequenceDiagram
    participant S as caller
    participant M as xglMcMain
    participant C as card
    S->>M: xglMcRequest(port, LIST, request)
    M->>C: read directory /BASLUS-21389Xeno3*
    C-->>M: up to 100 folders
    M->>M: mark numbers, find newest
    M->>S: callback(-1, work)
    S-->>M: start number or -1
    loop each save, nearest first
        M->>C: list folder (16 entries)
        C-->>M: entries
        M->>M: icon.sys 0x3C4? save 0x130B0?
        M->>C: open and read save
        C-->>M: data
        M->>S: callback(number, data)
        S-->>M: next number or -1
    end
    M->>S: callback(-2, work)
```

### Episode II clear data

The CHECK_OLD request looks for saves of earlier Xenosaga games. `gXglMcSearchFolderPaths` holds four folder name patterns, read from a copy of disc data in `xglCdSystemCnfAndMcFolders` (at +0x50, +0x68, +0x80 and +0x90):

| Index | Folder name | Search |
| --- | --- | --- |
| 0 | `/BISLPS-29002Xeno` | Wildcard listing |
| 1 | `/BISLPS-29005Xeno` | Wildcard listing |
| 2 | `/BISLPS-25353` | One fixed file |
| 3 | `/BASLUS-20892Xeno2` | Wildcard listing |

`BISLPS` names are Japanese releases and `BASLUS-20892` is the North American Xenosaga Episode II. The code can walk the patterns from index 0 to 3, but `xglMcStartQueuedRequest` starts the request at index 3 directly. In this release only Episode II saves are searched, and the code for the first three patterns is never reached.

For each Episode II save found, the layer reads 0x163B0 bytes of the save file and turns them into a short answer before it calls the callback with the pattern index and the data. For index 3, `data[0]` becomes 1 when byte 0x50E6 of the save is non-zero, and 0 otherwise. The unused branches read other bytes: for indexes 0 and 1, byte 0x10250 equal to 10 gives `data[0] = 1`, and bytes 0x10418, 0x10598, 0x10718, 0x10A18, 0x10B98 and 0x10D18 are copied into `data[1]` to `data[7]`. For index 2, bytes 0xA4 and 0x50 are copied. Byte 0x50E6 of an Episode II save is the byte that Episode II sets to 1 when a save is made on the end map of its story, so `data[0]` says whether the save is Episode II clear data. The rest of the layout of those saves belongs to the other game.

When no Episode II folder is left, the callback receives -2. The save screen's callback is `saveCardRequestCallback`, see [The new game configuration](#the-new-game-configuration).

### Blocking helpers

`xglMcEasyLoad(path, buffer, size)` and `xglMcEasySave(path, buffer, size)` work on card 0 without the queue. They call the Sony functions one after another and wait for each with `sceMcSync(0, ...)`. `xglMcEasyLoad` returns -1 when no card is present, a negative error from any step, or the number of bytes read. The game code has no callers for them in the main executable or the overlays. They are most likely tools for development.

## The save screen

`src/main/saveScreen.c` holds the save screen. The screen serves five purposes, chosen by the mode passed to `saveScreenRun(mode)`:

| Mode | Caller | Purpose |
| --- | --- | --- |
| 0 | `src/main/terminalObject.c`, the save point object | Save the game |
| 1 | `src/ov01/title.c` (Load Game), `src/main/dataMode.c` (Data mode), `src/main/gameScene.c` (debug entry `MCLOAD`) | Load a game |
| 2 | `src/ov01/title.c` (New game) | New game configuration: Episode II data and options |
| 3 | none | Same as mode 2 without the options list |
| 4 | `src/main/game_movie.c`, the intermission screen | Save the game, without drawing the field behind the screen |

`saveScreenRun` returns 1 when the screen ended with a result (a save made, a game loaded, a configuration accepted) and 0 when the player backed out. The title screen starts the game only on 1. The save point and the intermission screen go on in either case.

The save point object of `src/main/terminalObject.c` is a field object with several uses, selected by a row number of its parameters. Row 0 opens the save screen when the player stands at the object and presses CIRCLE, provided loop flags 0x04000800 are clear. Row 1 opens the U.M.N. scene list and row 3 a shop (see [The shop screen](../game/shop.md): the code names them a stream playback and a voice). Before row 0 or row 3, the object puts the camera slots aside and sets the sound output mode for menus. The intermission screen of `src/main/game_movie.c` offers the save on CIRCLE while it shows its picture. It calls mode 4, which becomes mode 0 with byte `unmodeled_5BB2D` set, a flag that only changes the drawing during setup.

### Running the screen

`saveScreenRun` prepares the machine for the screen:

1. It calls `sceMcSync` and `xglMcMain` twice, so a card operation still in progress is finished.
2. In mode 0 it returns 0 at once when `slotTransitionFramesLeft()` reports a difference, which blocks the save in situations the field code marks. Otherwise it draws one more field frame (the slots, the colour scale, a running movie, the actors) so that the screen shows a fresh picture behind the save screen.
3. It sets the frame rate to one vertical blank per frame, makes a memory pool of 1 MB at 0x980000, runs `saveScreenSession(mode)`, shuts the pool down and restores the frame rate.

`saveScreenSession` clears `gEpisodeTwoBonusFlag` and calls `saveScreenCreate`, which takes the screen record `McScreen` (0x5BB40 bytes) from the pool, clears it and stores it in `gSaveScreen` (0x00550BC0). Mode 4 is turned into mode 0. Then `saveScreenSetup` builds the menus. In mode 2 the session also fills the options list with entries 0, 1, 2 and 4 and starts with the Episode II question. In the other modes it plays sound 11 and starts with the card menu. `saveScreenLoop` then runs frames until the screen ends, and `saveScreenDestroy` resets the pad repeat, the card layer and the vibration, waits for disc reads, frees the icon buffer and the record.

`saveScreenStepFrame` is one frame of the screen. It stores the card status of `xglMcMain` in the screen (one word per port, `fileList.portResult`), steps the fades, handles a card error, runs either the yes or no prompt or the current menu callback, steps the fade of the selected file, and updates the key guide and the message sheet. `saveScreenLoop` adds the drawing (`saveScreenDraw`) and the frame end. A soft reset or loop flag 0x04000000 ends the screen with display state 3. The loop ends when `displayState` becomes non-zero.

| Display state | Meaning | Result of `saveScreenRun` |
| --- | --- | --- |
| 0 | Running | |
| 1 | Left by the player | 0, or 1 when a save was made (`fileLoaded`) |
| 2 | Accepted (a game was loaded or the configuration confirmed) | 1 |
| 3 | Reset | 0 |

### Callbacks

The screen is driven by pairs of callbacks: a menu callback that handles the buttons and a draw callback that draws the screen. `saveScreenSetMenu(menu, draw)` calls the new menu callback once with the argument 1 (setup) and stores it. From then on `saveScreenStepFrame` calls it with 0 every frame. A NULL menu ends the screen with display state 1, after sound 7 except in mode 2. `saveScreenSetDraw(draw)` switches the draw callback and lets the old one fade out.

Yes or no questions use the prompt `ChoicePrompt` at +0x5B610, defined with `choicePromptInit` and `choicePromptUpdate` in `src/main/partyRoster.c`. Its two answers are messages 0x74 and 0x75, "Yes" and "No". `saveScreenStartGauge(text, startOnSecond, nextMenu, nextDraw)` opens it and sets bit 0 of `requestBits`. While the bit is set, `saveScreenGaugeStep` runs instead of the menu. When the player answers with the first choice (state 0), the screen switches to `nextMenu` and `nextDraw` as its new menu and draw callbacks. With the other answer it returns to the menu that was active.

`saveScreenShowSheet(text, ...)` shows a message box that waits for a button and then goes to a given menu, and is used for errors and notices. Messages come from the message table of the game through `messageTextGet`. Many of them contain a `%d` for the card slot number, filled in by `saveScreenFormatText`.

### The screen record

The `McScreen` record is large because it holds five decoded thumbnails and a whole save image. Its main fields are:

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00000 | u8[100] | `fileUsed` | Used save numbers, filled by the EXIST request |
| 0x00064 | u8 | `lastSavedFile` | Newest save number of the card |
| 0x02000 | SaveImage | `picture` | A save image read from the card for the list |
| 0x150B0 | 16 bytes | `scanBuffer` | Result word of the card requests |
| 0x150C0 | u8[5][0xE000] | `thumbnails` | Five decoded thumbnails, 128 x 112 pixels of 4 bytes |
| 0x5B0C0 | char[0x80] | `message` | The formatted second message line |
| 0x5B140 | 0x340 bytes | `fields` | Background effect fields of the screen |
| 0x5B480 | function | `draw`, `drawFading` | Current and fading draw callbacks |
| 0x5B488 | function | `menu` | Current menu callback |
| 0x5B48C | function | `nextDraw`, `nextMenu` | The draw and menu callbacks that the first answer of the yes or no prompt installs |
| 0x5B494 | char[0x100] | `textBuffer` | Formatted message text |
| 0x5B598 | PagedTable | `portTable` | Menu of the two card slots |
| 0x5B5D4 | PagedTable | `fileTable` | Menu of the 50 files, or the options list in mode 2 |
| 0x5B610 | ChoicePrompt | `gauge` | The yes or no prompt |
| 0x5B61C | McFileList | `fileList` | Card status per port, scroll values, free space and the 50 file entries (0x18 bytes each, from +0x5B64C) |
| 0x5BB0C | s8 | `lastFile` | Cursor start when the save header names no file |
| 0x5BB0D | s8 | `cursorRow` | Row of the cursor on screen, 0 to 2 |
| 0x5BB0E | s8 | `fileCount` | Number of used files on the card |
| 0x5BB0F | u8[3] | `ringAlpha` | Fade of the cursor ring of each visible row |
| 0x5BB12 | McSlots | `slots` | File number and state of each of the five thumbnail slots |
| 0x5BB1C | s16 | `fade` | Fade-in of the screen, up to 255 |
| 0x5BB20 | u8 | `port` | Selected card slot |
| 0x5BB21 | u8 | `levelIndex` | Selected file number |
| 0x5BB22 | u8 | `mode` | Screen mode |
| 0x5BB23 | u8 | `uiState` | Step of the current card job |
| 0x5BB24 | u8 | `requestBits` | Bit 0: the prompt is open |
| 0x5BB29 | s8 | `cardReadPending` | A thumbnail read is in progress |
| 0x5BB2A | u8 | `loadingSlot` | Thumbnail slot being read |
| 0x5BB2B | s8 | `fileImageReady` | The icon file has been read from the disc |
| 0x5BB2C | s8 | `clearDataFound` | Episode II clear data was found |
| 0x5BB2D | s8 | | Set by mode 4 |
| 0x5BB2E | s8 | `displayState` | See the table above |
| 0x5BB2F | s8 | `fileLoaded` | A save was written |

### Setup

`saveScreenSetup` builds the card menu with three entries: message 0x25A and 0x25B for the two slots and message 0x25C for "back" (message 0x9E when the Database viewer opened the screen in boot mode 2). In mode 0 the cursor starts on the slot of the last save. Then it prepares the file table with room for 50 entries, clears the card results and resets the prompt and the message sheet.

In modes 0 and 4 setup also makes the thumbnail and loads the icon file:

1. It takes a 0xE000-byte buffer and encodes the picture on screen at quality 75. While the result is larger than 0x1000 bytes, it encodes again with a quality lower by 25 (50, 25, 0). Quality 0 is turned into 10 by the encoder call.
2. The first 0x1000 bytes of the result are copied into the image at offset 0x58 (`gSaveThumbnailEncoded`), and the buffer is freed.
3. It takes a 0x4000-byte buffer `gSaveFileBuffer` and reads `mnu\xx\icon.bin` into it, with `xx` replaced by the language code. The read callback `saveFileReadCallback` sets `fileImageReady` at state 4 and starts the read again at states -1 and -2.
4. While the read runs, mode 0 sends scratchpad command 23 and keeps drawing the field frame by frame. Mode 4 only waits.

Since the thumbnail is encoded before the save screen draws anything, the picture of a save shows the place as the player last saw it.

### The card menu

`saveScreenPortMenuUpdate` is the first menu of modes 0, 1 and 4. The upper message is `mode + 0x28A` and the lower one `mode + 0x258`, so each mode has its own instructions. The key guide shows messages 0x20, 0x1F (or 0x9E in boot mode 2) and 0x1E. A slot entry is shown active only while its card status is READY or UNFORMATTED.

Choosing a slot stores it as `port` and acts on the card status:

- READY: the file list opens.
- UNFORMATTED in mode 1: the file list opens as well, and shows no files.
- UNFORMATTED in the save modes: the screen asks with message 0x260 whether to format the card. A yes runs `saveScreenFormatCardUpdate`, which sends FORMAT (command 7), shows messages 0x28F and 0x290, and then polls the layer up to 101 times while the card still reports UNFORMATTED. A formatted card opens the file list, a failure shows message 0x290 with the slot number.
- Any other status: message 0x28C with the slot number, "Memory card (8MB) (for PlayStation®2) is not properly inserted in MEMORY CARD slot %d."

The back entry, TRIANGLE and CROSS end the screen. In boot mode 2 they also tell the Database viewer which way the screen was left, through `dataModeSaveAnswerSet`: 0 for the back entry, 1 for TRIANGLE and 2 for CROSS.

### The file list

`saveScreenFileListUpdate` reads the card. Its setup shows message 0x291, fills the file table with the numbers 0 to 49 (three visible rows), clears the slot records, resets the card layer and sends EXIST with file -1 so that `fileUsed` receives the used numbers. Its later frames run a small state machine:

| State | Work |
| --- | --- |
| 0 | When the EXIST result is in, mark each used file of 0 to 49 with file state 5 and count them. Place the cursor on the file of the last save when it was on this card, else on the newest file |
| 1 | Send FREE_SPACE into `fileList.freeSize` |
| 10 | When the result is in, take 0x2000 as the free space of an unformatted card |
| 11 to 15 | Wait one frame each |
| 16 | Give every unused file a state with `saveScreenGrantFileStates` and open the list |

`saveScreenGrantFileStates` walks the 50 files in order. Every file without a state gets state 1 while the free space holds 95 more units, and the 95 units are subtracted. The others get state 3. The free space is reported in kilobytes by the Sony library, and the value 0x2000 for an unformatted card is the 8 MB of an empty card, so every save needs 95 KB on the card. In mode 0 a card without files and without room for one shows message 0x28D and returns to the card menu.

| File state | Meaning |
| --- | --- |
| 0 | Not yet decided |
| 1 | Empty, a new save fits |
| 2 | A valid save that has been read |
| 3 | Empty, no room for a new save |
| 4 | Damaged: the checksum failed |
| 5 | Used, not yet read |

### Thumbnails in the list

The list shows three files at a time, but keeps five thumbnails ready. `McSlots` gives each of the five thumbnail slots the file number it holds and a slot state (0 empty, 1 reading, 2 ready). Each file entry stores the slot of its thumbnail and a picture state (0 none, 1 reading, 2 ready).

`saveScreenStartPendingLoads` runs every frame of the list. When a read has finished, `saveScreenFinishSlotLoad` handles it first. Then it looks at the five files of the window around the cursor, the three visible rows and one above and below as given by `gSaveWindowOffsets`. A file with state 2 or 5 and no picture is given to `saveScreenLoadFileIntoFreeSlot`, which picks the first slot that is empty or holds a file outside the window. `saveScreenStartSlotLoad` then clears `picture`, marks the slot and the file as reading and sends a LOAD of the whole save file (0x130B0 bytes) into `picture`. Only one read runs at a time.

`saveScreenFinishSlotLoad` waits until the card status is no longer busy. It marks the slot and the file ready. For a file that was not yet read (state 5) it calls `saveScreenLoadFileRecord`, and when the checksum fails, the file becomes state 4 and no thumbnail is decoded. Otherwise `saveThumbnailDecode` decodes the JPEG at offset 0x58 of `picture` into the slot. The source names the two arguments of `saveThumbnailDecode` the other way round: the first is the destination slot and the second is the save image.

`saveScreenLoadFileRecord(file, image)` turns a save into the values of its list row:

| Row value | Source in the save image |
| --- | --- |
| Play time | `playTime`, in seconds |
| Money | `savedState.money` |
| Leader | The entry under the cursor of roster 0 in `rosterTable`, a unit number |
| Leader level | `expLevel` of that unit in `battle.keySlots` |
| Clear mark | `clearMark` |
| Place texts | `saveScreenRecordLookup` on `savedState.saveTag` |

`saveScreenRecordLookup(record, place)` searches `saveScreenRecordTable` for a row whose key equals the place number divided by 10, and stops at a row with key 0 and value 0xFFFF. It returns two values for the row: an extra value from the table, and for rows from 10 on the text number `row + 0x2C6`. The two values give the two lines of place text in the list. The table itself lies in the data of the executable at 0x003E6E90 and is not described in the source.

```mermaid
flowchart TD
    A["saveScreenStartPendingLoads<br/>every frame"] --> B{"read pending?"}
    B -->|"yes"| C["saveScreenFinishSlotLoad"]
    C --> D{"card busy?"}
    D -->|"yes"| Z["try next frame"]
    D -->|"no"| E{"file state 5?"}
    E -->|"yes"| F["saveScreenLoadFileRecord<br/>checksum"]
    F -->|"fails"| G["file state 4<br/>no picture"]
    F -->|"passes"| H["file state 2"]
    E -->|"no"| I["saveThumbnailDecode<br/>picture + 0x58 to slot"]
    H --> I
    B -->|"no"| J["window of 5 files"]
    G --> J
    I --> J
    J --> K{"file in state 2 or 5<br/>without picture?"}
    K -->|"yes"| L["saveScreenLoadFileIntoFreeSlot<br/>LOAD 0x130B0 bytes into picture"]
    K -->|"no"| Z
```

### Moving and choosing

`saveScreenMenuStep` is the menu of the open list. Its setup shows message `mode + 0x292` and `mode + 0x25D` with the slot number. UP and DOWN move the cursor with key repeat. The list wraps from file 0 to file 49 and back, but a held direction stops at the ends and only a new press crosses them. The cursor row moves between 0 and 2, and the list scrolls by 0x670 units per row when the cursor leaves the visible rows. A ring around the cursor row fades in by 16 per vertical blank and the rings of the other rows fade out.

CIRCLE acts on the file under the cursor. In mode 0 it waits until the icon file has been read (`fileImageReady`).

| File state | Save (mode 0) | Load (mode 1) |
| --- | --- | --- |
| 1 | Ask with message 0x26F, the text 0x294 above, then save | Message 0x29F, there is nothing to load |
| 2 | Ask with message 0x26F, the text 0x295 above (overwrite), then save | Ask with message 0x270, the text 0x296 above, then load |
| 3 | Message 0x28D, not enough space | Message 0x29F |
| 4 | Message 0x29D, damaged | Message 0x29E, damaged |
| 0, 5 | Error sound only | Error sound only |

The prompt of a save starts on its second answer, so a careless press does not save. In the prompt UP and DOWN move between the answers, CIRCLE takes the highlighted one and CROSS takes the second. In the list, CROSS goes back to the card menu and TRIANGLE ends the screen, both only while no thumbnail read is pending.

### Saving

A yes to the save question runs `saveScreenSaveState`, the save. Its setup shows messages 0x297 and 0x299 and marks the card busy. Then:

1. Build the icon title into the icon file with `saveScreenBuildIconTitle`, see [The icon title](#the-icon-title).
2. Send CREATE (command 6) with `gSaveFileBuffer`, the icon file, for the chosen number.
3. When the card is no longer busy, call `xglMcImagePack` and send SAVE (command 5) with the image, 0x130B0 bytes.
4. When the card is done and the list has stopped moving, set the file to state 2, decode the new thumbnail from the image into the file's slot when the file has one (otherwise start the thumbnail reads), and fill its list row from the image.
5. Show message 0x29B, store the slot and file number in `gSaveGameHeader`, set `fileLoaded` and play sound 0x1C.
6. Wait for CIRCLE or CROSS to return to the list, or TRIANGLE to end the screen.

Between the steps, thumbnail reads that are still pending are completed first. A card error at any point is caught by `saveScreenHandleCardResult`, which runs while `messagePending` is set: every status other than READY, UNFORMATTED and busy resets the card layer, shows message 0x28C with the slot number and returns to the card menu.

```mermaid
sequenceDiagram
    participant P as player
    participant S as save screen
    participant L as xglMc layer
    participant I as image code
    participant C as card
    P->>S: CIRCLE on a file, then yes
    S->>S: saveScreenBuildIconTitle<br/>title into icon.bin
    S->>L: CREATE(file, icon.bin)
    L->>C: mkdir, delete, icons, dummy.bin
    C-->>L: done
    S->>I: xglMcImagePack
    I-->>S: image packed, checksum stored
    S->>L: SAVE(file, image, 0x130B0)
    L->>C: open, write, close
    L->>C: write icon.sys
    L->>C: list folder, check icon.sys
    C-->>L: done
    S->>S: file state 2, thumbnail, row
    S->>P: message 0x29B
```

### The icon title

`saveScreenBuildIconTitle(iconFile, number)` builds the text of the title in the console's memory card browser. It formats message 630 with `sprintf`, filling in:

- the name of the leader, message 679 plus the leader's unit number,
- the level of the leader as one or two digit texts (messages 631 to 640 for the digits 0 to 9),
- the clear word, message 641, a star (★), when the place is 7600, when loop flag 0x08000000 is set or when the clear mark `gSaveClearMark` of the image is set, and an empty text otherwise.

The result goes to `xglMcSetIconTitle` with the file number plus one, so the browser shows the number of the save as the player saw it in the list (1 to 50).

### Loading

A yes to the load question runs `saveScreenLoadState`, the load:

1. Show messages 0x298 and 0x29A and send LOAD (command 4) of 0x130B0 bytes straight into the image `gSaveImage`.
2. When the card is done and the list has stopped moving, show message 0x29C and store the slot and file number in `gSaveGameHeader`.
3. Call `monitorSetupRun(0)` so that the screen position of the loaded options takes effect, and play sound 0x1C.
4. Wait up to 0x3D frames or for CIRCLE or CROSS, then end the screen with display state 2.

The load does not check the checksum again. Only files that passed the check in the list (state 2) can be chosen. The unpack is left to the game start, see [Loading into the game](#loading-into-the-game).

### Drawing

`saveScreenDraw` draws the whole screen every frame: the background effect fields, the frame of the screen, the message lines, the card menu or the file list, and a box with the clock of the console and the current play time (`now - startTime`). `saveScreenDrawFileList` draws the three visible rows. `saveScreenDrawFileRow` draws one:

- the file number with message 609,
- for a valid save (state 2): the leader's name (message 679 plus the unit), the level, the play time up to 999:59:59, the money with message 92, the two lines of place text, the clear mark (message 642) and the thumbnail with `saveScreenDrawIcon`, or a column of glyphs while the thumbnail is not ready,
- for states 1, 3 and 4: messages `mode + 618`, `mode + 620` and 622 for an empty file, a file without room and a damaged file.

`saveScreenDrawIcon(x, y, picture, alpha)` sends the 0xE000 bytes of a decoded thumbnail to GS memory at block 0x3800 (0xE00 quadwords), draws a dark frame and then a sprite of 128 x 112 pixels textured with it. The texture register value 0x264023800 gives a 32-bit texture at block 0x3800, 128 pixels wide.

### The new game configuration

Mode 2 is opened by the New game entry of the title screen. It does two things before the game starts: it looks for Episode II clear data, and it lets the player set the options. The flow is:

1. `saveConfirmMenu` shows message 825 and asks the question of message 824. Because `saveScreenSession` has just cleared `gEpisodeTwoBonusFlag`, the question always comes first. A yes goes to the card menu, a no goes straight to the options.
2. `savePortMenuUpdate` shows messages 0x33A and 0x33B with the card menu. Choosing a slot with a READY or UNFORMATTED card opens the search. Backing out returns to the question.
3. `saveSlotListUpdate` shows message 0x291 and sends CHECK_OLD (command 8) with the callback `saveCardRequestCallback`. On an unformatted card it skips the search. The callback sets `clearDataFound` when an Episode II save reports clear data, `uiState` 1 when the search ends (code -2) and `uiState` 2 on an error (code -3).
4. When the search has ended and clear data was found, `saveBonusNoticeMenu` shows message 0x342, sets `gEpisodeTwoBonusFlag` to 1 and draws the notice of messages 829 and 830 with `saveBonusNoticeDraw`. CIRCLE or CROSS goes on to the options. Without clear data the screen shows message 0x33C and returns to the card menu. An error shows message 0x28C.
5. `saveFileMenuUpdate` is the options list described in [Option entries](#option-entries). Its help line is message 0x1A4 plus the entry, and its key guide shows messages 0x2B and 0x1E. CIRCLE on entry 4 opens the screen adjustment with a 0x2800-byte buffer.
6. CROSS asks the question of message 0x33F with message 0x340 above it. A yes runs `saveScreenConfirmNewGame`, which clears the story progress word of the image and ends the screen with display state 2. The title screen then starts the new game.

Mode 3 runs the same flow but ends after step 1 or step 4 instead of opening the options. Nothing in the game uses mode 3. `saveChoiceBoxDraw` draws the question box with the messages from 820 on, up to the first empty one and at most four lines.

```mermaid
stateDiagram-v2
    [*] --> Question: saveConfirmMenu<br/>message 824
    Question --> CardMenu: yes
    Question --> Options: no
    CardMenu --> Question: back
    CardMenu --> Search: slot READY or<br/>UNFORMATTED
    Search --> Found: Episode II save<br/>with clear byte
    Search --> NotFound: search ended
    Search --> Error: error
    Found --> Options: gEpisodeTwoBonusFlag = 1<br/>messages 0x342, 829, 830
    NotFound --> CardMenu: message 0x33C
    Error --> CardMenu: message 0x28C
    Options --> Confirm: CROSS
    Confirm --> Options: no
    Confirm --> [*]: yes, displayState 2
```

## Thumbnails

Every save carries a picture of the place where it was made. The picture is 128 x 112 pixels, stored as a JPEG file of at most 0x1000 bytes (4,096 bytes) at offset 0x58 of the image. It is made when the save screen opens in mode 0 and shown next to each valid save in the list.

`saveThumbnailEncode(quality, buffer)` makes it in two steps. First it sends `gSaveThumbnailDmaPacket`, a short packet of GS commands, over DMA channel 2. Before sending, it patches two words of the packet with the address of the current draw buffer of the renderer (`sRender.vram.draw_base`) and fixed sizes. The packet makes the GS produce a 128 x 112 copy of the screen at GS block 0x3800. Then it fills a `JpegEncodeRequest` and calls `xglJpegEncode`:

| Offset | Type | Field | Value for the thumbnail |
| --- | --- | --- | --- |
| 0x04 | u8 * | `outputBuffer` | The 0xE000-byte work buffer |
| 0x08 | s32 | `outputSize` | Written by the encoder: the size of the JPEG file |
| 0x0C | s16 | `frameBufferBase` | 0x3800 |
| 0x0E | s16 | `frameBufferWidth` | 8 (in units of 64 pixels, so 512) |
| 0x10 | s16 | `originX`, `originY` | 0, 0 |
| 0x14 | s16 | `width`, `height` | 128, 112 |
| 0x18 | u8 | `luminanceQuality` | The quality, or 10 when the quality is 0 or less |
| 0x19 | u8 | `chrominanceQuality` | The same |
| 0x1A | u8 | `samplingMode` | 0 (no chroma subsampling) |

The save screen tries the qualities 75, 50, 25 and 0 (encoded as 10) in turn and keeps the first result that fits in 0x1000 bytes. The loop has no other exit: every quality of 0 or less is encoded as 10, so a picture that did not fit at quality 10 would keep the loop running. The copy into the save image is always exactly 0x1000 bytes, the picture followed by the zeros of the cleared buffer. The encoder is never called anywhere else.

The list decodes a thumbnail with `saveThumbnailDecode(slot, image)`. It fills a `JpegDecodeControl` with the JPEG at `image + 0x58` as source and the 0xE000-byte slot as destination, with every other field 0, and calls `xglJpegDecode`. The result is 128 x 112 pixels of four bytes (0xE000 bytes), which `saveScreenDrawIcon` uploads to the GS as a texture.

## The JPEG codec

`src/main/xgl_jpeg.c` is a small baseline JPEG codec of the `xgl` library. It handles the usual 8 x 8 blocks with Huffman coding, one luminance and one chrominance quantization table, and three sampling modes. Its decoder serves every JPEG picture of the game, and its encoder serves only the save thumbnail.

All work data of the codec lives in the scratchpad of the EE, the 16 KB of fast memory at 0x70000000. The pointer `sw` points there, to a `JpegWork` record, and the decoded pixels of one block group (an MCU) are staged at 0x70003000. The main fields of `JpegWork` are:

| Offset | Field | Contents |
| --- | --- | --- |
| 0x00D0 | `luminanceQuantization` | 64 floats: the luminance quantizers for decoding, or their reciprocals for encoding |
| 0x01D0 | `chrominanceQuantization` | 64 floats: the same for chrominance |
| 0x02D0 | `quantizerValues` | Two tables of 64 bytes, the integer quantizers the encoder writes into the file |
| 0x0364 | `imageWidth`, `imageHeight` | Size of the image being decoded |
| 0x0368 | `maximumX`, `maximumY` | Last pixel to keep, 0x7FFF for no limit |
| 0x0370 | `luminanceDcCodes` | Huffman table of the luminance DC values |
| 0x03F0 | `chrominanceDcCodes` | Huffman table of the chrominance DC values |
| 0x0470 | `luminanceAcCodes` | Huffman table of the luminance AC values |
| 0x0C70 | `chrominanceAcCodes` | Huffman table of the chrominance AC values |
| | `idctBlock`, `idctStage` | Intermediate rows of the transforms |
| 0x1590 | `dcPredictors` | Last DC value of each component |
| 0x15A0 | `decodedYuvPixels` | Per-pixel Y, Cb and Cr of one MCU (or the quantized blocks while encoding) |
| 0x25A0 | `decodedMcuPlanes` | The 8 x 8 blocks of one MCU as floats |
| | `restartInterval` | MCUs between restart markers, and a countdown |
| 0x2BA8 | `colorScaleMode` | Scale mode of the request |
| 0x2BAC | scales | Luminance, two chrominance, red, green and blue scale factors |

The decoder stores the six scale factors from the request but the colour conversion never reads them. The percentages of a request therefore have no effect.

### Tables

The codec uses five constant tables. `ZigZag` maps the position of a coefficient in the file order to its place in the 8 x 8 block. `dctCosineTable` holds the 8 x 8 cosine basis of the forward transform. `LQTableOrg_1` and `CQTableOrg_2` are the base luminance and chrominance quantization tables. The quality scaling leaves them unchanged at quality 50. Their 64 values are, in row order, exactly the example luminance and chrominance tables K.1 and K.2 of Annex K of the JPEG specification (16, 11, 10, 16 ... and 17, 18, 24, 47, then 99 to the end). `headerALL` is a complete JPEG header of 624 bytes (0x26F are copied) with start of image, JFIF information, two quantization tables, the frame header, the four standard Huffman tables and the scan header. The encoder copies it and patches the fields that change.

`ZigZag` and `dctCosineTable` follow the save image in memory, at 0x004C67F0 and 0x004C6830.

### Encoding

`xglJpegEncode(request)` encodes a rectangle of GS memory:

1. `RebuildQuantizeTable` scales the base tables by the quality, in the way of the Independent JPEG Group: a quality below 1 becomes 1 and above 100 becomes 100. Below 50 the scale is `5000 / quality`, otherwise `200 - 2 x quality`. Each quantizer becomes `(standard x scale + 50) / 100`, clamped to 1 to 255, and its reciprocal is kept for the quantization.
2. `ExtractHuffmanTableSub` builds the encoding tables (code and length per symbol) from the four Huffman tables of `headerALL`, at offsets 0xB6, 0xD7, 0x18E and 0x1AF of the header.
3. The header is copied to the output. The two density words at offset 14 are set to `0xAF00 / height` and `0xFA00 / width`. The two quantization tables at offsets 25 and 94 receive the new quantizers in zigzag order. The frame header at offset 163 receives the height and the width, and its sampling byte becomes 0x11, 0x21 or 0x22 for sampling modes 0, 1 and 2.
4. For every MCU (8 x 8, 16 x 8 or 16 x 16 pixels), `sceGsSetDefStoreImage` and `sceGsExecStoreImage` read the pixels back from GS memory as 24-bit colour into the staging buffer.
5. Each pixel is converted to YCbCr: Y = 0.299 R + 0.587 G + 0.114 B, Cb = -0.16874 R - 0.33126 G + 0.5 B, Cr = 0.5 R - 0.41869 G - 0.08131 B.
6. `ConvertYUV2MCU` sorts the pixels into blocks, averaging the chrominance in the subsampled modes, and subtracts 128 from the luminance.
7. `FFDCT` transforms each block with two passes of the cosine table, rows then columns, scaled by 1/8.
8. `Quantize` multiplies each coefficient by its reciprocal quantizer and rounds halves away from zero.
9. `HuffmanEncode` writes the DC difference (`EncodeDc`) and the AC values (`EncodeAc`) with runs of zeros, the code 0xF0 for 16 zeros and an end-of-block code. `PutBits` packs the bits into bytes and writes a 0x00 after every 0xFF byte, as JPEG requires.
10. The last bits are flushed and the end-of-image marker FF D9 is written. `outputSize` receives the size.

```mermaid
flowchart TD
    A["xglJpegEncode(request)"] --> B["RebuildQuantizeTable<br/>quality to quantizers"]
    B --> C["ExtractHuffmanTableSub<br/>from headerALL"]
    C --> D["copy and patch header<br/>density, DQT, SOF"]
    D --> E{"next MCU?"}
    E -->|"yes"| F["sceGsExecStoreImage<br/>24-bit pixels"]
    F --> G["RGB to YCbCr"]
    G --> H["ConvertYUV2MCU<br/>blocks, Y - 128"]
    H --> I["FFDCT per block"]
    I --> J["Quantize"]
    J --> K["HuffmanEncode<br/>PutBits"]
    K --> E
    E -->|"no"| L["flush, FF D9<br/>outputSize"]
```

### Decoding

`xglJpegDecode(control)` decodes one JPEG file. Its request is a `JpegDecodeControl` of 0x20 bytes:

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | u8 * | `jpegBytes` | The JPEG file |
| 0x04 | u8 * | `decodedBuffer` | Destination in memory, or 0 to write to GS memory |
| 0x08 | s32 | `consumedSize` | Written back: bytes read up to the end marker |
| 0x0C | s16 | `frameBufferBase` | GS destination block, when `decodedBuffer` is 0 |
| 0x0E | s16 | `frameBufferWidth` | GS buffer width, in units of 64 pixels |
| 0x10 | u16 | `originX`, `originY` | GS position of the picture |
| 0x14 | s16[2] | `imageLimits` | Width and height to keep, 0 for all. Written back with the size of the image |
| 0x18 | u8 | `luminancePercent`, `chrominancePercent` | Scale percentages of mode 1 |
| 0x1A | u8 | `scaleMode` | 1 for YCbCr percentages, 2 for RGB percentages |
| 0x1B | u8 | `pixelFormat` | Bit 0: write 16-bit pixels |
| 0x1C | u8 | `redPercent`, `greenPercent`, `bluePercent` | Scale percentages of mode 2 |

The decoder walks the markers of the file. Each marker is found by skipping to the next 0xFF byte. D8 (start of image) needs no work, DD (restart interval), DB (quantization tables), C0 (baseline frame), C4 (Huffman tables) and DA (start of scan) are read by their own functions, D0 (the first restart marker) and D9 (end of image) end the walk, and every other marker is skipped by its length. At the end the size of the image and the number of bytes read are written back into the request.

| Marker | Function | Work |
| --- | --- | --- |
| FF DD | `DefineRestartInterval` | Stores the number of MCUs between restart markers |
| FF DB | `DefineQuantizeTable` | Stores each table as 64 floats in file order. Table 0 is the luminance table, any other number the chrominance table |
| FF C0 | `StartOfFrame` | Reads the height and width, and the sampling factors of the first component: 0x11 gives mode 0, 0x21 mode 1, anything else mode 2 |
| FF C4 | `DefineHuffmanTable` | Builds a decode table of (code, symbol) pairs, with a pair of symbol 0xFE after each code length and 0xFF at the end |
| FF DA | `StartOfScan` | Decodes the image |

`decode_sub` reads a Huffman symbol bit by bit. After each bit it compares the code read so far with the entries of the current code length, and moves on to the next length at each 0xFE pair. `HuffmanDecode` decodes one block: the DC difference is added to the predictor of the component, and each AC symbol inserts one zero per 0x10 of its value (its run length) before the value itself. Every value is multiplied by its quantizer and stored at its `ZigZag` place.

`StartOfScan` first loads constants into the vector unit VU0. Its I register gets 0.125. Vector registers 1 to 8 receive the rows of the inverse cosine basis and registers 11 to 18 the same rows times 0.125, registers 27 and 28 hold the factors of the final butterfly, and registers 21 to 26 hold the colour matrix and the clamp limits. Then it decodes the scan MCU by MCU:

1. When a restart interval is set and its countdown reaches 0, skip the two bytes of the restart marker, empty the bit reader and clear the DC predictors.
2. Decode the luminance blocks (one, two or four) and then one Cb and one Cr block.
3. When the MCU lies outside the limits of the request, drop it. Otherwise continue.
4. `FFIDCT` transforms each block. For each of the eight columns, the coefficients are sorted into even and odd order and multiplied with the basis rows. Two multiply-add chains give the even and odd halves, and a butterfly gives the eight outputs as sums and differences of the two halves. The second pass does the same over the rows with the scaled basis, which includes the factor 1/8.
5. `ConvertMCU2YUV` gathers the blocks into Y, Cb and Cr per pixel, repeating the chrominance of subsampled modes.
6. `ConvertYUV2RGB` converts each pixel on VU0 with R = Y + 1.402 Cr, G = Y - 0.34414 Cb - 0.71414 Cr, B = Y + 1.772 Cb, adds 128, converts to integers, clamps each channel to 0 to 255 with the parallel minimum and maximum instructions and packs the result into one 32-bit pixel with alpha 0.
7. Store the MCU:
   - With no destination buffer, upload the 32-bit MCU to GS memory at `originX + x`, `originY + y` with `sceGsSetDefLoadImage` and `sceGsExecLoadImage`.
   - With bit 0 of `pixelFormat`, write 16-bit pixels: `(R >> 3) + ((G >> 3) << 5) + ((B >> 3) << 10)`.
   - Otherwise copy the rows into the 32-bit destination, cut at the right edge of the image.

When the scan ends, `StartOfScan` looks for the next marker that is not a stuffed 0xFF 0x00 pair and returns its address, so the marker walk goes on from there.

```mermaid
flowchart TD
    A["xglJpegDecode(control)"] --> B["limits, scale mode"]
    B --> C{"next marker"}
    C -->|"D8"| C
    C -->|"DD"| D1["DefineRestartInterval"] --> C
    C -->|"DB"| D2["DefineQuantizeTable"] --> C
    C -->|"C0"| D3["StartOfFrame"] --> C
    C -->|"C4"| D4["DefineHuffmanTable"] --> C
    C -->|"other"| D5["skip by length"] --> C
    C -->|"DA"| S["StartOfScan<br/>load VU0 constants"]
    S --> M{"next MCU"}
    M -->|"yes"| H["HuffmanDecode<br/>Y blocks, Cb, Cr"]
    H --> W{"inside limits?"}
    W -->|"no"| M
    W -->|"yes"| I["FFIDCT on VU0"]
    I --> Y["ConvertMCU2YUV"]
    Y --> R["ConvertYUV2RGB on VU0"]
    R --> O["GS upload, 16-bit<br/>or 32-bit rows"]
    O --> M
    M -->|"no"| C
    C -->|"D0 or D9"| E["write size and<br/>consumedSize"]
```

### Users of the decoder

`xglJpegDecode` is called by the save screen (thumbnails), the movie code of `src/main/game_movie.c` (the intermission and synopsis pictures), the narration events of `src/main/NarrEv.c`, `xglDirectQueueRecords`, the Database viewer `src/main/dataMode.c`, `src/main/menuPad.c`, the stream player `src/main/sceneList.c` and `src/main/jpegLoad.c`. The picture files themselves are described on the [movies, images and icons page](../formats/movies-images-and-icons.md).

## The JPEG loader

`src/main/jpegLoad.c` wraps a disc read and a decode for pictures whose size is known in advance. Its size is kept in `gJpegImageSizeStorage`, 212 x 144 by default.

| Function | Work |
| --- | --- |
| `jpegBuffersAlloc` | Takes two buffers from the memory pool: a buffer for the compressed file of `width x height` bytes, rounded up to 0x800, and a buffer for the decoded picture of `width x height x 4` bytes, rounded up the same way |
| `jpegBuffersFree` | Frees both buffers |
| `jpegLoadSync(name)` | Clears both buffers, reads the file on channel 0, waits and decodes it into the second buffer |
| `jpegLoadAsync(name)` | Starts the read with the callback `jpegDecodeOnce` |
| `jpegDecodeOnce` | Read callback: when one read is left queued on channel 0, decodes the file and sets the stage to 2 |
| `jpegDecodeIsDone` | Returns the decode stage |
| `jpegDrawDecoded` | Queues the decoded picture for drawing with `xglDirectQueueLoadImage(buffer, 0xD3, 0x86)` |
| `jpegDrawDecodedAtImageSize` | Uses the stored size. No caller |

`jpegBuffersAlloc` is called by `src/main/databaseScreen.c`, which also frees the buffers, and `jpegLoadAsync` by the picture panel of the Database in `src/main/dbEntryViewer.c`. `jpegLoadSync` has no caller. `jpegDecodeIsDone` reads `gJpegDecodeStage[0]`, which is the same byte as the stage that `jpegDecodeOnce` writes, because the stage directly follows the eight bytes of the size storage. The name `jpegDrawDecoded` describes nothing of what the function does: it draws the picture. The Database panel is described on the [Database viewer page](../game/database-viewer.md).

The file also defines `gDatabaseEntryFlags`, the 512 Database entry flags that the save image keeps at offset 0x157C, see [Database and Segment File bytes](#database-and-segment-file-bytes).

## Party resources and voice streams

`src/main/gameLoopRuntime.c` holds, besides the story tables, the code that loads the files the current party needs. It runs when the party changes: the party natives of `src/main/partyNatives.c` call `partyResourcesUpdate` after they add, remove or reorder members, and the main menu, the shop screen of `src/main/shopScreen.c` and the scene code of `src/main/gameScene.c` call it as well. The subject is described from the party side on the [party and growth page](../game/party-and-growth.md) and from the sound side on the [audio page](audio.md).

### Tagged pool blocks

The party files are kept in blocks of the memory pool that carry a tag (see [Memory](memory.md) for the pool). `poolBlockLoadKey(tag, key)` asks for the file with `key` in the block with `tag`. When the block already holds that key, nothing happens. Otherwise it starts a load of the file with `xcLoadFile` (flags 3) into the tagged block. The function returns 0 on failure.

| Tag | Contents |
| --- | --- |
| 0xCF010100 + slot | Main resource file of the party member in roster slot 0 to 2 (the `key` of its entry) |
| 0xCF010200 + slot x 0x10 | First selectable part of the member, when its slot record names one |
| 0xCF010201 + slot x 0x10 | Second selectable part of the member, when its slot record names one |
| 0xCF020000 + slot | Second resource file of the member (`secondRecordKey`) |
| 0xCF010300 | Payload of the party leader (`fieldMotionPackKey`), which holds sound data |
| 0xCF801000 | A data block with the key 0x020B0001 |

The keys come from the entries of `gCharacterResourceTable` in `src/main/characterResourceTable.c`, which `characterResourceGet(id)` returns. For the low entries, the key is replaced by the corresponding kisekae value of the save, which lets a script change the files of a character. The selectable parts are values of the kisekae table as well (`weaponModelKeyAt`). When a part is not named, its block is cleared with `poolBlockTagWordSet`.

The block of tag 0xCF801000 holds `mdl\pac\items.chp` (key 0x020B0001, see [Files and resources](files-and-resources.md)), the pack of 24 item models. Each model is a small container with `pxy`, `txy`, `xhr` and `epf` sections, and the first one starts at 0x80 of the file. The block is reached through `residentFileRequest`, which requests the key, and `residentFilePartGet(index)`, which returns the address of section `index` (below 0x19) of the loaded file: the block base plus 0x80 plus the offset stored in word `index` of the block, or base plus 0x80 for index 0. `src/main/pickupCreate.c` reads a table of this file, and `src/main/trap.c` and `src/main/playerSpawner.c` take its section 0x16.
### The party update

`battleRosterCacheRefresh` copies up to three entry numbers of the current roster into the game loop block (`rosterIds`, `rosterCount`), and the number of the entry under the roster cursor (`cursorEntryId`) with its slot (`rosterSlot`). The cursor entry is the leader, the character the player controls.

`partyResourcesRequest` requests the files of every cached member and of the leader through the tags of the table. It counts the failures and returns 1 only when all requests went through.

`partyResourcesUpdate` runs the whole update:

1. Refresh the cache. When the leader or its slot changed, release the effect records of the old leader payload (`srsReleaseEffectRecordsByResource`).
2. Request the files with `partyResourcesRequest` and wait for the reads with `xglCdWaitQueueDrain(0, 0, 0)`.
3. Update the scale object of the game loop block. When its flag 0x100 changed, scale every display model of kind 0x50 by the ratio between the old and the new factor, 5 when the flag is set and 1 when it is clear.
4. Load the voice streams with `gameLoopLoadStreams` and install them with `streamInstallPoll(0)`.
5. Report the pool blocks with `poolBlockWalkReport`.

`gameLoopRebuildQueue` is a helper of the same block: it walks the committed lookup lists of the state block and appends the entry number of every non-zero first key found in the entry table to the queue of the game loop block.

```mermaid
flowchart TD
    A["party native, menu,<br/>shop or scene code"] --> B["partyResourcesUpdate"]
    B --> C["battleRosterCacheRefresh<br/>up to 3 members, leader"]
    C --> D{"leader changed?"}
    D -->|"yes"| E["release effects of<br/>old leader payload"]
    D -->|"no"| F
    E --> F["partyResourcesRequest<br/>tags 0xCF01xxxx, 0xCF02xxxx"]
    F --> G["wait for reads"]
    G --> H["scale object flag 0x100<br/>kind 0x50 models x5 or x1"]
    H --> I["gameLoopLoadStreams"]
    I --> J["streamInstallPoll(0)"]
    J --> K["poolBlockWalkReport"]
```

### Voice streams

The sound data of a place and of the leader are loaded as streams into memory of the IOP, the input and output processor that runs the sound driver. `gameLoopResetRpcState`, called by the full reset of the game loop, notifies the IOP and asks it for two buffer addresses with `ioRpcQueryValue(0x40800)` and `ioRpcQueryValue(0x1E800)`. The two arguments are the sizes of the two buffers. Every file that goes into them fits: the largest area bank, `snd\dat\MOR.dap`, has 254,016 bytes, below 0x40800 (264,192), and the largest footstep bank, `snd\dat\fs_cha_MIK.dap`, has 110,656 bytes, below 0x1E800 (125,952). It clears the two stream sizes.

`gameLoopLoadStreams` (called by `partyResourcesUpdate` and by the scene start of `src/main/gameScene.c`) loads two files:

1. The first stream name is the second effect record of the committed lists of the state block, that is, the three-letter area code given by the current place. The file is `snd\dat\<area>.dap`, the sound bank of the area (path type 0x05010000). When the name is empty, the stored name is cleared. When it differs from the last one, the path is built at 0x980800 (type 0x5010000) and the file is read on the stream channel to 0x990000. Its size is stored, and `ioRpcPostRecord` sends the data to the first IOP buffer. When the name is the same as before, loop flag `LOOP_FLAG_STREAM_LOADED` is set instead.
2. When there is a first stream, a companion name is formatted at 0x980C00 from `gFootstepNameFormatTable` (`fs_%s_%s`) with the three-letter code of the leader and the stream name. When that name differs from the last one, the file is read to 0xA50000 and sent to the second IOP buffer.

The leader code comes from `characterCodeGet(id)`, which returns entry `id` of `gCharacterCodes` or 0 for numbers of 0x12 and above. The strings are defined in `src/main/messageRuntime.c`.

| Id | Code | Id | Code |
| --- | --- | --- | --- |
| 0 | none | 9 | `can` |
| 1 | `shi` | 10 | `all` |
| 2 | `jin` | 11, 12 | none |
| 3 | `mom` | 13 | `ash` |
| 4 | `zig` | 14 | `zeb` |
| 5 | `kos` | 15 | `din` |
| 6 | `cha` | 16 | `reu` |
| 7 | `jrr` | 17 | none |
| 8 | `miy` | | |

The companion file `snd\dat\fs_<leader>_<area>.dap` therefore exists per leader and per area, and the disc holds 139 of them. It is the footstep bank of the leader: `streamInstallPoll` below fetches it back and installs it with `soundBankTagsSet`, which puts it at bank slot 7, the footstep list, and spreads its ground groups over slots 8 to 13 (see [Audio: Footsteps and area reverb](audio.md#11-footsteps-and-area-reverb)). The source calls its name format `gFootstepNameFormatTable` and its name buffer `STREAM_FOOTSTEP_NAME`. When an E.S. (ids 13 to 16) leads, the codes of the E.S. are used in the same way.

`streamInstallPoll(reload)` installs what was loaded. When a first stream is present and the companion has a size, it fetches the companion back from the IOP to 0xA50000, registers its sound tags with `soundBankTagsSet` and waits while `seBankBusy(7)` reports work. With `reload` set it also calls `gameLoopLoadSoundStream`. Then it registers the sound tags of the leader payload (tag 0xCF010300) when that payload has content, and waits while `seBankBusy(0xE)` reports work.

`gameLoopLoadFirstStream(force)` fetches the first stream back from the IOP to 0x990000 and installs it as sound bank 0x110 with `seBankInstall`, unless no stream is loaded or, without `force`, the stream did not change. `gameLoopLoadSoundStream` reads the file named by the third effect record of the committed lists into 0x9D8000 on the stream channel, waits on channel 2 and installs it as sound bank 0x110 as well.

```mermaid
sequenceDiagram
    participant G as gameLoopLoadStreams
    participant D as disc
    participant I as IOP buffers
    participant P as streamInstallPoll
    participant S as sound driver
    G->>D: place stream to 0x990000
    G->>I: ioRpcPostRecord (first buffer)
    G->>D: fs_leader_place to 0xA50000
    G->>I: ioRpcPostRecord (second buffer)
    P->>I: ioRpcFetchBlock companion
    P->>S: soundBankTagsSet, wait seBankBusy(7)
    P->>S: leader payload tags, wait seBankBusy(0xE)
    Note over G,S: gameLoopLoadFirstStream
    G->>I: ioRpcFetchBlock first stream
    G->>S: seBankInstall(0x110)
```
