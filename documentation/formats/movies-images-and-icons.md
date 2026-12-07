# Movies, images and icons

Xenosaga Episode III shows its pre-rendered scenes as CRI Sofdec movies
(`.sfd`), 39 files that hold 1 hour, 50 minutes and 23 seconds of video at
512 by 320 pixels. Each story movie can have a caption file next to it, and
so can each real-time event and each spoken battle line. These caption files
are plain text with one timed line per caption, and one of them uses a second,
positioned cue format that can also show a picture.

The still pictures of the game are JPEG files, 1,286 of them. They are the
pictures of the Database and of the Memory Code, the faces of the battle
cut-ins, the synopsis shown when a saved game is loaded, the pictures of the
narrated episodes, the intermission pictures and the game over screen. The
game decodes them with its own baseline JPEG decoder, which runs on the main
processor with help from the vector unit VU0. Four PNG files with an alpha
channel hold the title pictures, the frame of the synopsis and one picture of
a captioned movie.

The last two formats of this page belong to the memory card. `mnu\us\icon.bin`
is the template of a save folder, with the `icon.sys` description and the 3D
icon `system.ico` that the console browser shows. The picture shown next to
each save in the game's own save screen is a JPEG made by the game at save
time, with a fixed header that is stored in the executable.

Every layout on this page was checked by a parser on all files of its kind.
The page says on how many files each statement was checked. Paths are archive
paths written the way the game writes them, with `\`. How the game plays the
movies and the event captions is described in
[Cutscenes and movies](../scripting/cutscenes.md), the screens that show the
pictures in [Title and boot](../game/title-and-boot.md) and
[Database viewer](../game/database-viewer.md), and the save folder in
[Save data](../architecture/save-data.md).

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [1. Files at a glance](#1-files-at-a-glance)
- [2. Sofdec movies](#2-sofdec-movies)
  - [2.1 Where they are and who starts them](#21-where-they-are-and-who-starts-them)
  - [2.2 The program stream](#22-the-program-stream)
  - [2.3 The Sofdec header pack](#23-the-sofdec-header-pack)
  - [2.4 The CRI tag pack](#24-the-cri-tag-pack)
  - [2.5 Annotated start of a movie](#25-annotated-start-of-a-movie)
  - [2.6 The video stream](#26-the-video-stream)
  - [2.7 The audio stream](#27-the-audio-stream)
  - [2.8 How the game plays a movie](#28-how-the-game-plays-a-movie)
  - [2.9 The title clips](#29-the-title-clips)
  - [2.10 Statistics](#210-statistics)
  - [2.11 All movies](#211-all-movies)
- [3. Caption files](#3-caption-files)
  - [3.1 Where they are](#31-where-they-are)
  - [3.2 The text format](#32-the-text-format)
  - [3.3 Times](#33-times)
  - [3.4 Annotated example](#34-annotated-example)
  - [3.5 From the file to the screen](#35-from-the-file-to-the-screen)
  - [3.6 Battle captions](#36-battle-captions)
  - [3.7 The cue format](#37-the-cue-format)
  - [3.8 Statistics and oddities](#38-statistics-and-oddities)
  - [3.9 All event captions](#39-all-event-captions)
- [4. JPEG pictures](#4-jpeg-pictures)
  - [4.1 The families](#41-the-families)
  - [4.2 The structure of the files](#42-the-structure-of-the-files)
  - [4.3 What the game decoder accepts](#43-what-the-game-decoder-accepts)
  - [4.4 Annotated example](#44-annotated-example)
  - [4.5 Quality and tables](#45-quality-and-tables)
  - [4.6 How each family is used](#46-how-each-family-is-used)
  - [4.7 Duplicates](#47-duplicates)
  - [4.8 JPEG pictures inside credit.bin](#48-jpeg-pictures-inside-creditbin)
- [5. PNG pictures](#5-png-pictures)
- [6. icon.bin, the save folder template](#6-iconbin-the-save-folder-template)
  - [6.1 Layout](#61-layout)
  - [6.2 icon.sys](#62-iconsys)
  - [6.3 system.ico, the 3D icon](#63-systemico-the-3d-icon)
  - [6.4 How a save folder is made](#64-how-a-save-folder-is-made)
- [7. The save thumbnail](#7-the-save-thumbnail)
- [8. Files the code names that are not on the discs](#8-files-the-code-names-that-are-not-on-the-discs)
- [9. Open questions](#9-open-questions)
- [Source files](#source-files)

## 1. Files at a glance

The game data is stored in archive groups. Group 00 holds the common data and
is identical on both discs. Group 10 holds the story data of disc 1 and group
20 the story data of disc 2. The archives and their directory are described in
[Files and resources](../architecture/files-and-resources.md). None of the
files of this page is packed, so the sizes below are the sizes on the disc and
in memory. A file of group 00 exists on both discs with the same bytes and is
counted once.

| Format | Directory | Files | Bytes | Groups | Read by |
| --- | --- | ---: | ---: | --- | --- |
| Sofdec movie | `mov\` | 39 | 4,271,177,728 | 00 (3), 10 (15), 20 (21) | `moviePlayerStartFile` (`src/main/moviePlayer.c`) and the CRI Sofdec library |
| Movie captions, text format | `mov\us\` | 28 | 55,003 | 10 (13), 20 (15) | `captionLoadFile` and `caption_convert` (`src/main/game_movie.c`) |
| Movie captions, cue format | `mov\us\s020000.txt` | 1 | 4,411 | 10 | `captionConvertMono` (`src/main/game_movie.c`) |
| Picture of a cue caption | `mov\us\w09.png` | 1 | 98,342 | 10 | `captionParseRecord` |
| Event captions | `evt\us\` | 54 | 55,800 | 10 (36), 20 (18) | `captionLoadFile`, called by `src/main/EventViewer.c` |
| Battle captions | `mov\us\bat\` | 96 | 10,335 | 00 | `faceCutInStart` and `caption_begin` (`src/ov02/kaogura.c`) |
| JPEG, battle faces | `bat\bat_face\` | 21 | 201,053 | 00 | `faceCutInStart` (`src/ov02/kaogura.c`) |
| JPEG, Memory Code | `jpg\` | 348 | 3,718,858 | 00 | `src/main/dataMode.c` |
| JPEG, Database entries | `jpg\us\` | 680 | 7,010,331 | 00 | `src/main/dbEntryViewer.c` |
| JPEG, intermission | `mnu\intm\` | 10 | 1,042,960 | 00 | `intermissionScreenRun` (`src/main/game_movie.c`) |
| JPEG, synopsis | `mnu\syno\` | 71 | 2,030,697 | 00 | `synopsisLoad` (`src/main/game_movie.c`) |
| JPEG, narrated episodes | `mnu\pse\EP1\`, `mnu\pse\EP2\` | 145 | 12,088,209 | 00 | the `#IMG_READ` command of `src/main/NarrEv.c` |
| JPEG, test picture | `mnu\pse\test.jpg` | 1 | 130,179 | 00 | nothing |
| JPEG, scene list | `mnu\umn\` | 8 | 43,284 | 00 | `src/main/sceneList.c` |
| JPEG, game over and Database wall | `mnu\us\gameov1.jpg`, `mnu\us\wall.jpg` | 2 | 52,115 | 00 | `gameOverScreen`, `src/main/modelViewer.c` |
| PNG, title and synopsis frame | `mnu\titlebg.png`, `mnu\us\title1.png`, `mnu\us\syno.png` | 3 | 107,627 | 00 | `src/ov01/title.c`, `synopsisLoad` |
| Save folder template | `mnu\us\icon.bin` | 1 | 13,056 | 00 | the save screen (`src/main/saveScreen.c`) and `src/main/xgl_mc_request.c` |
| Save thumbnail | inside the save image | | at most 4,096 | | `saveThumbnailEncode` and `saveThumbnailDecode` (`src/main/saveScreen.c`) |

The directory `us` in a path is the language directory. The code never writes
it: it writes `xx` or leaves two characters free and fills them with
`xglGetLanguageCode` before the file is opened. The discs of this version
carry only `us`.

The JPEG pictures of `mnu\credit.bin` (four pictures) and of
`mnu\diskchg.bin` are stored inside packs with an offset table. The packs
themselves belong to the menu files, but the four credit pictures are
described in [section 4.8](#48-jpeg-pictures-inside-creditbin) because they
are ordinary JPEG files.

Each kind of file has its own reader. The movies go to the CRI Sofdec
library, which reads the stream from the disc, decodes the video in software
and plays the sound. The game hands it a file key and uploads the finished
frames. The caption files are converted in place into small records that are
stepped by the frame number of the movie, the event or the voice line. The
JPEG files are decoded by `xglJpegDecode` in `src/main/xgl_jpeg.c` into 32-bit
pixels. The PNG files go through the PNG reader of the executable
(`pngContextInit`, `pngContextReadInfo` and `pngContextReadImage`). The icon
template is not decoded at all. The game copies parts of it to the memory
card, and the browser of the console draws the icon.

The diagram below shows which code reads each kind of file.

```mermaid
flowchart LR
    subgraph disc["Files on the discs"]
        SFD["mov\*.sfd<br/>39 movies"]
        MCAP["mov\us\*.txt<br/>29 caption files"]
        ECAP["evt\us\*.txt<br/>54 caption files"]
        BCAP["mov\us\bat\*.txt<br/>96 caption files"]
        JPG["*.jpg<br/>1,286 pictures"]
        PNG["*.png<br/>4 pictures"]
        ICON["mnu\us\icon.bin"]
    end
    SFD --> MP["moviePlayerStartFile<br/>CRI Sofdec library"]
    MCAP --> CAP["captionLoadFile<br/>caption_convert, captionConvertMono"]
    ECAP --> CAP
    BCAP --> KAO["faceCutInStart<br/>caption_begin (OV02)"]
    MP --> MOV["moviePlayWithCaptions<br/>script native mpeg2"]
    CAP --> MOV
    CAP --> EVT["event player<br/>EventViewer.c"]
    JPG --> JD["xglJpegDecode"]
    PNG --> PD["pngContextReadImage"]
    JD --> SCR["Database, Memory Code, synopsis,<br/>intermission, game over, battle faces,<br/>narrated episodes, scene list"]
    PD --> TIT["title screen, synopsis frame,<br/>picture cue of s020000"]
    ICON --> SAVE["save folder<br/>icon.sys and system.ico"]
    ENC["xglJpegEncode<br/>headerALL"] --> THUMB["save thumbnail<br/>in the save image"]
```

## 2. Sofdec movies

### 2.1 Where they are and who starts them

The 39 `.sfd` files of `mov\` hold all the full-motion video of the game,
198,494 frames or 1 hour, 50 minutes and 23 seconds. Three of them are the
title clips `titlebg1.sfd`, `titlebg2.sfd` and `titlebg3.sfd` in group 00,
40 seconds each. The other 36 are story movies. The 15 of disc 1 (group 10)
last 40 minutes and 42 seconds together, the 21 of disc 2 (group 20) 1 hour,
7 minutes and 41 seconds. No story movie exists on both discs.

The story movies are named `s` plus six digits, for example `s000300` or
`s083410`. The digits rise with the story. Disc 1 holds `s000300` to
`s073600` and disc 2 holds `s080022` to `s100900`. Two names stand apart:
`s110200` (25 seconds) is on disc 1 and `s110100` (21 seconds) on disc 2. The
same six-digit numbers name the event caption files of `evt\us\`, so the
movies and the real-time events share one numbering of the scenes.

The game plays a story movie when a scene script asks for it. The script
native `mpeg2` calls `moviePlayWithCaptions(name)` in
`src/main/game_movie.c` ([Cutscenes and movies](../scripting/cutscenes.md)).
The name of each of the 36 story movies appears in exactly one script of the
scene scripts `cf\us\*.sb`, and every one of these scripts names only one
movie: `s000300` is played by `cf\us\7005.sb`, `s100120` by `7560.sb`,
`s110200` by `7710.sb` and so on (the full list is in
[section 2.11](#211-all-movies)). The scripts are numbered from 7005 to 7710
in story order. The three title clips are named by no script. The title
screen of OV01 plays them in a loop ([section 2.9](#29-the-title-clips)).

### 2.2 The program stream

A Sofdec file is an MPEG-1 program stream cut into packs of 2,048 bytes, the
size of a disc sector. Every file is a whole number of sectors, and every
sector but the last is one pack. The last sector holds the MPEG end code
`00 00 01 B9` followed by 2,044 bytes of `FF`. A pack starts with a 12-byte
pack header and then holds one or more packets, which together fill the pack
exactly.

| Offset in the pack | Size | Contents | Value in all 39 files |
| --- | --- | --- | --- |
| 0x00 | 4 | Pack start code | `00 00 01 BA` |
| 0x04 | 5 | System clock reference (SCR), MPEG-1 form (first nibble 2) | rises from pack to pack |
| 0x09 | 3 | Mux rate in units of 50 bytes per second, with marker bits | 267,138, which is 13,356,900 bytes per second |
| 0x0C | | Packets: a start code `00 00 01`, a stream id, a 16-bit length, then the body | |

The streams of the packets are few. Every file uses the same five stream ids
and nothing else. This was checked on every pack of the 39 files, 2,085,497
packs in all.

| Stream id | Name | Use |
| --- | --- | --- |
| `BB` | System header | Packs 0 and 1 only. Pack 0 announces the audio stream, pack 1 the video stream |
| `BE` | Padding stream | Fills the rest of a pack with `FF` |
| `BF` | Private stream 2 | Packs 2 and 3 only: the Sofdec header and the CRI tags |
| `C0` | MPEG audio stream 0 | Carries the ADX sound, not MPEG audio |
| `E0` | MPEG video stream 0 | The MPEG-1 video |

The first four packs are the same kind of pack in every file. From pack 4 on,
a pack holds one of three packet layouts: a video packet that fills the
pack, a video packet followed by padding, or an audio packet followed by
padding. No pack mixes audio and video.

| Pack | Packets | Contents |
| --- | --- | --- |
| 0 | `BB`, `BE` | System header `88 27 05 06 20 FF C0 C0 04`: rate bound 267,138, one audio stream, fixed bit rate flag, no video stream, then stream `C0` with a buffer of 4 units of 128 bytes |
| 1 | `BB`, `BE` | System header `88 27 05 02 21 FF E0 E0 2E`: no audio stream, one video stream, then stream `E0` with a buffer of 46 units of 1,024 bytes |
| 2 | `BF` | The Sofdec header, a 2,030-byte body ([section 2.3](#23-the-sofdec-header-pack)) |
| 3 | `BF`, `BE` | The CRI tags ([section 2.4](#24-the-cri-tag-pack)) |
| 4 to last but one | `E0`, or `E0` and `BE`, or `C0` and `BE` | The audio and video streams, interleaved |
| last | none | End code `00 00 01 B9` and `FF` fill, without a pack header |

The packets of the two elementary streams carry the MPEG-1 buffer field
(`40 04` for audio, `60 2E` for video, the same sizes as in the system
headers) and time stamps. The first audio packet and the first video packet
both have a presentation time stamp of 0, and the first video packet a
decoding time stamp of 0 as well. The SCR of every pack is larger than the one
before it in all 39 files.

The diagram shows the order of the packs in a file.

```mermaid
flowchart LR
    P0["pack 0<br/>BB system header<br/>audio stream C0"] --> P1["pack 1<br/>BB system header<br/>video stream E0"]
    P1 --> P2["pack 2<br/>BF Sofdec header<br/>2,030 bytes"]
    P2 --> P3["pack 3<br/>BF CRI tags<br/>BE padding"]
    P3 --> P4["packs 4 ...<br/>E0 video<br/>C0 ADX audio"]
    P4 --> PE["last sector<br/>00 00 01 B9<br/>FF fill"]
