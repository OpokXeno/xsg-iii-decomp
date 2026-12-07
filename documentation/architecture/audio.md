# Audio

Xenosaga Episode III makes its sound with two engines that run side by side. Short sounds come from sound banks: menu clicks, footsteps, the hum of a machine room, the cues of events and battles. The SNDF sound driver plays them. It is an IOP module (`SNDFI.IRX`) with a client library on the EE. Music, spoken lines and the long sound tracks of events stream from the disc as CRI ADX files. Four ADX players do that work, and the game calls them sound slots. Sony's sound library (`libsd` and `sdrdrv`) sits under both engines and gives the game direct access to the mixer of the sound processor.

The game code on the EE side is small next to these libraries. It loads banks and tells the driver which sound numbers they hold. It starts a sound by its number on one of 63 voice channels and follows the channel until the sound ends. It moves volumes in steps once per frame, and it queues music changes so that one track fades out before the next one starts. A list of 64 cue records adds what the field needs on top of this: sounds that get quieter with distance, sounds bound to a line, an ambient loop for each area of a map and fades started by scripts. Footsteps pick their sound from the ground under the foot, and each area of a map also chooses how much reverb the mix gets.

This page follows that code from the start of the console to the last frame of a scene. The interface of the libraries themselves is on [Runtime libraries](runtime-libraries.md). The layout of the bank and ADX files on the disc is on [Sound files](../formats/sound.md).

[← Back to the overview](../README.md)

## Contents