```

### 2.3 The Sofdec header pack

Pack 2 holds one private stream 2 packet with a body of 2,030 bytes. The body
is the Sofdec header: the version of the multiplexer, the file name, the
playing times and one record for each stream of the file. The table gives the
layout, checked on all 39 files. Offsets are from the start of the packet
body, which is file offset 0x1012.

| Offset | Size | Type | Contents | Values on the discs |
| --- | --- | --- | --- | --- |
| 0x00 | 14 | bytes | Zero | 0 in all files |
| 0x0E | 24 | text | Format name, padded with spaces | `SofdecStream` |
| 0x26 | 2 | bytes | Format version | `02 15` |
| 0x28 | 6 | bytes | Zero | 0 |
| 0x2E | 12 | text | File name in 8.3 form, padded | for example `s000300 .sfd` |
| 0x3A | 12 | text | Date and time of the multiplexing, `YYYYMMDDhhmm` | 2006-01-02 to 2006-07-03 |
| 0x46 | 8 | bytes | Zero | 0 |
| 0x4E | 32 | text | Multiplexer name | `SFM Ver.2.21 2003-08-27 CRI-MW  ` |
| 0x6E | 48 | bytes | Constant block, not identified | the same in all files, starts `00 08 00 00 00 00 00 00 02 00 00 00 00 08` |
| 0x9E | 4 | bytes | Not identified | `03 01 01 01` |
| 0xA2 | 4 | u32 BE | Mux rate in bytes per second | 13,356,861 |
| 0xA6 | 4 | u32 BE | Length of the audio in milliseconds | equal to the ADX sample count divided by 48 in all 39 files |
| 0xAA | 4 | u32 BE | Length of the video in milliseconds | within 1 ms of frames × 1001 / 30 in 28 files and within 2 ms in the other 11 |
| 0xAE | 4 | u32 BE | Number of video frames | equal to the number of pictures in the stream in all 39 files |
| 0xB2 | 188 | bytes | Zero | 0 |
| 0x16E | 64 | record | Stream record of the private stream itself | name `<SFM_P2>.TMP`, a date, stream id `BF` |
| 0x1AE | 64 | record | Stream record of the video | name `s000300.sfv`, the date of the video stream, stream id `E0`, then `00 FF FF 20 01 40 04 01 00 00 10 00 0F 03` |
| 0x1EE | 64 | record | Stream record of the audio | name `s000300.sfa`, stream id `C0`, then `00 00 02 80 BB` |
| 0x22E | 1,472 | bytes | Zero | 0 in all files |

The three stream records share one layout, checked on all 39 files.

| Offset in the record | Size | Contents |
| --- | --- | --- |
| 0x00 | 12 | Name of the source stream in 8.3 form, padded with spaces (`<SFM_P2>.TMP`, `NAME.sfv`, `NAME.sfa`) |
| 0x0C | 12 | Date and time of the source stream, `YYYYMMDDhhmm` |
| 0x18 | 1 | Stream id: `BF`, `E0` or `C0` |
| 0x19 | 39 | Parameters of the stream. Zero for `BF`. `00 FF FF 20 01 40 04 01 00 00 10 00 0F 03` and zeros for the video. `00 00 02 80 BB` and zeros for the audio |

The stream records name the two source files that were multiplexed: a video
elementary stream `.sfv` and an audio stream `.sfa`. Inside the video record
the bytes `20 01 40` are the picture size in the packing of an MPEG sequence
header, 512 by 320. Inside the audio record `02` is the number of channels and
`80 BB` the sample rate 48,000 in little-endian order, while the other
numbers of the header are big-endian. The date at 0x3A of the header is
the date of the multiplexing, the date inside the video record the date of
the video stream. The video streams date from 2005-10-21 (`s110200`) to
2006-07-03 (`s100900`). The multiplexing dates fall on five days:
2006-01-02 (the three title clips), 2006-06-01 (10 movies), 2006-06-07 (12),
2006-06-14 (13) and 2006-07-03 (`s100900` alone).

The game does not read this header. The CRI library reads it when the movie
starts.

### 2.4 The CRI tag pack

Pack 3 holds a second private stream 2 packet, 576 bytes long in every file,
followed by padding. Its body is a list of text tags written by the CRI tools,
each a NUL-terminated name followed by NUL-terminated fields padded with
spaces. The list starts with `CRITAGS` and ends with `SFVFTRE` and
`CRITAGE`. The fields that could be compared with the stream agree with it in
all 39 files.

| Tag | Fields found | Meaning |
| --- | --- | --- |
| `CRITAGS`, `SFVFTRS`, `SFV` | lengths in decimal text | Start of the tag list and of the video tags |
| `SFV:TOP` | `000:00:00:00`, `0V029970`, the frame count, `IPB` | Start time code, frame rate 29.97, number of frames, picture types used |
| `SFV:DCD` | the frame count and 0 | Not identified further |
| `SFV:ECD` | `CRI_SVE 3.81CRI`, `512`, `320`, `V0`, the number of the last frame, two bit rates, then encoder settings | Encoder name, picture size, the last frame (frames minus 1 in all 39 files) and the target bit rate. The 15 movies of disc 1 give 7,000,000 bits per second, the 21 movies of disc 2 and the 3 title clips 6,000,000 |
| `TMPGLib 1.95.14` | | Name of a second encoder library, the same in every file |
| `SFV:SRC` | `512`, `320`, `29970`, the frame count | Size and frame rate of the source |
| `SFV:BTM` | `Sofdec Elem Stm` | End of the video tags |
| `SFVFTRE`, `CRITAGE` | `0000000` | End of the list |

The tag list of every file also contains the bytes `00 00 01 B7`, the MPEG
sequence end code, between `SFV:BTM` and `SFVFTRE`. The real sequence end code
of the video is at the end of the `E0` stream.

### 2.5 Annotated start of a movie

`mov\s080350.sfd` of group 20 is the shortest movie: 5,967,872 bytes, 2,914
sectors, 240 frames or 8 seconds. Its first two packs are shown below with
their meaning.

```text
000000  00 00 01 BA                    pack start code
000004  21 00 01 00 01                 SCR 0 (MPEG-1 form)
000009  88 27 05                       mux rate 267,138 x 50 bytes per second
00000C  00 00 01 BB 00 09              system header, 9 bytes follow
000012  88 27 05                       rate bound 267,138
000015  06                             audio bound 1, fixed bit rate
000016  20                             video bound 0
000017  FF                             reserved
000018  C0 C0 04                       stream C0, buffer 4 x 128 bytes
00001B  00 00 01 BE 07 DF              padding stream, 2,015 bytes of FF follow
...
000800  00 00 01 BA 21 00 01 00 1D 88 27 05
00080C  00 00 01 BB 00 09 88 27 05
000815  02                             audio bound 0, fixed bit rate
000816  21                             video bound 1
000817  FF
000818  E0 E0 2E                       stream E0, buffer 46 x 1,024 bytes
00081B  00 00 01 BE 07 DF              padding
```

Pack 4 at 0x2000 is the first audio pack. Its packet starts with the buffer
field and a presentation time stamp of 0, and its body starts with the ADX
header ([section 2.7](#27-the-audio-stream)).

```text
002000  00 00 01 BA 21 00 01 00 6F 88 27 05
00200C  00 00 01 C0 07 E7              audio packet, 2,023 bytes
002012  40 04                          buffer field, 4 x 128 bytes
002014  21 00 01 00 01                 PTS 0
002019  80 00 01 1C                    ADX: signature 0x8000, data at 0x11C + 4
00201D  03 12 04 02                    encoding 3, block 18 bytes, 4 bits, 2 channels
002021  00 00 BB 80                    48,000 samples per second
002025  00 07 0A 9A                    461,466 samples
002029  01 F4                          high-pass cut-off 500 Hz
00202B  04 00                          version 4, flags 0
```

The video starts in pack 5. Its first packet holds the sequence header at
0x281E:

```text
00281E  00 00 01 B3                    sequence header
002822  20 01 40                       512 x 320
002825  C4                             aspect code 12, frame rate code 4 (29.97)
002826  FF FF E3 82                    bit rate 0x3FFFF (variable), VBV buffer 112
002829  ... 10 08 08 10 ...             intra quantizer matrix, 64 entries of 8 bits,
                                       starting at the last bit of 0x2829
00286A  00 00 01 B2 ...                user data
002876  00 00 01 B8 ...                first group of pictures
```

### 2.6 The video stream

The `E0` stream of every file is an MPEG-1 video stream (no MPEG-2 extension
start codes appear in any file). Each file has one sequence header at the
start and one sequence end code at the end. The values below are the same in
all 39 files unless the table says otherwise.

| Field of the sequence header | Value |
| --- | --- |
| Picture size | 512 by 320 |
| Pel aspect ratio code | 12, the MPEG-1 code for 4:3 pictures of 525-line video |
| Frame rate code | 4, which is 29.97 frames per second |
| Bit rate field | 0x3FFFF, the value for a variable bit rate |
| VBV buffer size | 112 (units of 16 Kbit) in the 21 movies of disc 2 and the 3 title clips, 136 in the 15 movies of disc 1 |
| Intra quantizer matrix | loaded (flag 1), a custom matrix |

The picture is 32 macroblocks wide and 20 high. Every picture is coded as a
single slice. Every group of pictures starts with an I picture, so the number
of groups equals the number of I pictures, 13,681 in all. The usual group is
15 pictures long (10,943 groups), followed by 13 (1,413) and 17 (617). The
first group of 37 files is `IPBBPBBPBBPBB`. Every picture is preceded by a
user data block (start code `00 00 01 B2`), and one more user data block
follows the sequence header, so a file has one user data block more than it
has pictures.

| Picture type | Pictures | Share |
| --- | ---: | ---: |
| I | 13,681 | 6.9 % |
| P | 53,868 | 27.1 % |
| B | 130,945 | 66.0 % |
| All | 198,494 | |

The video data of the 39 files adds up to 3,845,772,328 bytes, an average of
4.6 Mbit per second over the 6,623 seconds of video. The encoder target was
7,000,000 bits per second for disc 1 and 6,000,000 for disc 2, according to
the CRI tags.

### 2.7 The audio stream

The `C0` stream carries CRI ADX sound, not MPEG audio. Every movie has exactly
one audio stream, and the header of all 39 is the same apart from the sample
count. The ADX format itself is described with the other ADX streams on the
[sound page](sound.md).

| Offset | Size | Field | Value in all 39 files |
| --- | --- | --- | --- |
| 0x00 | 2 | Signature | `80 00` |
| 0x02 | 2 | Offset of the data minus 4 | 0x11C, so the sound data starts at 0x120 |
| 0x04 | 1 | Encoding | 3, standard ADX |
| 0x05 | 1 | Block size | 18 bytes |
| 0x06 | 1 | Bits per sample | 4 |
| 0x07 | 1 | Channels | 2 |
| 0x08 | 4 | Sample rate | 48,000 |
| 0x0C | 4 | Sample count | per file, see [section 2.11](#211-all-movies) |
| 0x10 | 2 | High-pass cut-off | 500 Hz |
| 0x12 | 1 | Version | 4 |
| 0x13 | 1 | Flags | 0 |

The stream is the header, then the blocks, 18 bytes per channel and 32
samples per block, then an 18-byte end block that starts `80 01 00 0E`. The
size of the audio stream matches this sum in all 39 files. The audio of the
39 files is 362,011,950 bytes.

The audio is a little longer than the video in 37 of the 39 movies, by 1.2 to
5.0 seconds. The title clips have exactly the length of their video (1,921,920
samples, 40.04 seconds). In `s093800` the audio is 0.01 seconds shorter and in
`s100900` 0.45 seconds shorter than the video.

### 2.8 How the game plays a movie

The CRI Sofdec library does the decoding. The game code around it is small and
lives in `src/main/moviePlayer.c` and `src/main/game_movie.c`. The steps of
`moviePlayWithCaptions` are given on the
[cutscenes page](../scripting/cutscenes.md). The points that concern the file
are these.

1. The movie size is set to 512 by 320 with `moviePlayerSetDimensions`, the
   size of the files.
2. The caption file is loaded first, from `mov/<lang>/NAME.txt`, into the
   start of the movie work buffer. The player work area follows it.
3. `moviePlayerStartFile` builds the path `mov\NAME.sfd` (the name with the
   suffix `.sfd`, slashes turned into `\`), looks it up in the archive
   directory with `xglCdCheckFile`, and gives the library the key
   `"%08x.%08x"` made of the first sector of the file and its size in sectors.
   The library reads the disc by sector through that key, not by name.
4. The player was created by `moviePlayerSetupObject` with file type 1, a
   maximum bit rate of 7,000,000, three frame pools, one stream and
   composition mode 17. The bit rate is the encoder target of the disc 1
   movies, the highest on the discs.
5. The library returns decoded frames as 32-bit pixels.
   `makeGstransChain` uploads each frame to the GS as 16 by 16 macroblocks of
   0x400 bytes, 640 of them for a 512 by 320 picture.
6. The picture is placed at x 0, y 55 on a 640 by 448 display. Its last line
   is line 374. The prefix line of every movie caption file starts with
   `$ay375;`, so the captions start at the first line below the picture
   ([section 3.5](#35-from-the-file-to-the-screen)).
7. Each frame, the caption stepper gets the frame stamp of the decoded frame,
   so the captions follow the video even when frames are dropped.
8. The movie ends when the player reports status 3 (end of play) or 4
   (error), or when the player skips it.

The library itself is started by `moviePlayerInit` with a display rate of
59.94 fields per second.

The diagram shows the path of a movie from the disc to the screen.

```mermaid
flowchart TD
    SB["scene script cf\us\7NNN.sb<br/>native mpeg2(name)"] --> MPW["moviePlayWithCaptions(name)"]
    MPW --> CAPL["captionLoadFile(buffer, 'mov/', name)<br/>mov/us/NAME.txt"]
    MPW --> START["moviePlayerStartFile<br/>mov\NAME.sfd"]
    START --> KEY["xglCdCheckFile<br/>key '%08x.%08x'<br/>first sector . sectors"]
    KEY --> CRI["CRI Sofdec library<br/>demultiplex, MPEG-1 decode,<br/>ADX sound"]
    CRI --> FR["frame of 512 x 320<br/>32-bit pixels"]
    FR --> GS["makeGstransChain<br/>640 macroblocks of 0x400 bytes"]
    GS --> SCR["screen 640 x 448<br/>picture at y 55"]
    CRI --> STAMP["frame stamp"]
    STAMP --> CST["captionStepText<br/>text below the picture"]
    CAPL --> CST
```

### 2.9 The title clips

`titlebg1.sfd`, `titlebg2.sfd` and `titlebg3.sfd` are the moving background
of the title screen. They are in group 00, so both discs have them. Each is
exactly 1,200 frames (40.04 seconds) with 1,921,920 samples of sound, and
they differ only in their pictures and their sizes (20,105,216, 29,118,464
and 17,833,984 bytes). Their video streams date from 2005-12-19 and they were
multiplexed on 2006-01-02, five months before the story movies.

`Title()` in `src/ov01/title.c` plays them through the same player as the
story movies, with differences that matter for the files.

- It sets the player size to 512 by 448 with a vertical origin of 20,
  although the clips are 512 by 320.
- It sets the volume to 0, so the sound track of the clips is never heard.
  The title screen plays its own music instead.
- It loads no caption file, and none exists for these names.
- The digit at offset 7 of the name `titlebg1.sfd` selects the clip. The
  first clip is always 1. When a clip ends, `titleAdvanceMovie` reads the
  next digit from the six characters `231312` that follow the name in the
  data of OV01, two candidates per clip, and picks one of the two with a
  random bit. Clip 1 is followed by 2 or 3, clip 2 by 1 or 3, and clip 3 by 1
  or 2.

The rotation is shown below.

```mermaid
stateDiagram-v2
    [*] --> T1: title screen opens
    T1: titlebg1.sfd
    T2: titlebg2.sfd
    T3: titlebg3.sfd
    T1 --> T2: random bit 0
    T1 --> T3: random bit 1
    T2 --> T1: random bit 0
    T2 --> T3: random bit 1
    T3 --> T1: random bit 0
    T3 --> T2: random bit 1