1. [Files](#1-files)
2. [The layers](#2-the-layers)
3. [Start-up](#3-start-up)
4. [The sound record block](#4-the-sound-record-block)
5. [The SNDF client](#5-the-sndf-client)
6. [Sound numbers and bank slots](#6-sound-numbers-and-bank-slots)
7. [Sound layout modes](#7-sound-layout-modes)
8. [Bank files and their installation](#8-bank-files-and-their-installation)
9. [Playing a sound](#9-playing-a-sound)
10. [Field banks and the scene resource list](#10-field-banks-and-the-scene-resource-list)
11. [Footsteps and area reverb](#11-footsteps-and-area-reverb)
12. [The cue list](#12-the-cue-list)
13. [Music](#13-music)
14. [ADX sound slots](#14-adx-sound-slots)
15. [Volume ramps, the volume curve and the effect return level](#15-volume-ramps-the-volume-curve-and-the-effect-return-level)
16. [Sound in one frame](#16-sound-in-one-frame)
17. [Pause, menus and scene changes](#17-pause-menus-and-scene-changes)
18. [The sound natives of scripts](#18-the-sound-natives-of-scripts)
19. [Events, movies and narrated scenes](#19-events-movies-and-narrated-scenes)
20. [Battle sound](#20-battle-sound)
21. [The minigame and the title](#21-the-minigame-and-the-title)
22. [Save points and other terminals](#22-save-points-and-other-terminals)
23. [The other natives of databaseNatives.c](#23-the-other-natives-of-databasenativesc)
24. [Common sound numbers](#24-common-sound-numbers)
25. [Quirks in the code](#25-quirks-in-the-code)

## 1. Files

The sound code of the EE is spread over nine files of the main executable, with callers in almost every part of the game. The table lists the nine files first, then the headers, then the files that use sound most and that this page explains where they touch it.

| File | Contents |
| --- | --- |
| `src/main/sound_driver.c` | The core: the sound record block `gSoundRecordBlock`, the start-up `soundDriverSetup`, sound numbers and their assignment, bank installation, starting and stopping sounds on voice channels, the four ADX sound slots, the per-frame step `soundApplySettings`, the sound layout modes and the effect return level. It also holds the tables `soundBankSlotBounds`, `soundBankGroups`, `soundCueGroupTable` and `soundLayoutMemoryPairs` |
| `src/main/se_volume.c` | The volume ramp (`seVolumeRampSet`, `seVolumeRampStep`) and the volume curve `seVolumeCurve` that turns a level from 0 to 127 into a CRI output volume |
| `src/main/soundCommand.c` | The music queue: a ring of 32 commands for ADX slot 0, run once per frame by `musicQueueUpdate`, and the calls `musicQueuePlay`, `musicQueueFadeStop`, `musicQueuePause` and `musicQueueResume` |
| `src/main/soundCue.c` | The cue list `gSoundCueStorage`: the listener, 64 cue records (tracked sounds, fades, point and line sources, area ambience, ADX slot records), the per-frame `soundCueUpdate`, the snapshot taken around scene changes, the footstep command `footstepCommand` and the footstep tag tables |
| `src/main/sbSoundNatives.c` | The 16 sound natives of the script module `sound` (`se`, `seFade`, `sePos`, `adxLoad`, `roboFoot` and the others) and their table `gSbSoundNativeTable` |
| `src/main/databaseNatives.c` | Mostly not sound: the end callback of the font selection, a flag clear of the game loop, the movie native and four small table natives. One native calls a sound function |
| `src/main/sceneResourceList.c` | The parser of the scene resource list `cf\NNNN.t`, whose `mapse` lines name the sound banks of a place, and the preload of the listed resources |
| `src/main/xenoActorAdxSound.c` | Starting the ADX track of a real-time event on slot 1 and silencing it again |
| `src/main/terminalObject.c` | The update of the save point and of three other terminal objects of the field: the entry sound, the spinning effect and the screen behind a button press |
| `include/main/sound_driver.h` | `SoundRecordBlock`, `SoundSlot`, `SoundChannelState` and the constants of the cue table |
| `include/main/se_volume.h` | `VolumeRamp` |
| `include/main/soundCommand.h` | The prototypes of the music queue |
| `include/main/soundCue.h` | The prototypes of `footstepCommand` and `soundBankTagsSet` |
| `include/main/sceneResourceList.h` | `SceneResourceList`, the parsed resource list |
| `src/main/control_entry.c` | `InitializeSystem`, which loads the IOP modules and starts the sound system |
| `src/main/xgl_render.c` | `xglRenderFrame`, which calls `soundApplySettings` every frame |
| `src/main/gameLoop.c`, `src/main/gameScene.c`, `src/main/gameLoopRuntime.c` | The field loop, scene changes and the loading of the field banks |
| `src/main/xgl_jpeg.c` | Holds the data words `imm1_4` (the pair lists of the layout modes) and `gXglJpegSdataParamWord` (the four reverb presets) |
| `src/main/playerController.c`, `src/main/sc_get.c` | The callers of the footstep command |
| `src/main/XenoActorEvent.c`, `src/main/EventViewer.c`, `src/main/NarrEv.c`, `src/main/messageRuntime.c`, `src/main/game_movie.c` | Events, movies and narrated scenes |
| `src/ov02/battle_sound_slots.c`, `src/ov02/battleSoundNatives.c`, `src/ov02/sound_effect.c`, `src/ov02/kaogura.c` | Battle sound in overlay 2 |
| `src/ov04/minigame_main.c`, `src/ov04/voice.c`, `src/ov04/text_util.c` | Sound of the minigame in overlay 4 |
| `src/ov01/title.c` | The title music and its cursor sounds |

## 2. The layers

Four layers take part when the game makes a sound. The game code at the top owns the tables this page describes. Under it the code calls three libraries linked into the main executable: the EE client of SNDF, the EE side of CRI ADX and Sony's remote calls into `libsd`. Each of the three talks to its own module on the IOP, and the IOP modules drive the sound processor (SPU2).

The SNDF client sits at `0x17CE40` to `0x181950` in the main executable. That zone holds 84 functions and 19,216 bytes. The game calls 22 of them, and those 22 carry the names used on this page (`soundIopDriverSetup`, `soundChannelStartVoice`, `seBankLoadFile` and so on). The IOP side is `SNDFI.IRX`, whose strings name it "SNDF Driver Ver 2.27k (Jan 31 2006)" and mention an "EE Work Size", an "IOP Work Size" and a base sample rate `BASE_SFREQ`. SNDF plays every sound effect of the game. The voices it starts come from banks the game has handed to it, and a sound is chosen by bank, program, key and index. The game never builds those four numbers by hand. It assigns them to sound numbers when a bank is installed and later starts sounds by number.

The CRI ADX library fills most of the range `0x120250` to `0x17CE40` together with the other CRI code (Sofdec and the CRI file system). The game reaches it through thin wrappers in `src/main/sound_driver.c`. Many of the CRI functions carry game-style names such as `soundVoiceCreate` or `soundVoicePause`, but by their shape and position they are the ADXT player calls (`ADXT_Create`, `ADXT_Pause` and so on). An ADXT player is called a sound slot on this page, because that is how the game numbers them (slots 0 to 3).

The third library is Sony's remote interface to `libsd`. The game calls two functions of the SDK zone: `soundIopDriverStart` at `0x3031D0` and `soundIopParam` at `0x303328`. By their shape they are `sceSdRemoteInit` and `sceSdRemote`. The first argument of every `soundIopParam` call is 1, and the second selects the operation: `0x8000` initialises the library, `0x8010` sets a parameter and `0x8020` reads one back. The game uses them for the mixer settings and for the effect return level of [section 15](#15-volume-ramps-the-volume-curve-and-the-effect-return-level).

The diagram shows the layers and the main calls between them.

```mermaid
flowchart TD
    subgraph EE["EE, main executable"]
        G["Game code<br/>sound_driver.c, soundCue.c,<br/>soundCommand.c, se_volume.c"]
        S["SNDF client<br/>0x17CE40 to 0x181950"]
        C["CRI ADX<br/>ADXT players, ADXM server"]
        R["libsd remote calls<br/>soundIopParam"]
    end
    subgraph IOP["IOP modules"]
        SI["SNDFI.IRX"]
        CI["CRI_ADXI.IRX"]
        SD["SDRDRV.IRX + LIBSD.IRX"]
    end
    SPU["SPU2 sound processor"]
    G -->|"banks, voices,<br/>commands"| S
    G -->|"open, start, pause,<br/>volume of 4 slots"| C
    G -->|"mixer and effect<br/>return volume"| R
    S --> SI
    C --> CI
    R --> SD
    SI --> SPU
    CI --> SPU
    SD --> SPU
```

The code at the top also keeps three queues of its own. The voice channel table follows what SNDF plays, the cue list moves volumes and pans of field sounds, and the music ring orders the commands for slot 0. None of them waits on the IOP. A request is written to a table, and `soundApplySettings`, `soundCueUpdate` and `musicQueueUpdate` carry it out on the next frame.

## 3. Start-up

The sound system starts in `InitializeSystem` in `src/main/control_entry.c`, as part of the loading of the IOP modules. The order matters, because SNDF and CRI both use `libsd` and must find it ready.

1. The IOP is rebooted with `cdrom0:\IOP\IOPRP300.IMG;1`.
2. The modules `sio2man`, `mcman`, `mcserv`, `padman`, `libsd` and `sdrdrv` are loaded in that order.
3. `soundIopDriverStart()` starts the remote interface to `libsd`, and `soundIopParam(1, 0x8000, 0)` initialises the library.
4. `cri_adxi` is loaded with the two arguments "sdinit=0" and "spucore=2". The first tells CRI not to initialise `libsd` again. The second is the SPU2 core setting of the CRI module. `xglCdSifLoadModule` passes the arguments as a list of strings that ends with two zero bytes, so both reach the module.
5. `sndfi` is loaded without arguments, then `iopsub`.
6. `xglCdInitial()` starts the file library, and then `soundDriverSetup()` starts the sound code of the game.

The loading of the modules belongs to [Files and resources](files-and-resources.md#iop-modules), which lists the same order. The game work after it is `soundDriverSetup` in `src/main/sound_driver.c`.

1. The layout mode is set to `0xFF`, which means no mode. The next step forces a real mode change.
2. The ADX side starts: `soundAdxps2Setup(0)`, `soundAdxmSetup(0)`, then `sceGsSyncVCallback(soundVSyncCallback)` and `soundAdxtInit()`. The vertical sync callback calls `ADXM_ExecVint(0)`, which serves the ADX players at each vertical blank, and ends the handler with `sync` and `ei`.
3. `soundDriverOutputOff(0)` is called. It is one of two small CRI calls that the battle and the E.S. scenes use as an on and off switch around bank loads. Both forward to the CRI IOP module: `soundDriverOutputOn(n)` sends request 0x10 and `soundDriverOutputOff(n)` request 0x11 for output 0 or 1 and remember the state, so a second call with the same state sends nothing. What the IOP module does with the request is not visible in the EE code.
4. The SNDF driver is set up with `soundIopDriverSetup`. Its parameter block has six words, and only the first and the last are set: a work size of `0x35100` and a work address of `0x1D9000`.
5. `soundDriverStartOutputRate()` starts the SNDF client with a base sampling rate of 48,000 Hz. The client prints "EE Work Size %d, %d" and "IOP Work Size %d, %d", sends the IOP the pitch correction of that rate in cents (1200 × log2(rate / 48000), so 0 here) with request 0x100, clears its tables, sends the rate with request 0x1600 and marks itself started, which `soundDriverDrainEvents` checks every frame. Then the SNDF command `0xA0320000` is sent with the argument `0x7D` (125). What the driver does with that command is not visible in the EE code.
6. `soundLayoutModeSelect(0)` selects layout mode 0, the mode of the field ([section 7](#7-sound-layout-modes)). `soundSetFullVolume` sets the music scale and the three default levels to `0x7F`.
7. The sound number table is cleared. For each number from 1 to 255 the driver call `soundChannelSetEnable(n, 1)` is made as well.
8. The 63 voice channels are cleared, and the four ADX slot records lose their buffers and handles.
9. The driver work pointer of the record block is set to the static array `sSoundDriverWork` (18,265 bytes).
10. Two mixer parameters are written with `soundIopParam(1, 0x8010, ...)`: register `0x800` gets `0xFF0` and register `0x801` gets `0xFCC`. Request 0x8010 of the sound library's IOP remote is the parameter write, and parameter `0x800` is the MMIX register (the mixer switches) of SPU2 core 0, `0x801` the same register of core 1. `0xFF0` turns on bits 4 to 11 of core 0, `0xFCC` bits 2, 3 and 6 to 11 of core 1.

After `InitializeSystem` the boot code of `gameBootAndScreenLoop` calls `seLoadMasterBank()`. It runs after the first studio update and before overlay 1 and the logo pictures, so the first sounds of the menus are already in memory when the title appears. The master bank is described in [section 8](#8-bank-files-and-their-installation).

```mermaid
sequenceDiagram
    participant Init as InitializeSystem
    participant IOP as IOP
    participant Setup as soundDriverSetup
    participant Boot as gameBootAndScreenLoop
    Init->>IOP: reboot with IOPRP300.IMG
    Init->>IOP: load sio2man, mcman, mcserv,<br/>padman, libsd, sdrdrv
    Init->>IOP: soundIopDriverStart,<br/>soundIopParam(1, 0x8000, 0)
    Init->>IOP: load cri_adxi "sdinit=0" "spucore=2"
    Init->>IOP: load sndfi, iopsub
    Init->>Setup: after xglCdInitial
    Setup->>Setup: ADX setup, vsync callback
    Setup->>IOP: soundIopDriverSetup<br/>(0x35100, 0x1D9000)
    Setup->>Setup: mode 0, full volume,<br/>clear tables
    Setup->>IOP: mixer 0x800 = 0xFF0,<br/>0x801 = 0xFCC
    Boot->>IOP: seLoadMasterBank<br/>snd\dat\Master.dap
```

The four ADX slots do not exist yet at this point. Each slot needs a work buffer, and the game gives those only when it knows what the next screen needs ([section 14](#14-adx-sound-slots)). The title screen, the field, a battle and the event viewer all set their own buffers.

## 4. The sound record block

`gSoundRecordBlock` at `0x4C7038` holds the whole state of the sound code that is not in the cue list or the music ring. It is `0x670` bytes long and is declared in `include/main/sound_driver.h`. Several other names point into it, because code outside `sound_driver.c` reaches its parts by address.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x000` | `u8` | `master_volume` | A scale from 0 to 127 applied to the level of ADX slot 0 (the music). `soundSetFullVolume` sets it to 127 and nothing changes it later |
| `0x001` | `u8[3]` | `volumeLevels` | Three default levels, all 127. The third one, at `0x4C703B`, is read as `gSoundSlotDefaultLevel`: the level a slot gets when a caller passes -1. The first two are never read |
| `0x004` | `u8` | `layoutMode` | The current sound layout mode (0 field, 1 battle, 3 minigame, `0xFF` none) |
| `0x005` | `u8[3]` | | Unused |
| `0x008` | `u8 *` | `driver_work` | The driver work area `sSoundDriverWork`. `gSoundDriverWorkPointer` (`0x4C7040`) names the same word |
| `0x00C` | `VolumeRamp` | `effect_return_ramp` | The ramp of the effect return level ([section 15](#15-volume-ramps-the-volume-curve-and-the-effect-return-level)). `seMasterVolumeRamp` (`0x4C7044`) names the same bytes |
| `0x010` | `u32[328]` | `channelAssign` | The sound number table: one word per sound number, `bank << 24 \| kind << 16 \| group << 8 \| index`. Entries `0x100` to `0x147` are a save area ([section 7](#7-sound-layout-modes)) |
| `0x530` | `SoundChannelState[64]` | `channelStates` | The voice channels 1 to 63. Channel 0 is not used |
| `0x630` | `SoundSlot[4]` | `soundSlotRecords` | The four ADX sound slots, 16 bytes each |

The memory picture shows the same block.

```
0x4C7038 +-------------------------------+
         | master_volume, 3 levels       |  +0x000
         | layout mode, 3 unused bytes   |  +0x004
         | driver_work pointer           |  +0x008
         | effect_return_ramp (4 bytes)         |  +0x00C
0x4C7048 +-------------------------------+
         | channelAssign[0x000..0x0FF]   |  sound numbers 0..255
         | channelAssign[0x100..0x117]   |  save area, 24 words
         | channelAssign[0x118..0x147]   |  save area, 48 more words
0x4C7568 +-------------------------------+
         | channelStates[0..63]          |  4 bytes per voice channel
0x4C7668 +-------------------------------+
         | soundSlotRecords[0..3]        |  16 bytes per ADX slot
0x4C76A8 +-------------------------------+
```

A voice channel state (`SoundChannelState`) is one word that the code reads as a word, as a half-word or as four bytes.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0` | `counter` | The sound number playing on the channel, 0 when the channel is free |
| `+1` | `state` | 0 started, 1 playing, 2 stop requested ([section 9](#9-playing-a-sound)) |
| `+2` | `volume` | The volume the sound was started with or last set to |
| `+3` | `pan` | The pan the sound was started with or last set to |

Three more names point into this array. `gSoundVoiceVolume` (`0x4C7568`) is the array itself, used as words by `soundChannelMarkStop`. `gSoundChannelVolumeBytes` (`0x4C756A`) is the volume byte of channel 0, so `gSoundChannelVolumeBytes[n * 4]` is the volume of channel `n`. `gSoundChannelPanBytes` (`0x4C756B`) is the pan byte in the same way. All three are views of `channelStates`.

An ADX sound slot (`SoundSlot`) has four fields.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x0` | `int` | `driver_id` | The handle of the ADXT player, 0 when none exists |
| `0x4` | `u8 *` | `voiceWork.voiceWorkBuffer` | The work buffer of the player. A slot without a buffer is closed |
| `0x8` | `int` | `voiceWork.voiceWorkSize` | The size of that buffer |
| `0xC` | `VolumeRamp` | `ramp` | The volume ramp of the slot. Its byte `set_level` is used as a pause flag |

`gSoundVoices` at `0x4C7668` is the same array seen as words, so `gSoundVoices[4]` is the handle of slot 1. The talking portraits of the battle read it that way ([section 20](#20-battle-sound)).

The file declares one more type that nothing uses. The union `SoundControl` and its extern `soundCtrl` describe an older layout of a sound control block with a song number, three levels and two slots. No code reads it, and its layout does not match `gSoundRecordBlock`.

## 5. The SNDF client

The game calls 22 functions of the SNDF client. They are library code, so the table says what the game uses them for, read from the calls. The names are the ones the source gives them. `korgEvagAllUnitsSoundOff` belongs to SNDF like the others, as Episode III has no KORG driver, so its KORG prefix is misleading.

| Address | Function | How the game uses it |
| --- | --- | --- |
| `0x17CE40` | `soundIopDriverSetup` | Starts the driver with a six-word parameter block (work size `0x35100`, work address `0x1D9000`) |
| `0x17D020` | `soundDriverStartOutputRate` | Called once at setup, without arguments. Starts the client with the base rate 48,000 Hz (see [Start-up](#3-start-up), step 5) |
| `0x17D348` | `soundSongSetPairTable` | Takes a table of 48 keys and 48 values, the pair list of a layout mode ([section 7](#7-sound-layout-modes)) |
| `0x17D5A0` | `soundSlotRegisterBank` | Registers a bank that is in EE memory with a bank slot |
| `0x17D6E8` | `soundSlotRegisterNumberedBank` | The same registration without waiting: it hands the bank to the driver and returns at once. `soundSlotRegisterBank` first checks that the client has started (error -30 otherwise) and then waits, polling the transfer, until `soundBankLoadStatus` leaves the busy state 1. Both refuse a bank whose table size or sample area size is larger than the share of its slot ([section 7](#7-sound-layout-modes)) |
| `0x17DAF0` | `soundChannelClearActive` | Releases a bank slot. `soundBankSlotRelease` calls it |
| `0x17E040` | `soundDriverReadVectorWords` | Takes four consecutive words. Only `soundDriverSetVector` calls it, and nothing calls that |
| `0x17E790` | `soundChannelStartVoice` | Prepares a voice channel with bank slot, kind, group and index |
| `0x17E820` | `soundChannelNoteOn` | Starts the prepared voice |
| `0x17E970` | `soundChannelKeyOff` | Releases the voice of a channel |
| `0x17E9E0` | `soundChannelSetVolume` | Volume of a channel, 0 to 127 |
| `0x17EA50` | `soundChannelSetPan` | Pan of a channel |
| `0x17EAC0` | `soundChannelSetCentre` | Centres the pan of a channel |
| `0x17ECA8` | `soundChannelIsPlaying` | 0 once the voice of a channel has ended |
| `0x17ED00` | `soundChannelSetEnable` | Called with every number from 1 to 255 and the value 1 at setup. It queues a request of kind 9 to the driver with the number and the state 1 (any other value is sent as 2), and returns -10 for the number 0. What the driver does with the state of a number is not visible in the EE code |
| `0x17EDF0` | `soundBankLoadStatus` | The load status of a bank slot, read by `seBankBusy` |
| `0x17F210` | `soundDriverDrainEvents` | Called every frame once the client has started. It copies the status block that the IOP wrote back (one record for each of the 48 bank slots), moves up to 128 queued commands of 20 bytes into the send buffer, and when the last call has finished sends them with one asynchronous `sceSifCallRpc` (function 0x8000). Then it runs the slot callbacks and polls the bank transfers of all 48 slots. Every command of `soundDriverSendCommand` therefore reaches the IOP with the next frame |
| `0x1801C0` | `seBankLoadFile` | Loads a bank file from the disc into a bank slot. Only the unused `seBankLoadNumbered` calls it |
| `0x180838` | `korgEvagAllUnitsSoundOff` | Called only by `sndfDriverReset`, which nothing calls and which passes no arguments. It queues for a bank slot the command word `(0xA0 + n) << 24 \| a << 16 \| b << 8` with `n` from 8 to 15 and `a`, `b` below `0x80` |
| `0x1808E0` | `soundToneStart` | Starts a sound given as a 28-bit id with volume and pan bytes. Only `seVoiceStart` calls it, for ids tagged `0x1xxxxxxx`, and no caller passes such an id |
| `0x180978` | `soundDriverSendCommand` | Sends a command word with a target and one argument |
| `0x180DD8` | `soundDriverSendUploadBlock` | Sent once after the master bank with `0xA4000000` and `0x600` |

The command words of `soundDriverSendCommand` that the game uses are few. Their exact meaning in SNDF is not documented anywhere in the code, so the table gives what the callers show.

| Command | Target | Argument | Sent by | Reading |
| --- | --- | --- | --- | --- |
| `0xA0000100` | 0 | 0 | `soundChannelsReset` | Stops every voice. The game clears its channel table right after |
| `0xA0001100` | bank slot | 0 | `soundBankSlotRelease` | Stops what a bank slot plays before the slot is released |
| `0xA0000500` | 0 | 0 | `soundDriverSetOutputMode(1)` | Sent when the pause menu, a save point screen or a shop opens. Most likely a pause of the SNDF voices |
| `0xA0000600` | 0 | 0 | `soundDriverSetOutputMode(0)` | The matching resume |
| `0xA0000800` | 0 | 0 | `soundDriverSetStreamMode(1)` | Sent with `soundStreamSetMode(0)` of CRI. Most likely stereo output |
| `0xA0000900` | 0 | 0 | `soundDriverSetStreamMode(0)` | Sent with `soundStreamSetMode(1)`. Most likely mono output |
| `0xA0320000` | 0 | `0x7D` | `soundDriverSetup` | Once at setup. Not known |

The stereo and mono reading of `soundDriverSetStreamMode` comes from its callers. The option screen in `src/main/saveScreen.c` toggles the option flag `soundMode` of the option block `gSaveImage` and passes it on. The new game defaults in `src/main/optionsSceneReturn.c` set it to 1, and loading a save in `src/main/mcSaveImage.c` applies the saved value again. A sound option that is stored in the save, toggled on the option screen and passed to both engines at once is the sound output setting.

## 6. Sound numbers and bank slots

The game never starts a bank voice by its bank coordinates. Every playable sound has a sound number from 1 to 255, and the word `channelAssign[number]` of the record block says where it lives.

| Bits | Field | Meaning |
| --- | --- | --- |
| 24 to 31 | bank | The bank slot that holds the sound |
| 16 to 23 | kind | The kind of the bank entry (the low nibble of its flags) |
| 8 to 15 | group | The group byte of the bank entry |
| 0 to 7 | index | The position of the number inside the range of its bank entry |

A word of 0 means the number is not assigned. `soundCueStart` passes the four bytes to SNDF as they are, so the meaning of kind, group and index inside a bank is a matter of the bank format, described on [Sound files](../formats/sound.md).

### Bank slots and their first numbers

SNDF keeps banks in numbered bank slots. Each slot has a fixed first sound number, and the numbers of its entries follow one after the other from there. `soundChannelAssign(id, kind, group, range)` in `src/main/sound_driver.c` does the assignment.

1. For a bank slot below `0x100` it looks up the first number of the slot in a table of boundaries. The row of the table depends on the current layout mode through `soundBankSlotBounds`. The next entry of the row is the end.
2. For an id of `0x100` or more the range is the single number `id & 0xFF`.
3. A nonzero `range` argument replaces the end: the high half is added to the first number and the low half is the count.
4. Every number of the range gets the word `id << 24 | kind << 16 | group << 8 | i`, where `i` counts from 0.

When a bank is installed, every entry of the bank calls this with a range made of its offset and its length, so the next boundary in the table does not limit a bank. Only `soundChannelAssignDefault` passes a range of 0 and fills a slot up to the next boundary, and nothing calls it.

The boundary table has three rows, one for each group of layout modes. The first row, for the field, gives the first numbers of 22 bank slots. The debug sound tester of `src/main/debugMenus.c` names some of them (`gDebugSeBankBaseIds` and the bank name list of the tester), and those names are in the last column.

| Bank slot | First number | Use in the field | Tester name |
| --- | --- | --- | --- |
| 0 | `0x01` (1) | The master bank: menu and system sounds | `SYSTEM` |
| 1 | `0x13` (19) | The second bank of `snd\dat\Master.dap`. The master list holds four banks and is installed at slot 0, so it fills the slots 0 to 3 | |
| 2 | `0x20` (32) | The same | |
| 3 | `0x2B` (43) | The same | |
| 4 | `0x100` | A battle voice bank, kept but silent in the field | |
| 5 | `0x118` | A battle voice bank, kept but silent in the field | |
| 6 | `0x130` | A battle voice bank, kept but silent in the field | |
| 7 | `0x40` (64) | The follow-up step sound of the leader | `FOOT` |
| 8 to 13 | `0x42`, `0x46`, `0x4A`, `0x4E`, `0x52`, `0x56` | Four step sounds for each of six ground groups | |
| 14 | `0x5A` (90) | The bank of the roster cursor payload | `BREAK` |
| 15 | `0x5E` (94) | Second slot of the group of slot 14, filled only by a list | |
| 16 | `0x60` (96) | The sound bank of the map | `MAP_M` |
| 17 | `0x80` (128) | The second bank of the area list (`mapse C`) | `MAP_BG` |
| 18 | `0xA0` (160) | A slot of the map list that no list of the discs fills (the four leading entries of a `mapse L` list are empty) | `MAP00_M` |
| 19 | `0xAF` (175) | The same, never filled | `MAP00_BG` |
| 20 | `0xB9` (185) | Steps of other units on the map | `MAP00_FOOT` |
| 21 | `0xEC` (236) | The second bank of the map list (`mapse L`), which only ten lists have | `MAP00b` |

The tester also lists `MAP00` at 201, which is not a boundary of the row. The uses come from the code that installs each slot ([section 10](#10-field-banks-and-the-scene-resource-list) and [section 11](#11-footsteps-and-area-reverb)). Which banks of the map list are really present depends on the bank files on the disc.

The second row serves the battle and two related modes. Its slots match the table `gSoundHandleSlots` of `src/ov02/battle_sound_slots.c`, which pairs each battle sound slot with a bank slot and a first number: (4, 96), (5, 120), (6, 144), (8, 168), (9, 192), (10, 216), (11, 240) and (7, 64).

| Bank slot | First number | Use in battle |
| --- | --- | --- |
| 0 to 3 | 1, `0x13`, `0x20`, `0x2B` | As in the field |
| 4, 5, 6 | `0x60`, `0x78`, `0x90` | Voice banks of the three party members |
| 7 | `0x40` | The sound bank of the battle map |
| 8, 9, 10 | `0xA8`, `0xC0`, `0xD8` | Voice banks of up to three enemies |
| 11 | `0xF0` | The bank of the current action |

The third row is for layout mode 3, the minigame of overlay 4. It lists 14 bank slots: 1, `0x13`, `0x20`, `0x2B`, `0x40`, `0x4C`, `0x60`, `0x66`, `0x70`, `0x40`, `0xC0`, `0xD0`, `0xE0` and `0xF0`. Slot 9 starts at `0x40` like slot 4, so the two would share their numbers if both were loaded.

The diagram shows how a sound number is found from a bank entry and how it leads back to the bank.

```mermaid
flowchart LR
    B["Bank in bank slot s<br/>entry e: offset, length,<br/>group, kind"] --> A["soundChannelAssign<br/>first number of s<br/>plus offset of e"]
    A --> T["channelAssign[n]<br/>s, kind, group, i"]
    N["soundCueStart(n)"] --> T
    T --> V["soundChannelStartVoice<br/>(channel, s, kind, group, i)"]
```

The first four slots and their numbers are the same in all three rows, so the sounds of the master bank (slot 0) keep their numbers in every mode. That is why a menu can play sound number 1 or 2 anywhere in the game without knowing the current mode.

## 7. Sound layout modes

`gSoundRecordBlock.layoutMode` and the function `soundLayoutModeSelect` select the sound layout mode: which row of the boundary table applies, how SNDF divides its memory between the bank slots and which bank assignments are live. The music of the game has nothing to do with it.

| Mode | Boundary row | Pair list | Selected by |
| --- | --- | --- | --- |
| 0 | 0 (field) | 22 pairs | The field loop (`gameRuntimeFullReset`, `minigameRun`, `gameRunBattle`) and `soundDriverSetup` |
| 1 | 1 (battle) | 12 pairs | `soundSlotSystemReset` in `src/ov02/battle_sound_slots.c` at the start of a battle |
| 2 | 1 | 12 pairs | Only the battle script native `batSndMode` |
| 3 | 2 (minigame) | 14 pairs | `src/ov04/minigame_main.c` |
| 4 | 1 | 12 pairs | Only the battle script native `batSndMode` |
| `0xFF` | | | The value before the first selection |

`soundBankSlotBounds` holds eight entries (0, 1, 1, 2, 1, 0, 0, 0), and `soundLayoutMemoryPairs` has five lists followed by a null pointer, so modes 5 to 7 have no pair list.

### Changing the mode

`soundLayoutModeSelect(mode)` does nothing when the mode is already current. Otherwise it works in four steps.

1. It releases bank slots. When the new or the old mode is 3, it calls `soundBankSlotRelease(-1)`, which releases slots 4 to 47. Otherwise it calls `soundBankSlotRelease(-2)`, which releases slots 7 to 47. Slots 0 to 3 always stay, and so do the party voice banks in slots 4 to 6 when the minigame is not involved.
2. It copies the pair list of the new mode into a table of 48 keys and 48 values and hands it to `soundSongSetPairTable`.
3. When the old mode is 1, 2 or 4, it saves the 72 words `channelAssign[0x60..0xA7]` into the save area `channelAssign[0x100..0x147]`.
4. When the new mode is 1, 2 or 4, it copies the save area back to `0x60..0xA7`. Then it stores the new mode.

Steps 3 and 4 keep the party voice banks alive. In the battle row, slots 4, 5 and 6 own the numbers `0x60` to `0xA7` (three banks of 24 numbers). In the field row the same three slots start at `0x100`, `0x118` and `0x130`, the save area. When a battle ends, the assignments of the voice banks move to the save area and the field banks take over `0x60` and up. The banks themselves stay in SNDF memory, because mode 0 never releases slots 4 to 6. At the next battle the assignments come back and the banks need no reload when the party has not changed. `soundSlotSystemReset` checks exactly that: it keeps the battle sound slots 0 to 2 while the roster entry they were loaded for is still the same. Field code cannot play these numbers, because `soundCueStart` refuses numbers of `0x140` and up and treats `0x101` to `0x13F` as updates of a voice channel ([section 9](#9-playing-a-sound)).

```mermaid
stateDiagram-v2
    [*] --> None: soundDriverSetup
    None --> Field: soundLayoutModeSelect(0)
    Field --> Battle: soundLayoutModeSelect(1)<br/>restore 0x60..0xA7
    Battle --> Field: soundLayoutModeSelect(0)<br/>save 0x60..0xA7
    Battle --> BattleB: script native<br/>mode 2 or 4
    BattleB --> Battle: mode 1
    Field --> Minigame: soundLayoutModeSelect(3)<br/>release slots 4..47
    Minigame --> Field: soundLayoutModeSelect(0)<br/>release slots 4..47
    None: mode 0xFF
    Field: mode 0, row 0
    Battle: mode 1, row 1
    BattleB: mode 2 or 4, row 1
    Minigame: mode 3, row 2
```

### The pair lists

The pair lists are rows of the data array `imm1_4` in `src/main/xgl_jpeg.c`, at word offsets 24, 70, 96, 148 and 122 for modes 0 to 4. The array name and its file have nothing to do with sound, and the lists only happen to sit there. Each list is a run of key and value pairs that ends with the key -1.

The number of pairs in each list is the number of bank slots in the boundary row of the mode: 22 for mode 0, 12 for modes 1, 2 and 4, 14 for mode 3. The sums of the two columns also match the setup of the driver. In mode 0 the keys add up to `0x350C0`, just under the SNDF work size `0x35100`, and the values add up to `0x1D9000`, exactly the work address passed at setup. Modes 1, 2 and 4 give `0x34BC0` and `0x1D9000`. Mode 3 gives `0x1E7C0` and `0x199000`. `soundSongSetPairTable` checks that every key is a multiple of 32 and every value a multiple of 64, sends the 48 pairs to the driver with request 0x300 and keeps them. The bank registration then refuses a bank whose table size (+0x10 of the bank header) is larger than the key of its slot or whose sample area size (+0x18) is larger than the value (see [Sound files: Bank header](../formats/sound.md#bank-header)). So each pair gives one bank slot its share of two memories: the key is the space for the tables in the driver's work area of `0x35100` bytes, and the value the space for the samples in the sound memory of the SPU2, whose bank part ends at `0x1D9000`.

| Bank slot | Mode 0 | Mode 1 | Mode 2 | Mode 4 | Mode 3 |
| --- | --- | --- | --- | --- | --- |
| 0 | `0x4800`, `0x60000` | `0x4800`, `0x60000` | `0x4800`, `0x60000` | `0x4800`, `0x60000` | `0x4800`, `0x60000` |
| 1 | `0x3800`, 0 | `0x3800`, 0 | `0x3800`, 0 | `0x3800`, 0 | `0x3800`, 0 |
| 2 | `0x3C00`, 0 | `0x3C00`, 0 | `0x3C00`, 0 | `0x3C00`, 0 | `0x3C00`, 0 |
| 3 | `0x1FC0`, 0 | `0x1FC0`, 0 | `0x1FC0`, 0 | `0x1FC0`, 0 | `0x1FC0`, 0 |
| 4 | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x2C00`, `0x79000` |
| 5 | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x1800`, 0 |
| 6 | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x6000`, `0x3A000` | `0x3000`, 0 |
| 7 | `0x400`, `0x3000` | `0x1000`, `0x20000` | `0x1000`, `0x20000` | `0x1000`, `0x20000` | `0x800`, 0 |
| 8 | `0x480`, `0x4800` | `0x4000`, `0x20000` | `0x6000`, `0x30000` | `0xC000`, `0x60000` | `0x1000`, 0 |
| 9 | `0x480`, `0x4800` | `0x4000`, `0x20000` | `0x6000`, `0x30000` | 0, 0 | 0, 0 |
| 10 | `0x480`, `0x4800` | `0x4000`, `0x20000` | 0, 0 | 0, 0 | `0x2000`, `0x30000` |
| 11 | `0x480`, `0x4800` | `0x8000`, `0x4B000` | `0x8000`, `0x4B000` | `0x8000`, `0x4B000` | `0x2000`, `0x30000` |
| 12 | `0x480`, `0x4800` | | | | `0x2000`, `0x30000` |
| 13 | `0x480`, `0x4800` | | | | `0x2000`, `0x30000` |
| 14 | `0x1000`, `0xB000` | | | | |
| 15 | `0x2000`, 0 | | | | |
| 16 | `0x2000`, 0 | | | | |
| 17 | `0x5000`, `0x40000` | | | | |
| 18 | `0x40`, 0 | | | | |
| 19 | `0x40`, 0 | | | | |
| 20 | `0x8D80`, `0x62000` | | | | |
| 21 | `0x800`, 0 | | | | |

The table explains several things the code alone does not. Slots 4 to 6 get the same space in the field and in battle, so the party voice banks can stay where they are. Modes 2 and 4 differ from mode 1 only in the enemy slots 8 to 10: mode 2 gives two enemy banks half again as much memory and drops the third, mode 4 gives one enemy bank three times the memory and drops the other two. The battle scripts choose them with the native `sndMode`: mode 2 is set by eight scripts (`DOU_B02`, `HAK_B01`, `HAK_B06`, `HAK_B09`, `HAK_B13`, `MIK_B01`, `MIK_B12`, `RAV_B02`), mode 4 by 24, among them 13 of the 16 E.S. battles (`MIK_B12` sets mode 2 and later mode 4). They are likely the layouts of battles against two or one large enemy. Several slots get no sound memory at all (0 in the second column), which suggests banks that only hold programs that play samples of another bank.

## 8. Bank files and their installation

### The master bank

`seLoadMasterBank` runs once at boot. It reads `snd\dat\Master.dap` with `xglCdReadFile` to the fixed address `0x01F00000`, installs it in bank slot 0 with `seBankInstall(0, 0x01F00000)` and sends `soundDriverSendUploadBlock(0xA4000000, 0x600)`. The master bank holds the sounds that every part of the game shares: cursor moves, confirm and cancel, menu windows, the save point. The file is a list of four banks, which fill the slots 0 to 3 with the sound numbers 1 to 50. Only the first bank carries samples, and the other three play its samples. Bank slot 0 is never released afterwards, as no layout change touches slots 0 to 3.

### Single banks and bank lists

`seBankInstall(id, address)` installs a bank file that is already in EE memory. The bank slot is `id & 0xFF`. The bits above select how a single bank is registered, and only that: an id up to `0x100` uses `soundSlotRegisterNumberedBank`, a larger id `soundSlotRegisterBank`. Field code passes `0x110` for bank slot 16, and the minigame adds `0x100` (`SE_BANK_ID_BASE` in `include/main/xgl_render.h`) to its bank numbers.

The file at the address is one of two things.

- A single bank starts with the word `0x5F327370`, the text "ps2_". The slot is released with `soundBankSlotRelease`, and `seBankRegister` registers the bank and assigns its numbers.
- Any other first word starts a bank list. The first word is the size in bytes of an offset table that follows it. Each word of the table is the end offset of one bank, counted from the first 64-byte boundary after the table. Every bank starts on a 64-byte boundary. A list fills consecutive bank slots from the slot of the id, one slot per entry. An entry whose bank is empty (its end equals its start) skips its slot without touching it.

A null address only releases the slot.

Before a bank of a list is registered, its slot is released. In layout mode 0 this happens by group: `soundBankGroups` lists the pairs (7, 13), (14, 15), (16, 17) and (18, 21), and the first bank that lands in a group releases every slot of that group at once. So installing the footstep list at slot 7 clears slots 7 to 13, and installing the map list at slot 16 clears 16 and 17 and, when the list reaches that far, 18 to 21. Old banks of a group cannot survive next to the new ones. In the other modes each slot is released on its own.

```mermaid
flowchart TD
    A["seBankInstall(id, address)<br/>slot = id & 0xFF"] --> N{"address is 0?"}
    N -->|yes| R["release slot"]
    N -->|no| M{"first word<br/>is 'ps2_'?"}
    M -->|yes| S["release slot<br/>seBankRegister(slot, bank,<br/>id <= 0x100)"]
    M -->|no| L["bank list: offset table,<br/>banks on 64-byte boundaries"]
    L --> E{"next entry<br/>non-empty?"}
    E -->|yes| G{"mode 0?"}
    G -->|yes| GR["release every slot of the<br/>group of slot, once per group"]
    G -->|no| SR["release slot"]
    GR --> REG["seBankRegister(slot, bank, 0)"]
    SR --> REG
    REG --> NX["slot + 1"]
    E -->|empty| NX
    NX --> E
```

### Registering a bank

`seBankRegister(slot, bank, numbered)` hands the bank to SNDF and then reads its entry table to assign sound numbers. The word at offset `0xA4` of the bank is the offset of the entry table. The first byte of the table is the number of entries minus one. The entries follow as four-byte records from offset 4 on, so entry `n` sits at `4 * n` for `n` from 1 to the count.

| Offset | Size | Field | Meaning |
| --- | --- | --- | --- |
| `0x0` | 2 | `lengthOffset` | The offset, from the start of the table, of a byte that holds the length minus one |
| `0x2` | 1 | `group` | The group byte, stored in bits 8 to 15 of the number word |
| `0x3` | 1 | `flags` | The low nibble is the kind, stored in bits 16 to 23 |

The loop walks the entries from the highest index down to 1, so the entry with the highest index gets the first numbers of the slot. Each entry takes as many numbers as its length, starting where the previous one stopped, and calls `soundChannelAssign` with that offset and length. A bank whose table offset is 0 points the table at the bank itself and gets no numbers. The exact format of the bank and of its entries is on [Sound files](../formats/sound.md).

### Loading banks from the disc by the driver

`seBankLoadNumbered(id, number)` releases the slot, builds a location key for `snd\dat\<number>.dat` and asks SNDF to load it itself with `seBankLoadFile(id, key, work, 0x20000, 0, 0)`, using the first word of `gSoundDriverWorkPointer` as the work area. Nothing in the game calls it. Every bank is read by the game's own file code and installed from memory instead.

`seBankBusy(id)` asks `soundBankLoadStatus(id)` how far the driver is with a slot. A status of 0 or 2 returns 0 (idle or done), status 3 returns -2 (an error) and any other status is returned as it is. The callers wait in a loop while the result is above 0, so a value of 1 means the driver is still working on the slot. The comment of the function speaks of a sound that finished playing, but the status is that of a bank load.

### Location keys

Files that the drivers read themselves are not given by name. `soundFileKeyBuild(path, dir, name, ext)` builds the path `snd\<dir>\<name><ext>`, turning every slash of the name into a backslash, looks the file up with `xglCdCheckFile` and overwrites the path with the text `"%08x.%08x"`: the first sector of the file and its length in sectors of `0x800` bytes, both in hexadecimal. The ADX player and SNDF receive that key instead of a path and read the sectors directly. `soundSlotStartNumbered` uses it for `snd\adx\<name>.adx` and `seBankLoadNumbered` for `snd\dat\<name>.dat`. How a path turns into a sector is explained on [Files and resources](files-and-resources.md#from-a-path-to-a-position).

## 9. Playing a sound

### Starting a sound

`soundCueStart(id, volume, pan)` in `src/main/sound_driver.c` is the only way the game starts a bank sound. The id is a sound number in its low byte, and the bits above can carry a channel hint. The function returns a voice handle, which is the voice channel plus `0x100`.

1. An id of 0 returns 0 at once.
2. When bits 16 and up of the id are nonzero, they are a channel hint. A hint with any of the bits `0xF000` set is ignored, any other hint names the voice channel to use (its low byte).
3. Without a hint, an id of `0x140` or more returns 0. An id from `0x101` to `0x13F` is a voice handle, not a sound number: the call only changes the volume and the pan of channel `id & 0xFF` (a negative value keeps the old one), stores them in the channel state and returns the id. This is how fades and positional sounds move a playing voice.
4. The word `channelAssign[number]` is read. A word of 0 means nothing is assigned to the number, and the call returns 0.
5. For numbers below `0x40` the exclusive group of the number is looked up in `soundCueGroupTable`. Every voice channel that plays a number below `0x40` of the same group gets a stop request. Group 0 stops every channel that plays a number below `0x40`.
6. A channel is chosen. With a hint, the hinted channel must be free (its half-word is 0), or the call returns 0. Without a hint, the first channel from 1 up whose state word is 0 is taken. When all 63 are busy the search ends at channel 64, past the table ([section 25](#25-quirks-in-the-code)).
7. The channel state gets the number, state 0, the volume and the pan.
8. SNDF receives `soundChannelStartVoice(channel, bank, kind, group, index)` and `soundChannelNoteOn(channel)`, then `soundChannelSetVolume(channel, volume)`. A pan whose low byte is `0xFF` centres the voice with `soundChannelSetCentre`, any other pan goes through `soundChannelSetPan`.
9. The call returns `channel + 0x100`.

```mermaid
flowchart TD
    A["soundCueStart(id, volume, pan)"] --> Z{"id = 0?"}
    Z -->|yes| R0["return 0"]
    Z -->|no| H{"bits 16+ set?"}
    H -->|yes| HV["channel hint<br/>(ignored if & 0xF000)"]
    H -->|no| U{"id >= 0x140?"}
    U -->|yes| R0
    U -->|no| UP{"id >= 0x101?"}
    UP -->|yes| UPD["set volume and pan of<br/>channel id & 0xFF<br/>return id"]
    UP -->|no| W
    HV --> W["word = channelAssign[id & 0xFF]"]
    W --> W0{"word = 0?"}
    W0 -->|yes| R0
    W0 -->|no| G["number < 0x40:<br/>stop channels of the same group"]
    G --> C["pick hinted or first free channel"]
    C --> S["state: number, 0, volume, pan<br/>StartVoice, NoteOn, SetVolume,<br/>SetPan or SetCentre"]
    S --> RH["return channel + 0x100"]
```

The exclusive groups decide which system sounds cut each other off. The table `soundCueGroupTable` has 56 entries, one for each number from 0 to 55.

| Group | Sound numbers |
| --- | --- |
| 0 (stops all below `0x40`) | 0, 11, 20, 21, 26, 31, 48, 51 to 55 |
| 1 | 1, 3, 6, 7, 8, 10, 14 |
| 2 | 4, 5, 9, 12, 13, 15, 16, 17, 18 |
| 3 | 23, 24, 25, 27, 28, 29, 30 |
| 4 | 19 |
| 5 | 2, 22 |
| 6 | 32, 33, 38 |
| 7 | 34, 35, 36, 37, 39, 42 |
| 8 | 40 |
| 9 | 41 |
| 10 | 43 |
| 11 | 44, 45, 46, 47 |
| 12 | 49 |
| 13 | 50 |

Number 1 (the cursor) is in group 1, so a fast cursor stops its own previous click before it clicks again. Number 26 (`0x1A`, the menu window sound) is in group 0 and silences every other system sound when a menu opens or closes. The loop that applies the groups runs over channels whose number is below `0x40`, so numbers 56 to 63 read their group from the bytes that follow the table ([section 25](#25-quirks-in-the-code)).

### Three short forms

Most callers do not use `soundCueStart` directly.

| Function | What it does |
| --- | --- |
| `seVoiceStartDefault(n)` | `seVoiceStart(n, 127, 0xFFFF)`: full volume, centred. The common way to play a menu sound |
| `seVoiceStart(n, volume, pan)` | An id tagged `0x1xxxxxxx` goes to the SNDF call `soundToneStart` with the tag removed. Any other id is masked to its low byte and passed to `soundCueStart`. Only `seVoiceStartDefault` calls it, so the tone path is never used |
| `seVoiceStartDriver(n)` | `soundCueStart(n, 0x7F, 0xFFFF)` without masking, so a hint in the id survives. Used for footsteps, battle voices and the minigame, and it returns the handle |

### Stopping and finding sounds

`soundIdVoicesReset(id)` stops sounds by number or by handle. An id below `0x100` marks every channel that plays that number. A larger id marks channel `id & 0xFF`. The marking is done by `soundChannelMarkStop(channel)`, which writes `0x200` into the state word: number 0, state 2. It requests the stop that the next frame carries out.

`soundChannelLookup(key)` answers two questions. With a number below 256 it returns the handle of the first channel that plays it, or 0. With a handle it returns the state byte of the channel. The script native `se` uses it to reuse a sound that is already playing ([section 18](#18-the-sound-natives-of-scripts)).

`soundChannelsReset` sends the SNDF command `0xA0000100` and clears all 63 channel states at once. It is used when everything must stop: before a snapshot of the cue list, by the minigame, by the movie screens and by the debug sound tester. `soundDriverCheckStatus(status)` calls it for a negative status and does nothing otherwise.

`soundBankSlotRelease(n)` works on bank slots. For a slot it sends `0xA0001100` and releases the slot with `soundChannelClearActive`. A negative argument releases a whole range: -1 releases slots 4 to 47, any other negative value slots 7 to 47. Both ranges run well past the 22 slots that any layout mode uses.

### The channel states

Once per frame `soundApplySettings` walks the channels 1 to 63 and moves each busy one through its states.

| State | Meaning | What the frame step does |
| --- | --- | --- |
| 0 | Started this frame | Moves to state 1 |
| 1 | Playing | Frees the channel when its number is 0 or when `soundChannelIsPlaying` returns 0 |
| 2 | Stop requested | Calls `soundChannelKeyOff` and sets the word to `0x100` (number 0, state 1) |

The state 0 step gives SNDF one frame before the game asks it whether the voice plays. A stopped voice passes through state 1 with number 0, which frees it on the following frame. A channel is therefore busy for at least two frames, and a sound that stops is free one frame after its key-off.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Started: soundCueStart<br/>(number, state 0)
    Started --> Playing: next frame
    Playing --> Free: voice ended<br/>(soundChannelIsPlaying = 0)
    Playing --> StopRequested: soundChannelMarkStop<br/>(word = 0x200)
    Started --> StopRequested: soundChannelMarkStop
    StopRequested --> Releasing: soundChannelKeyOff<br/>(word = 0x100)
    Releasing --> Free: next frame
    Free: word 0
    Started: state 0
    Playing: state 1, number set
    StopRequested: state 2
    Releasing: state 1, number 0
```

## 10. Field banks and the scene resource list

### The mapse lines

Every place of the field has a scene resource list, a short text file `cf\NNNN.t` that names the map, the actors, the enemies, the models, the motions, the effect files and the event of the place. `sceneListParse` in `src/main/sceneResourceList.c` reads it into a `SceneResourceList` record. The list, its commands and how it is read ahead of time are described on [Files and resources](files-and-resources.md#the-scene-resource-list). For sound one command matters.

| Line | Stored in | Use |
| --- | --- | --- |
| `mapse C <name>` | `effectRecords[1]` | The sound bank list of the map. Its name also selects the footstep tags and the footstep bank of the leader |
| `mapse L <name>` | `effectRecords[2]` | A second sound bank list of the map |
| `event <name>` | `effectRecords[0]` | The event of the place (not sound) |

`sceneListMapseLine` reads the line with the format `"%s %c %s"`, finds the kind letter in `gEffectKindChars` ("CL") and copies up to 15 characters of the name into the record. A line with another letter is ignored. Each record is 16 bytes with a zero in its last byte.

The other functions of the file preload the resources of a list. `sceneListSubmitKeys` submits every model, enemy and motion key of the list to the pool loader (`sceneListQueueKeyRead` and `sceneListQueueReplaceRead`), and `sceneListQueueEffectRead` and `sceneListQueueEffectParamRead` queue the effect files. These functions queue disc reads into the resource pool. Their details belong to [Files and resources](files-and-resources.md#loading-by-key) and [sef](../libraries/sef.md).

### Banks kept in IOP memory

The field keeps two of its sound files in IOP memory, so that the EE buffers they pass through can be reused. At each reset of the game loop, `gameLoopResetRpcState` in `src/main/gameLoopRuntime.c` asks the IOP for two blocks with `ioRpcQueryValue`: one of `0x40800` bytes for the map bank list and one of `0x1E800` bytes for the footstep bank. The addresses go to `firstStreamAddress` and `streamAddress` of the game loop block. The names of these fields and functions speak of streams, but what they move are sound bank files.

`gameLoopLoadStreams` runs when a place is entered and again when the party changes.

1. It reads the name of `effectRecords[1]` (the `mapse C` line). An empty name clears the remembered name. A name equal to the remembered one only sets the loop flag `LOOP_FLAG_STREAM_LOADED`.
2. For a new name it builds the path of the file (path type `0x5010000`), reads it on disc channel 2 to `0x990000`, remembers the name and the size, waits for the read and copies the file into IOP memory with `ioRpcPostRecord`.
3. When a map bank name is set, it builds the name of the footstep bank with the format `"fs_%s_%s"` (`gFootstepNameFormatTable`, whose name is wrong as well) from the short name of the leading character and the map bank name. The short names come from `gCharacterCodes`, indexed by the roster cursor entry: `shi`, `jin`, `mom`, `zig`, `kos`, `cha`, `jrr`, `miy`, `can`, `all`, `ash`, `zeb`, `din` and `reu`. The ids 11, 12 and 17 have no name, so those characters have no footstep bank.
4. When that name differs from the remembered one, the file is read to `0xA50000` and copied into IOP memory as well.

The banks are installed by three other functions.

- `streamInstallPoll(reload)` fetches the footstep bank back from IOP memory to `0xA50000` and calls `soundBankTagsSet(0xA50000, 0, mapName)`, which installs it at bank slot 7 and sets the footstep tags of the map ([section 11](#11-footsteps-and-area-reverb)). It waits with `xglSleep` until `seBankBusy(7)` is no longer positive. With `reload` set it also calls `gameLoopLoadSoundStream`. Then it looks for the pool block of the roster cursor payload (`0xCF010300`). When that block has content, the content is installed at bank slot 14 through `soundBankTagsSet(0, content, mapName)` and the code waits on `seBankBusy(14)`.
- `gameLoopLoadFirstStream(force)` fetches the map bank list back from IOP memory to `0x990000` and installs it with `seBankInstall(0x110, 0x990000)`, which fills bank slots from 16 on. Without `force` it does nothing while `LOOP_FLAG_STREAM_LOADED` says the same list is still loaded.
- `gameLoopLoadSoundStream` reads the file of `effectRecords[2]` (the `mapse L` line) to `0x9D8000` and installs it at `0x110` as well, straight from the EE buffer.

```mermaid
sequenceDiagram
    participant Scene as sceneRecordUpdate
    participant Loader as gameLoopRuntime.c
    participant Disc as disc channel 2
    participant IOPm as IOP memory
    participant SNDF as SNDF
    Scene->>Loader: gameLoopLoadStreams
    Loader->>Disc: mapse C file to 0x990000
    Loader->>IOPm: ioRpcPostRecord (0x40800 block)
    Loader->>Disc: fs_<chr>_<map> to 0xA50000
    Loader->>IOPm: ioRpcPostRecord (0x1E800 block)
    Scene->>Loader: soundCueReset, streamInstallPoll(1)
    Loader->>IOPm: ioRpcFetchBlock to 0xA50000
    Loader->>SNDF: seBankInstall(7) footstep list
    Loader->>Disc: mapse L file to 0x9D8000
    Loader->>SNDF: seBankInstall(0x110)
    Scene->>Loader: gameLoopLoadFirstStream(0)
    Loader->>IOPm: ioRpcFetchBlock to 0x990000
    Loader->>SNDF: seBankInstall(0x110) map list
```

The order in which `sceneRecordUpdate` in `src/main/gameScene.c` calls these functions on entering a place is: `gameLoopLoadStreams`, the resource preload, a wait for disc channel 0, `soundCueReset`, `streamInstallPoll(1)` and `gameLoopLoadFirstStream(0)`. The return from a battle runs `soundLayoutModeSelect(0)`, `gameLoopLoadFirstStream(1)` and `gameLoopLoadSoundStream` in `gameRunBattle`, because the battle mode has released every bank slot from 7 up. `minigameRun` in `src/main/gameLoop.c` does the same after reloading the overlays. A change of the party leader calls `gameLoopLoadStreams` and `streamInstallPoll(0)` from the party code in `src/main/gameLoopRuntime.c`, so the footsteps follow the character who walks in front.

Both lists are installed at slot 16, but they do not replace each other. An area list (`mapse C`) has two banks, which fill the slots 16 and 17. A map list (`mapse L`) starts with four empty entries, so its first bank lands in slot 20 (and a second one, in ten lists, in slot 21). The two lists therefore sit side by side, and no file of the discs fills slot 18 or 19. The `mapse L` list is installed after the footstep bank and before the `mapse C` list (the lists and their banks are laid out on [Sound files](../formats/sound.md)).

## 11. Footsteps and area reverb

### Area tags

The collision mesh of a map assigns an area id to each part of the ground. `mapSoundAreaProbe(position, distance)` returns the id of the area under a point ([Maps and collision](../game/maps-and-collision.md)). The table `gSoundBankTagTable` of 96 bytes gives each area id (minus one) a tag byte with two parts.

| Bits | Meaning |
| --- | --- |
| 3 to 7 (`tag & 0xF8`) | The ground group: which footstep sounds the ground makes |
| 0 to 1 (`tag & 3`) | The reverb preset of the area ([section 15](#15-volume-ramps-the-volume-curve-and-the-effect-return-level)) |

The table is built in threes. Area ids 1, 2 and 3 have the tags `0x00`, `0x01` and `0x02`, ids 4 to 6 have `0x08` to `0x0A`, and so on: each ground group appears with the presets 0, 1 and 2, so the collision mesh picks the ground and the room size together with one id. The groups `0x00` to `0x58`, `0x70`, `0x78`, `0x80` and `0x88` appear. The ids 28 to 40, 59 to 70, 77 to 90 and 94 to 96 are 0 (ground group 0, preset 0), and so are 50 to 55 apart from their presets. Preset 3 never appears in the table.

A map does not have a footstep bank for every ground group. `soundBankTagsSet(footBank, payload, mapName)` in `src/main/soundCue.c` installs the footstep list at slot 7 and the payload at slot 14 (each only when its address is not 0), then matches the first three letters of the map bank name against `gSoundBankNameTable`. Its 19 entries each give a three-letter code and the six ground groups whose sounds the footstep list holds, in the order of bank slots 8 to 13.

| Code | Ground groups (slots 8 to 13) |
| --- | --- |
| `UMD` | none |
| `MUJ` | `0x00`, `0x10`, `0x50`, `0x70`, `0x80`, `0x88` |
| `SYU` | `0x00`, `0x10`, `0x78` |
| `ELS` | `0x00`, `0x08`, `0x10` |
| `ZCF` | none |
| `ZDA` | `0x00`, `0x08`, `0x30`, `0x38` |
| `REN` | `0x00`, `0x48`, `0x50` |
| `KYM` | `0x00`, `0x18`, `0x50`, `0x58` |
| `MOR` | `0x00`, `0x18`, `0x48`, `0x50`, `0x58` |
| `KYO` | `0x00`, `0x10`, `0x18`, `0x48`, `0x50`, `0x58` |
| `DOU` | `0x00`, `0x08`, `0x48`, `0x50` |
| `CIT` | `0x00`, `0x10`, `0x48`, `0x50`, `0x58` |
| `HOS` | `0x00`, `0x30`, `0x58` |
| `RAV` | `0x00`, `0x08`, `0x30` |
| `MER` | none |
| `DYU` | `0x00`, `0x10` |
| `HAK` | `0x00`, `0x20`, `0x28`, `0x88` |
| `MIK` | `0x00`, `0x08`, `0x38`, `0x40`, `0x48`, `0x50` |
| `MEV` | `0x00`, `0x10`, `0x30`, `0x70`, `0x88` |

The six tags are copied into `voiceGroupTags` of the cue state. When the code is not in the table the tags are left as they are, which after `soundCueReset` means six zeros. Unused tag places are 0 as well, the same value as the first real group, so a ground group of 0 always finds the first slot. "none" in the table means that only ground group 0 has steps on those maps.

### The step of the leader

`footstepCommand(group, mode, area, position)` is the footstep command. Group 0 is the leader, whose sound needs no distance.

| Mode | What happens |
| --- | --- |
| -2 | Only the reverb preset: when the preset of the area differs from the selected one, it is selected and the effect return level ramps to it in steps of 8 |
| -3 | Stops sound numbers 64 to 89 (the whole footstep range) |
| other negative | A countdown. When `gSeVoiceStartDelay` is running, it counts down and plays number 64 or 65 (`0x40` plus the parity of the last step) when it reaches 0 |
| 0 and up | A step (modes 4 and up count as mode minus 4). The tag of the area is looked up in `voiceGroupTags`. At place `i` the preset of the area is selected if needed and number `0x42 + i * 4 + mode` is played with `seVoiceStartDriver`. In any case the countdown restarts at 4 frames with the parity `mode & 1` |

The four numbers of each ground group are the step sounds for modes 0 to 3, and number 64 or 65 follows four moving frames later. The movement code of the leader (`playerWalkModeUpdate` in `src/main/playerController.c`) calls the command with mode -1 on each frame the leader turns or moves, which drives that countdown. A step whose ground group is not in the six tags of the map makes no sound, but its follow-up sound still plays.

### Steps of other units

A group above 0 is another walking unit. Its sound depends on the distance to the listener.

1. Mode -3 stops the four numbers `group * 4 + 181` to `group * 4 + 184`. Other negative modes return.
2. The audible radius is `audibleRadius` of the cue state (10, or 40 when the leader has the flag `0x100`). Modes 4 and up count as mode minus 4, and mode 5 makes the step audible at any distance.
3. The distance from the listener to the position is measured. When it is inside the radius, the volume is `127 - ((distance * 256 / radius) * 127 >> 8)`, or 127 without a radius.
4. When the listener is not in the fixed-position state -2, a pan angle is computed from the offset. The voice is then started with the fixed pan 64, so the angle is never used ([section 25](#25-quirks-in-the-code)).
5. When the volume is at least 1, the tag of the area is looked up in `slotGroupTags` (four entries, [section 12](#12-the-cue-list)), and number `group * 4 + mode + j + 181` is played, where `j` is the place of the tag.

These numbers start at 185 for group 1, which is the first number of bank slot 20 in the field row. The four ground groups of other units come from the cue list resource of the map, so slot 20 holds four step sounds for each of up to four groups.

```mermaid
flowchart TD
    A["footstepCommand(group, mode, area, pos)"] --> G{"group = 0?"}
    G -->|yes| M2{"mode"}
    M2 -->|"-2"| PR["select reverb preset<br/>of the area"]
    M2 -->|"-3"| ST["stop numbers 64..89"]
    M2 -->|"other negative"| CD["count down, then play<br/>64 + parity"]
    M2 -->|"0 and up"| LK["tag = gSoundBankTagTable[area-1]<br/>find tag in voiceGroupTags"]
    LK --> PL["select preset, play<br/>0x42 + i*4 + mode"]
    PL --> RS["restart countdown (4)"]
    G -->|no| O3{"mode -3?"}
    O3 -->|yes| ST2["stop 4 numbers<br/>of the group"]
    O3 -->|no| D["volume from distance<br/>and audible radius"]
    D --> V{"volume >= 1?"}
    V -->|yes| PO["find tag in slotGroupTags<br/>play group*4 + mode + j + 181<br/>at pan 64"]
```

### Who calls it

| Caller | Calls |
| --- | --- |
| `playerWalkModeUpdate` in `src/main/playerController.c` | Group 0, mode -1 on each moving frame (the countdown) |
| `scGroundEffectUpdate` in `src/main/sc_get.c` | The contact objects of walking actors. It probes the area under the contact point and calls group 0 with mode -2, 4, 5 or a mode from `scFootBoneAndCueTable` (35, 36, 36, 35, 2, 3, 0, 1) for the leader, and group `index + 1` with modes 0, 4 or 5 and the probe position for other units |
| The native `roboFoot` | Group 0 with mode 0 or 1 for an E.S., or mode -3 through `scQueueDefaultRequest` ([section 18](#18-the-sound-natives-of-scripts)) |
| The debug foot tester in `src/main/debugMenus.c` | Bank 0 to 4 as the group and num 0 to 3 as the mode |

## 12. The cue list

The cue list adds behaviour over time to bank sounds: fades, sounds that follow a point or a line, an ambient loop per area and ADX tracks that must be resumed after a scene change. It lives in `gSoundCueStorage` (type `SoundCueState`) and is defined in `src/main/soundCue.c`.

### The cue state

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x000` | `Vector4` | `listenerPos` | Where the listener is |
| `0x010` | `Vector4` | `panReferencePos` | The point from which pan angles are measured |
| `0x020` | `SoundCueRecord[64]` | `cueRecords` | The cue records, 48 bytes each |
| `0xC20` | `u8` | `cueUpdateEnabled` | 0 stops `soundCueUpdate` |
| `0xC21` | `u8` | `listenerMode` | 0: the listener follows the leader. Other values: the listener record or the camera |
| `0xC22` | `s16` | `listenerTargetId` | The target of the listener record, -1 when there is none |
| `0xC24` | `float` | `audibleRadius` | The radius for steps of other units |
| `0xC28` | `s8` | `activeAreaId` | The area the leader has just entered |
| `0xC29` | `s8` | `probedAreaId` | The area under the leader in this frame |
| `0xC2A` | `u16` | `ambientHandle` | The voice handle of the current ambient loop |
| `0xC2C` | `u8` | `ambientFlags` | The flags of the zone that started it |
| `0xC2D` | `u8` | `ambientSoundNumber` | Its sound number |
| `0xC30` | `SavedVoice[32]` | `savedVoices` | The snapshot of playing voices |
| `0xCB0` | `s32[4]` | `savedSlotStartArgs` | The file names of ADX slots in the snapshot |
| `0xCC0` | `u8[6]` | `voiceGroupTags` | The ground groups of the leader's footstep slots 8 to 13 |
| `0xCC6` | `u8` | `selectedPreset` | The selected reverb preset (`0xFF` none) |
| `0xCC8` | `u8[4]` | `slotGroupTags` | The ground groups of other units' steps, sorted, `0xFF` when unused |

### Cue records

Each record is 48 bytes. The first 12 bytes are common, and a union at `0x0C` depends on the kind.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x00` | `kind` | The kind, 0 when the record is free |
| `0x01` | `soundNumber` | The sound number of positional records |
| `0x02` | `voiceHandle` | The voice handle, or the slot for kind 8 |
| `0x04` | `recordId` | `0x200` plus the index of the record |

| Kind | Name | Union fields |
| --- | --- | --- |
| 0 | Free | |
| 2 | Track | `soundNumber` at `0x0C`: a started voice followed until it ends |
| 3 | Volume fade | `startVolume`, `endVolume`, `fadeTick`, `durationTicks`, `stopWhenDone` |
| 4 | Pan fade | The same fields, applied to the pan |
| 5 | Point source | `volumeLow`, `volumeHigh`, `isMono`, `voicePreStarted`, `pos` (w = radius), `dir` (x = 256 / radius) |
| 6 | Line source | The same, with `pos` the start of the segment and `dir` its direction (w = length) |
| 7 | Area ambient | `soundNumber`, `areaId`, `voiceLevel`, `voicePan`, `zoneFlags`, `isActive` |
| 8 | ADX slot | `slotStartArg`: the file name the slot plays |
| 9 | Listener | `targetId` and `pos` (w = audible radius) |

`soundCueCommand(op, arg)` is the single entry point.

| Op | What it does |
| --- | --- |
| 1 with an argument | Frees the first record whose voice handle or record id equals the argument and stops its voice. Without a match it stops the argument as a number or handle |
| 9 | With `arg >= 0` it sets `listenerMode`. With a negative argument it returns the listener record. When there is none it goes on as a push of kind 9 |
| 10 | Places the listener again (`soundCueListenerUpdate`) |
| 11 | Selects a reverb preset: when it differs from `selectedPreset` the effect return level ramps to preset `arg` in steps of 8 |
| Any kind | Pushes a record: takes the first free record (or the record past the last when all 64 are busy), sets the kind and the handle and gives it the id `0x200 + n` |

### The listener

`soundCueListenerUpdate` runs at the start of each update.

1. It finds the leader with `RgDispModelFindByKey(0)` and probes the area under its position (`+0x40`). When the area changed since the last frame, the new area becomes `activeAreaId`. Without a leader the active area is 0.
2. The audible radius is 10, or 40 when the leader has the flag `0x100`. The target id is reset to -1.
3. In listener mode 0 with a leader, the listener is the leader's position and the pan reference lies halfway between the camera (`xglStudioGetCamera2(0)`, position at `+0xD0`) and the leader.
4. Otherwise the first listener record decides. A target of 0 or more is a model found by key, a target of -3 is the fixed position of the record. Its w component becomes the audible radius. Without a listener record the camera is used. Listener and pan reference are the same point in this case.

`soundPanAngleFromOffset(x, z)` turns a horizontal offset into a pan value. It takes `atan2(z, x)`, subtracts the camera yaw (`gRgSceneRoot[0]` `+0xA4`), wraps the angle into 0 to 2π, scales it to 0 to 255, folds values above 128 back (`256 - value`) and clamps the result to 127. A sound straight in front gives 0, one straight behind gives 127, and both sides give the same values. The result therefore says how far round the sound is and not on which side ([section 25](#25-quirks-in-the-code)).

### The update

`soundCueUpdate` runs every frame of the field loop ([section 16](#16-sound-in-one-frame)) unless `cueUpdateEnabled` is 0. It places the listener, forgets an ambient handle whose channel has fallen silent and then walks the 64 records.

| Kind | Each frame |
| --- | --- |
| Track | Freed when its channel is silent, which also clears the ambient handle. Otherwise the track becomes the current ambient sound. A different sound that was ambient before is faded out |
| Volume and pan fade | Freed when the channel is silent. The tick counts up from its start value, which is negative for a delay. While the tick is above 0 and not past the duration, the value is `start + (((end - start) << 8) * tick / duration >> 8)`. Past the duration the end value is applied and the record is freed. A volume fade with `stopWhenDone` stops its voice instead of setting the last value |
| Point source | Freed when a pre-started voice has ended. Only while loop flag `0x100` (the field runs) is set: the volume is `low + ((high - low) * (distance * 256 / radius)) >> 8` inside the radius and 0 outside, and the pan comes from the offset unless the record is mono |
| Line source | The same, measured to the nearest point of a segment |
| Area ambient | Only while the field runs. When the leader is in the area of the record and the record is active or the area has just been entered, a different ambient sound is faded out and the record's sound starts |
| ADX slot | Freed once the status of the slot is 5 (play end) or more |

After the walk, the current ambient sound fades out when there are ambient records but the leader stands in none of their areas.

The formula gives `volumeLow` at the source and `volumeHigh` at the edge of the radius, in a straight line between them. The script native `sePos` fills `volumeLow` with its level argument (127 by default) and `volumeHigh` with its next argument (0 by default), so a scripted sound fades linearly from full volume at the source to silence at the radius. A nonzero `isMono` (the direction mode argument) keeps the pan unset.

The line source does its maths on VU0. The record holds the start point `P` in `pos` and the unit direction `D` in `dir` with the length `L` in `dir.w`. For the listener `Q` it computes the distance from `Q` to the infinite line (the square root of `|Q - P|² - ((Q - P)·D)²`), the projection of `Q - P` on `D`, the distances from `Q` to both end points and the end point `P + D·L`, and the sign of the cross product of `D` and `Q - P`. Three cases follow.

1. When the distance to the line is inside the radius and the foot of the perpendicular lies between the two end points, that distance is used, and the pan is taken from the direction of the line, turned according to the side on which the listener stands.
2. Otherwise, when the start point is inside the radius, the distance to it is used with the pan towards it.
3. Otherwise, when the end point is inside the radius, the distance to it is used with the pan towards it.

The volume is then `low + ((high - low) * (distance * 256 / radius)) >> 8` like for a point. A source that starts its voice itself (the start flag of the native) keeps the voice. A source without its own voice starts one when the volume rises above 0 and stops it when the volume drops to 0 (`soundCueVoiceSync`).

An area ambient record starts its sound at its level and pan, or at volume 0 with a fade of 10 ticks up to the level when bit 0 of its flags is set. The ambient sound that it replaces is faded out over 10 ticks with a stop at the end when bit 1 of that sound's flags was set, or stopped at once (`soundCueAmbientFadeOut`). The native `seID` creates these records with the flags 3 by default, so ambient loops fade in and out unless a script asks otherwise.

```mermaid
flowchart TD
    U["soundCueUpdate"] --> E{"cueUpdateEnabled?"}
    E -->|no| X["return"]
    E -->|yes| L["soundCueListenerUpdate"]
    L --> R["for each of 64 records"]
    R --> K{"kind"}
    K -->|"2 track"| T["follow voice,<br/>becomes ambient"]
    K -->|"3, 4 fade"| F["step tick,<br/>soundCueStart(handle, v or -1, p or -1)"]
    K -->|"5 point"| P["distance to point"]
    K -->|"6 line"| LN["VU0 distance to segment"]
    P --> VS["soundCueVoiceSync"]
    LN --> VS
    K -->|"7 area"| A["leader in area?<br/>swap ambient with fades"]
    K -->|"8 slot"| S["free when slot status >= 5"]
    R --> END["ambient records but no area:<br/>fade out ambient"]
```

### Snapshot and reset

A scene change or a battle would cut every sound. The cue list saves what it needs first.

`soundCueSnapshotSave` stops the update, clears the 32 saved voices and walks the records. Each track, point or line record saves the state word of its channel (number, state, volume and pan), with the state byte replaced by the channel number. Each ADX slot record saves the slot number plus one with the marker `0xFF`, and its file name goes to `savedSlotStartArgs`. Then `soundChannelsReset` stops everything. The records themselves stay.

`soundCueSnapshotRestore` turns the update back on, forgets the areas (both ids become -1) and the ambient number, stops every channel and waits one frame. Then it restarts each saved voice. A bank sound is started with `soundCueStart` on its old channel (the channel is passed as a hint, number plus `(channel + 0x100) << 16`) with its saved volume and pan, so the handles in the records are valid again. An ADX slot gets its default volume, starts its saved file again and loses its loop flag.

`soundCueReset` prepares the list for a new place.

1. Point and line voices are stopped. Track and area records only note that an ambient sound existed.
2. The whole state is cleared, the update is enabled, the areas become -1, the audible radius -1.0 and the preset `0xFF`. The ambient handle is kept, and the ambient number too when an ambient record existed, so an ambient loop that the next place also uses continues without a break.
3. The cue list resource of the map (`mapRecordGroupFind(0x700, -1)`) gives a list of items, each pointing at a key. The distinct keys are collected (up to 32), each is turned into a ground group through `gSoundBankTagTable`, the distinct groups are sorted and the first four go to `slotGroupTags`. Unused places get `0xFF`.

`soundCueResetAtSystemReset` calls `soundCueReset` and clears the word `gSoundSubsystemResetWord`. `gameRuntimeFullReset` calls it at every start of the game loop.

## 13. Music

The music of the field plays on ADX slot 0 and is driven through a small command queue in `src/main/soundCommand.c`. The queue makes sure that a change of music always runs in order: fade out, stop, start, fade in. A caller only says which track it wants and how fast the fades are.

### The command ring

The ring `sSoundCommandRing` holds 32 commands of 8 bytes. A write index, a read index and a count (`sSoundRingCount`) manage it, and `musicQueuePush` refuses a command when 32 are waiting.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x0` | `opcode` | The command |
| `0x4` | `level` | The target level of a volume command |
| `0x6` | `fadeStep` | The fade step of a volume command, in levels per frame |
| `0x4` | `entry` | For a start command the two halves hold one pointer, the name of the track |

| Opcode | Name | What `musicQueueUpdate` does |
| --- | --- | --- |
| 0 | Stop | Clears the state flags and stops slot 0 |
| 1 | Start | Starts `snd\adx\<entry>.adx` on slot 0 (`soundSlotStartNumbered`) and sets the flag playing |
| 2 | Pause | Pauses slot 0 and sets the flag paused |
| 3 | Resume | Resumes slot 0 and clears the flag paused |
| 4 | Volume | Sets the level of slot 0 with the given step. A step of 0 applies at once. Any other step also starts a wait of `0x80 / step` frames and sets the flag waiting |

The state flags `sSoundStateFlags` are 1 (playing), 2 (paused) and 4 (waiting). Besides the ring the file keeps `sSoundPlayingKey` (the key of the current track), `sSoundPlayingLevel` (its level) and `sSoundVolumeWaitTicks`.

`musicQueueUpdate` runs every frame of the field loop. While the flag waiting is set, it only counts the wait down and clears the flag at 0. Otherwise it takes commands from the ring one by one and carries them out, until the ring is empty or a volume command starts a wait. The wait of `0x80 / step` frames is the time the ramp needs to cross the whole range of 128 levels, so the next command (a stop or a start) never comes before the fade has ended, whatever the starting level was.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Running: ring not empty
    Running --> Running: stop, start, pause,<br/>resume, volume step 0
    Running --> Waiting: volume with step n<br/>wait 0x80 / n frames
    Waiting --> Running: wait over
    Running --> Idle: ring empty
```

### Playing a track

`musicQueuePlay(key, level, fadeOut, fadeIn)` is the call that changes the music. A negative level becomes `0x7F`, a negative step becomes 2. The key is a resource key whose name `xcKeyRecordName` looks up in the key table ([Files and resources](files-and-resources.md#resource-keys)). That name, such as `M09`, becomes the file `snd\adx\M09.adx`.

| Case | Commands queued |
| --- | --- |
| Key 0, or a key without a name | Volume 0 with `fadeOut`, Stop |
| The key that already plays | Volume `level` with `fadeIn`. The track goes on |
| Any other key | Volume 0 with `fadeOut`, Start, Volume `level` with `fadeIn` |

The key and level that are now playing are remembered for the next call. With the default step of 2, a fade takes 64 frames. A step of 0 cuts at once. A step of `0x20` (used for the music of a place) takes 4 frames.

The other calls of the file are simple.

| Function | What it queues or does |
| --- | --- |
| `musicQueueFadeStop(step)` | Forgets the key and queues Volume 0 with the step (2 for a negative value) and Stop |
| `musicQueuePause` | Queues Pause (command 2) |
| `musicQueueResume(step)` | Queues Volume 0 at once, Resume and Volume to the remembered level with the step, so it resumes paused music with a fade in |
| `musicQueueReset` | Clears the ring, the flags, the key, the level and the wait, then closes and reopens the four ADX slots (`soundSlotsReset`) |
| `musicQueueClear` | Clears the indexes, the count, the flags and the key and stops slot 0. The commands stay in the array but are no longer counted |
| `musicQueueCountGet` | Returns the number of waiting commands |

### The music of a place

The key of the place's music is kept in the game loop block, at `0x3E4860`. The source knows this word twice: as `musicKey` of the game loop block (`include/main/gameLoop.h`, offset `0x1B0`) and as the array `gScriptBgmNumber` of `src/main/scriptStoredValue.c`.

- The script native `setBGM` (`scriptBgmSet`) stores a key there without playing anything. The place then starts that music when it is ready.
- `changeBGM` (`scriptBgmChange`) stores the key and plays it at once with `musicQueuePlay(key, level, step, step)`, where the level is argument 3 (default `0x7F`) and the step is argument 2 (default 2). Both fades use the same step.
- When a place has been set up, its last setup step `gameStartPlaceMusic` in `src/main/gameScene.c` plays the stored key with a fade in of `0x20`. The fade out of the old track is 8 when the loop flag `0x20000000` is set (the place before was a field place and this one an event place) and 0 otherwise. The name of this step speaks of a pad combo, but its main work is the music.
- After a battle, `gameRunBattle` plays the stored key again with fade out 0 and fade in `0x20`.
- The change between kinds of places resets the key: leaving an event place of kind 4 or 5 or entering a place of kind 2 sets it to 0, and leaving a field place for an event place fades the music out over 8 steps ([Events](../scripting/events.md#scene-kinds)).

Because the key is compared with the playing one, a place that names the same music as the place before only sets the level, and the track continues across the door.

```mermaid
sequenceDiagram
    participant Script
    participant Key as music key (0x3E4860)
    participant Play as musicQueuePlay
    participant Ring as command ring
    participant Slot0 as ADX slot 0
    Script->>Key: setBGM(key)
    Note over Key: place setup ends
    Key->>Play: gameStartPlaceMusic<br/>(key, -1, 0 or 8, 0x20)
    Play->>Ring: Volume 0, Start, Volume 127
    Ring->>Slot0: fade out, wait
    Ring->>Slot0: start snd\adx\name.adx
    Ring->>Slot0: fade in, wait
```

## 14. ADX sound slots

### Work buffers

A sound slot is an ADXT player of the CRI library. It exists only while it has a work buffer. `soundWorkSource(slot, buffer, size)` manages the buffers.

- With a buffer pointer and a size of 0 it stores the current buffer of the slot through the pointer and returns it. The disc change screen uses this to ask whether slot 1 already has a buffer.
- In every other case it stores the buffer and the size and recreates the player. A null buffer closes the slot.
- A slot number of 4 or more does nothing.

`soundWorkBufferSize(n)` computes a buffer size: `(max(n, 2) * 0xD511 + 0xDD11)` rounded down to a multiple of `0x800`, plus `0x8200`. The argument grows the buffer by about 53 KB per step. What it counts in CRI terms is not certain. A possible reading is the number of disc sectors the player buffers.

| n | Size |
| --- | --- |
| 2 | `0x30200` |
| 3 | `0x3DA00` |
| 7 | `0x73200` |
| 8 | `0x80200` |
| 12 | `0xB5A00` |

Each part of the game gives the slots its own buffers.

| Owner | Slot 0 | Slot 1 | Other slots |
| --- | --- | --- | --- |
| The field (`soundWorkSourcesInit` in `src/main/gameLoop.c`) | size 7 | size 8 | closed |
| A battle (`src/ov02/battle_scene.c`) | size 2 | size 2 | closed |
| The battle test program (`src/ov02/test.c`) | size 12 | size 3 | closed |
| Narrated events (`src/main/NarrEv.c`) | size 12 | | |
| The event viewer (`src/main/EventViewer.c`) | | size 8 | |
| The movie list (`src/main/movieList.c`) | size 8 | | |
| The title (`src/ov01/title.c`) | `0x80000` bytes after the title files | | |
| The minigame (`src/ov04/minigame_main.c`) | size 2 at `0xA2E392` | | |
| The disc change screen (`src/main/game_movie.c`) | | `0x40000` bytes when slot 1 had none | |

`soundWorkSourcesInit` closes all four slots, then finds the pool block tagged `0xCF800000` (or allocates one of `0x100000` bytes and tags it) and gives slot 0 the first `0x73200` bytes and slot 1 the next `0x80200`. That block belongs to memory bank 1, which every place takes ([Events](../scripting/events.md#scene-kinds)), so the field music never loses its buffer. `soundWaitAndInitSlots`, called when the field loop ends, closes and reopens the slots, waits until slots 0 and 1 report status 0 and then closes all four.

### Opening a player

`soundSlotCreate(n)` destroys the old player of the slot when there is one. Without a buffer the handle becomes 0. Otherwise it creates a player with `soundVoiceCreate(2, buffer, size)` (by its shape `ADXT_Create` with two channels), calls `soundVoiceSetReloadSct(handle, 0x1E)` and `soundVoiceSetSvrFreq(handle, 1)` and sets the default volume with `soundSlotSetVolume(n, -1, 0)`. The two calls in the middle are setup calls of the ADX player, and which of their CRI names fits which address is not certain. `soundSlotsCreateAll` does this for all four slots and nothing calls it. `soundSlotsReset` stops and recreates every slot that has a buffer.

### Starting and controlling a slot

| Function | What it does |
| --- | --- |
| `soundSlotGet(n)` | The slot record, or 0 when `n >= 4` or the slot has no buffer. Every other function does nothing for such a slot |
| `soundSlotStartFile(n, key)` | Sets the loop flag of the player and starts the location key |
| `soundSlotStartNumbered(n, name)` | Builds the location key of `snd\adx\<name>.adx` and starts it with the loop flag set |
| `soundSlotStartKey(n, key)` | The same as `soundSlotStartFile`. Nothing calls it |
| `soundSlotPlayPlaylist(n, name, ...)` | Plays a list of names that ends with 0 as one seamless stream ([below](#playlists)) |
| `soundSlotStartMemory(n, value)` | Sets the loop flag and hands the value to `soundAdxtSetParameter` ([below](#playing-from-memory)) |
| `soundSlotSetPause(n, flag)` | Pauses (1) or resumes (0) the player and records the flag in `ramp.set_level` |
| `soundSlotSetLevelIfStill(n, flag)` | Pauses or resumes the player only when `ramp.set_level` is 0, that is when no one paused the slot on purpose |
| `soundSlotStop(n)` | Stops the player and unpauses it. The pause flag in the ramp stays as it was |
| `soundSlotSetVolume(n, level, step)` | Sets the level with a ramp ([section 15](#15-volume-ramps-the-volume-curve-and-the-effect-return-level)). A negative step only asks whether the ramp still moves |
| `soundSlotStatus(n)` | The status of the player, -1 for a closed slot |
| `soundSlotPositionFrames(n)` | The play position in frames: samples divided by the sample rate, times 30 |
| `soundSlotClearLoopFlag(n)` | Clears the loop flag, so the file ends at its end |
| `soundSlotSetDriverParam(n, value)` | Passes the value to `soundVoiceSetSvrFreq` |

Every start sets the loop flag, so a track loops until someone clears the flag. That is what music needs. One-shot tracks such as the voice lines of events and the voices of battle clear the flag right after the start or let the slot run to its play end and stop it.

The status values are those of the CRI player.

| Status | Meaning | Used by the game |
| --- | --- | --- |
| 0 | Stopped | `soundWaitAndInitSlots` waits for it |
| 1 | Reading the header | |
| 2 | Preparing | |
| 3 | Playing | `xenoActorPlayAdxSound` waits for it |
| 4 | Decoding done | |
| 5 | Play end | Cue records of kind 8 end at 5 or more, the battle voice wait ends outside 5 and 6, the disc change screen chains its second prompt |
| 6 | Error | |

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Stopped: soundWorkSource<br/>(buffer, size)
    Stopped --> Header: soundSlotStartNumbered
    Header --> Preparing
    Preparing --> Playing: status 3
    Playing --> Paused: soundSlotSetPause(n, 1)
    Paused --> Playing: soundSlotSetPause(n, 0)
    Playing --> DecodeEnd: file decoded<br/>(loop flag clear)
    DecodeEnd --> PlayEnd: status 5
    Playing --> Stopped: soundSlotStop
    PlayEnd --> Stopped: soundSlotStop
    Stopped --> Closed: soundWorkSource(n, 0, 0)
```

### Playlists

`soundSlotPlayPlaylist(n, name, ...)` takes a variable list of file names. It clears the seamless list of the player, then for each name builds the location key into the pool `gSoundPlaylistKeyPool` (1,024 bytes, the keys follow one another because the player keeps pointers to them) and adds it to the list. A name that starts with `<` ends the list and makes it loop. Then it starts the list. The calls behind it have the shape of the CRI calls `ADXT_ResetEntry`, `ADXT_EntryFname`, `ADXT_SetSeamlessLp` and `ADXT_StartSeamless`.

The intermission screen in `src/main/game_movie.c` is the only user. It plays `sys\system08` on slot 1 while the screen waits. CROSS plays `sys\system09` followed without a gap by `sys\system10`, and CIRCLE fades slot 1 out with a step of 8 ([Events](../scripting/events.md#the-intermission-screen)).

### Playing from memory

`soundSlotStartMemory` is used only by the disc change screen of `src/main/game_movie.c`. That screen reads a table file of pointers, relocates them, and passes one of them to `soundSlotStartMemory(1, pointer)` for each prompt it shows, chaining a second prompt once the first has reached status 5. The disc can be out of the drive at that moment, so the prompts cannot stream. The value is the address of ADX data in memory: `soundAdxtSetParameter` is `ADXT_StartMem`. It calls the routine whose error messages name it `adxt_StartMem2` ("adxt_StartMem2: parameter error", "can't create sj (adxt_StartMem)") with the data address and the length `0x40000000`, so the player reads the stream straight from memory. The name of the wrapper hides this.

## 15. Volume ramps, the volume curve and the effect return level

### Ramps

Every level that moves over time is a `VolumeRamp` of four bytes, defined in `include/main/se_volume.h`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x0` | `s8` | `levelDelta` | Added to the level each frame, 0 when the ramp is still |
| `0x1` | `u8` | `set_level` | Not part of the ramp. Sound slots use it as their pause flag |
| `0x2` | `u8` | `target` | The level the ramp moves to |
| `0x3` | `u8` | `currentLevel` | The level now |

`seVolumeRampSet(ramp, level, step)` stores the target. A step of 0 jumps there, stops the ramp and returns the level, and the caller applies it at once. Otherwise it sets `levelDelta` to plus or minus the step, or leaves the ramp still when the level is already there, and returns -1. `seVolumeRampStep(ramp)` adds the delta and stops at the target, or at 0 and 127. It returns the new level, or -1 when the ramp did not move, so the frame step only talks to the hardware when something changed.

`soundSlotSetVolume(n, level, step)` uses this for the ADX slots. A negative level becomes the default slot level (127). Slot 0 is scaled by `master_volume` (always 127). The level is clamped to 127. When the ramp jumps, `soundSlotApply` sends the level at once. Otherwise the frame step does it.

### The volume curve

The CRI player takes its output volume in tenths of a decibel, from 0 (full) down to -999 (silent). `seVolumeCurve(level)` turns a level from 0 to 127 into that scale with the table `seVolumeCurveTable` of 36 values, one for every fourth level, and linear interpolation in between. Level 127 and above give 0.

| Level | 0 | 4 | 8 | 16 | 32 | 48 | 64 | 80 | 96 | 112 | 124 | 127 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Volume (0.1 dB) | -999 | -692 | -553 | -414 | -276 | -195 | -137 | -92 | -56 | -25 | -5 | 0 |

Half the level (64) is therefore about -14 dB, which sounds like a little less than half as loud. `soundSlotApply` passes the result to `ADXT_SetOutVol`. The movie player uses the same curve for Sofdec (`mwPlySetVolumeSofdec` in `src/main/moviePlayer.c`), so movies and ADX tracks follow the same loudness scale.

### The effect return level

The field `gSoundRecordBlock.effect_return_ramp` and the functions `soundEffectReturnSet`, `soundEffectReturnRamp` and `soundEffectReturnWrite` set the level at which the reverb effect of the SPU2 comes back into the mix.

`soundEffectReturnWrite(value)` writes the same value with `soundIopParam(1, 0x8010, register, value)` to four registers: `0xB80`, `0xC80`, `0xB81` and `0xC81`. In the numbering of Sony's sound library, `0xB80` and `0xC80` are the left and right effect return volumes (EVOL) of core 0, and the low bit selects core 1. `soundEffectReturnSet(value)` first reads the old value of `0xB80` with `soundIopParam(1, 0x8020, 0xB80)`. A negative value writes nothing. A value above `0x7FFF` is looked up in `gSoundVolumeCurve` and multiplied by `0x102`, any other value is written as it is. It returns the old value. `soundEffectReturnRamp(level, step)` looks a level above `0x7FFF` up the same way, starts the ramp of `effect_return_ramp` and writes the result when the ramp jumps. The frame step writes `level * 0x102` on every frame the ramp moves. Multiplying by `0x102` turns a level from 0 to 127 into a register value from 0 to about `0x7FFF`.

The lookup reaches outside its table. `gSoundVolumeCurve` is at `0x5491A8`, and `0x8000 + n` lands at `0x5511A8 + n`. That address holds `gXglJpegSdataParamWord` of `src/main/xgl_jpeg.c`, the word `0x0064280F`, whose four bytes are the real preset table.

| Preset | Byte | Register value | Reading |
| --- | --- | --- | --- |
| 0 | 15 | `0x0F1E` | Little reverb |
| 1 | 40 | `0x2850` | Medium reverb |
| 2 | 100 | `0x6468` | Strong reverb |
| 3 | 0 | 0 | No reverb |

The presets reach the mix in three ways.

- The leader's footsteps (`footstepCommand` with group 0) select the preset of the area under the foot whenever it changes ([section 11](#11-footsteps-and-area-reverb)). The room changes its echo as the leader walks from a corridor into a hall.
- Cue command 11 and the script native `fx` select a preset by number.
- The minigame calls `soundEffectReturnSet(0x8000)` (preset 0) and the title `soundEffectReturnSet(0x3265)` (a level of about 50).

All the field paths ramp with a step of 8, so a change takes up to 13 frames. `selectedPreset` in the cue state remembers the preset.

```mermaid
flowchart LR
    A["area id under the foot"] --> T["gSoundBankTagTable<br/>tag & 3"]
    N["native fx / cue op 11"] --> P
    T --> P["preset n"]
    P --> R["soundEffectReturnRamp<br/>(0x8000 + n, 8)"]
    R --> L["gSoundVolumeCurve[0x8000 + n]<br/>= 15, 40, 100 or 0"]
    L --> MR["effect_return_ramp"]
    MR -->|"each frame:<br/>level * 0x102"| W["soundEffectReturnWrite<br/>EVOL of both cores"]
```

The reverb itself (its type, delay and feedback) is set by SNDF or by the default of `libsd`. The EE code only changes the return level.

## 16. Sound in one frame

Sound work is spread over two places in each frame. The field loop `Game` in `src/main/gameLoop.c` runs the queues of the game, and `xglRenderFrame` in `src/main/xgl_render.c` runs the drivers. The loop of `Game` calls `xglSleep`, runs one step of the step stack, and then, while the loop flag `LOOP_FLAG_FRAME_ENABLED` is set, calls `musicQueueUpdate` and `soundCueUpdate` before the menu, scene and display updates.

`xglRenderFrame` calls `xglRenderMove`, then `soundApplySettings`, then `xglPadRead`. Every screen of the game goes through it, the menus and the title included, so the driver side runs on every frame.

`soundApplySettings` works in five steps.

1. For each of the four slots with a buffer, it steps the volume ramp and, when it moved, applies the level with `soundSlotApply`.
2. It steps `effect_return_ramp` and, when it moved, writes `level * 0x102` to the effect return registers.
3. It calls `soundDriverDrainEvents` of SNDF.
4. It calls `soundAdxmExecMain`, which runs the main server of the ADX library. The vertical blank callback runs `ADXM_ExecVint` on its own.
5. It walks the 63 voice channels and moves them through their states ([section 9](#9-playing-a-sound)).

```mermaid
sequenceDiagram
    participant Game as Game loop
    participant Ring as musicQueueUpdate
    participant Cue as soundCueUpdate
    participant Frame as xglRenderFrame
    participant Apply as soundApplySettings
    participant Drv as SNDF and CRI
    Game->>Ring: commands for slot 0
    Ring->>Drv: start, stop, set volume
    Game->>Cue: listener, fades, sources, ambience
    Cue->>Drv: soundCueStart (start or update)
    Game->>Frame: frame step
    Frame->>Apply: soundApplySettings
    Apply->>Drv: slot ramps (ADXT_SetOutVol)
    Apply->>Drv: effect return level
    Apply->>Drv: soundDriverDrainEvents, soundAdxmExecMain
    Apply->>Apply: advance channel states
```

A sound started in frame `n` is in state 0 until the end of that frame and asked about from frame `n + 1`. A stop requested in frame `n` reaches SNDF at the end of the same frame. A fade of the cue list moves its volume in `soundCueUpdate` and reaches SNDF at once, because `soundCueStart` with a handle sends the volume directly.

## 17. Pause, menus and scene changes

### The pause menu

`gameLoopStartMenuUpdate` in `src/main/gameLoop.c` handles START on the field.

| Event | Sound calls |
| --- | --- |
| Open | `musicQueuePause` (pause the music), `soundDriverSetOutputMode(1)` (pause SNDF), `soundSlotSetLevelIfStill(1, 1)` (pause slot 1 unless already paused), sound `0x1A` |
| Close (START again after 16 frames) | `musicQueueResume(16)` (resume the music with a fade of 8 frames), `soundDriverSetOutputMode(0)`, `soundSlotSetLevelIfStill(1, 0)`, sound `0x1A` |
| Soft reset while open | `musicQueueFadeStop(0)`, `soundDriverSetOutputMode(0)` |
| Change of party slot (button `0x10`) | `musicQueueResume(32)` (resume the music with a fade of 4 frames), `soundDriverSetOutputMode(0)`, sound 2 |

The sound `0x1A` belongs to exclusive group 0 ([section 9](#9-playing-a-sound)), so opening the menu also silences the system sounds that were still playing. The pause of SNDF stops ambient loops and footsteps where they are, and the resume lets them go on.

### Menus and terminals opened from the field

Three other screens are framed the same way: `soundDriverSetOutputMode(1)` and `soundSlotSetLevelIfStill(1, 1)` before, `soundDriverSetOutputMode(0)` and `soundSlotSetLevelIfStill(1, 0)` after, with the camera slots saved and restored around them (`cameraCaptureOrRestoreSlots`).

- The main menu, opened with TRIANGLE (`mainMenuRun`, called from `src/main/gameScene.c`).
- The save screen of a save point ([section 22](#22-save-points-and-other-terminals)).
- The shop screen of a shop terminal (same section).

The music on slot 0 keeps playing in these screens. Only SNDF and slot 1 are paused.

### Scene changes

The scene chain of `src/main/gameScene.c` treats sound at several of its steps.

| Step | Sound work |
| --- | --- |
| `gameResetRuntimeState` | Saves the cue list snapshot (which stops every voice), resets the music queue and the slots (`musicQueueReset`) and resets the cue list (`soundCueResetAtSystemReset`) |
| `gameWaitSceneLoad` | Leaving a field place (kind 0, 1 or 3) for an event place (kind 4, 5 or 6) sets loop flag `0x20000000` and fades the music out with step 8. Leaving a place of kind 4 or 5 clears the music queue, stops slot 0 and sets the music key to 0. Entering a place of kind 2 sets the key to 0 too |
| `gameSetupSceneMemory` | Kind 2 clears the music queue. Kinds 4, 5 and 6 save the cue list snapshot |
| `sceneRecordUpdate` | Loads the sound banks of the place and resets the cue list ([section 10](#10-field-banks-and-the-scene-resource-list)) |
| `gameSetupSceneNatives` | With the loop flag `0x20000000`, waits until the ring is empty and the ramp of slot 0 has stopped, so the fade out of the old music is complete before the new place starts |
| `gameStartPlaceMusic` | Plays the music of the place ([section 13](#13-music)) |
| `gameResetFlagsAndAdvance` path | Stops slot 1 unless the place is of kind 4, sends `scQueueDefaultRequest` (stops footsteps), then resets the cue list |

A battle started from the field uses the snapshot as well. `gameSuspendPlaceScript` stops the music at once (`musicQueueFadeStop(0)`), saves the cue list snapshot and plays sound `0x1F`, the sound of a battle that starts from the field. It also suspends the script threads of the place and prepares the battle ([Events](../scripting/events.md#battles-started-from-the-field)). The battle itself runs in `battleRequestRun` of `src/main/sb_vm.c`, which stops slot 1, sets it to full volume and passes 0 to `soundSlotSetDriverParam(1, ...)` before the battle, and stops slot 1, calls `soundDriverSetEnable(0, 0)` and passes 1 to `soundSlotSetDriverParam` after it. When the battle returns, `gameRunBattle` calls `soundDriverCheckStatus(0x13)` (which does nothing for a positive value), selects layout mode 0, reinstalls the map banks, restores the snapshot and plays the music key again with a fade in of `0x20`.

```mermaid
sequenceDiagram
    participant Field
    participant Cue as cue list
    participant Music as music queue
    participant Battle as battleRequestRun
    Field->>Music: musicQueueFadeStop(0)
    Field->>Cue: soundCueSnapshotSave<br/>(all voices stop)
    Field->>Field: sound 0x1F
    Field->>Battle: run the battle (mode 1)
    Battle-->>Field: result
    Field->>Field: soundLayoutModeSelect(0)
    Field->>Field: reinstall map banks (slot 16)
    Field->>Cue: soundCueSnapshotRestore<br/>(voices restart on old channels)
    Field->>Music: musicQueuePlay(key, -1, 0, 0x20)
```

## 18. The sound natives of scripts

The script module `sound` gives place and event scripts direct control over the sound code. Its 16 natives are in the table `gSbSoundNativeTable` of `src/main/sbSoundNatives.c` (17 entries with the terminator), except the two music natives, which are in `src/main/scriptStoredValue.c`. The full list with every argument is on [Natives](../scripting/natives.md#the-sound-module). This section says what each one does in the sound code.

| Native | C function | Sound work |
| --- | --- | --- |
| `setBGM` | `scriptBgmSet` | Stores the music key of the place ([section 13](#13-music)) |
| `changeBGM` | `scriptBgmChange` | Stores the key and plays it at once |
| `se` | `sbNativeSe` | `soundCueStart` with volume (default 127) and pan (argument plus 64, clamped to 0 to 127, centred when omitted). With the track flag, a number below 256 that already plays is reused (`soundChannelLookup`), and a cue record of kind 2 follows the voice |
| `seStop` | `sbNativeSeStop` | Cue command 1: releases a record by handle or id and stops its voice |
| `seFade` | `sbNativeSeFade` | A volume fade record from the current volume of the channel to the target, over the given ticks plus one, after a delay, optionally stopping the voice at the end |
| `sePan` | `sbNativeSePan` | The same for the pan, without the stop |
| `sePos` | `soundPointSourceCreate` | A point source: position, radius, volume at the source (default 127), volume at the edge (default 0), mono flag and a start flag. With the start flag a voice starts at once at volume 0 and pan 64, and the record keeps it |
| `seLine` | `soundLineSourceCreate` | A line source from a start point to an end point, with the normalised direction and the length kept in the record and the same further arguments |
| `seID` | `soundAreaAmbientCreate` | An area ambient record: sound, area id, level, pan and flags (default 3, fade in and fade out), active at once |
| `adxLoad` | `soundSlotLoadTrack` | Writes `mev/<name>` into the path buffer of a slot (`gSoundSlotTrackPaths`, four buffers of 64 bytes, default slot 1), pauses the slot, sets the default volume and starts `snd\adx\mev\<name>.adx` |
| `adxPlay` | `soundSlotPlayTrack` | Resumes the slot. Mode 2 also pushes an ADX slot record with the path, so the track survives a snapshot. Modes 1 and 2 clear the loop flag, so the track plays once |
| `adxFade` | `sbNativeAdxFade` | `soundSlotSetVolume` with level, step and slot (default 1) |
| `panMode` | `soundListenerModeSet` | Cue command 9: sets the listener mode |
| `panPos` | `soundListenerPlace` | Gets or creates the listener record and fills it: target (default -3, a fixed position), radius (default 10.0) and position. Then cue command 10 places the listener |
| `fx` | `soundReverbPresetSelect` | Cue command 11: selects a reverb preset |
| `roboFoot` | `sbNativeMapProbeRequest` | Probes the area under the leader. Mode 0 stops the footstep sounds (`scQueueDefaultRequest` sends mode -3). Modes 1 and 2 play a footstep of the leader's group with mode 0 or 1 |

`adxLoad` and `adxPlay` are a pair. `adxLoad` starts the track paused, so that it can buffer while the script prepares the scene, and `adxPlay` lets it go at the right moment. The default slot 1 is the slot of event voices and sound tracks, so music on slot 0 continues under them. `roboFoot` exists for the E.S., whose steps the scripts of E.S. scenes trigger themselves instead of the walking code.

```mermaid
sequenceDiagram
    participant Script
    participant Slot1 as ADX slot 1
    participant Cue as cue list
    Script->>Slot1: adxLoad(name): pause, default volume,<br/>start mev/name
    Note over Slot1: buffering while paused
    Script->>Slot1: adxPlay(1, 2): resume
    Script->>Cue: record of kind 8 (slot 1, path)
    Script->>Slot1: clear loop flag
    Note over Cue: snapshot keeps the track<br/>across a scene change
    Cue->>Cue: free the record at status 5
```

## 19. Events, movies and narrated scenes

### Event sound tracks

The real-time events of the game ([Cutscenes](../scripting/cutscenes.md)) take their voices and sound from one ADX track on slot 1. `xenoActorPlayAdxSound(fileName)` in `src/main/xenoActorAdxSound.c` starts it.

1. It copies the file name and cuts it at the first dot, so `name.ext` becomes `name`.
2. It builds `snd/adx/<name>.adx` and asks for the size of that file. When the file does not exist, nothing happens and the event runs silent.
3. It sets bit 4 of the stream flags of the disc block `gEventDesc` (word `+0x3F4C`), pauses slot 1, gives it the default volume and starts `snd\adx\<name>.adx`.
4. It waits with `xglSleep` until the status of slot 1 is 3 (playing), then resumes the slot.

The function blocks until the player really plays, so the first frame of the event and the first sample of its track start together. The loop flag of the player stays set, but none of the 70 event tracks of the discs carries a loop block, so each ends at its last sample. `xenoActorPlayBufferedAdx` (in the same file) only calls `xenoActorPlayAdxSound` with the name buffer `gXenoActorBufferA`, and the event viewer calls the same function with the buffer of the current event. `eventViewerSilenceSound` resumes slot 1, sets its volume to 0 and stops it, which the event viewer calls when an event ends. The fourth function of the file, `xglCdRingReadNoNotify`, is an empty completion callback of the disc ring and has nothing to do with sound.

While the event runs, `xenoActorEventAudioSyncStep` in `src/main/XenoActorEvent.c` compares the position of slot 1 in frames (`soundSlotPositionFrames(1)`) with the frame of the event and holds the picture when the sound runs more than two frames behind. The details are on [Cutscenes](../scripting/cutscenes.md#time-and-audio-sync). The event viewer (`src/main/EventViewer.c`) gives slot 1 a buffer of size 8. Its pause button (bit `0x800` of the pad, START) plays sound 26 and pauses or resumes slot 1 together with the event clock.

```mermaid
sequenceDiagram
    participant EV as EventViewer
    participant Adx as xenoActorPlayAdxSound
    participant Slot1 as ADX slot 1
    participant Ev as XenoActorEvent
    EV->>Adx: name of the event
    Adx->>Slot1: pause, default volume,<br/>start snd\adx\name.adx
    loop until status 3
        Adx->>Adx: xglSleep
    end
    Adx->>Slot1: resume
    loop every frame
        Ev->>Slot1: soundSlotPositionFrames(1)
        Ev->>Ev: hold the picture when<br/>sound is 3 frames behind
    end
    EV->>Slot1: eventViewerSilenceSound
```

### Other users of the slots

| Part | Slot | Sound work |
| --- | --- | --- |
| Narrated events (`src/main/NarrEv.c`) | 0 | A buffer of size 12. The narration plays on slot 0 and the scene goes on when the slot reaches status 5. Slot 0 is stopped at the end |
| The message movies of `src/main/messageRuntime.c` | 1 | Before a movie with a sound path, slot 1 is stopped and set to full volume. The track of the movie (its path with a prefix) starts on slot 1, and the layer ends when the slot reaches status 5. At the end the slot fades out with a step of 16 |
| The intermission screen (`src/main/game_movie.c`) | 1 | `sys\system08`, and the playlist `sys\system09` and `sys\system10` ([section 14](#playlists)) |
| The disc change screen (`src/main/game_movie.c`) | 1 | Spoken prompts played from memory ([section 14](#playing-from-memory)) |
| The movie list (`src/main/movieList.c`) | 0 | A buffer of size 8 |
| Sofdec movies (`src/main/moviePlayer.c`) | none | The movie sound goes through Sofdec, with the volume curve of [section 15](#15-volume-ramps-the-volume-curve-and-the-effect-return-level) |

## 20. Battle sound

A battle runs in overlay 2 and selects layout mode 1 at its start (`soundSlotSystemReset` in `src/ov02/battle_sound_slots.c`). The battle side of the sound code is described on [Battle engine](../game/battle-engine.md#battle-sound). This section gives the parts that meet the code of this page.

- Eight battle sound slots pair with bank slots 4 to 11 of the battle row ([section 6](#6-sound-numbers-and-bank-slots)). Party voice banks go to bank slots 4 to 6, enemy banks to 8 to 10, the bank of the current action to 11 and the sound bank of the battle map to 7. A sound of a battle slot is the first number of its bank slot plus an index (`firstVoice + n - 1` in `soundSlotVoiceStart`), started with `seVoiceStartDriver`.
- The banks are installed one at a time by `soundSlotLoadNext` with `seBankInstall`, and `soundSlotCurrentBankReady` waits until `seBankBusy` of the slot returns 0. It tests the end of a bank load. While the banks load, `soundSlotSystemInit` stops slot 1, calls `soundDriverSetEnable(0, 0)` and `soundSlotSetDriverParam(1, 1)`. When the last bank is in, the loader sets the parameter back to 0 and calls `soundDriverSetEnable(0, 1)`.
- `soundSlotSystemReset` keeps the party slots 0 to 2 when their roster entry has not changed, which works because the layout mode keeps their banks and saves their numbers ([section 7](#7-sound-layout-modes)).
- `unitSoundSlotRelease` releases a bank slot with `soundBankSlotRelease` when a unit leaves.
- Spoken lines of the characters stream from `bat_voice\<name><kind>` files on ADX slot 1. Both ADX slots get buffers of size 2 in `src/ov02/battle_scene.c`.
- `src/ov02/battleSoundNatives.c` holds the battle natives that start a keyed track on slot 0 (full volume, step 15) or slot 1 (full volume at once), wait for slot 1 to leave the statuses 5 and 6, select a layout mode (`batSndMode`, the only way to reach modes 2 and 4) and start an entry of the face cut-in table with its caption (`batCaption`).
- The face cut-ins of `src/ov02/kaogura.c` install a sample callback on the player of slot 1 (`gSoundVoices[4]` is its handle) that averages eight samples, and read `soundVoiceGetLevel` of the same player while a voice plays. `soundVoiceGetLevel` does not measure a loudness: it reads the two counters of the player that `soundVoiceGetTime` (`ADXT_GetTime`) reads through the same inner routine, the samples played and the sample rate, and returns the play time in hundredths of a second. `faceCutInsUpdate` turns it into frames at 30 per second (× 30 / 100) and passes it to `captionPlayIndex`, so the voice time drives the caption of the cut-in like the frame stamp of a movie. Sound `0x27` plays when a face picture has been decoded.
- `src/ov02/sound_effect.c` wraps the slot system: each of its functions first runs `soundSlotSystemInit` once (`seInitOnce`), and `seReleaseIfReady` polls the loader.

The E.S. battles run through `battleRequestRun` in `src/main/sb_vm.c`, which handles slot 1 and the driver switch around the battle in the same way ([section 17](#17-pause-menus-and-scene-changes)).

## 21. The minigame and the title

### The minigame of overlay 4

The minigame of overlay 4 ([Minigame](../game/minigames/hakox.md)) uses its own layout. Its start in `src/ov04/minigame_main.c` selects layout mode 3, which releases bank slots 4 to 47 and switches to the third boundary row, and sets the effect return level to preset 0 with `soundEffectReturnSet(0x8000)`. Then it loads bank 4 and plays a first sound.

`soundBankLoad(bank, file, useLoaded)` reads a bank file of the overlay (or takes the file that is already loaded), installs it with `seBankInstall(bank + 0x100, data)`, waits on `seBankBusy` and frees the file. Adding `0x100` keeps the bank slot equal to the bank number. Banks 10 to 13 are installed later during play from file data that is already in memory.

ADX slot 0 gets a buffer of size 2 at the fixed address `0xA2E392`. `musicPlay` in `src/ov04/text_util.c` plays one of two tracks on it, `M55` or `M09`, at full volume, and `soundDefaultSlotReset` fades it out with a step of `0x1E`. The voices of the minigame (`src/ov04/voice.c`) are bank sounds started with `seVoiceStartDriver`. Each voice of banks 0 to 3 may start at most twice (`VOICE_START_LIMIT`), so the same line is not repeated over and over. At its end the minigame resets the slots and all channels.

### The title

The title screen of overlay 1 (`src/ov01/title.c`) sets the master volume to `0x3265` (`soundEffectReturnSet`) and gives slot 0 a buffer of `0x80000` bytes right after its model and motion files. After 150 frames it stops slot 0, starts `M78`, sets its volume to 0 and ramps it to 96 with a step of 1, so the title music fades in over 96 frames. Moving the cursor plays sound 1 and accepting plays sound 2. On leaving, the buffer of slot 0 is taken back (`soundWorkSource(0, 0, 0)`).

## 22. Save points and other terminals

`src/main/terminalObject.c` holds the save point and three other terminal objects of the field. Its update `terminalUpdate` runs them. `servicePointCreate` in `src/main/playerController.c` creates them: it gives each object one of four model ids (`0x02040189` to `0x0204018C`, one per row), half the game scale as its range and `terminalUpdate` as its update. The row of the object (`terminalRow`, 0 to 3) selects what it is.

| Row | What it opens | Through |
| --- | --- | --- |
| 0 | The save screen | `saveScreenRun(0)` |
| 1 | A screen run by `sceneListRun` in `src/main/sceneList.c`, which ends by entering the place chosen on it (`sceneEnterWithReturn`). It is the scene list of the U.M.N. point (see [The shop screen and the U.M.N. scene list](../game/shop.md)) | `sceneListRun` |
| 2 | Nothing | |
| 3 | The shop screen, which reads the shop file named by the object | `shopOpenGuarded(voiceId)` in `src/main/shopScreen.c` |

Every frame the update does the following.

1. It measures the distance from the leader to the object. Outside the range (`halfScale`) it clears the bit "inside".
2. Inside the range, when the bit was clear, it plays sound `0x19`, starts the spin of the effect at `0.6283185` (one tenth of a turn per frame) and, for a save point, calls `battleEntriesResetToMax`. Then it sets the bit.
3. While the leader is inside, an effect record is spawned every 30 frames from the position, rotation and scale of the object and the row of `gTerminalRingTable`.
4. The spin rate decays by `0.95` each frame down to `0.10471975` (one sixtieth of a turn per frame) and is added to the angle of the effect.
5. After an optional wait, when no menu or event blocks it (loop flags `0x04000800`), the leader can interact (flag `0x400000`), is inside and CIRCLE (`0x20`) is pressed, the screen of the row opens.

Rows 0 and 3 wrap their screen in the same frame as the main menu: camera slots saved, `soundDriverSetOutputMode(1)` and `soundSlotSetLevelIfStill(1, 1)` before, the reverse after. Row 1 has no such frame, because `sceneListRun` enters a new place.

```mermaid
flowchart TD
    U["terminalUpdate"] --> D{"leader within<br/>halfScale?"}
    D -->|no| C["clear 'inside'"]
    D -->|"yes, just entered"| E["sound 0x19, spin 0.628<br/>row 0: battleEntriesResetToMax"]
    D -->|"yes"| I["inside"]
    E --> I
    I --> S["every 30 frames:<br/>spawn effect record"]
    S --> P{"CIRCLE pressed and<br/>leader may interact?"}
    P -->|"row 0"| R0["pause SNDF and slot 1<br/>saveScreenRun(0)<br/>resume"]
    P -->|"row 1"| R1["sceneListRun"]
    P -->|"row 3"| R3["pause SNDF and slot 1<br/>shopOpenGuarded(id)<br/>resume"]
```

The other helpers of the file restart the effect of the object with a new kind (`terminalRestartEffect`, called from `src/main/stepMove.c`) and switch its scale between 1.0 and 5.0 (`terminalScaleSelect`, called from a native of `src/main/find_native_method.c`). Sound plays only a small part here, and the page that owns the objects is [Map units](../game/map-units.md).

## 23. The other natives of databaseNatives.c

`src/main/databaseNatives.c` holds mostly code other than sound.

| Function | What it is |
| --- | --- |
| `xglFontSelectFinalCallback(mode)` | Flushes the font and selects the final packet callback of slot 19 of the render state block: `njPlaneDrawMessageZTest` for mode 1, `njPlaneDrawMessage343` otherwise. The pause menu, the event viewer and the movie screens call it |
| `gameClearRuntimeFlag` | Clears the word `gGameLoopRuntimeFlag[0]` |
| `sbNativeSegAddrOn` | The native `addrOn` of the module registered as `seg`: plays the movie of message text 340, 341 or 342 and plays sound 12 or 39 when the stored kind of the row changes |
| `sbNativeSegGetAddrOn`, `sbNativeSegGetComplete` | The natives `getAddrOn` and `getComplete` of the same module |
| `sbNativeDatabaseSetFlag`, `sbNativeDatabaseGetComplete` | The natives `setFlag` and `getComplete` of the module `database` |
| `sbNativeModelViewerSetFlag` | The native `setFlag` of the module `modelviewer` |

The tables that register these natives are in `src/main/segmentFile.c`, and the natives are described on [Natives](../scripting/natives.md#the-seg-database-and-modelviewer-modules). The table that these natives read holds the rows of the Database and Segment File screens ([The Database and the Segment File](../game/database-and-segment-file.md)).

## 24. Common sound numbers

The master bank in slot 0 holds the sounds that every screen uses. The game starts them by number, mostly with `seVoiceStartDefault`. The table counts the calls with a constant number in the source and gives the use that the callers show.

| Number | Calls | Where it is used |
| --- | --- | --- |
| 1 | 45 | The cursor moves, an option is toggled |
| 2 | 64 | A choice is confirmed |
| 3 | 29 | An action is refused (the "else" branch of a confirm) |
| 6 | 15 | The SQUARE actions of the menus, the start of a save gauge |
| 7 | 18 | A prompt or a page opens |
| 8 | 50 | A screen or a list is left |
| 10 | 8 | Menu sounds of several screens |
| `0x0B` (11) | 4 | The start of the shop and of the travel screen |
| `0x19` (25) | 1 | The leader enters the range of a save point or terminal |
| `0x1A` (26) | 6 | A menu window opens or closes, the event viewer pauses |
| `0x1E` (30) | 6 | Menu sounds of several screens |
| `0x1F` (31) | 1 | A battle starts from the field |
| `0x27` (39) | 2 | A face picture is ready, a movie row is marked |

Numbers 1 to 18 belong to the first range of slot 0 in every layout mode, so these sounds work in the field, in battle and in the minigame alike.

## 25. Quirks in the code

- **The group table is too short.** `soundCueStart` looks up the exclusive group for any number below `0x40`, but `soundCueGroupTable` has 56 entries. Numbers 56 to 63 read the first bytes of `soundLayoutMemoryPairs` that follows it, which are bytes of pointers.
- **The free channel search runs off the table.** When all 63 voice channels are busy, the search ends with channel 64 and writes its state word past `channelStates`, into the first slot record.
- **Pan from an angle.** `soundPanAngleFromOffset` returns how far round a sound is (0 in front, 127 behind) and the same value for left and right. The point and line sources pass that value as a pan, so a sound to the left and one to the right sound alike.
- **Steps of other units ignore the pan.** `footstepCommand` computes the pan angle of the step and then starts the voice with the fixed pan 64.
- **A level of 127 overflows the effect return.** The frame step writes `level * 0x102` to the effect return registers without a check. Level 127 gives `0x80FE`, above the `0x7FFF` that `soundEffectReturnSet` treats as the limit. No preset reaches it (the largest is 100).
- **The presets are read through a foreign array.** `gSoundVolumeCurve[0x8000 + n]` lands in a data word of `src/main/xgl_jpeg.c`. The pair lists of the layout modes sit in the same file.
- **Bank slot ranges beyond the layout.** `soundBankSlotRelease(-1)` and `(-2)` release bank slots up to 47 although no layout mode uses more than 22.
- **Two banks in one range.** In the minigame row, bank slots 4 and 9 both start at `0x40`.
- **The tone path is dead.** `seVoiceStart` sends ids tagged `0x1xxxxxxx` to `soundToneStart`, but its only caller, `seVoiceStartDefault`, is always called with small sound numbers.
- **Unused functions.** `seBankLoadNumbered`, `soundChannelAssignDefault`, `soundSlotsCreateAll`, `soundSlotStartKey`, `sndfDriverReset`, `soundDriverSetVector` and `soundDriverNoop` have no callers.
- **A status check that never fires.** `gameRunBattle` calls `soundDriverCheckStatus(0x13)`, which only acts on a negative value.
- **A duplicated word.** The music key at `0x3E4860` is declared both as a field of the game loop block (`musicKey`) and as the array `gScriptBgmNumber`.
- **Data of other parts.** `src/main/sound_driver.c` also holds `xglIntcSlotMap` and the timer words `intrTimerActive`, `intrTimerStart` and `intrTimerAccum` of the interrupt code, and the work words `gIoRpcCallBlock` of the IOP call code.
- **An odd buffer address.** The minigame gives ADX slot 0 a work buffer at `0xA2E392`, an address that is not aligned to 64 bytes.
- **A music reset stops every slot.** The music queue only controls slot 0, but `musicQueueReset` stops and reopens all four slots, so a reset of the music also stops an event track on slot 1.