```

### 2.10 Statistics

The counts below cover all 39 files and were made by reading every pack.

| Measure | Value |
| --- | --- |
| Files | 39 (3 title clips, 15 on disc 1, 21 on disc 2) |
| Bytes | 4,271,177,728 (group 00: 67,057,664, group 10: 1,694,771,200, group 20: 2,509,348,864) |
| Packs | 2,085,497, plus one end sector per file |
| Frames | 198,494 (title clips 3,600, disc 1 73,187, disc 2 121,707) |
| Playing time | 1:50:23 in all, story movies 1:48:23 |
| Video data | 3,845,772,328 bytes |
| ADX data | 362,011,950 bytes |
| Shortest | `s080350`, 240 frames, 8.0 seconds |
| Longest | `s100120`, 44,608 frames, 24 minutes 48 seconds, 879,413,248 bytes |
| Second longest | `s100900`, 22,102 frames, 12 minutes 17 seconds |
| Movies with a caption file | 29 of the 36 story movies |

The two longest movies are the last two of the story numbering, apart from
the `s110` movies. `s100120` alone is a fifth of the movie data. Its caption
file is also the largest of all, 635 records.

### 2.11 All movies

The table lists every movie, group by group. Length is
the frame count at 29.97 frames per second. Audio samples is the sample count
of the ADX header, at 48,000 per second. Captions gives the number of records
of the caption file ([section 3](#3-caption-files)), with the records that
show text. The last column names the scene script that plays the movie.

| Movie | Group | Bytes | Frames | Length | Audio samples | Captions | Started by |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| `titlebg1` | 00 | 20,105,216 | 1,200 | 0:40 | 1,921,920 | none | title screen |
| `titlebg2` | 00 | 29,118,464 | 1,200 | 0:40 | 1,921,920 | none | title screen |
| `titlebg3` | 00 | 17,833,984 | 1,200 | 0:40 | 1,921,920 | none | title screen |
| `s000300` | 10 | 106,975,232 | 4,164 | 2:19 | 6,769,827 | 44 records, 25 with text | `cf\us\7005.sb` |
| `s000600` | 10 | 76,619,776 | 2,785 | 1:33 | 4,611,262 | 36 records, 18 with text | `cf\us\7015.sb` |
| `s010300` | 10 | 115,693,568 | 4,179 | 2:19 | 6,765,837 | 89 records, 46 with text | `cf\us\7035.sb` |
| `s020000` | 10 | 215,056,384 | 7,454 | 4:09 | 12,128,451 | cue format, 86 cues | `cf\us\7037.sb` |
| `s030100` | 10 | 107,673,600 | 3,841 | 2:08 | 6,242,819 | 48 records, 27 with text | `cf\us\7090.sb` |
| `s031300` | 10 | 353,165,312 | 15,153 | 8:26 | 24,352,906 | 135 records, 72 with text | `cf\us\7110.sb` |
| `s060300` | 10 | 42,504,192 | 2,186 | 1:13 | 3,559,786 | 28 records, 14 with text | `cf\us\7145.sb` |
| `s060400` | 10 | 152,035,328 | 6,449 | 3:35 | 10,458,322 | 101 records, 55 with text | `cf\us\7150.sb` |
| `s060700` | 10 | 75,210,752 | 4,233 | 2:21 | 6,864,298 | 73 records, 42 with text | `cf\us\7165.sb` |
| `s061400` | 10 | 80,457,728 | 4,761 | 2:39 | 7,707,546 | 74 records, 44 with text | `cf\us\7175.sb` |
| `s072900` | 10 | 89,001,984 | 5,152 | 2:52 | 8,388,739 | 110 records, 57 with text | `cf\us\7260.sb` |
| `s073120` | 10 | 140,314,624 | 7,480 | 4:10 | 12,046,346 | 169 records, 90 with text | `cf\us\7275.sb` |
| `s073300` | 10 | 50,405,376 | 1,836 | 1:01 | 3,025,579 | 36 records, 19 with text | `cf\us\7285.sb` |
| `s073600` | 10 | 66,500,608 | 2,772 | 1:32 | 4,496,235 | 21 records, 11 with text | `cf\us\7295.sb` |
| `s110200` | 10 | 23,156,736 | 742 | 0:25 | 1,286,651 | none | `cf\us\7710.sb` |
| `s080022` | 20 | 12,388,352 | 474 | 0:16 | 859,154 | none | `cf\us\7303.sb` |
| `s080030` | 20 | 19,253,248 | 752 | 0:25 | 1,273,466 | 8 records, 4 with text | `cf\us\7305.sb` |
| `s080350` | 20 | 5,967,872 | 240 | 0:08 | 461,466 | none | `cf\us\7651.sb` |
| `s081600` | 20 | 87,674,880 | 3,553 | 1:59 | 5,785,898 | 14 records, 7 with text | `cf\us\7350.sb` |
| `s083110` | 20 | 38,701,056 | 1,580 | 0:53 | 2,621,602 | 18 records, 9 with text | `cf\us\7365.sb` |
| `s083200` | 20 | 95,918,080 | 4,345 | 2:25 | 7,045,802 | 81 records, 43 with text | `cf\us\7370.sb` |
| `s083410` | 20 | 126,566,400 | 6,608 | 3:40 | 10,702,602 | 126 records, 65 with text | `cf\us\7380.sb` |
| `s090100` | 20 | 19,605,504 | 720 | 0:24 | 1,285,898 | none | `cf\us\7390.sb` |
| `s090200` | 20 | 18,073,600 | 715 | 0:24 | 1,215,642 | none | `cf\us\7395.sb` |
| `s093500` | 20 | 195,584,000 | 7,834 | 4:21 | 12,723,314 | 103 records, 57 with text | `cf\us\7460.sb` |
| `s093600` | 20 | 134,074,368 | 5,347 | 2:58 | 8,690,730 | 71 records, 36 with text | `cf\us\7465.sb` |
| `s093800` | 20 | 29,876,224 | 1,185 | 0:40 | 1,897,335 | none | `cf\us\7470.sb` |
| `s094110` | 20 | 49,567,744 | 2,206 | 1:14 | 3,714,779 | 26 records, 14 with text | `cf\us\7510.sb` |
| `s094210` | 20 | 30,400,512 | 1,242 | 0:41 | 2,126,515 | 18 records, 10 with text | `cf\us\7515.sb` |
| `s094600` | 20 | 30,388,224 | 1,661 | 0:55 | 2,783,554 | 17 records, 9 with text | `cf\us\7520.sb` |
| `s094820` | 20 | 88,520,704 | 3,961 | 2:12 | 6,522,498 | 60 records, 32 with text | `cf\us\7535.sb` |
| `s095200` | 20 | 116,879,360 | 4,648 | 2:35 | 7,601,891 | 77 records, 43 with text | `cf\us\7545.sb` |
| `s100010` | 20 | 130,705,408 | 7,299 | 4:04 | 11,860,131 | 92 records, 48 with text | `cf\us\7550.sb` |
| `s100120` | 20 | 879,413,248 | 44,608 | 24:48 | 71,514,208 | 635 records, 340 with text | `cf\us\7560.sb` |
| `s100900` | 20 | 384,888,832 | 22,102 | 12:17 | 35,376,842 | 207 records, 113 with text | `cf\us\7600.sb` |
| `s110100` | 20 | 14,901,248 | 627 | 0:21 | 1,243,437 | none | `cf\us\7700.sb` |

Seven short story movies have no caption file: `s080022`, `s080350`,
`s090100`, `s090200`, `s093800`, `s110100` and `s110200`, all shorter than
40 seconds. `s020000` is the only movie
with a caption file in the cue format ([section 3.7](#37-the-cue-format)).

## 3. Caption files

### 3.1 Where they are

Captions are plain text files with the extension `.txt`, one file per movie,
per event or per battle voice line. They sit in the language directory `us`
of three places. The game builds the path from a prefix, the language code
and the name of the scene, so a missing file simply means no captions.

| Set | Directory | Files | Bytes | Groups | Loaded by | Path built as |
| --- | --- | ---: | ---: | --- | --- | --- |
| Movie captions | `mov\us\` | 29 | 59,414 | 10 (14), 20 (15) | `moviePlayWithCaptions` | `captionLoadFile(buffer, "mov/", name)`, `mov/us/NAME.txt` |
| Event captions | `evt\us\` | 54 | 55,800 | 10 (36), 20 (18) | the event player, `src/main/EventViewer.c` | `captionLoadFile(buffer, "evt/", name)`, `evt/us/NAME.txt` |
| Battle captions | `mov\us\bat\` | 96 | 10,335 | 00 | `faceCutInStart`, `src/ov02/kaogura.c` | `sprintf("mov/%s/bat/%s.txt", language, name)` |

All 179 files were parsed with a parser that follows the game's own rules
(sections 3.2 to 3.5). 177 are in the text format, one (`mov\us\s020000.txt`)
is in the cue format of [section 3.7](#37-the-cue-format), and one
(`evt\us\s060600.txt`) is empty, 0 bytes.

Each movie caption file has the name of its movie and is in the same archive
group, which holds for all 29. Each event caption file has the name of an
event of `evt\` and is in the group of that event, which holds for 53 of the
54. The exception is the empty `s060600.txt`, for which no event exists. The
`evt\` directory holds 72 events (71 with an `.xev` and an `.xep` file, one
with only an `.xep`), so 19 events have no caption file.

The battle caption files are named `CHRV_EVEnnnn` (67 files) and
`KAOV_EVEnnnn` (29 files). 90 of them have a voice stream of the same name in
`snd\adx\bat_voice\`, the stream they caption. The other six
(`CHRV_EVE0200`, `CHRV_EVE0201`, `CHRV_EVE0203`, `CHRV_EVE0204`,
`CHRV_EVE0305` and `KAOV_EVE0304`) have no voice stream, and 199 battle voice
streams have no caption file.

### 3.2 The text format

A caption file in the text format is a list of lines. A line ends with
CR LF or with LF alone. The battle files use CR LF throughout, the movie and
event files mix both endings, often within one file. The parser of the game,
`caption_getparam` and `caption_nextline` in `src/main/game_movie.c`, reads
the first character of each line to decide what the line is.

| First character | Kind of line | What the parser does |
| --- | --- | --- |
| a digit or `+` | Caption line | Reads the time, skips spaces and tabs, and takes the rest of the line as the text |
| `;` | Comment | Skips the line |
| CR or LF | Empty line | Skips the line |
| anything else | End | Ends the list. The files end with the line `end` |

No file on the discs uses comment lines or empty lines, and every file ends
with `end` and a line break. The text of a caption line runs to the end of
the line. Three characters inside the text are special.

| In the text | Meaning |
| --- | --- |
| `\` | Ends the current screen line and starts a new one. The character after the `\` is skipped, so the files write `\n` |
| `[base/ruby]` | A word with ruby text above it. It is expanded to `$rubyb;base$rubys;ruby$rubye;` |
| `$name...;` | A control tag of the font, passed through unchanged ([Fonts and text](../libraries/fonts-and-text.md)) |

The first line of a file has a special role. When its time is 0, its text is
not a caption but a prefix that the game prints before every caption. Every
text file on the discs starts with such a line, and the prefix is one of two
strings of font tags.

| Files | First line |
| --- | --- |
| 28 movie and 53 event files | `00:00:00	$ay375;$xx0,24;$rubyy-4;$col707070;` |
| 96 battle files | `00:00:00	$ay390;$xx0,22;$rubyy-4;` |

By their names, the tags set the vertical position (`$ay`), a size
(`$xx0`), the offset of ruby text (`$rubyy`) and, in movies and events, a
colour (`$col`). The tags themselves belong to the fonts page. Apart from these prefix lines, no caption on
the discs uses a `$` tag or ruby. A line break `\n` appears 362 times, and no
caption has more than two screen lines or more than 51 characters on one
screen line.

A caption line without text is a clear: it shows nothing and so removes the
caption before it. Most captions are followed by a clear, which is why the
files have about as many empty records as records with text.

### 3.3 Times

The time at the start of a caption line is read by `captionParseTime`. It is a
frame number written as groups of digits separated by colons. The parser keeps
a running total. At the first colon it multiplies the total by 60, at every
later colon by 30, and then adds the next group. A `+` before the time adds
the result to the time of the previous caption line. The time ends at a comma,
a space, a tab or a line break.

| Written | Read as | Frames |
| --- | --- | ---: |
| `150` | a frame count | 150 |
| `00:23:05` | 0 × 1,800 + 23 × 30 + 5, minutes, seconds and frames | 695 |
| `03:35:24` | 3 × 1,800 + 35 × 30 + 24 | 6,474 |
| `+00:01:05` | the previous time plus 35 | |
| `1:05` | 1 × 60 + 5 | 65 |

The two-colon form is minutes, seconds and frames at 30 frames per second, and
it is the form of every start time in the movie and battle files. Eleven event files
of disc 1 (`s000500` to `s030700`) write 433 of their times as a bare frame
count. No file uses the one-colon form, which would not read as seconds and
frames, since the first colon multiplies by 60. 430 lines use a `+` (218 in
movie files, 212 in event files).

The frame number is compared with a different clock in each set of files.

| Set | Frame number given to the stepper |
| --- | --- |
| Movie captions | The stamp of the decoded movie frame, 29.97 frames per second |
| Event captions | The frame of the event, 30 frames per second |
| Battle captions | A count derived from the progress of the voice stream |

Two limits of the parser matter for anyone who writes such files. The time is
stored in 16 bits, so the largest time is 65,535 frames (36 minutes and 25
seconds). The longest caption file, of `s100120`, ends at 44,488. And a time
may contain only digits, colons and a leading `+`: the parser does not move
past any other character, so a letter inside a time makes it loop forever.

### 3.4 Annotated example

`mov\us\s000300.txt` (group 10) captions the first story movie. Its first six
lines are shown here with a `⇥` for each tab:

```text
00:00:00⇥$ay375;$xx0,24;$rubyy-4;$col707070;     CR LF
00:23:05⇥Miyuki!                                   LF
00:24:08                                           LF
00:24:10⇥You didn't tell me that they\nhad macrophages deployed!   LF
00:27:10                                           LF
00:27:23⇥What the hell have you been doing?        LF
```

The first line is the prefix. The second shows "Miyuki!" at frame 695
(23 seconds and 5 frames), and the third clears it at frame 728. The fourth
shows two screen lines at frame 730, the fifth clears them at 820, and the
sixth shows a new caption at 833. The file goes on in the same way to its
44th record and ends with `end`.

### 3.5 From the file to the screen

`captionLoadFile` reads the whole file into the buffer it is given and checks
its first four bytes. The word `mono` selects the cue format, anything else
the text format, and the file is then converted in place. The function
returns the end of the converted data rounded up to 64 bytes, which is where
the movie player or the event heap starts.

`caption_convert` turns the text into records written over the text itself.
First comes the prefix, then one
record per caption line, then an end record.

| Part | Size | Contents |
| --- | --- | --- |
| Prefix | variable | A screen line header (2 bytes), the text of the first line, NUL. When the first time is not 0, the prefix is a single NUL and the first line becomes an ordinary record |
| Record | 2 | Start frame, 16 bits, low byte first |
| | 2 | Screen line header: the byte 1, then the complement of half the width of the line in pixels |
| | variable | Text of the first screen line |
| | 3 + variable | For each further screen line: a line feed byte, a new screen line header, the text |
| | 1 | NUL |
| End record | 2 | `FF FF`, written for the line `end` |

The screen line header moves the text left by half its width, so each line is
centred on the position the prefix tags set. The width comes from
`xglFontGetStringWidth` with the style string that the stepper uses. The
first records of `s000300.txt` become:

```text
01 w0 "$ay375;$xx0,24;$rubyy-4;$col707070;" 00        prefix
B7 02 01 w1 "Miyuki!" 00                               frame 695
D8 02 01 FF 00                                         frame 728, clear (width 0)
DA 02 01 w2 "You didn't tell me that they" 0A 01 w3 "had macrophages deployed!" 00
                                                       frame 730, two lines
```

Here `w1`, `w2` and `w3` stand for the complements of the half widths, which
depend on the font.

`captionStepText(frame, draw)` keeps a cursor on the current record. On each
call it looks at the start frame of the next record and moves the cursor
there when the frame has reached it. It moves at most one record per call, so
when several records are due at once, they are taken one per frame. Then it
draws. It prints the style string
`$bg3;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;$alpha0,2,0,2,0,0x80;$shadow+1,+1,01000000;`,
then the prefix, then the text of the current record. The prefix comes
after the style string. Every tag stores its value in the font state at the
moment it is read (`xglFontCmdAx` sets the cursor, `xglFontCmdXx` the size
values), so a tag of the prefix replaces what the style string set: the
battle prefix `$xx0,22;` replaces the `$xx0,24` of the style string. Line 375 is the first line below the movie picture,
and battle captions use line 390.

Whether the text is drawn depends on its first character and on the caption
option of the game, byte +0x3F of the save image
([Save data](../architecture/save-data.md)).

- A caption whose text starts with a dot or a space is always drawn, and a
  leading dot is replaced by a space. One caption on the discs uses this: the
  line `00:21:25⇥...intruders...Zohar...` of `evt\us\s061600.txt` is shown
  even when the player has turned captions off.
- Any other caption is drawn only when the option byte is not 0.

The end record holds `FF FF`. The stepper reads the frame as an unsigned
16-bit number, so it would move onto the end record at frame 65,535, which no
movie or event reaches.

The diagram follows one caption file from the disc to the screen.

```mermaid
flowchart TD
    F["mov/us/NAME.txt<br/>or evt/us/NAME.txt"] --> L["captionLoadFile<br/>read whole file"]
    L --> M{"first 4 bytes<br/>'mono'?"}
    M -->|yes| MONO["captionConvertMono<br/>16-byte cue records"]
    M -->|no| CC["caption_convert<br/>in place"]
    CC --> P["prefix<br/>time 0 line"]
    CC --> R["records<br/>frame, line headers, text"]
    CC --> E["end record FF FF"]
    R --> ST["captionStepText(frame)<br/>one record per call"]
    ST --> D{"text starts with<br/>dot or space?"}
    D -->|yes| ALW["drawn always<br/>dot becomes space"]
    D -->|no| OPT{"caption option<br/>byte +0x3F set?"}
    OPT -->|yes| DRAW["style string, prefix, text"]
    OPT -->|no| NONE["not drawn"]
    ALW --> DRAW
```

### 3.6 Battle captions

The battle overlay OV02 captions the voice lines of characters during battles.
`faceCutInStart` in `src/ov02/kaogura.c` starts a line: it reads a face
picture `bat\bat_face\NAME.jpg` ([section 4.6](#46-how-each-family-is-used)),
plays the voice stream `bat_voice\NAME`, and builds the caption path
`mov/us/bat/NAME.txt` with the language code. It reads the caption file only
when `xglCdGetFileSize` reports a size above 0, so a line without a file is
played without captions. The file is read into the work buffer of the voice
slots and converted by `caption_begin`, which runs `caption_convert` on text
that is already in memory. `captionPlayIndex` then steps it with a count
that follows the voice stream.

The battle files are the smallest captions. A file holds 1 to 5 records, 145
in all, of which 139 show text and 6 are clears. The first record of every
file is at frame 2, and the last time in any file is frame 340. Most files
hold a single line and no clear. `mov\us\bat\CHRV_EVE0000.txt` is a complete example:

```text
00:00:00⇥$ay390;$xx0,22;$rubyy-4;
00:00:02⇥KOS-MOS, surrender and become part of me!
end
```

| Records in the file | Files |
| ---: | ---: |
| 1 | 67 |
| 2 | 15 |
| 3 | 9 |
| 4 | 4 |
| 5 | 1 |

### 3.7 The cue format

One file uses a second format: `mov\us\s020000.txt`, the captions of the
movie `s020000` on disc 1. This movie shows a long text that scrolls in
paragraphs at chosen places of the screen, and ends with a picture. The file
starts with the four letters `mono` and a line break, then an empty line, then one cue per line, then `end`. It holds 86 cues in 4,411 bytes. The
layout below was checked on this file, the only one in the cue format.

Each cue line has seven fields: a start time, a tab, then six fields
separated by commas.

| Field | Read by | Meaning |
| --- | --- | --- |
| Start time | `captionParseTime` | The frame of the movie where the cue starts, in the time syntax of [section 3.3](#33-times) |
| x | `captionParseTime` | Left edge of the text in pixels |
| y | `captionParseTime` | Top of the text in pixels, measured from the top of the picture |
| Fade-in | `caption_parseFrameArg` | Frames of the fade-in. Empty keeps the value of the previous cue |
| Hold | `caption_parseFrameArg` | Frames at full opacity. Empty keeps the previous value |
| Fade-out | `caption_parseFrameArg` | Frames of the fade-out. Empty keeps the previous value |
| Text | | The text to the end of the line, or a picture name when x and y are both 0 |

The first lines of the file show how a paragraph is built. The first cue sets
the three durations, and the cues after it leave them empty and inherit them.

```text
mono

00:05:00⇥30,30,30,00:10:00,60,One year has now passed since
00:05:00⇥30,50,,,,the battle in Old Miltian space.
00:09:15⇥30,70,,,,Ever since the Zohar was swallowed
00:09:15⇥30,90,,,,up by the giant Gnosis,
```

The first two cues start at frame 150, at x 30 and at y 30 and 50, fade in
over 30 frames, hold for 300 frames (10 seconds) and fade out over 60. The
next two start at frame 285 with the same durations, 20 pixels lower. In the
whole file the text starts at x 30 in most cues, and the y values run from 20
to 290 in steps of 10 or 20. The durations take nine combinations, from
5, 20 and 5 frames for a short line to 30, 360 and 60 for the picture.

The last cue is the picture:

```text
04:04:00⇥0,0,30,00:12:00,60,w09
```

It starts at frame 7,320 at x 0 and y 0, which marks it as a picture. The
name `w09` becomes `mov/us/w09.png`, the PNG file of group 10 described in
[section 5](#5-png-pictures), a 512 by 320 picture of the game logo with the
subtitle "Also sprach Zarathustra". The movie has 7,454 frames, so the logo
fades in during its last 134 frames and the movie ends while the picture is
still held.

`captionConvertMono` converts the file in two passes. The first pass counts
the pictures. The game then allocates 0xA0000 bytes for each picture plus one
more block of the same size for the texts, and the second pass writes one
16-byte record per cue over the start of the file, copies each text into the
text block and decodes each picture into its own block. 0xA0000 bytes is one
512 by 320 picture of 32-bit pixels, the size of a movie frame.

| Offset | Size | Contents |
| --- | --- | --- |
| 0x00 | 2 | Start frame, -1 ends the list |
| 0x02 | 2 | x |
| 0x04 | 2 | y |
| 0x06 | 2 | Fade-in frames |
| 0x08 | 2 | Hold frames |
| 0x0A | 2 | Fade-out frames |
| 0x0C | 4 | Address of the text, or of the decoded picture when x and y are 0 |

Picture names are kept in a small name table so that a picture used twice is
decoded once. The table is placed right after the first NUL byte of the
buffer. The file itself contains no NUL, so the first one is in the bytes
that follow the file in memory, which the disc read fills with the sector
padding of the archive (the 32-byte pattern `MONOLITHSOFT Xenosaga Episode.2`
and a NUL). The PNG is read to 0x980000 and decoded into its block.

`captionDrawCues` draws every cue whose time span contains the current frame.
The alpha rises from 0 to 0x80 during the fade-in, stays at 0x80 during the
hold and falls during the fade-out. A text cue is drawn at x and y + 55, so
y is counted from the top of the movie picture, and only when the caption
option is on. A picture is drawn over the whole movie area in every case.

```mermaid
sequenceDiagram
    participant F as s020000.txt
    participant C as captionConvertMono
    participant B as picture blocks
    participant D as captionDrawCues
    C->>F: pass 1, count pictures
    C->>B: allocate (pictures + 1) x 0xA0000
    C->>F: pass 2, 16-byte records over the file
    C->>B: texts into block 0
    C->>B: w09.png decoded into block 1
    loop every movie frame
        D->>F: records whose span holds the frame
        D->>B: text at (x, y + 55) or picture, alpha 0 to 0x80
    end
```

### 3.8 Statistics and oddities

| Set | Files | Records | With text | Clears | Last time in a file |
| --- | ---: | ---: | ---: | ---: | ---: |
| Movie captions, text format | 28 | 2,517 | 1,350 | 1,167 | 44,488 (`s100120`) |
| Movie captions, cue format | 1 | 86 cues | 85 texts, 1 picture | | 7,320 |
| Event captions | 53 (+1 empty) | 2,463 | 1,324 | 1,139 | 13,785 (`s094010`) |
| Battle captions | 96 | 145 | 139 | 6 | 340 |

The records do not always rise in time. In 12 files a record has an earlier
time than the record before it: the movie captions `s000600`, `s010300`,
`s030100` and `s100120` and the event captions `s021200`, `s031200`,
`s060100`, `s072600`, `s081500`, `s093000`, `s093910` and `s094010`. Six more
files have two records with the same time. `s000600.txt` shows the effect:

```text
00:31:18⇥Sorry, didn't mean to hurt your feelings.
00:33:26
00:33:02⇥I don't waste brainpower on trivial things.
00:36:17
```

The clear at frame 1,016 is followed by a caption at frame 992. Since the
stepper takes one record per call and only checks that the frame has passed
the start, the clear is shown for a single frame at 1,016 and the next caption
appears one frame later, 24 frames after its written time. Such records do no
harm, but their written times are not the times on the screen.

Other details found in the files:

- `mov\us\s060400.txt` ends with a clear at frame 6,474, after the last of
  the 6,449 frames of the movie. That clear is never reached, which makes no
  difference because the movie ends.
- `mov\us\s100120.txt` has the only byte above 0x7E in all caption files: the
  byte 0xE4, a Latin-1 "ä", in the caption `It's the Dämmerung!` at
  `24:24:10` (frame 43,930). The caption is drawn correctly. The font code
  takes a byte of 0x80 or above as the first byte of an EUC pair only for the
  few pairs of `xglFontIsTextureGlyphCode`, and 0xE4 followed by `m` is not
  one of them. It is drawn as a single-byte character with the glyph
  256 + 0xE4 − 0x80 = 356, and the glyphs 256 to 383 of `mnu\us\font0.bin`
  hold the characters 0x80 to 0xFF of the Windows Latin-1 code page, with
  "ä" at 356 (see [Fonts and text](../libraries/fonts-and-text.md#euc-jp)).
- `evt\us\s060600.txt` is empty. No event of that name exists, so the game
  never reads it.
- The event captions of `s094010` are the longest of their set: 253 records
  over 13,785 frames, 7 minutes and 40 seconds.
- No battle file uses a `+` time.

### 3.9 All event captions

The table lists the 54 files of `evt\us\` with their group, the number of
records (without the prefix and the end record), the records that show text,
and the time of the last record in event frames.

| Caption file | Group | Records | With text | Last time (frames) |
| --- | --- | ---: | ---: | ---: |
| `s000100.txt` | 10 | 2 | 1 | 150 |
| `s000500.txt` | 10 | 4 | 2 | 225 |
| `s000700.txt` | 10 | 11 | 6 | 1,554 |
| `s010100.txt` | 10 | 59 | 30 | 4,005 |
| `s010200.txt` | 10 | 65 | 34 | 2,900 |
| `s021200.txt` | 10 | 82 | 43 | 9,570 |
| `s021500.txt` | 10 | 14 | 7 | 2,165 |
| `s022300.txt` | 10 | 22 | 11 | 1,463 |
| `s025100.txt` | 10 | 37 | 20 | 2,485 |
| `s025300.txt` | 10 | 86 | 49 | 4,840 |
| `s025800.txt` | 10 | 2 | 1 | 165 |
| `s030600.txt` | 10 | 113 | 65 | 5,425 |
| `s030700.txt` | 10 | 73 | 44 | 4,500 |
| `s031200.txt` | 10 | 32 | 17 | 2,480 |
| `s040110.txt` | 10 | 14 | 8 | 1,012 |
| `s041710.txt` | 10 | 20 | 12 | 1,545 |
| `s060100.txt` | 10 | 127 | 68 | 5,480 |
| `s060600.txt` | 10 | 0 | 0 | empty file |
| `s060720.txt` | 10 | 2 | 1 | 480 |
| `s061420.txt` | 10 | 28 | 15 | 1,050 |
| `s061600.txt` | 10 | 59 | 30 | 2,325 |
| `s061700.txt` | 10 | 45 | 25 | 2,489 |
| `s061900.txt` | 10 | 58 | 31 | 3,060 |
| `s070500.txt` | 10 | 9 | 5 | 910 |
| `s070710.txt` | 10 | 12 | 6 | 889 |
| `s071400.txt` | 10 | 9 | 5 | 778 |
| `s071500.txt` | 10 | 15 | 8 | 680 |
| `s071610.txt` | 10 | 76 | 40 | 3,945 |
| `s071620.txt` | 10 | 14 | 7 | 515 |
| `s071800.txt` | 10 | 37 | 20 | 1,740 |
| `s072000.txt` | 10 | 7 | 4 | 355 |
| `s072100.txt` | 10 | 201 | 110 | 9,680 |
| `s072600.txt` | 10 | 65 | 35 | 3,620 |
| `s072800.txt` | 10 | 8 | 4 | 550 |
| `s073100.txt` | 10 | 28 | 14 | 1,475 |
| `s073500.txt` | 10 | 49 | 26 | 2,880 |
| `s080600.txt` | 20 | 85 | 44 | 4,369 |
| `s080820.txt` | 20 | 35 | 19 | 1,591 |
| `s081100.txt` | 20 | 8 | 4 | 1,260 |
| `s081500.txt` | 20 | 148 | 80 | 6,147 |
| `s081800.txt` | 20 | 13 | 7 | 832 |
| `s083000.txt` | 20 | 22 | 12 | 908 |
| `s090900.txt` | 20 | 18 | 10 | 762 |
| `s091100.txt` | 20 | 34 | 19 | 1,754 |
| `s091500.txt` | 20 | 25 | 14 | 1,335 |
| `s091600.txt` | 20 | 12 | 6 | 1,545 |
| `s091800.txt` | 20 | 73 | 38 | 3,306 |
| `s092100.txt` | 20 | 14 | 7 | 580 |
| `s092300.txt` | 20 | 42 | 22 | 2,740 |
| `s092600.txt` | 20 | 14 | 7 | 743 |
| `s092900.txt` | 20 | 20 | 11 | 1,307 |
| `s093000.txt` | 20 | 109 | 56 | 6,300 |
| `s093910.txt` | 20 | 53 | 27 | 2,280 |
| `s094010.txt` | 20 | 253 | 137 | 13,785 |

## 4. JPEG pictures

### 4.1 The families

All 1,286 JPEG files of the discs are in group 00, so both discs carry them.
They fall into families by directory, and within a family the pictures share
their size and, with few exceptions, their encoding. The table was made by a
parser that walked every segment of every file.

| Directory | Files | Bytes | Smallest, largest | Size in pixels | Chroma | IJG quality | Distinct pictures |
| --- | ---: | ---: | --- | --- | --- | --- | ---: |
| `bat\bat_face\` | 21 | 201,053 | 7,500, 10,991 | 128 × 128 | 4:4:4 | 94 (20), 97 (1) | 20 |
| `jpg\` (`mcimg_NNNN`) | 348 | 3,718,858 | 4,492, 19,286 | 205 × 179 | 4:2:0 | 90 | 348 |
| `jpg\us\` (`dtimg_NNNN`) | 680 | 7,010,331 | 3,621, 18,843 | 211 × 134 (678), 211 × 140 (2) | 4:2:0 (473), 4:4:4 (207) | 90 (473), 94 (204), other (3) | 364 |
| `mnu\intm\` | 10 | 1,042,960 | 50,268, 129,861 | 512 × 448 | 4:4:4 | other | 10 |
| `mnu\pse\EP1\` | 71 | 9,539,004 | 34,911, 215,515 | 512 × 448 | 4:2:0 (70), 4:4:4 (1) | 100 (69), 75 (1), other (1) | 71 |
| `mnu\pse\EP2\` | 74 | 2,549,205 | 13,700, 75,533 | 512 × 448 | 4:2:0 | 75 (50), 90 (24) | 74 |
| `mnu\pse\test.jpg` | 1 | 130,179 | | 512 × 448 | 4:4:4 | other | 1 |
| `mnu\syno\` | 71 | 2,030,697 | 11,330, 47,195 | 512 × 448 | 4:4:4 | 80 | 71 |
| `mnu\umn\` | 8 | 43,284 | 4,137, 6,833 | 128 × 112 | 4:2:0 | 90 | 8 |
| `mnu\us\` | 2 | 52,115 | 13,829, 38,286 | 512 × 448 | 4:4:4 | 94 (`gameov1.jpg`), other (`wall.jpg`) | 2 |
| All | 1,286 | 26,317,686 | | | 4:2:0 (973), 4:4:4 (313) | | 969 |

"Chroma" is the sampling of the colour components: 4:2:0 when the luminance
component has the sampling factors 2 by 2 (byte `22`) and the two colour
components 1 by 1, 4:4:4 when all three are 1 by 1 (byte `11`). No file uses
4:2:2. The IJG quality is the quality setting of the Independent JPEG Group
library that reproduces both quantization tables of the file exactly, found
by scaling the standard tables of the JPEG standard with each setting from 1
to 100. "Other" marks the 16 files whose tables match no setting. They were
saved by programs with tables of their own ([section 4.5](#45-quality-and-tables)).

The 512 by 448 pictures cover the whole screen of the game, the same size as
its frame buffer. The smaller ones are drawn inside a frame of a menu.

### 4.2 The structure of the files

Every file is a baseline JPEG: one `SOF0` frame with 8-bit samples and three
components, one scan with all three components, Huffman coding, and no other
coding process. Every file starts with `SOI` and ends with `EOI` as its last
two bytes. No file has bytes after `EOI`, fill bytes before a marker or a
comment segment. The 1,286 files use five orders of segments.

| Segments in file order | Files | Families |
| --- | ---: | --- |
| `SOI APP0 DQT DQT SOF0 DHT DHT DHT DHT SOS EOI` | 1,270 | every family except `mnu\intm\` and `test.jpg` |
| `SOI APP0 APP1 APP13 APP1 APP2 APP14 DQT SOF0 DRI DHT SOS EOI` | 10 | `mnu\intm\` |
| `SOI APP0 APP1 APP13 APP1 APP14 DQT SOF0 DRI DHT SOS EOI` | 4 | `mnu\pse\test.jpg`, one of `EP1\`, two of `jpg\us\` |
| `SOI APP0 APP12 APP2 APP14 DQT SOF0 DHT SOS EOI` | 1 | `mnu\us\wall.jpg` |
| `SOI APP0 DQT DHT SOF0 SOS EOI` | 1 | one of `jpg\us\` |

The usual form has one `DQT` segment per table (67 bytes each) and one `DHT`
segment per Huffman table. The 16 other files hold both quantization tables in
one `DQT` segment of 132 bytes and all four Huffman tables in one `DHT` segment
of 418 bytes. The 14 files with Photoshop segments also set a restart interval
(`DRI`): 64 macroblocks in 12 files and 27 in 2. Their scans hold the restart
markers `RST0` to `RST7` in order, 55 in each of the 12 files and 16 in each of
the 2.

The application segments name the programs that wrote the files.

| `APP0` (JFIF) | Other application segments | Files | Families |
| --- | --- | ---: | --- |
| version 1.1, aspect ratio only, 1 × 1 | none | 947 | `jpg\` (343), `jpg\us\` (452), `EP1\` (70), `EP2\` (74), `mnu\umn\` (8) |
| version 1.0, aspect ratio only, 1 × 1 | none | 227 | `bat\bat_face\` (21), `jpg\us\` (205), `mnu\us\gameov1.jpg` |
| version 1.1, 96 dots per inch | none | 71 | `mnu\syno\` |
| version 1.1, 72 dots per inch | none | 23 | `jpg\` (2), `jpg\us\` (21) |
| version 1.1, 100 dots per inch | none | 3 | `jpg\` |
| version 1.2, 72 dots per inch | `APP1` Exif, `APP13` `Photoshop 3.0`, `APP1` XMP, `APP14` `Adobe`, in 10 files also `APP2` | 14 | `mnu\intm\` (10), `test.jpg`, `EP1\` (1), `jpg\us\` (2) |
| version 1.2, 100 dots per inch | `APP12` `Ducky`, `APP2` ICC profile, `APP14` `Adobe` | 1 | `mnu\us\wall.jpg` |

226 of the 227 files with JFIF 1.0 differ in one more way: their components
have the identifiers 0, 1 and 2, while all other files use 1, 2 and 3. The
227th, a file of `jpg\us\`, is the one with the short segment order
`SOI APP0 DQT DHT SOF0 SOS EOI`. Together with
their 4:4:4 sampling and their optimised Huffman tables, this marks them as the
output of one tool, used for the battle faces, the game over picture and the
4:4:4 Database pictures.

### 4.3 What the game decoder accepts

`xglJpegDecode` in `src/main/xgl_jpeg.c` decodes every JPEG file of the game.
It is a small baseline decoder of the game's own library. Its header walk is
simple: it searches the next `FF` byte, reads the marker after it, and acts on
the marker.

| Marker | What the decoder does |
| --- | --- |
| `SOI` (`D8`) | Nothing |
| `DRI` (`DD`) | Reads the restart interval |
| `DQT` (`DB`) | Reads 8-bit tables of 65 bytes until the segment ends. Table 0 is the luminance table, any other number is taken as the chrominance table |
| `SOF0` (`C0`) | Reads the height and the width, and the sampling factors of the first component only: `11` gives 4:4:4, `21` gives 4:2:2, `22` and any other value give 4:2:0 |
| `DHT` (`C4`) | Reads Huffman tables. `00` is the luminance DC table, `01` the chrominance DC table, `10` the luminance AC table, and any other class and number is taken as the chrominance AC table |
| `SOS` (`DA`) | Skips the 12 bytes of a three-component scan header without reading them, then decodes the scan and returns at the marker that ends it |
| `RST0` (`D0`) or `EOI` (`D9`) | Ends the walk |
| any other | Skips the segment by its length |

The decoder ignores the component identifiers and the table numbers of the
frame and scan headers. It always decodes three components in the order
luminance, first chrominance, second chrominance, with the luminance tables
for the first and the chrominance tables for the other two. That is why the
226 files with the identifiers 0, 1 and 2 decode like the others. Every file on
the discs fits these rules: all use 8-bit tables numbered 0 and 1, the Huffman
tables `00`, `01`, `10` and `11`, and the samplings `22` or `11`. The
application segments, including the large Photoshop segments of up to 5 KB,
are skipped by their lengths.

Every picture of this page is decoded to 32-bit pixels, four bytes per pixel,
in the destination buffer of the request. The request can also ask for 16-bit
pixels or for a transfer straight to the GS. The colour conversion and the inverse
transform run on the vector unit VU0. The request can scale the luminance and
chrominance or the red, green and blue channels by a percentage, and can limit
the width and height that are written. These options are described with the
codec on the [save data page](../architecture/save-data.md).

The diagram shows the walk.

```mermaid
flowchart TD
    S["cursor at the file"] --> F["search the next FF byte"]
    F --> M{"marker"}
    M -->|"D0 RST0 or D9 EOI"| END["end: size and dimensions<br/>written back to the request"]
    M -->|"D8 SOI"| F
    M -->|"DD DRI"| DRI["restart interval"] --> F
    M -->|"DB DQT"| DQT["table 0 luminance<br/>other chrominance"] --> F
    M -->|"C0 SOF0"| SOF["height, width,<br/>sampling of component 1"] --> F
    M -->|"C4 DHT"| DHT["00, 01, 10 by number<br/>other: chrominance AC"] --> F
    M -->|"DA SOS"| SOS["decode the scan<br/>VU0 transform and colour"] --> F
    M -->|"other"| SKIP["skip by length"] --> F
```

### 4.4 Annotated example

`mnu\umn\1.jpg` is the first of the eight pictures of the scene list, 6,166
bytes. Its header, up to the frame header, reads:

```text
0000  FF D8                         SOI
0002  FF E0 00 10                   APP0, 16 bytes
0006  4A 46 49 46 00                "JFIF"
000B  01 01                         version 1.1
000D  00 00 01 00 01                aspect ratio only, 1 x 1
0012  00 00                         no thumbnail
0014  FF DB 00 43                   DQT, 67 bytes
0018  00                            8-bit table 0 (luminance)
0019  03 02 02 03 02 02 03 03 ...   64 values in zigzag order (IJG quality 90)
0059  FF DB 00 43                   DQT
005D  01                            8-bit table 1 (chrominance)
005E  03 04 04 05 04 05 09 05 ...   64 values (quality 90)
009E  FF C0 00 11                   SOF0, 17 bytes
00A2  08                            8-bit samples
00A3  00 70 00 80                   height 112, width 128
00A7  03                            three components
00A8  01 22 00                      component 1: sampling 2 x 2, table 0
00AB  02 11 01                      component 2: sampling 1 x 1, table 1
00AE  03 11 01                      component 3: sampling 1 x 1, table 1
00B1  FF C4 ...                     four DHT segments, then SOS and the scan
```

The first quantization value 3 is the DC step of quality 90 (the standard
value 16 scaled by 0.2 and rounded). The picture has 8 by 7 macroblocks of
16 by 16 pixels.

### 4.5 Quality and tables

The quantization tables of 1,270 files are the two standard tables of the JPEG
standard scaled by one IJG quality setting.

| IJG quality | Files | Families |
| ---: | ---: | --- |
| 100 | 69 | `EP1\` |
| 97 | 1 | `bat\bat_face\zebulun.jpg` |
| 94 | 225 | `bat\bat_face\` (20), `jpg\us\` (204), `gameov1.jpg` |
| 90 | 853 | `jpg\` (348), `jpg\us\` (473), `EP2\` (24), `mnu\umn\` (8) |
| 80 | 71 | `mnu\syno\` |
| 75 | 51 | `EP2\` (50), `EP1\` (1) |
| other | 16 | `mnu\intm\` (10), `test.jpg`, `EP1\` (1), `jpg\us\` (3), `wall.jpg` |

At quality 100 every quantization step is 1, which is why the `EP1\` pictures
are the largest files, 134 KB on average against 34 KB for `EP2\` at the same
size of 512 by 448.

939 files use the four standard Huffman tables of the JPEG standard (Annex K),
the same tables that the game's own encoder writes
([section 7](#7-the-save-thumbnail)). The other 347 use optimised tables
computed for the picture, which makes their `DHT` segments shorter: the four
segments take 29, about 70, 28 and about 55 bytes instead of 31, 181, 31 and
181. All files of `bat\bat_face\`, `mnu\syno\`, `mnu\umn\` and `mnu\us\` use
optimised tables, and so do 15 of the 16 files with a single `DHT` segment.

### 4.6 How each family is used

Each family has one reader. The table sums up who reads which file and where
the picture goes.

| Family | Reader | Path built as | Picture buffer |
| --- | --- | --- | --- |
| `mnu\syno\` | `synopsisLoad` (`src/main/game_movie.c`) | `mnu\syno\NNN.jpg`, three digits | 512 × 448 at load address + 0x1FE00 |
| `mnu\intm\` | `intermissionScreenRun` | `mnu\intm\NN.jpg`, two digits | 512 × 448 screen buffer |
| `mnu\us\gameov1.jpg` | `gameOverScreen` | `mnu\xx\gameov1.jpg` with the language | 512 × 448 |
| `mnu\us\wall.jpg` | the model viewer of the Database (`src/main/modelViewer.c`) | `wall.jpg` in the language-bound menu files (key `0x0900000C`) | 512 × 448 backdrop |
| `jpg\mcimg_NNNN.jpg` | the Memory Code (`src/main/dataMode.c`) | `jpg\mcimg_%04d.jpg` | 0x9800-byte file buffer, 0x25000-byte picture buffer, 205 × 179 |
| `jpg\us\dtimg_NNNN.jpg` | the entry viewer of the Database (`src/main/dbEntryViewer.c`) | `jpg\<lang>\dtimg_%04d.jpg` | 211 × 134 |
| `mnu\umn\N.jpg` | the scene list (`src/main/sceneList.c`) | `mnu\umn\%d.jpg` with the slot number plus 1 | eight slots of 0xE000 bytes, 128 × 112 |
| `bat\bat_face\NAME.jpg` | the battle voice cut-ins (`faceCutInStart`, `src/ov02/kaogura.c`) | `bat\bat_face\%s.jpg` | decoded by `faceCutInJpegReadDone`, 128 × 128 |
| `mnu\pse\EP1\`, `EP2\` | the narrated episodes (`src/main/NarrEv.c`) | `#IMG_READ n EP1/NAME.jpg` in the episode script, with the prefix `mnu/pse/` | 512 × 448 |

#### The synopsis

When a saved game is loaded, `synopsisLoad` picks a picture
by the story progress from a table of 79 rows, each a threshold and a picture
number ([Title and boot](../game/title-and-boot.md)). The table names 72
distinct pictures: 5, every multiple of 10 from 10 to 670, and 391, 641, 642
and 643. The 71 files of `mnu\syno\` are exactly these pictures except
picture 5. `mnu\syno\005.jpg` does not exist, so the first row of the table,
which the progress 0 to the first threshold selects, makes `synopsisLoad`
return -1 and no synopsis is shown. The picture is decoded 0x1FE00 bytes into
the work area. Over its bottom 128 rows the frame `mnu\us\syno.png` is blended
([section 5](#5-png-pictures)), and a 512 by 64 panel at +0xC0000 of the
picture is made opaque for the text.

#### The intermission

The intermission number is the pending movie word of the game loop.
`intermissionScreenRun` writes its two digits into `mnu\intm\00.jpg` and
reads the file. The discs hold `01.jpg` to `10.jpg`, all
made in Photoshop, at 4:4:4 and with restart markers. A missing number makes
the screen return without showing anything. The black cover starts at 128 and drops by 2
per frame, so the picture fades in over 64 frames.

#### The Memory Code and the Database

The 348 `mcimg` pictures are numbered
7000 to 7699 and 8000 to 9248 (101 and 247 files). The number is the picture
number of an event or a scene of the Memory Code
([Database viewer](../game/database-viewer.md)). The largest file is 19,286
bytes, well inside the file buffer of 0x9800 bytes, and the decoded picture of
146,780 bytes fits the 0x25000-byte buffer. The 680 `dtimg` pictures belong to
the entries of the Database. Their numbers run from 0 to 2379 in three ranges:
327 files below 1000, 332 from 1000 to 1999 and 21 from 2000. Many numbers of
the second range show the same picture as the number 1000 lower
([section 4.7](#47-duplicates)).

#### The battle faces

The 21 pictures of `bat\bat_face\` are the faces shown
when a character speaks in battle: `asher`, `dinah`, `dinah_b`, `dinah_f`,
`dinah_r`, `reuben` and `zebulun`, each with a `_dead` variant, and
`eve00` to `eve06`. `eve00.jpg` and `eve01.jpg` are byte for byte the same.

#### The narrated episodes

The episode scripts `mnu\pse\episode1.txt` and
`episode2.txt` load their pictures with lines such as
`#IMG_READ 0 EP1/001_000001.jpg`. The first script names each of the 71 files
of `EP1\` once, the second has 76 references to the 74 files of `EP2\`.
No picture of the two directories is left unused. `mnu\pse\test.jpg` is named
by no script.

The diagram groups the families by the screen that shows them.

```mermaid
flowchart LR
    subgraph full["512 x 448, full screen"]
        SY["mnu\syno\ 71"]
        IN["mnu\intm\ 10"]
        GO["gameov1.jpg"]
        WA["wall.jpg"]
        EP["EP1\ 71, EP2\ 74"]
    end
    subgraph small["inside a menu frame"]
        MC["jpg\mcimg 348<br/>205 x 179"]
        DT["jpg\us\dtimg 680<br/>211 x 134"]
        UM["mnu\umn 8<br/>128 x 112"]
        BF["bat\bat_face 21<br/>128 x 128"]
    end
    SY --> S1["synopsis at load"]
    IN --> S2["intermission"]
    GO --> S3["game over"]
    WA --> S4["Database model viewer"]
    EP --> S5["narrated episodes"]
    MC --> S6["Memory Code"]
    DT --> S7["Database entries"]
    UM --> S8["scene list"]
    BF --> S9["battle voice cut-in"]
```

### 4.7 Duplicates

The 1,286 files hold 969 different pictures. No picture is shared between two
families. Inside the families only two have copies.

- `bat\bat_face\eve00.jpg` and `eve01.jpg` are identical.
- `jpg\us\` holds 364 different pictures in 680 files. 263 pictures exist
  more than once, in 579 files, and one picture exists six times
  (`dtimg_0241`, `0243`, `0267`, `1241`, `1243` and `1267`). The copies are
  separate files on the disc, so the Database can read every entry's picture
  by its own number.

The two pictures of 211 by 140 pixels are `dtimg_0124.jpg` and
`dtimg_1124.jpg`, a number and its copy 1000 higher. All other `dtimg`
pictures are 134 rows high. The entry viewer cuts the six extra rows: the
panel of `src/main/dbEntryViewer.c` draws the picture as strips 211 pixels
wide down to the texture row 134 and never reads below it, so rows 134 to 139
of these two pictures never reach the screen.

### 4.8 JPEG pictures inside credit.bin

`mnu\credit.bin` (72,064 bytes, group 00) holds the pictures of the credits
that the logo screen of OV01 shows (`src/ov01/logo.c`). It is a pack with an
offset table, checked here on this one file. The first word is the size of the table in bytes, 16, so the
table has four entries. The table words are `0x10`, `0x4F50`, `0x9F2C` and
`0xD22E`. The data starts at 0x40, the table size rounded up to 64 bytes, and
picture k starts at 0x40 plus its table offset rounded up to 64. The first
word is the size and stands for the offset 0, which the loader writes back as
0.

| Picture | File offset | Bytes | Size in pixels | Chroma |
| ---: | --- | ---: | --- | --- |
| 0 | 0x00040 | 20,304 | 512 × 448 | 4:4:4 |
| 1 | 0x04FC0 | 20,396 | 512 × 448 | 4:4:4 |
| 2 | 0x09F80 | 13,038 | 512 × 448 | 4:4:4 |
| 3 | 0x0D280 | 18,117 + 59 bytes of padding | 512 × 448 | 4:4:4 |

Each picture is a complete JPEG file that ends with `EOI`, and the bytes
between two pictures are padding up to the next multiple of 64. The four
pictures have the plain segment order of section 4.2. `mnu\diskchg.bin`
(234,176 bytes) uses the same kind of table with eight entries. Its first entry is a 512 by 448 JPEG picture, the background of the disc
change screen. The other seven are short CRI ADX sounds (signature `80 00`,
data offset 0x24, one channel, 24,000 samples per second, 1.0 to 1.7 seconds
each), the voices of that screen.
The pack layouts belong to the menu files.

## 5. PNG pictures

Four PNG files hold pictures that need an alpha channel. They are ordinary
PNG files: an 8-byte signature, an `IHDR` chunk, `IDAT` chunks of 8,192 bytes
except the last, and `IEND`. All four are 8-bit RGBA (colour type 6), not
interlaced, with a zlib stream that starts `78 9C`. None has an ancillary
chunk. Every chunk CRC is correct, and the inflated data of each file is
exactly one filter byte plus 4 bytes per pixel for every row. This was checked
on all four files.

| File | Group | Bytes | Size in pixels | Chunks | Alpha values | Shown by |
| --- | --- | ---: | --- | ---: | --- | --- |
| `mnu\titlebg.png` | 00 | 33,424 | 512 × 448 | 7 | 0 to 250, 97 % of the pixels 0 | the title screen, as the layer drawn over the title clips |
| `mnu\us\title1.png` | 00 | 57,508 | 512 × 448 | 10 | 0 to 255 | the title screen: the game logo, the subtitle and the copyright line |
| `mnu\us\syno.png` | 00 | 16,695 | 512 × 128 | 5 | 0 to 255 | the synopsis: a small logo at the left of the bottom band |
| `mov\us\w09.png` | 10 | 98,342 | 512 × 320 | 14 | 0 to 255 | the last cue of the movie `s020000`: the large game logo |

`titlebg.png` shows only thin grey and blue construction lines, circles and
squares, on a transparent background. `title1.png` shows the logo
"Xenosaga Episode III", the subtitle "Also sprach Zarathustra" and the
copyright line of Namco Bandai Games. `title1.png` and `syno.png` are in the
language directory (the code writes `mnu\xx\`), `titlebg.png` is not. `w09.png`
is in the language directory of the movie captions of disc 1.

The PNG reader of the executable decodes a file that is already in memory
([Runtime libraries](../architecture/runtime-libraries.md#zlib-and-libpng)).
`pngContextInit` prepares a context with a work area. `pngContextReadInfo`
reads the chunks, inflates the image data and writes the unfiltered rows, one
after the other, to the pixel buffer named in the second word of the context.
`pngContextReadImage` turns those rows into 32-bit pixels for the GS at the
address it is given: it looks up the colours of a palette image, gives the
pixels of an RGB image the alpha 0x80, and for an RGBA image clears the fully
transparent pixels and halves the other alphas as (alpha + 1) / 2.

- `Title()` in `src/ov01/title.c` reads `title1.png` and `titlebg.png` when
  `xglCdGetFileSize` finds them and decodes each into a region of 0xE0000
  bytes, 512 by 448 pixels of 4 bytes. `titleSendBackground` later sends the
  background picture as four strips of 112 rows.
- `captionParseRecord` decodes `w09.png` into its 0xA0000-byte block, 512 by
  320 pixels, with the work area at 0x980000
  ([section 3.7](#37-the-cue-format)).
- `synopsisLoad` reads `syno.png` and blends 0x10000 pixels, 128 rows of 512,
  from address 0xA40000 over the bottom 128 rows of the synopsis picture. Each
  pixel with an alpha above 0 is mixed with the weight (alpha + 1) / 2 out of
  128. The function calls `pngContextInit` and `pngContextReadInfo` but not
  `pngContextReadImage`. It sets the pixel buffer of the context to 0xA40000
  first, so `pngContextReadInfo` decodes the rows of `syno.png`, an RGBA
  picture of 512 by 128 pixels, to that address, and the blend reads them
  there. The halving of the alpha that `pngContextReadImage` would do is part
  of the blend weight.

## 6. icon.bin, the save folder template

### 6.1 Layout

A save of Xenosaga Episode III is a folder on the memory card. Besides the
save data it holds the files that the browser of the console reads to show
the save: `icon.sys`, which describes the entry, and a 3D icon. The game keeps
both in one template file, `mnu\us\icon.bin` (13,056 bytes, group 00), named
`mnu\xx\icon.bin` in the code (`gSaveIconPathTemplateText` in
`src/main/saveScreen.c`). The layout below was checked on this file, the only template on the
discs. The file is a create request of the memory card layer, `McCreateFileTable` in `src/main/xgl_mc_request.c`: a table of 16
words, then the contents of `icon.sys`, then the other files.

| Offset | Size | Contents |
| --- | --- | --- |
| 0x0000 | 64 | Table of 16 signed words: 8, 964 (0x3C4), 12,966 (0x32A6), then 13 zeros |
| 0x0040 | 0x3C4 | `icon.sys`, 964 bytes |
| 0x0404 | 60 | Zero, padding to a multiple of 64 |
| 0x0440 | 11,942 | `system.ico` |
| 0x32E6 | 26 | Zero |

The words of the table are offsets measured from the end of the table. The
data starts at word 0 rounded up to 64, here 8 rounded up to 0x40. File k
starts at word k rounded up to 64 and ends at word k + 1, both measured from
there. `icon.sys` ends at 0x3C4. `system.ico` starts at 0x400 and ends at
0x32A6, so it lies at 0x440 to 0x32E6 in the file. Word 3 is 0, which tells the
create request that the template has no `copy.ico` and no `delete.ico`.

### 6.2 icon.sys

The `icon.sys` part has the layout that the PlayStation 2 browser reads. The
game models it as `McIconSys` (a header of 0xC0 bytes, the title, the three
icon names and a reserved area).

| Offset | Size | Field | Value in icon.bin |
| --- | --- | --- | --- |
| 0x000 | 4 | Magic | `PS2D` |
| 0x004 | 2 | Reserved | 0 |
| 0x006 | 2 | Byte offset of the second line of the title | 32 |
| 0x008 | 4 | Reserved | 0 |
| 0x00C | 4 | Opacity of the background | 64 |
| 0x010 | 64 | Background colours of the four corners, 4 words each (red, green, blue, alpha) | top left and top right 0, 0, 0, bottom left and bottom right 128, 128, 128 |
| 0x050 | 48 | Directions of three lights, 4 floats each | (0.5, 0.5, 0.7071), then two zero lights |
| 0x080 | 48 | Colours of the three lights | (0.8, 0.8, 0.8), then zero |
| 0x0B0 | 16 | Ambient colour | (0.3, 0.3, 0.3) |
| 0x0C0 | 68 | Title in Shift-JIS, two lines | see below |
| 0x104 | 64 | File name of the icon in the list | `system.ico` |
| 0x144 | 64 | File name of the icon when copying | `system.ico` |
| 0x184 | 64 | File name of the icon when deleting | `system.ico` |
| 0x1C4 | 512 | Reserved | 0 |

So the browser shows the save over a background that runs from black at the
top to grey at the bottom, lit by one white light from the upper front, and
uses the same icon for the list, for copying and for deleting.

The title holds 33 full-width Shift-JIS characters and a NUL. The first line
is `ＸｅｎｏｓａｇａＥＰＩＩＩ−００`, 16 characters or 32 bytes, which is
why the second line starts at byte 32. The second line is the placeholder
`セーブされたロケーション１６文字`, "saved location, 16 characters". The game
never writes this placeholder to a card unchanged. `xglMcSetIconTitle`
replaces the two zeros (characters 14 and 15) with the number of the save
file in full-width digits, and replaces the second line, from character 16,
with up to 16 characters of a text that `saveScreenBuildIconTitle` builds from
the message 630, the name of the party leader, the leader's level and, in some
cases, the message 641. The rest of the second line is filled with zeros. A
save in the console browser is therefore titled like `ＸｅｎｏｓａｇａＥＰＩＩＩ−０７`
followed by the leader text.

### 6.3 system.ico, the 3D icon

`system.ico` is a PlayStation 2 3D icon: a model with vertex positions,
normals, texture coordinates and colours, an animation, and a 128 by 128
texture. The parser read the whole file and accounted for every byte.

| Offset | Size | Field | Value |
| --- | --- | --- | --- |
| 0x000 | 4 | Magic | 0x00010000 |
| 0x004 | 4 | Number of shapes (animation targets) | 1 |
| 0x008 | 4 | Texture type | 0x0E, a compressed texture |
| 0x00C | 4 | Not identified | 0 |
| 0x010 | 4 | Number of vertices | 36 |
| 0x014 | 36 × 24 | Vertices | see the next table |
| 0x374 | 20 | Animation header: tag, frame length, speed, offset, frame count | 1, 1, 1.0, 0, 1 |
| 0x388 | 16 | Frame 0: shape 0, one key, key time 0.0 and value 1.0 | |
| 0x398 | 4 | Size of the compressed texture | 11,018 |
| 0x39C | 11,018 | Texture, run-length coded | |

| Offset in the vertex | Size | Contents |
| --- | --- | --- |
| 0x00 | 8 | Position of shape 0: x, y, z, w as signed 16-bit numbers, 4,096 = 1.0 |
| 0x08 | 8 | Normal: x, y, z, w |
| 0x10 | 4 | Texture coordinates u, v, 4,096 = 1.0 |
| 0x14 | 4 | Colour, red, green, blue, alpha |

The 36 vertices make 12 triangles, the six faces of a box. Its corners are at
x ±2.5, y from -3.09 to 0 and z ±0.25: a flat card 5 units wide, 3.09 high and
0.5 thick. Each face has two triangles with the normal of the face, and every
face maps the same part of the texture, u from 0 to 1 and v from 0 to 0.617,
the top 79 rows. Every vertex has the colour (127, 127, 127, 128). The
animation has one frame, so the card does not change shape. It turns only by
the rotation the browser gives to every icon.

The texture is 128 by 128 pixels of 16 bits (5 bits each of red, green and
blue and one bit of alpha). It is coded in runs of 16-bit words. A word with
the top bit set is followed by 0x10000 minus the word literal pixels. Any
other word is followed by one pixel that repeats as many times as the word
says. The 11,018 bytes decode to exactly 16,384 pixels, in 595 repeat runs and
533 literal groups. The picture shows the logo "Xenosaga Episode III" with the
subtitle "Also sprach Zarathustra" on a white ground in its top 79 rows, which
is the part the card shows.

```mermaid
flowchart TD
    ICO["system.ico, 11,942 bytes"] --> H["header 20 bytes<br/>0x10000, 1 shape, type 0x0E, 36 vertices"]
    ICO --> V["36 vertices of 24 bytes<br/>position, normal, uv, colour"]
    ICO --> A["animation<br/>1 frame, key 0.0 = 1.0"]
    ICO --> T["texture<br/>11,018 bytes run-length coded"]
    V --> BOX["box 5 x 3.09 x 0.5<br/>12 triangles"]
    T --> TEX["128 x 128, 16-bit pixels<br/>logo in the top 79 rows"]
    BOX --> CARD["the icon: a card<br/>with the logo on every face"]
    TEX --> CARD
```

### 6.4 How a save folder is made

When the save screen opens for saving, it makes the thumbnail
([section 7](#7-the-save-thumbnail)) and then reads `icon.bin` into a buffer of
0x4000 bytes. Before a save it lets `xglMcSetIconTitle` put the number and the
leader text into the title, and hands the buffer to the
create request of the memory card layer. `xglMcAdvanceCreateRequest` then
runs one step per frame.

1. It deletes an old save and an old `dummy.bin` of the folder. A missing file
   is not an error.
2. It copies the `icon.sys` part of the buffer into its own state. The file
   `icon.sys` of the folder is written from this copy when the save itself is
   written, after its reserved tail has been cleared.
3. It opens, writes and closes `system.ico` with the bytes from 0x400 to
   0x32A6 of the data part.
4. Because word 3 of the table is 0, it ends here. With a longer table it
   would go on with `copy.ico`, `delete.ico` and a `dummy.bin` that fills the
   folder up to 0x42400 bytes, counting each file rounded up to 1 KB.

The save data itself is written by other requests
([Save data](../architecture/save-data.md)).

```mermaid
sequenceDiagram
    participant S as save screen
    participant B as icon.bin buffer
    participant R as create request
    participant M as memory card
    S->>B: read mnu\us\icon.bin
    S->>B: xglMcSetIconTitle, number and leader text
    S->>R: create request with the buffer
    R->>M: delete old save and dummy.bin
    R->>R: keep the icon.sys part
    R->>M: open, write, close system.ico (11,942 bytes)
    R->>R: word 3 is 0, stop
    S->>M: save request writes the data and icon.sys
```

## 7. The save thumbnail

Every save carries a picture of the place where it was made, shown next to
the save in the game's own save screen. The picture is not a file of the disc.
The game makes it at save time with its own baseline JPEG encoder,
`xglJpegEncode` in `src/main/xgl_jpeg.c`, and stores it in the save image at
offset 0x58, in a field of 4,096 bytes ([Save data](../architecture/save-data.md)).

`saveThumbnailEncode(quality, buffer)` in `src/main/saveScreen.c` first
sends a GS packet that copies a 128 by 112 reduction of the screen to GS block
0x3800, then asks the encoder for a JPEG of that region.

| Field of the request | Value for the thumbnail |
| --- | --- |
| Frame buffer base, width | 0x3800, 8 (512 pixels) |
| Origin | 0, 0 |
| Width, height | 128, 112 |
| Luminance and chrominance quality | the quality given, or 10 when it is 0 or less |
| Sampling | 0, which is 4:4:4 |

The encoder does not build the JPEG headers itself. It copies a fixed header
of 0x26F (623) bytes, `headerALL` in the data of the executable (624 bytes at
0x004C69B0 of `SLUS_213.89`, the last byte being a zero that is not copied),
patches five places in it, and appends the scan. No thumbnail exists on the discs, so the layout below comes from the 624
bytes of `headerALL`, parsed from the executable, and from the encoder that
patches them.

| Offset | Segment | Contents in headerALL | Patched with |
| --- | --- | --- | --- |
| 0x000 | `SOI` | | |
| 0x002 | `APP0`, 16 bytes | `JFIF` 1.1, aspect ratio only, density 100 × 125 | at 0x00E: X density = 44,800 / height, Y density = 64,000 / width, so 400 × 500 for the thumbnail |
| 0x014 | `DQT`, table 0 | 64 values of `FF` | at 0x019: the luminance table of the quality, in zigzag order |
| 0x059 | `DQT`, table 1 | 64 values of `FF` | at 0x05E: the chrominance table |
| 0x09E | `SOF0`, 17 bytes | 8-bit, height and width `FFFF`, three components 1, 2, 3 with the tables 0, 1, 1, sampling of component 1 `FF`, of components 2 and 3 `11` | at 0x0A3: height and width, at 0x0A9: the sampling `11`, `21` or `22` |
| 0x0B1 | `DHT` `00` | standard luminance DC table | read by the encoder to build its codes |
| 0x0D2 | `DHT` `10` | standard luminance AC table | read by the encoder |
| 0x189 | `DHT` `01` | standard chrominance DC table | read by the encoder |
| 0x1AA | `DHT` `11` | standard chrominance AC table | read by the encoder |
| 0x261 | `SOS`, 12 bytes | components 1, 2, 3 with the tables `00`, `11`, `11`, spectral range 0 to 63 | |
| 0x26F | | scan data, then `EOI` | written by the encoder |

The density values keep the ratio of 4 to 5 that `headerALL` has for a 512 by
448 picture (44,800 / 448 = 100 and 64,000 / 512 = 125). The quantization
tables are the standard tables of the JPEG standard (`LQTableOrg_1` and
`CQTableOrg_2` in the executable) scaled by the quality in the manner of the
IJG library. A thumbnail is therefore a file in the same plain segment order
as 1,270 of the pictures on the disc, with the standard Huffman tables of 939
of them, at 4:4:4 like the faces of the battle cut-ins.

The save screen tries the qualities 75, 50 and 25 and then 0, which the
encoder turns into 10, and keeps the first JPEG of at most 0x1000 bytes. The
loop has no other way out: if even quality 10 gave more than 4,096 bytes, the
next values (-25, -50 and so on) would all be encoded as 10 again and the loop
would not end. The JPEG is then copied into the save image as a block of
exactly 0x1000 bytes, the picture followed by the zeros of the cleared work
buffer.

To show a save, `saveThumbnailDecode` decodes the JPEG at offset 0x58 of the
save image with `xglJpegDecode` into a slot of 0xE000 bytes, 128 by 112 pixels
of 4 bytes, which the save screen uploads as a texture.

```mermaid
flowchart LR
    SCR["screen"] --> PKT["GS packet<br/>128 x 112 copy at block 0x3800"]
    PKT --> ENC["xglJpegEncode<br/>quality 75, 50, 25, 10"]
    HDR["headerALL<br/>623 bytes"] --> ENC
    ENC --> J["JPEG of at most 4,096 bytes<br/>4:4:4, standard Huffman tables"]
    J --> IMG["save image +0x58<br/>0x1000 bytes"]
    IMG --> CARD["memory card"]
    CARD --> DEC["saveThumbnailDecode<br/>xglJpegDecode"]
    DEC --> TEX["0xE000-byte slot<br/>texture of the save list"]
```

## 8. Files the code names that are not on the discs

The code and the data name a few files of these formats that neither disc
holds.

| Named as | Named by | What happens |
| --- | --- | --- |
| `mnu\syno\005.jpg` | the first row of the synopsis table, `synopsisLoad` | The read fails, the function returns -1 and no synopsis is shown for the earliest story progress |
| `mnu\intm\11.jpg` and higher | `intermissionScreenRun` for an intermission number above 10 | The screen returns at once. Only `01.jpg` to `10.jpg` exist |
| `mov/sfd.lst` | `movieListLoadLines` in `src/main/movieList.c`, the developer movie list | The developer list has no file to read |
| `mnu/pse/test.txt` | the fifth entry of the episode script list of `src/main/NarrEv.c` | The file is absent, so this entry of the list cannot play |
| `_prog/iwase/cat.jpg`, `_prog/iwase/cat2.jpg` | `narrEvCatPictureTest` in `src/main/NarrEv.c` | Pictures of a development path. The test loop reads the two pictures in turn every 60 frames, or on a button, while it types a test text |
| a caption `mov\us\NAME.txt` for 7 story movies, `evt\us\NAME.txt` for 19 events and `mov\us\bat\NAME.txt` for 199 battle voice lines | the caption loaders | The scene plays without captions |

The opposite also occurs. `mnu\pse\test.jpg`, `evt\us\s060600.txt` and the
caption files of six battle lines (`CHRV_EVE0200`, `0201`, `0203`, `0204`,
`0305` and `KAOV_EVE0304`) are on the disc, but nothing names them or the
voice stream they would caption is missing.

## 9. Open questions

- The block at 0x6E, the bytes
  `03 01 01 01` at 0x9E and the parameter bytes of the stream records are the
  same in all 39 files, and their meaning is not known. The game does not read
  them.
- The battle captions are stepped by the count
  `soundVoiceGetLevel(voice) × 30 / 100` (`faceCutInsUpdate` in
  `src/ov02/kaogura.c`). `soundVoiceGetLevel` returns 100 times the quotient
  of two numbers that the sound driver reports for the voice stream. What
  these two numbers measure was not established, so the times of
  `mov\us\bat\` are given in frames only.
- The word at 0x0C of `system.ico` is 0. Its role in the 3D icon format was
  not established. The game only copies the file to the memory card.

The decoding of `syno.png`, the drawing of the byte 0xE4 and the height of
the two 140-row `dtimg` pictures are settled above.

## Source files

The CRI Sofdec library, the PNG reader and the memory card library of the
console are not game code. The game code that names, reads and writes the
files of this page:

| File | Role for these formats |
| --- | --- |
| `src/main/moviePlayer.c` | `moviePlayerSetDimensions`, `moviePlayerSetupObject` (creation parameters of the Sofdec player), `moviePlayerStartFile` (path `mov\NAME`, file key `%08x.%08x`), `makeGstransChain` (macroblock upload) |
| `src/main/xgl_1.c` | `gMoviePathPrefixText`, the prefix `mov\` |
| `src/main/game_movie.c` | `moviePlayWithCaptions`, the caption loader and both caption formats (`captionLoadFile`, `caption_convert`, `caption_getparam`, `caption_nextline`, `captionParseTime`, `captionStepText`, `captionConvertMono`, `captionParseRecord`, `captionDrawCues`), `synopsisLoad` (`mnu\syno\NNN.jpg`, `syno.png`), `intermissionScreenRun` (`mnu\intm\NN.jpg`), `gameOverScreen` (`gameov1.jpg`) |
| `src/main/EventViewer.c` | Loads the event captions with `captionLoadFile(buffer, "evt/", name)` and steps them |
| `src/main/movieList.c` | The developer movie list `mov/sfd.lst` |
| `src/ov01/title.c` | The title clips `titlebg1.sfd` to `titlebg3.sfd` and their rotation (`titleAdvanceMovie`), `title1.png` and `titlebg.png` |
| `src/ov01/logo.c` | `mnu\credit.bin`, the credit pictures |
| `src/ov02/kaogura.c` | `faceCutInStart`: battle faces `bat\bat_face\%s.jpg`, battle captions `mov/%s/bat/%s.txt`, voice streams `bat_voice\%s`, `faceCutInJpegReadDone` |
| `src/main/xgl_jpeg.c` | `xglJpegDecode` (marker walk, `DefineQuantizeTable`, `DefineHuffmanTable`, `StartOfFrame`, `StartOfScan`), `xglJpegEncode` with the header `headerALL` and the tables `LQTableOrg_1` and `CQTableOrg_2` |
| `src/main/dataMode.c` | The Memory Code pictures `jpg\mcimg_%04d.jpg` |
| `src/main/dbEntryViewer.c` | The Database entry pictures `jpg\<lang>\dtimg_%04d.jpg` |
| `src/main/modelViewer.c` | The backdrop `wall.jpg` of the model viewer |
| `src/main/sceneList.c` | The scene list pictures `mnu\umn\%d.jpg` |
| `src/main/NarrEv.c` | The episode scripts and their `#IMG_READ` pictures under `mnu/pse/` |
| `src/main/jpegLoad.c` | A small loader that reads and decodes a JPEG file into a buffer |
| `src/main/saveScreen.c` | The save screen: `gSaveIconPathTemplateText` (`mnu\xx\icon.bin`), `saveThumbnailEncode`, `saveThumbnailDecode`, `saveScreenBuildIconTitle` (the leader text of the title) |
| `src/main/xgl_mc_request.c` | `McCreateFileTable`, `McIconSys`, `xglMcSetIconTitle`, `xglMcAdvanceCreateRequest` |
| `src/main/mcSaveImage.c` | The save image with the thumbnail field `gSaveThumbnailEncoded` |
