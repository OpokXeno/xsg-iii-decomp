# The shop screen and the U.M.N. scene list

Two full-screen menus of Xenosaga Episode III live in the files `src/main/shopScreen.c` and `src/main/sceneList.c`. The first is the **shop**. It reads a small table from the file `mnu\shop\NN.shp`, offers the items and equipment of that table for sale, buys and sells them for money and has a built-in equipment page. The second is a **list of eight scene entries**. Each entry has a preview picture read from `mnu\umn\N.jpg`, a title, a short text and an unlock condition tied to the story progress. When the player confirms an entry the game leaves the field menu and enters a special place with a way back.

Both screens are started from the field by a small object that stands on a map. The object has one of four models called `Save_P`, `Evs_P`, `Ret_P` and `Shop_P`. The player walks into its range and presses CIRCLE. The shop can also be opened by a script through the native `OpenShop`. Both screens take over the game loop while they are open, draw the same moving backdrop (the shard field) behind their windows and give control back when they close. The shop returns a flag that says whether anything was bought or sold. A change of equipment on its equipment page does not set that flag.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/shopScreen.c` | The shop. Opening and closing (`shopOpenGuarded`, `shopOpenAndRun`, `shopScreenInit`, `shopScreenDestroy`), the per-frame update and the frame loop (`shopScreenUpdate`, `shopScreenRun`), the item lists and their rules (`shopListBuild`, `shopListHeadingSetup`, `shopSceneEnter`), the equipment page (`shopEquipSetMode`, `shopEquipUpdate`), all drawing (`shopScreenDraw`, `shopPanelDraw`, `shopStatCompareDraw`, `shopInfoBoxDraw`) and the shop table type `ShopTable` |
| `src/main/sceneList.c` | The scene list. The state block (`SceneList`), the sequential preview loader (`previewReadStart`, `previewReadCallback`, `jpegDecode`), the drawing of the panels and the preview pictures (`sceneEntryPanelDraw`, `previewPictureSubmit`, `sceneListDraw`), the per-frame update, the frame loop and the entry point `sceneListRun`, plus the table of the eight entries `gSceneListEntries` |

Other files take part and are explained on their own pages. `src/main/terminalObject.c` holds the update of the field object that starts both screens (see [Audio](../architecture/audio.md)) and `src/main/playerController.c` creates that object (see [Map units](map-units.md)). `src/main/partyNatives.c` holds the native `OpenShop` (see [Natives](../scripting/natives.md)). `src/main/equipSkill.c` holds the item tables, the inventory counts and the equip commands that the shop uses (see [Party and growth](party-and-growth.md)). The windows, lists and prompts come from `src/main/pagedTable.c`, `src/main/sheetFrame.c`, `src/main/helpLine.c`, `src/main/menuStatusWindows.c`, `src/main/keyGuide.c` and `src/main/partyRoster.c` (see [Windows and widgets](../libraries/ui-windows.md)). The moving backdrop of both screens is drawn by `src/main/shardField.c` (see [Party and growth: The shard field](party-and-growth.md#the-shard-field)). The equipment page of the shop is a copy of the equipment page of the main menu in `src/main/mainMenu.c` (see [Main menu](main-menu.md)).

## How the screens are reached

The screens are started from two places. The field object can open both of them, the native `OpenShop` opens only the shop.

1. The field object. A script creates it with the native `setNumber` and the selector 0x8000 (see [Natives](../scripting/natives.md)). `setNumber` takes two to four values: the key of the new slot, the selector, then an index from 0 to 3 and an argument. An argument that the script leaves out is -1. `slotCreateBySelector` in `src/main/find_native_method.c` reads them and `slotCreateFocus` passes the key, the index and the argument on. The creation function `servicePointCreate` in `src/main/playerController.c` picks the model from the index and stores the argument. The object it creates is an interaction point of the field. The update function of the new object is `terminalUpdate` in `src/main/terminalObject.c`.
2. The native `OpenShop`. The function `scriptOpenShop` in `src/main/partyNatives.c` reads one argument, the shop number, and calls `shopOpenGuarded` between two calls of `cameraCaptureOrRestoreSlots` (1, then 0). Those two calls save the camera slots before the screen and put them back afterwards. The native returns the result of the shop.

The four values of the index select a model and an action.

| Index | Model id | Model name | Action when the player presses CIRCLE inside the range |
| --- | --- | --- | --- |
| 0 | 0x02040189 | `Save_P` | `saveScreenRun(0)`, the save screen (see [Save data](../architecture/save-data.md)) |
| 1 | 0x0204018A | `Evs_P` | `sceneListRun()`, the scene list of this page |
| 2 | 0x0204018B | `Ret_P` | None. The update function has no case for this index |
| 3 | 0x0204018C | `Shop_P` | `shopOpenGuarded(argument)`, the shop of this page. The argument is the shop number |

The four model names are the last four entries of the model name table `gXcMdlObjNames` of `src/main/xc_decode.c`, which has 397 names (the strings themselves are stored in `src/main/characterResourceTable.c`). The ids are the key base 0x02040000 plus the position in that table (393 to 396). See [Files and resources](../architecture/files-and-resources.md) for the key base.

### The field object

`terminalUpdate` runs every frame for each of these objects.

1. It finds the player slot (`RgDispModelFindByKey(0)`) and measures the distance between the player and the object. The range is the field `halfScale` of the object, which `servicePointCreate` sets to half of the game scale (`gGameLoopRuntimeView.gameScale` times 0.5).
2. When the player is outside the range, bit 0 of the object flags is cleared. When the player comes inside and the bit was clear, the object starts its entry reaction: the spawn counter is set to 0, the rate is set to 0.6283185 (36 degrees in radians), the menu sound 0x19 plays and, for index 0 only, `battleEntriesResetToMax` runs.
3. While the bit is set, a counter runs down and every 30 frames `terminalSpawnRing` spawns an effect record at the object. The record gets a row of four floats from `gTerminalRingTable`, one row per index (the table has four rows).
4. The rate is multiplied by 0.95 each frame and clamped at 0.10471975 (6 degrees in radians). It is added to an accumulator of the object state every frame.
5. A wait counter that `servicePointCreate` sets to 75 frames must reach 0 before the object accepts input. While it counts down the function returns after this step.
6. The input test needs four things at once: bit 0x04000800 of the first game loop flag word is clear, the player slot has bit 0x400000 set, the in-range bit is set and CIRCLE (0x20) is newly pressed. The meaning of the first two flags is explained on [Field](field.md).
7. For the save point and the shop the function first calls `cameraCaptureOrRestoreSlots(1)`, `soundDriverSetOutputMode(1)` and `soundSlotSetLevelIfStill(1, 1)`. After the screen returns it undoes the three calls with the arguments 0. The scene list does not make these calls.

```mermaid
flowchart TD
    S["Script native setNumber<br/>selector 0x8000"] --> O["Field object<br/>model Save_P, Evs_P, Ret_P or Shop_P"]
    O --> U["terminalUpdate<br/>every frame"]
    U --> R{"Player in range<br/>75 frames passed<br/>CIRCLE pressed"}
    R -->|"index 3"| SH["shopOpenGuarded<br/>the shop"]
    R -->|"index 1"| SP["sceneListRun<br/>the scene list"]
    R -->|"index 0"| SV["saveScreenRun(0)<br/>the save screen"]
    N["Script native OpenShop"] --> SH
    SH --> SR["Result 0 or 1<br/>something was bought or sold"]
    SP --> SC["sceneEnterWithReturn<br/>a special place"]
```

Only index 3 passes its argument on. The argument of the shop object becomes the shop number, so a map script chooses the shop file with the fourth value it gives to `setNumber`. A shop object created without that value gets the shop number -1, which the path format turns into `mnu\shop\-1.shp`. The shop number 0 is special and is explained in [The shop table](#the-shop-table).

## The shop table

Every shop reads one small file, `mnu\shop\NN.shp`. The file name is made with the format `"mnu\\shop\\%02d.shp"` and the shop number, so shop 7 is `mnu\shop\07.shp`. The file is read into a block of 0x214 bytes (`ShopTable`, held by `gShopTable`), so a file cannot be longer. The block is zeroed first. A shop number of 0 reads no file at all and the shop runs on the empty block. A number whose file is missing leaves the block empty too, because the read function reports the missing file by its return value and the shop does not look at it. The files on the disc, their number and their contents are described on [Game tables](../formats/game-tables.md).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `u8[0x200]` | `entries` | The item numbers of every list, one after the other |
| +0x200 | `u8[8]` | `counts` | The number of entries of each list. The index is the item category (0 to 7) |
| +0x208 | `u8[8]` | `offsets` | The position in `entries` where each list starts |
| +0x210 | `u8` | `tailA` | Not zero when the shop sells equipment for the first party. It decides whether the command 101 appears |
| +0x211 | `u8` | `tailB` | Not zero when the shop sells parts for the second party (the E.S.). It decides whether the command 102 appears |
| +0x212 | `u16` | `tailC` | In the shop files it holds the total number of entries of the file. The shop clears it and does not read it |

The list of a category is the run `entries[offsets[c]]` to `entries[offsets[c] + counts[c] - 1]`. An item number is one byte, which is enough because the item tables of the game have at most 0xC0 entries per category (`INVENTORY_CATEGORY_CAPACITY`). The categories are the item categories of the whole game, the same ones that `itemDataGet`, `itemTextGet` and the inventory use. Only categories 0 to 7 can be sold in a shop. The shop code gives these meanings to them.

| Category | Holds | Equipment slot it fills (`gItemCategoryEquipSlots`) |
| --- | --- | --- |
| 0 | Consumable items. The only category whose price is read from the item record at +0x20 | none |
| 1 | Weapons. The numbers below 108 (0x6C) are weapons of the characters. The numbers from 108 are weapons of the E.S. | slot 0, or slot 5 and 6 for the E.S. weapons |
| 2 | Armor | slot 1 |
| 3 | Accessories. The equipment type of the record (4, 2 or 1) decides which of the three accessory slots takes the item | slots 2, 3 and 4 |
| 4 | E.S. frames | slot 7 |
| 5 | E.S. generators | slot 8 |
| 6 | E.S. CPUs | slot 9 |
| 7 | E.S. skill disks (the unit skills) | slots 10 to 19 |

The data tables of these categories are listed on [Database](database-and-segment-file.md) and [Party and growth](party-and-growth.md). Their getter functions carry battle names (`battleWeaponEntryGet`, `battleArmorEntryGet` and so on) because the tables are stored in the battle overlay data. For the shop only three things of a record matter. The price (`itemPriceGet`), the name text (`itemTextGet` with the text kind 0) and the description text (the text kind 1).

Equipment records carry two more things that the shop reads: a flags halfword at +0x04 and a character mask at +0x0C. The flag `ITEM_NOT_SELLABLE` (0x20) in the flags removes the item from the sell lists. A consumable record has the same bit in its halfword at +0x04 (`readyFlags`) with the same effect. The character mask has one bit per character, bit (character - 1) set when that character can equip the item.

## Opening and closing the shop

The whole life of the shop is the call `shopOpenGuarded(shopNumber)`. The steps are the same for the field object and for the native.

1. The vsync counter `gVsyncsPerFrame` is saved and set to 1, so the animations of the screen run at the speed of one step per frame.
2. `memPoolInit(0x980000, 0x100000)` makes a private memory pool of 1 MiB at address 0x980000. This is also the area that the cluster ring of the event player uses (see [Memory](../architecture/memory.md)). The state of the shop and its file block are taken from this pool.
3. `shopOpenAndRun(shopNumber)` opens the shop, runs it and closes it.
4. `pagedTablePoolShutdown()` and `memPoolReset()` release the lists and the pool and the vsync counter is restored.
5. When `gShopEquipChanged` is set, `partyResourcesUpdate()` runs once. The flag is set by the equipment page when an equip command succeeded, so the field refreshes what it shows of the party.
6. The result of step 3 is returned. It is the value of `resetFlag` (see [The frame loop](#the-frame-loop)). The value -1 exists only on paper: `shopOpenAndRun` returns it when `shopScreenInit` returns 0, and `shopScreenInit` always returns 1 because it never checks the result of `memPoolAlloc`.

`shopOpenAndRun` is short. It calls `shopScreenInit(shopNumber)` and returns -1 when that returns 0, which does not happen. Then it plays sound 0xB, calls `shopScreenRun()` and `shopScreenDestroy()` and returns the result of the run.

### What `shopScreenInit` does

1. `inventoryMoneyAdd(0)` adds no money. The function stores the money through its clamp, so this call only brings the stored value into the range 0 to 99,999,999.
2. `menuDrawListInit()` empties the list of frame callbacks and the pad status. `pagedTablePoolInit()` prepares the pool of list buffers and `systemMessageTableEnable()` rewinds the buffer arena.
3. The state block (0x9D0 bytes) and the shop table block (0x214 bytes) are allocated and zeroed. `shopTableClear` clears the counts, offsets and tail bytes once more and the flag `gShopTableResetFlag`.
4. When the shop number is not 0, the path is made and the file is read with `xglCdReadFile(path, block, 1, 0)`. The option 1 starts an asynchronous read and the notify value 0 selects the current callback (see [Files and resources](../architecture/files-and-resources.md)). Right after the read is started the screen sends the global fade command with the parameters (10, 0, 0, 0, 128) in mode 1 (`filterGlobalFadeInStart`). While the read is pending the loop keeps the field visible. Each pass draws one frame: when bit 0x40 of the game loop flags is set it sets the colour filter 34 with the key 0xA0 (`slotSetupMode0(0xA0, 0x22, …)`, see [Screen effects](../libraries/screen-effects.md)), then it calls `pxySetColorScale`, `pxyEnableFlag8`, `messageSystemStep`, `XenoActorDisp` and `menuFrameStep`. After the read the same command is sent again in mode 0 (`filterGlobalFadeAwayStart`).
5. The bit rows of the state are copied from the global template `gShopSeenItems` (see [Items that are new](#items-that-are-new)).
6. `shardFieldInit` starts the moving background field in the first 0x340 bytes of the state. The key guide (`keyGuideReset`) and the help window (`helpLineReset`) are reset. The background field is the code of `src/main/shardField.c`: `shardFieldInit` loads the two payload sections of `mnu\umn.bin` (a model and its texture), sets up camera 0 and seeds four shards, `shardFieldUpdate` draws the model four times with slow random tilts plus the four shards every frame, and `shardFieldRelease` ends it. The same backdrop is used by the scene list of this page, the main menu, the save screen, the battle result screen (`src/main/battleResultScreen.c`) and the decode screen of the Database (`src/main/dataMode.c`). It is described in full on [Party and growth: The shard field](party-and-growth.md#the-shard-field).
7. The top menu is built (see [The top menu](#the-top-menu)) and the other tables are created with their capacities: the item list (512), the party members (10), the slot kinds (8), the slot menu of the equipment page (6) and its item list (256). The item frame at +0x430 gets its title (message 84), its origin (16, 47), one column, 10 rows and its column widths. The help text 108 and the key guide 7 are set, the screen is put in scene 0, the fade of the top menu is set to 0x80 at once and `gShopEquipChanged` is cleared.
8. The fade level is set to 48 and the pad repeat is set with `xglPadSetRepeat(0, 0xF000, 300, 3)` for the four direction buttons. The first value after the mask is the delay before the repeat starts. 300 frames is long enough for the repeat never to start before the fade has run up to level 80, where the update sets the delay to 10 (see [Fade in](#fade-in)).

`shopScreenDestroy` closes the screen. It sets the pad repeat back to its defaults (`xglPadSetDefaults`), waits with `menuFrameStep` until no CD request is pending, calls `shardFieldRelease` on the state (which ends the background field) and frees the state.

```mermaid
sequenceDiagram
    participant C as Caller<br/>object or native
    participant G as shopOpenGuarded
    participant S as shopOpenAndRun
    participant I as shopScreenInit
    participant R as shopScreenRun
    C->>G: shop number
    G->>G: save vsync, set 1<br/>memPoolInit 0x980000, 1 MiB
    G->>S: shop number
    S->>I: shop number
    I->>I: allocate state and table<br/>read mnu/shop/NN.shp
    I-->>S: always 1
    S->>S: sound 0xB
    S->>R: run until endFlag
    R-->>S: resetFlag
    S->>S: shopScreenDestroy
    S-->>G: resetFlag
    G->>G: release lists and pool<br/>restore vsync
    G->>G: partyResourcesUpdate<br/>when an equip succeeded
    G-->>C: result
```

### The shop state

The state is one 0x9D0-byte block (`ShopState`). It starts with the background field and holds the lists, a copy of one unit's parameters for the stat comparison, the equipment page and a few control bytes at the end. The source reads the same block through four views (`ShopState`, `ShopEquipView`, `ShopStatView` and `ShopFrameView`, plus `ShopScreenView` in the update), so some ranges have two uses. The equipment page sees the 0x470 bytes from +0x550 to +0x9C0 as its own record (`ShopEquipPage`), and the stat comparison keeps its rows inside that range, because the two are never shown at the same time.

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | 0x340 | background field | The block of the moving background (`shardFieldInit` takes its address) |
| +0x340 | 0x3C | `commandMenu` | The top menu. Its entries are message numbers (100 to 107 and 118) |
| +0x37C | 0x3C | `slotKinds` | The kinds of equipment slot. The entry value is an equipment slot number from 0 to 10 |
| +0x3B8 | 0x3C | `itemList` | The item list of the current scene. The entry value is the item number. Capacity 512 |
| +0x3F4 | 0x3C | `partyList` | The party members of the current party. The entry value is the character number. Capacity 10 |
| +0x430 | 0x20 | item frame | The `TiFrameSheet` that draws the item list: title (message 84), the text above the value column, one column, 10, 8 or 7 rows, the origin and the two column widths |
| +0x450 | 4 | `fadeMenu` | The fade level of the top menu. Level and target as two `s16` |
| +0x454 | 4 | `fadePanel` | The fade level of the list panel |
| +0x458 | 4 | `fadeCards` | The fade level of the party cards of the equipment page |
| +0x45C | 0xC | `prompt` | The yes and no prompt (`ChoicePrompt`) of the confirmation |
| +0x468 | 0xE8 | unit copy | A copy of the `BattleStats` of the unit under test (see [The stat comparison](#the-stat-comparison)) |
| +0x550 | 0x3C | slot menu | The six or five slots of the equipment page |
| +0x594 | 0x3C | equip list | The items that fit the selected slot (capacity 256) |
| +0x58C | 4 | slot menu fade | The fade of the slot menu (`slotMenuFade` of `ShopEquipPage`) |
| +0x5D0 | 4 | item list fade | The fade of the equipment item list (`equipListFade`) |
| +0x5D8 | 0x20 | item list frame | The `TiFrameSheet` of the equipment item list (`equipFrame`) |
| +0x5F8 | 4 | `ctrl` | The mode word of the equipment page. Bits 0 to 3 are the mode, bits 4 to 7 the previous mode, bits 8 to 11 a view state, bit 12 is 1 for the E.S. party, the upper half is a fade level that counts up to 128 |
| +0x5FC | 4 | page fade | The third fade of the equipment page (`pageFade`) |
| +0x600 | 0x60 | stat rows | Eight rows of the stat comparison, each a message text, the old value and the new value (`statRows`) |
| +0x660 | 4 | row count | The number of stat rows (`statRowCount`) |
| +0x664 | 4 | `showMessage` | A function that the frame drawer calls when it is not 0. It draws a message window |
| +0x668 | 0x100 | held items | The item numbers of a sell list. The equipment page uses 0x180 bytes from here as the item buffer of `equipMenuTableFill` |
| +0x768 | 0x180 | text buffer | The first 0x80 bytes hold the path of the shop file. From +0x7E8 the heading text of the list is formatted, and the equipment page formats its help text there in mode 4 |
| +0x8E8 | 0xD8 | `bitRows` | A copy of the template bits (nine rows of 24 bytes) |
| +0x9C0 | 1 | `scene` | The scene number, 0 to 7 |
| +0x9C1 | 1 | sub state | 0 browsing, 1 quantity, 2 confirmation |
| +0x9C2 | 1 | `shopMode` | The mode of the shop. Bit 0 sells, bit 1 works on equipment, bit 2 selects the E.S. party |
| +0x9C3 | 1 | `category` | The item category of the current list |
| +0x9C4 | 1 | detail state | 0, 1 or 2. 2 shows the effect list of the item |
| +0x9C5 | 1 | match count | The number of party members who can use the current item |
| +0x9C6 | 2 | quantity | The quantity of the transaction (`s16`) |
| +0x9C8 | 2 | fade level | Counts up by 2 per frame, starts at 48 |
| +0x9CA | 1 | pair slot flag | The result of `equipPairSlotOpen` for the E.S. under edit |
| +0x9CB | 1 | `endFlag` | 1 closes the shop, 2 closes it because of the soft reset |
| +0x9CC | 1 | `resetFlag` | 1 after a purchase or a sale. It is the result of the shop |

## The top menu

The top menu (`commandMenu`) is built once in `shopScreenInit`. Each entry is a message number. The same number is the command the update code tests and the message that the help bar shows at the bottom of the screen while the entry is under the cursor. The texts come from the message table `menutext.txd`, and the table gives the English text of each entry.

| Entry | Appears when | Text | Scene | `shopMode` |
| --- | --- | --- | --- | --- |
| 100 | The shop table has a category 0 list | "Buy Items" | 1 | 0 |
| 101 | `tailA` is not 0 | "Buy Equipment", for the characters | 2 | 2 |
| 102 | `tailB` is not 0 | "Buy E.S. Equipment" | 3 | 6 |
| 103 | The shop has any of the entries 101 or 102, or has no item list at all | "Sell Items" | 4 | 1 |
| 104 | Same condition as 103 | "Sell Equipment" | 5 | 3 |
| 105 | Same condition as 103 and the second roster is not empty | "Sell E.S. Equipment" | 6 | 7 |
| 106 | Same condition as 103 | "To Equip Screen", the equipment page of the characters | 7 | 2 |
| 118 | Same condition as 103 and the second roster is not empty | "To E.S. Equip Screen" | 7 | 6 |
| 107 | Always, last | "Quit" | none | none |

The order in the menu is 100, 101, 102, then 103, 104, 105, then 106, 118 and 107. The key flag 0x200 is set on the last entry of the buy group and on the last entry of the sell group, which makes the menu draw an extra gap after it (`PAGED_TABLE_KEY_RULE`).

One case is special. When the table has an item list (entry 100) and neither `tailA` nor `tailB`, the variable `hasDefaultEntry` stays 1 and the menu holds only 100 and 107. A shop that sells only consumables therefore offers no sale, no equipment page and no E.S. commands. Every other shop shows the sell and equip commands, even a shop whose table is empty (the shop number 0).

The top menu runs in the scene 0. It moves with UP and DOWN, CIRCLE chooses the command, CROSS and the entry 107 leave the shop and TRIANGLE leaves the shop from any scene (`endFlag` = 1 and sound 7).

## Scenes

The state byte `scene` at +0x9C0 tells what the screen does. `shopSceneEnter(scene)` changes it.

| Scene | Screen | Help window text | Prompt text |
| --- | --- | --- | --- |
| 0 | The top menu | 108 | none |
| 1, 2, 3 | A buy list | 109 (not shown in the equipment modes, where the list heading is shown) | 114 |
| 4, 5, 6 | A sell list | 111 (same exception) | 115 |
| 7 | The equipment page | 0xF4 and the following ones, see [The equipment page](#the-equipment-page) | none |

On every call `shopSceneEnter` first sets the target of the three fade values to 0, so everything of the old scene fades out. Then it rebuilds the party lists when the mode works on equipment or the scene is 7.

- `partyList` gets one entry per member of the roster of the current party (`battleRosterEntryIdGet`). The roster is 0 for the characters and 1 for the E.S. The entries with the character numbers 8 to 12 are left out, except in scene 7 where they are kept and given the greyed flag 0x100 by `shopPartyMarkEntries`. The cursor is put back where it was.
- `slotKinds` gets the slot kinds. The characters have five (0 to 4: weapon, armor and the three accessory kinds), the E.S. have six (5 to 10: the two weapon kinds, frame, generator, CPU, skill disks). The value of an entry is the equipment slot number of `equipSlotGet`.

Then the scene starts. Scene 0 raises the fade of the top menu to 0x80 and sets the help text 108 and the key guide 7. Scenes 1 to 6 raise the fade of the list panel, call `shopListBuild` and `shopListHeadingSetup`, clear the sub state, start the prompt (`choicePromptInit` with the text, answer 0 and width 201) and set the help text. Scene 7 clears the fade level of the equipment page and enters the mode 2 of that page.

```mermaid
stateDiagram-v2
    [*] --> Menu
    Menu: Scene 0 top menu
    Buy: Scenes 1 to 3 buy list
    Sell: Scenes 4 to 6 sell list
    Equip: Scene 7 equipment page
    Menu --> Buy: 100, 101, 102
    Menu --> Sell: 103, 104, 105
    Menu --> Equip: 106, 118
    Buy --> Menu: CROSS in the list
    Sell --> Menu: CROSS in the list
    Equip --> Menu: CROSS on the party list
    Menu --> [*]: 107, CROSS or TRIANGLE
    Buy --> [*]: TRIANGLE
    Sell --> [*]: TRIANGLE
    Equip --> [*]: TRIANGLE
```

## The item list

### Which source list is used

`shopListBuild` first chooses the category (`category`) and the source list from `shopMode`.

| `shopMode` | Mode | Category | Source of the numbers |
| --- | --- | --- | --- |
| 0 (4, 5) | Buy items | 0 | The shop table list of category 0 |
| 1 | Sell items | 0 | Every item 1 to 0xBF of category 0 that the inventory holds (`inventoryHeldItemsCollect`) |
| 2, 6 | Buy equipment | `slotKindResolve` of the current slot kind | The shop table list of that category |
| 3, 7 | Sell equipment | The same | The inventory items of that category |

`slotKindResolve` turns a slot kind (0 to 10) into the category. The kinds 0 to 10 give the categories 1, 2, 3, 3, 3, 1, 1, 4, 5, 6, 7 (`gPagedEntryKindTable`).

### Which entries are kept

The function then walks the source list and appends the entries that pass these rules. The rules are applied in this order.

1. In category 3 the item must have the equipment type that belongs to the current kind. The kinds 2, 3 and 4 map to the types 4, 2 and 1 (`gEquipKindTypes`).
2. In category 1 the number 108 (0x6C) or more is an E.S. weapon. It is kept only in the E.S. modes (bit 2). In the E.S. modes the kind 5 keeps the items whose equipment descriptor has the flags value 1 and the kind 6 those with the value 0 (`equipDescriptorGet`). The numbers below 108 are kept only in the other modes.
3. When selling, a consumable whose bit 0x20 of the halfword at +0x04 is set is dropped, and so is an equipment item with `ITEM_NOT_SELLABLE`.
4. When buying, the entry is greyed (key flag 0x100, which the list refuses to select) if the money is lower than the price, or if the number owned has reached the limit. The number owned is the inventory count plus, in the equipment modes, the number of party members who wear the item (`equipItemWearerCount`). The limit is 99, with one exception: item 56 (0x38) of category 0 has the limit 10. That item is the trap of the field, whose count the field shows on screen while traps can be used (see [Field: Traps](field.md#traps)).
5. When buying, the bit of the item is set in the global template bit rows (see [Items that are new](#items-that-are-new)).
6. The entry is appended with the key 2 and the greyed flag when it applies.

```mermaid
flowchart TD
    A["Next number of the source list"] --> B{"Category 3 and the type<br/>does not fit the kind"}
    B -->|"yes"| X["Skip"]
    B -->|"no"| C{"Category 1 and the weapon owner<br/>or the weapon kind does not fit<br/>the mode and the slot kind"}
    C -->|"yes"| X
    C -->|"no"| D{"Selling"}
    D -->|"yes"| E{"Not sellable bit set"}
    E -->|"yes"| X
    E -->|"no"| K["Append with key 2"]
    D -->|"no, buying"| F["Owned = count<br/>+ wearers in equipment modes"]
    F --> G{"Money below the price<br/>or owned at the limit"}
    G -->|"yes"| H["Key 2 and 0x100<br/>greyed"]
    G -->|"no"| I["Key 2"]
    H --> J["Set the template bit"]
    I --> J
    J --> K2["Append"]
```

After the loop the function sets the text box of the list (width 253, height 25 per row) and the table flags 0x4C. It moves the origin of the item frame: (16, 47) for the item lists and (16, 91) for the equipment lists, which leaves room for the party strip above. The number of rows is 10 for the item lists, 8 for the characters and 7 for the E.S. When the call asks to keep the position (the second argument is 0), the cursor and the first visible entry are put back and the cursor row gets the slot byte 0x80. In the equipment modes the function ends with a call of `shopListHeadingSetup`.

### The heading and the party strip

`shopListHeadingSetup` prepares what the list shows about the current item.

1. It formats the heading of the list with `sprintf` into the text buffer at +0x7E8. The format is the message 0x79 when selling and 0x77 when buying and the argument is the message 0x7B plus the number of the current slot kind, which is the name of that kind. Then it sets the help window text to the new string (it first sets it to nothing so that the window restarts its animation).
2. `shopCurrentItemData` finds the record of the current item (see below). When the list is empty every party member is greyed.
3. For each entry of `partyList` the greyed flag 0x100 is set and then cleared again when the character mask of the item has the bit of that character. The first character that can use the item is remembered, the number of such characters is counted in the match count and, when the cursor stands on a character who cannot use the item, it moves to the first one that can.
4. The key guide is rebuilt. The code for the buttons is 15 when two or more characters can use the item and 7 otherwise. In the categories 3 and 7 (accessories and skill disks) the detail state is set to 1 on the first call and the SQUARE entry of the guide gets the text of the message 0x21, unless the detail state is already 2, which hides the entry. All other categories reset the detail state to 0.

`shopCurrentItemData` returns the item record of the current list entry. In the equipment modes it asks `itemDataGet` for the category of the current slot kind and the number of the entry. Otherwise it asks for the consumable record of the number (`battleItemRecordGet`). It returns 0 when the list is empty.

### Items that are new

`gShopSeenItems` is a global array of 216 bytes, nine rows of 24 bytes, one bit per item number. Opening the shop copies it into the state (`bitRows`). Every time a buy list is built, the bit of each listed item is set in the global array, not in the copy. The drawing code compares each entry with the copy. When the bit is not set in the copy, it draws the message 122 left of the entry in a pulsing colour. So an item that the shop shows for the first time carries a marker, and on the next visit of any shop it has none. Sell lists do not set bits. The array is defined in `src/main/mcSaveImage.c` and sits at offset 0x1330 of the save image `gSaveImage` (the region `newGameClearedRegion1330`, 0xD8 bytes), so it is saved with the game. A new game clears it (`src/main/partyRoster.c`). See [Save data](../architecture/save-data.md).

## Controls and sounds

| Button | Top menu | List browsing | Quantity | Confirmation |
| --- | --- | --- | --- | --- |
| UP, DOWN | Cursor | Cursor, with a wrap | UP adds 1, DOWN subtracts 1 | Chooses the answer |
| LEFT, RIGHT | none | The slot kind tab (equipment modes). In the item modes they page a long list | RIGHT adds 10, LEFT subtracts 10 | none |
| L1, R1 | none | The previous or next party member who can use the item (when two or more can) | none | none |
| CIRCLE | Chooses the command | Opens the quantity | Opens the confirmation | Accepts the answer under the cursor |
| CROSS | Leaves the shop | Back to the top menu (from the detail view back to the list) | Back to the list | Cancels, back to the quantity |
| SQUARE | none | Opens the effect list of an accessory or a skill disk. CROSS closes it again | none | none |
| TRIANGLE | Leaves the shop | Leaves the shop | Leaves the shop | Leaves the shop |

TRIANGLE is read at the end of `shopScreenUpdate` for every scene, so it closes the shop at any time and plays sound 7. The pad repeat for the four direction buttons starts with a delay of 300 frames and is set to a delay of 10 and an interval of 3 when the fade level reaches 80, a moment after the screen has finished opening. The soft reset (L1, R1, SELECT held and START pressed) closes the shop from the frame loop.

Sounds are played with `seVoiceStartDefault`.

| Sound | Played when |
| --- | --- |
| 1 | The cursor moves, a quantity changes, or the kind tab changes |
| 2 | A command or an entry is chosen |
| 3 | A greyed entry is chosen, an empty list is chosen, a direction key is pressed with no effect on the quantity, a greyed party member is chosen on the equipment page, an equip command is refused, or the window about the free second weapon slot opens |
| 6 | SQUARE opens the effect list |
| 7 | The shop is left |
| 8 | A cancel |
| 0xB | The shop opens (`shopOpenAndRun`) |
| 0x1D | A purchase or a sale is done |

The list tables play sounds 1, 2, 3 and 8 on their own when their flag 0x08 is set, which the item list sets. The flag 0x40 of the same table turns off the confirm sound of the table, so that the shop plays its own sound 2 and 0x1D at the right moments.

## Buying and selling

The sub state byte at +0x9C1 runs the transaction in the scenes 1 to 6. `shopScreenUpdate` first reads the data of the entry under the cursor: the number, its record, the count owned (plus the wearers when buying equipment), the unit price and the limit.

### Browsing (sub state 0)

The prompt is updated without being active. The item list is updated, and in the equipment modes a cursor move calls `shopListHeadingSetup`. The three results of the list are these.

- A chosen entry. When the list is not empty, the sub state becomes 1, the quantity is set to 1, the detail state to 0 and the help text becomes 110 (buy) or 112 (sell). The key guide becomes 7 and sound 2 plays. When the list is empty, sound 3 plays.
- A cancel. When the detail view is open (detail state 2) it goes back to the list view (state 1) and `shopListHeadingSetup` runs. Otherwise the shop returns to scene 0.
- Neither. In the equipment modes the kind tab list is updated. When the kind changes, the list is rebuilt keeping the cursor, `shopListHeadingSetup` runs and sound 1 plays. When two or more characters can use the item, L1 and R1 move the cursor of the party strip over the characters who can use it. When the detail state is 1, SQUARE sets it to 2, plays sound 6 and rebuilds the key guide.

### Quantity (sub state 1)

While the quantity is chosen the first row of the info box shows the number owned, and a second pair of rows shows the result. The quantity (`s16` at +0x9C6) is changed by the repeat bits of the pad.

| Button | Change |
| --- | --- |
| UP | +1 |
| DOWN | -1 |
| RIGHT | +10 |
| LEFT | -10 |

The new value is clamped. Below 1 it becomes 1. When selling, the maximum is the count owned. When buying, the maximum is the limit minus the count owned, and also the whole number of units the money pays for (money divided by the price, when the price is not 0). When the value changed, sound 1 plays. When a direction key was pressed and the value did not change, sound 3 plays.

CIRCLE moves on to the confirmation. CROSS rebuilds the list, goes back to the sub state 0, plays sound 8 and sets the help text of the list again.

### Confirmation (sub state 2)

On entry the answer of the prompt is set to 0 (`choicePromptInitNoText`), the help text is the message 113 and sound 2 plays. The prompt (`choicePromptUpdate` with the active flag) returns a decision when CIRCLE or CROSS is pressed, and a press of UP or DOWN changes the answer with sound 1. CROSS always decides for answer 1. When the decision is answer 0 the transaction is carried out. Otherwise the sub state goes back to 1, the help text of the quantity returns and sound 8 plays.

The transaction:

- Selling: the count of the item is lowered by the quantity and not below 0 (`itemCountSet`). The money is raised by half the unit price (price shifted right by 1) times the quantity.
- Buying: the count is raised by the quantity and clamped at the limit. The money is lowered by the unit price times the quantity.

Then the list is rebuilt keeping the cursor, the sub state goes back to 0, sound 0x1D plays and the help text of the list returns. The byte `resetFlag` is set to 1. It is the result of the whole shop. The money itself is always kept in 0 to 99,999,999 by `itemCountSet`.

```mermaid
stateDiagram-v2
    [*] --> Browse
    Browse: Sub state 0 browse the list
    Qty: Sub state 1 choose the quantity
    Ask: Sub state 2 confirm
    Browse --> Qty: CIRCLE on an entry sound 2
    Qty --> Browse: CROSS sound 8
    Qty --> Ask: CIRCLE sound 2
    Ask --> Qty: answer 1 or CROSS sound 8
    Ask --> Browse: answer 0 transaction, sound 0x1D resetFlag = 1
```

```mermaid
sequenceDiagram
    participant P as Player
    participant U as shopScreenUpdate
    participant I as Inventory
    P->>U: CIRCLE on the entry
    U->>U: quantity = 1<br/>help text 110 or 112
    P->>U: UP, DOWN, LEFT, RIGHT
    U->>U: clamp by owned,<br/>limit and money
    P->>U: CIRCLE
    U->>U: prompt, answer 0
    P->>U: CIRCLE on answer 0
    alt buying
        U->>I: itemCountSet(count + quantity)
        U->>I: inventoryMoneyAdd(-price x quantity)
    else selling
        U->>I: itemCountSet(count - quantity)
        U->>I: inventoryMoneyAdd((price >> 1) x quantity)
    end
    U->>U: rebuild the list<br/>sound 0x1D, resetFlag = 1
```

## The equipment page

The scene 7 is the equipment page of the main menu, running inside the shop. The functions `shopEquipSetMode` and `shopEquipUpdate` have the same steps and the same help texts as `equipPageUpdate` in `src/main/mainMenu.c`. The four message window functions it uses (`sceneShowMsgPairD7`, `sceneShowMsgPairE5`, `sceneShowMsgPairE7` and `sceneShowMsgPairE8`) are defined in `src/main/mainMenu.c` too, but only the shop calls them. The main menu page shows its windows in its own way. The page is described for the player on [Main menu](main-menu.md) and [Party and growth](party-and-growth.md). This section lists what the shop copy does.

The state of the page is the word `ctrl` at +0x5F8. Its low nibble is the mode, the next nibble the previous mode, bits 8 to 11 a view state that SQUARE sets and CROSS clears, bit 12 is 1 for the E.S. party and the upper half holds the fade level of the page panel. The unit phase is the cursor of the slot menu, plus 5 when bit 12 is set. So the phases 0 to 4 are the slots of a character (weapon, armor, three accessories) and the phases 5 to 10 are the slots of an E.S.

| Mode | Screen | Leaves by |
| --- | --- | --- |
| 2 | Choosing the party member. The cards of the party are visible. Help text 0xF4, or 0xF5 for the E.S. | CIRCLE to mode 3 with sound 2. CROSS back to the top menu with sound 8. CIRCLE on a greyed member to mode 7 with sound 3 |
| 3 | Choosing the slot. Help text 0xF2, key guide 15. The slot menu has 5 entries, or 6 for the E.S. On the accessory slots (phases 2 to 4) the guide shows SQUARE, and SQUARE sets the view state with sound 6 | CIRCLE to mode 4 with sound 2. CROSS first clears a set view state, otherwise it goes back to mode 2. Both play sound 8 |
| 4 | Choosing the item for the slot. The list is filled by `equipMenuTableFill` and drawn in a frame at (272, 137) with 10 rows. The E.S. slots 9 and 10 use a frame with a third column. The help text is formatted for the slot, or message 0xE6 for the skill disks (phase 10). SQUARE sets the view state on the accessory slots and on the skill disks | CIRCLE equips with `equipSlotCommand`. CROSS first clears a set view state. Otherwise it goes back to mode 3, or to mode 12 when the E.S. still has a free second weapon slot. With that flag set, L1, R1, L2, R2 or TRIANGLE also open mode 12 (`padButtonPressedIf`) |
| 7 | A message window for a refused member (message 0xD7 under 0x5A) | Any confirm or cancel, to mode 2 |
| 8 | A message window after a change that had a side effect (0xE7 or 0xE5 under 0xE4) | Any confirm or cancel, to mode 4 |
| 12 | A message window about the second weapon slot of the E.S. (0xE8 under 0xE9). Entering it plays sound 3 | Any confirm or cancel, to mode 4 |

In every mode except 2, 7 and 8 the buttons L1 and R1 switch to the previous or next party member, with sound 1, and the cursor skips the members 8 to 12 (`shopPartyCursorSeek`). In mode 4 the switch also refills the item list for the new member. The slot menu stays active in mode 4 as well: there it moves with LEFT and RIGHT (its `altPageSize` gets 0x88), and moving it refills the list for the new slot.

When CIRCLE equips an item, `equipSlotCommand` (`src/main/equipSkill.c`) refuses an item that the inventory does not hold, puts the item in the slot, takes it out of the inventory, returns the old item to the inventory and keeps the pair of E.S. weapon slots consistent. For the skill disk slot (phase 10) it toggles the unit skill instead (`unitSkillToggle`). A success plays sound 2 and sets `gShopEquipChanged` so that the field refreshes after the shop. Two cases open a message window. Equipping a CPU (phase 9) calls `unitSkillsClear`, which returns every installed skill disk to the inventory, and shows the window when a skill was installed. Changing the first weapon slot of an E.S. (phase 5) shows the window when the item of the second weapon slot changed. After each success `equipPairSlotOpenStore` stores in +0x9CA whether the E.S. still has its second weapon slot free. A failure plays sound 3.

```mermaid
stateDiagram-v2
    [*] --> Member
    Member: Mode 2 choose the party member
    Slot: Mode 3 choose the slot
    Item: Mode 4 choose the item
    Refused: Mode 7 message window
    Side: Mode 8 message window
    Pair: Mode 12 message window
    Member --> Slot: CIRCLE
    Member --> Refused: CIRCLE on a greyed member
    Refused --> Member: CIRCLE or CROSS
    Slot --> Item: CIRCLE
    Slot --> Member: CROSS
    Item --> Slot: CROSS
    Item --> Pair: CROSS with a free second weapon slot
    Pair --> Item: CIRCLE or CROSS
    Item --> Side: equip with a side effect
    Side --> Item: CIRCLE or CROSS
    Member --> [*]: CROSS leaves the page
```

## The stat comparison

In the equipment buy and sell lists the right half of the screen shows what the current item would change for the selected party member. `shopStatCompareDraw(character, kind, itemNumber)` builds the rows and draws them.

1. It clears the row count and resolves the category of the kind. It gives up (no rows) when the category is not 1 to 7, when the item has no record, when the character number is 0, when the item number is 0, or when the character mask of the item does not contain the character.
2. It copies the `BattleStats` of the character into the state (+0x468). It remembers the item in the slot of that kind and, for the E.S. weapon slots, the item in the paired slot, and the current HP and EP of the character.
3. It puts the item into the slot with `equipSlotItemSet`. This is a real change of the live party data, so the stats the game reads next are the stats with the new item. For the second E.S. weapon slot it skips the trial when the item in the first slot has a paired item, because that item fills the pair.
4. It compares eleven values of the new stats with the copy and keeps a row for each one that differs. It stops after 8 rows.
5. It puts the old items back and restores HP and EP.

The eleven values and the message of their name are in this order.

| Index | Value | Message | Message for the E.S. |
| --- | --- | --- | --- |
| 0 | Maximum HP | 0x3D | 0x3D |
| 1 | Maximum EP | 0x3E | 0x4C |
| 2 | Physical attack | 0x41 | 0x4E |
| 3 | Physical defence | 0x42 | 0x4F |
| 4 | Magic attack | 0x46 | 0x46 |
| 5 | Magic defence | 0x47 | 0x47 |
| 6 | Break gauge maximum | 0x5E | 0x5E |
| 7 | Hit rate | 0x43 | 0x43 |
| 8 | Evasion rate | 0x44 | 0x44 |
| 9 | Roll bias | 0x45 | 0x45 |
| 10 | Critical rate | 0x48 | 0x48 |

The E.S. variants apply when the character number is 13 or more. A row is also kept when the value did not change but the item is a weapon or armor whose record lists a bonus of that kind (the records of the categories 1 and 2 hold four bonus pairs, each a kind and an amount), when the item is an E.S. frame and the value is the maximum HP, or when it is an E.S. generator and the value is the maximum EP. So an item that raises a value but leaves it capped still shows a row.

If no row was kept, one empty row is drawn. The box is drawn at x 272 to 496 and y 106 downwards with a row pitch of 17 pixels. Each row shows the name, an arrow sprite, the old value in grey and the new value. The new value is drawn in colour 0x80713F37 when it is higher and 0x8016164A when it is lower. Equal values keep the grey. The font colour word holds red in its low byte (see [Fonts and text](../libraries/fonts-and-text.md)), so a higher value is drawn in blue (red 0x37, green 0x3F, blue 0x71) and a lower one in red (red 0x4A, green 0x16, blue 0x16).

```mermaid
flowchart TD
    A["Current item, kind and character"] --> B{"Category 1 to 7<br/>item exists<br/>character can use it"}
    B -->|"no"| Z["Empty row"]
    B -->|"yes"| C["Copy the BattleStats<br/>of the character"]
    C --> D["Equip the item for the test<br/>equipSlotItemSet"]
    D --> E["Compare eleven values"]
    E --> F["Keep a row per difference<br/>at most 8"]
    F --> G["Put the old items back<br/>restore HP and EP"]
    G --> H["Draw the rows"]
    Z --> H
```

## Drawing the shop

`shopScreenDraw` runs once per frame as a completion callback, so it draws at the end of the frame step. The order of the layers is fixed.

1. `xglFontFlush`, the digit step 10 and the alpha scale 128 are set and the sprite queue is reset (`fontQueueSpriteReset`).
2. The background field (`shardFieldUpdate`) is drawn with the alpha `screenFade << 3` while the fade level is below 16, otherwise with 128.
3. The top menu is drawn with its page function (`pagedTableDrawPage`) at (16, 47) when the fade level is 57 or more. Its alpha is twice the level minus 112, so it ramps up.
4. The list panel (`shopPanelDraw`) is drawn when its fade value (`fadePanel`) is not 0.
5. In scene 7 the page fade level (upper half of `ctrl`) is raised by 16 per frame step up to 128 and `equipPageDrawPanel` draws the page.
6. The party cards (`rosterCardsDraw`) are drawn when the fade value of the cards (`fadeCards`) is not 0.
7. The help window frame (`helpLineDrawRow(415)`) is drawn from the level 49 on, ramping up in 15 levels.
8. The key guide (`keyGuideDrawAt`) is drawn from the level 81 on at the row 398 minus the latched position of the help window. Its alpha reaches 128 at level 96.
9. The help bar (`helpBarDraw`) shows a text. The message 120 in scene 0, the message 3 in scene 7, and in the other scenes the message of the command under the cursor of the top menu, which is the command that opened the scene.
10. When `showMessage` is set (the message windows of the modes 7, 8 and 12), the function is called.

### The list panel

`shopPanelDraw` draws the list scenes. All positions are in screen pixels. The code stores most of them in sixteenths of a pixel with the offset of `CELL_GS_X` and `CELL_GS_Y` (see [Fonts and text](../libraries/fonts-and-text.md)).

~~~
x:    16                  253    305                      496
y: 47 +-------------------+      +------------------------+
      | item frame        |      | info box 1   y 264     |
      |   name  | value   |      | info box 2   y 327     |
      |   ...             |      +------------------------+
      |   up to 10 rows   |
  298 +-------------------+
      | description box, width 253
~~~

The item frame shows one row per entry. The name is the text kind 0 of the item (`itemTextGet`). The value column holds the count owned when selling and the price when buying. The text above the value column is the message 86 when selling and 85 when buying. The row colour depends on the slot byte of the entry, which the list animates: 0x80626262 below 0x11 and 0x80767B5D from there on. While a quantity or a confirmation is open the cursor row has the colour 0x80785C5A. A greyed entry is drawn at half strength. A row of a buy list that is new (see [Items that are new](#items-that-are-new)) gets the marker message 122 at its left, pulsing with the status byte 1. The row of the cursor is highlighted when a quantity or a confirmation is open.

Below the frame, at (16, 298), a text box of width 253 shows the description of the current item (text kind 1). It is taller for the E.S. (`entryTextBoxTallDrawKeepColour`). Its colour is 0x80284680 (red 0x80, green 0x46, blue 0x28, a brown tone) for the category 3 and grey (0x80626262) otherwise.

The two info boxes (`shopInfoBoxDraw(305, 264)` and `shopInfoBoxDraw(305, 327)`) are blended rectangles of 191 by 63 pixels with two ruled lines each. The labels sit at x 312 and the values at x 410 and 478.

| Row (y of the value) | Label (drawn 2 or 3 pixels lower) | Value |
| --- | --- | --- |
| 269 | Message 85 when selling and browsing, otherwise 86 | When selling and browsing: half the price at x 478. Otherwise the count owned at x 410 |
| 332 | Message 87 | The money at x 478 |
| 288 | During a quantity or a confirmation | The quantity at x 410 on a highlight bar, with a "-" or "+" sign at x 371 |
| 306 | Message 88, same condition | The count owned after the transaction at x 410, clamped to 0 and the limit |
| 351 | Same condition | The total price at x 478, with the sign at x 371 |
| 369 | Message 89, same condition | The money after the transaction at x 478, capped at 99,999,999 |

The sign is "+" when selling and "-" when buying in the row of the total, and the reverse in the row of the quantity bar. In the equipment modes (bit 1) the panel also draws the party strip at y 42 (one glyph per member, 32 pixels apart, centred on seven places that start at x 272, a worn-item sprite on members who wear the item and a cursor frame when two or more members can use it), the tab row of the slot kinds at (142, 47) (`pagedTableDrawCellRow`), and the stat comparison box. When the detail state is 2, everything from the info boxes on (the boxes, the party strip, the stat comparison and the prompt) is drawn with the colour scale 64, and after the prompt `poolEntryListDraw` (`src/main/menuStatusWindows.c`) draws the list of effects of the item at (272, 42) at full strength. The item frame and the description box above keep their colours. Finally the prompt (`choicePromptDraw`) is drawn at y 174 in every list scene.

### Fade in

The fade level at +0x9C8 starts at 48 and grows by two per frame. It controls the sequence in which the parts appear.

| Level | What happens |
| --- | --- |
| below 16 | The background and the whole screen ramp with the alpha level times 8 (not used at start, because the level starts at 48) |
| 49 | The help window frame starts to appear. It reaches full alpha at 64 |
| 57 | The top menu starts to appear. It reaches full alpha at 120 |
| 65 | The help window starts to update (`helpLineUpdate`) |
| 80 | The pad repeat is set to delay 10 and interval 3 |
| 81 | The key guide is drawn |
| 255 | The level stops growing |

## The frame loop

`shopScreenRun` is the loop of the shop. Each pass does these steps.

1. `shopScreenUpdate` runs the scene.
2. When the soft reset is held (`menuPadSoftReset`) the function sets bit 26 of the flags of the effect system (`gameAbortRequest`) and sets `endFlag` to 2.
3. When `endFlag` is not 0, `menuTransitionBegin` is called with 30 when it is 2 and with 5 when it is 1. That function starts the cross fade command and exchanges two of the screen slots, see [Screen effects](../libraries/screen-effects.md) and [Rendering](../architecture/rendering.md).
4. `menuDrawListAdd(shopScreenDraw)` registers the drawing and `menuFrameStep` ends the frame.
5. The loop ends when `endFlag` is not 0.

After the loop `menuTransitionEnd` puts the slots back. After a soft reset the shop also sends the global fade command with the parameters (0, 0, 0, 0, 128) in mode 0. The return value is `resetFlag` as a signed byte: 1 when a purchase or sale was made, otherwise 0. The equipment page does not set it, even though it changes the party.

Per frame, `shopScreenUpdate` also steps the three fade values, updates the key guide (`keyGuideUpdate`) and the help window (once the level is 65), and raises the fade level. It reads TRIANGLE last, after the scene has run, so a press of TRIANGLE ends the shop in the same frame whatever the scene did with the other buttons. The drawing never runs inside the update: it is registered as a completion callback and runs when `menuFrameStep` closes the frame.

The loop as a flow, with the two exits:

```mermaid
flowchart TD
    A["shopScreenUpdate<br/>scene, fades, key guide,<br/>help window, TRIANGLE"] --> B{"Soft reset held<br/>menuPadSoftReset"}
    B -->|"yes"| C["gameAbortRequest<br/>endFlag = 2"]
    B -->|"no"| D{"endFlag"}
    C --> D
    D -->|"1"| E["menuTransitionBegin(5)"]
    D -->|"2"| F["menuTransitionBegin(30)"]
    D -->|"0"| G["menuDrawListAdd<br/>shopScreenDraw"]
    E --> G
    F --> G
    G --> H["menuFrameStep"]
    H --> I{"endFlag still 0"}
    I -->|"yes"| A
    I -->|"no"| J["menuTransitionEnd"]
    J --> K{"endFlag 2"}
    K -->|"yes"| L["global fade command<br/>mode 0"]
    K -->|"no"| M["return resetFlag"]
    L --> M
```

## The scene list

The second screen of the page is started by the field object with the index 1 (the model `Evs_P`). The function `sceneListRun` opens it and, when the player picks an entry, enters the place of that entry. The screen shows up to eight panels. Each panel has a number, a title line, a text line and a preview picture, and the player picks one panel.

### The eight entries

The entries are the rows of `gSceneListEntries`, a table of eight records of four `u16` values.

| Offset | Meaning |
| --- | --- |
| +0x0 | Bits 0 to 13 hold the place number to enter. Bits 14 and 15 hold the roster to select (0 or 1) |
| +0x2 | The entry key in that place, which says where the player appears (see [Events](../scripting/events.md)) |
| +0x4 | The story progress needed to list the entry. It is compared with the save state index (`storyProgressGet()`) |
| +0x6 | Always 0 |

The values of the table, with the first field split into its two parts:

| Entry | Place | Roster | Entry key | Listed from progress |
| --- | --- | --- | --- | --- |
| 0 | 1010 | 0 | 1 | 0 |
| 1 | 1150 | 0 | 101 | 102 |
| 2 | 1810 | 0 | 100 | 102 |
| 3 | 2110 | 1 | 3 | 116 |
| 4 | 2670 | 0 | 101 | 257 |
| 5 | 3710 | 1 | 101 | 269 |
| 6 | 3830 | 0 | 100 | 284 |
| 7 | 4010 | 1 | 100 | 314 |

The thresholds never decrease from one entry to the next. So the entries that are listed always form the first N entries of the table, and the position in the list is the same number as the index in the table. The code relies on this: it uses the list position to read the picture, the texts and the table record.

The place numbers are numbers of the field places (see [Events](../scripting/events.md)). The screen is the dive menu of the U.M.N. (the prompt 0x30D is "Dive?" and the way back 0x310 is "Quit U.M.N.?"), and the two text lines of each panel (messages 0x320 + 2 × entry and 0x321 + 2 × entry of `menutext.txd`) name the eight places:

| Entry | Place | Title line | Text line |
| --- | --- | --- | --- |
| 0 | 1010 | Vector S-Line Division | Sector One |
| 1 | 1150 | Pedea Island | Cove |
| 2 | 1810 | CAT Testing Ground | Connecting Bridge |
| 3 | 2110 | Floating Landmass | Starting Point |
| 4 | 2670 | Miltia | Old Church |
| 5 | 3710 | Tactical Warship Merkabah | Outer Shell |
| 6 | 3830 | Durandal | Dock Area |
| 7 | 4010 | Abel's Ark | Starting Point |

The locked window explains the two locks: 0x313 "Cannot be used right now." over 0x312 "At least three party members are required.", or over 0x314 "E.S. is unusable since the Vessel of Anima is missing." for the fourth panel before the progress 199.

### Setting up the list

`sceneListSetup` builds the list.

1. The fade timer and the prompt are cleared. `keyGuideReset` and `helpLineReset` reset the key guide and the help window.
2. A paged table with capacity 8 and a page size of 3 is created. For every table index from 0 to 7 whose threshold is not above the save state index, an entry is appended with the table index as its value. The key is 2, or 258 (2 plus the greyed flag 0x100) when the first roster has fewer than 3 members. So with fewer than three party members every panel is locked.
3. When the save state index is below 199 and the list entry at position 3 is not greyed yet, that entry gets the flags 0x8100. This locks the fourth panel (the place 2110) until the progress has reached 199. The flag 0x8000 makes the locked window show a different message.
4. The ring size is the number of listed entries. The table flags get 0x16, the three highlight frames get the levels 0x80, 0 and 0, and the scroll position, its previous value and the base offset are set from the cursor: cursor times 0x670 minus 0x3F0.
5. `sceneListPromptSet(0)` sets the idle help text 0x30E and key guide 7. `previewReadStart(0)` starts reading the first picture. The pad repeat is set to delay 10 and interval 3 for the direction buttons.

An entry therefore passes through three tests. The story progress decides whether it is listed at all, the size of the first party decides whether every listed entry is greyed, and the fourth position has one extra lock tied to the progress 199. A greyed entry stays visible and opens the locked window when chosen.

```mermaid
flowchart TD
    A["Table entry i, 0 to 7"] --> B{"storyProgressGet() >= threshold i"}
    B -->|"no"| X["Not listed"]
    B -->|"yes"| C{"First roster has<br/>3 members or more"}
    C -->|"no"| G["Listed, key 258<br/>greyed"]
    C -->|"yes"| D["Listed, key 2"]
    D --> E{"List position 3<br/>and progress below 199"}
    E -->|"yes"| F["Flags 0x8100<br/>greyed, second locked text"]
    E -->|"no"| H["Open entry"]
```

### The state block

The state is one block of 0x7E3C0 bytes (`SceneList`), taken from the memory pool and zeroed by `sceneListAlloc`. The pool is the same private pool as the one of the shop (`memPoolInit(0x980000, 0x100000)` in `sceneListRun`).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| +0x00000 | 8 x 0xE000 | `previewPicture` | The decoded preview picture of each entry, 128 by 112 pixels of 4 bytes |
| +0x70000 | 0xE000 | `previewFileBuffer` | The buffer that receives one picture file. The read itself has no size limit, so a picture file must fit in these 0xE000 bytes |
| +0x7E000 | 0x340 | `backgroundFieldBlock` | The block of the moving background field (`shardFieldInit`) |
| +0x7E340 | 0x3C | `pagedTable` | The list of entries. Its cursor is the entry under the cursor |
| +0x7E37C | 0xC | `prompt` | The yes and no prompt |
| +0x7E390 | 4 | `scrollPosition` | The scroll position of the panels in sixteenths of a pixel |
| +0x7E394 | 4 | `scrollTarget` | The position the scroll moves to |
| +0x7E398 | 4 | `scrollPrevious` | The scroll position of the previous frame |
| +0x7E39C | 1 | `cursorFrame` | Which of the three screen positions holds the cursor, 0 to 2 |
| +0x7E39D | 1 | `chosenEntry` | The entry that was chosen |
| +0x7E39E | 3 | `frameFade` | The brightness of the three highlight frames |
| +0x7E3A1 | 1 | `entryCount` | The number of listed entries |
| +0x7E3A2 | 8 | `previewState` | Per entry. 0 not started, 1 reading, 2 decoded and ready |
| +0x7E3AA | 2 | `fadeInTimer` | Counts up by 2 per frame step and stops once it has passed 255 |
| +0x7E3AC | 2 | `slideStartOffset` | The screen position of the chosen panel when the prompt opened |
| +0x7E3AE | 1 | `promptOpen` | 1 while the confirmation prompt is open |
| +0x7E3AF | 1 | `slideState` | 0 idle, 1 the chosen panel slides up, 2 it slides back |
| +0x7E3B0 | 1 | `slideProgress` | The progress of that slide, 0x80 at the start and 0 at the end |
| +0x7E3B1 | 1 | `lockedWindowOpen` | 1 while the window for a locked entry is open |
| +0x7E3B2 | 1 | `exitPhase` | 1 leave without a choice, 2 leave with a choice or a soft reset |

### Loading the preview pictures

The pictures are read one after the other through the single file buffer. The path of the picture of list position n is `mnu\umn\<n + 1>.jpg`, written with `sprintf` into the shared text buffer `gFontEscapeBuffer` by `previewPathBuild`.

1. `previewReadStart(slot)` sets `previewState[slot]` to 1, sets the read tag to the slot and starts an asynchronous read (`xglCdReadFile` with the option 1) into `previewFileBuffer` with `previewReadCallback` as the notify function.
2. The callback receives the event, a value and the tag. On the event 4 (done) it decodes the JPEG into `previewPicture[tag]` with `xglJpegDecode`, using a zeroed control block that holds only the source and the destination (`jpegDecode`). Then it sets `previewState[tag]` to 2. On the events -2 (a read error) and -1 it decodes nothing and the entry stays at 1. The reader of `src/main/xgl_cd.c` never sends -1, so that case is only a guard. The events 0 to 3 (the file lookup, the size and two kinds of progress report) make the callback return at once.
3. After the events 4, -2 and -1 the callback starts the read of the next list position while it is below the ring size.

So a read error does not stop the chain. A file that the reader cannot find stops the chain. The callback starts the next read while the reader is still busy with the current one, so the request is queued, and `queue_next` starts it after the callback through `xglCdStartQueuedRead`. When the lookup in `xglCdGetFilePos` fails, `xglCdReadFilePart` sends only the lookup event 0 and returns -1 without a final event. The callback is then not called again, and the later panels keep their placeholder text. All eight pictures `mnu\umn\1.jpg` to `8.jpg` are on both discs, the largest 6,833 bytes, so the game itself never reaches this case. The panel of an entry whose picture is not ready shows a frame with two lines of placeholder text instead, "NOW" and "LOADING" (the messages 0x264 and 0x265).

```mermaid
sequenceDiagram
    participant S as sceneListSetup
    participant R as previewReadStart
    participant C as previewReadCallback
    participant J as xglJpegDecode
    S->>R: slot 0
    R->>R: previewState 1<br/>read mnu/umn/1.jpg
    R-->>C: event 4, tag 0
    C->>J: decode into previewPicture 0
    C->>C: previewState 2
    C->>R: slot 1, if below the ring size
    R-->>C: event 4, tag 1
    C->>J: decode into previewPicture 1
    C->>R: slot 2 ...
```

### The panels

Every panel is 431 pixels wide and 103 pixels high (0x670 sixteenths). `sceneEntryPanelDraw(slot, row, alpha)` draws one at the pixel row `row`. Positions below are pixels.

| Part | Position and size |
| --- | --- |
| Dark body | x 41 to 472, height 103 |
| Title strip | x 45, 4 pixels below the top, width 424 and height 18 |
| Number | A small mark at x 53, the label message 0x30C at x 69, then the number of the entry as two digits. The code draws the digit 0 first and the number after it |
| Rules | Three horizontal lines at 49, 71 and 93 pixels below the top, from x 61 to x 365 |
| Texts | The message 0x320 + 2 x slot at (63, top + 49) and the message 0x321 + 2 x slot at (63, top + 71) |
| Preview | An 84 by 74 backdrop at (380, top + 25), with the picture of 80 by 70 pixels at (382, top + 27) |

The preview is not a font sprite. `previewPictureSubmit` sends the 0xE000 bytes of the decoded picture (0xE00 quadwords) to the GS through a VIF packet that points at the picture memory and a template of VIF words (`gPicturePacketTemplate`, 112 bytes). Then it writes GS register values to the direct queue (see [Rendering](../architecture/rendering.md)). They set a texture of 128 pixels width at the base address 0x3800 and draw one sprite with the texture coordinates (0, 0) and (128, 112), so the 128 by 112 picture is shown at 80 by 70 pixels. The alpha of the panel is applied to the backdrop and to the sprite.

### Scrolling

Panels sit directly below each other at a pitch of 0x670. The first visible panel starts at 0x3F0 (63 pixels). The visible window ends at 0x2270 (551 pixels). The top of a panel above 0x3F0 and the top of a panel below 0x10D0 (269 pixels) are faded, with the alpha 0x80 minus the distance divided by 8.

- With three or more entries the list is a ring. The drawer draws the entries from minus the ring size to twice the ring size and takes the entry as the position modulo the ring size, so the list wraps around without a jump. Two arrow sprites at the top and the bottom of the list show that it scrolls.
- With fewer than three entries nothing wraps. The panels are drawn from the first position and the cursor toggles between two entries.

Each frame step the scroll position moves by one eighth of the remaining distance to its target (a shift by 3), so it eases to a stop. The cursor frames are three rectangles drawn at the three screen positions, each as wide as a panel (431 pixels). The frame at `cursorFrame` brightens by 16 per frame step and the other two fade out. With the ring, moving the cursor 1 down moves `cursorFrame` up to 2. After that the scroll target moves instead, so the cursor stays on the third position and the panels scroll.

```mermaid
flowchart TD
    A["UP or DOWN"] --> B{"Three or more entries"}
    B -->|"no, two entries,<br/>a new press"| C["Toggle the cursor<br/>cursorFrame xor 1<br/>sound 1"]
    B -->|"yes, repeat"| D["Move the cursor by 1<br/>wrap around"]
    D --> E{"cursorFrame at the end"}
    E -->|"no"| F["cursorFrame moves by 1"]
    E -->|"yes"| G["scrollTarget<br/>moves by 0x670"]
    F --> H["Sound 1"]
    G --> H
    H --> I["scrollPosition eases<br/>to scrollTarget"]
```

### Input and states

The update function `sceneListUpdate` has four situations.

| Situation | Buttons |
| --- | --- |
| Idle | UP and DOWN move the cursor. CIRCLE on a listed and unlocked entry sets `chosenEntry` and opens the prompt (`sceneListPromptSet(1)`, sound 2). CIRCLE on a greyed entry opens the locked window (`lockedWindowOpen` = 1, key guide 7, sound 3). CROSS and TRIANGLE leave without a choice (`exitPhase` = 1, sound 7) |
| Locked window | CIRCLE or CROSS closes it (sound 8). TRIANGLE leaves |
| Prompt | The prompt asks the question with the message 0x30D and the help text is the message 0x30F. UP and DOWN change the answer, CIRCLE and CROSS decide. Answer 0 stores `chosenEntry` in `gSceneListChoice`, sets `exitPhase` to 2 and plays sound 2. Answer 1 plays sound 8. Both return to the idle situation |
| Sliding | While `slideState` is 1 the progress `slideProgress` falls by 16 per frame step from 0x80 to 0, which moves the chosen panel to the top position. The chosen panel is then drawn on its own and left out of the list, and the other panels fade out because their alpha is lowered by the fade-in of the prompt. When the prompt closes the panel slides back (`slideState` 2) |

The prompt starts on the answer 1 (`choicePromptInit(…, 1, 0)`), so CIRCLE without a move cancels. The locked window is drawn by `centeredTextWindowDraw(256, 160, …)` with the heading 0x313 and the body 0x312, or 0x314 when the entry has the flag 0x8000. While it is open, the whole list is drawn dimmed (colour scale 0x40 instead of 0x80).

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Locked: CIRCLE on a greyed entry sound 3
    Locked --> Idle: CIRCLE or CROSS sound 8
    Idle --> Prompt: CIRCLE on an open entry sound 2
    Prompt --> Idle: answer 1 or CROSS sound 8
    Prompt --> Done: answer 0 gSceneListChoice = chosenEntry
    Idle --> Left: CROSS or TRIANGLE sound 7
    Locked --> Left: TRIANGLE
    Done --> [*]
    Left --> [*]
```

### The frame loop

`sceneListRunLoop` is the loop of the list. It follows the loop of the shop with two differences: it also calls `pxyEnableFlag8` every pass, and after a soft reset it sends no fade command. One pass runs `sceneListUpdate`, the soft reset test (`menuPadSoftReset` sets bit 26 of the effect flags and `exitPhase` to 2), a call of `menuTransitionBegin` with 30 for phase 2 and 5 for phase 1, `pxyEnableFlag8`, the registration of `sceneListDraw` as a completion callback and `menuFrameStep`. The loop ends when `exitPhase` is not 0 and the function `menuTransitionEnd` runs. The result is 0.

The drawing function `sceneListDraw` draws in this order. The background field, the panels (with their scroll and fades), the three cursor frames, the two scroll arrows (only when three or more entries are listed), the sliding panel when a choice is open, the prompt at y 174, the locked window, the help window frame at row 415 (0x19F), the key guide at row 398 minus the latched help position (0x18E) and the help bar with the message 9. The fade timer (`fadeInTimer`) scales the alpha of the background, the help window frame, the key guide and the help bar while it is below 16. The alpha of the panels is lowered by a value taken from the state of the prompt, so the list dims while the prompt opens.

### Entering the place

`sceneListRun` is the entry point. It saves the vsync counter and sets it to 1, makes the pool at 0x980000 with 0x100000 bytes, sets `gSceneListChoice` to 0xFF and calls `sceneListPipeline`. That function allocates the state (it would return -1 when `sceneListAlloc` returns 0, which never happens because `sceneListAlloc` always returns 1), starts the background field, plays sound 0xB, runs `sceneListSetup`, `sceneListRunLoop` and `sceneListShutdown`. `sceneListShutdown` waits for the pending CD requests, ends the background field and frees the state.

After the pool is released and the vsync counter restored, an index other than 0xFF means the player chose an entry. The function reads the table record and calls `sceneEnterWithReturn(place, entryKey, roster)` from `src/main/optionsSceneReturn.c`. That function does nothing when the flag 0x200000 (`LOOP_FLAG_SCENE_RETURN`) of the game loop block is already set. Otherwise it:

1. Refreshes roster 0 of a taken roster snapshot (the native `ptSaveUMNParty` takes one, see [Natives](../scripting/natives.md)) when a snapshot exists.
2. Stores the position of the player, the current place number and the current roster index in the save image (`sceneReturn`).
3. Selects roster 1 when the roster bits of the record are set.
4. Sets the flag 0x200000, clears the save word table (`clearSaveWordTable`) and requests the place change with the place number and the entry key.

The way back is through the main menu. While the flag 0x200000 is set, the main page of the menu has one extra command (entry 9). It opens a prompt (the message 0x310). When the answer is 0, the menu closes with the bit 0x2 of `gMainMenuExitActions` set and `mainMenuRun` calls `sceneReturnRestore`, which puts the roster snapshot back, clears the flag and returns the player to the stored place and position (see [Main menu](main-menu.md)).

```mermaid
flowchart TD
    A["Evs_P object<br/>CIRCLE in range"] --> B["sceneListRun"]
    B --> C["Scene list<br/>up to 8 panels"]
    C -->|"CROSS or TRIANGLE"| D["Return<br/>no place change"]
    C -->|"answer 0"| E["gSceneListChoice = entry"]
    E --> F["sceneEnterWithReturn<br/>place, key, roster"]
    F --> G["Special place<br/>flag 0x200000 set"]
    G --> H["Main menu<br/>extra command and prompt"]
    H -->|"answer 0"| I["sceneReturnRestore<br/>back to the stored place"]
```

## Lists used by both screens

Both screens are built on the paged table (`PagedTable`, 0x3C bytes, see [Windows and widgets](../libraries/ui-windows.md)). A table holds the entry values, a 16-bit key per entry, a slot byte that the screen animates for the highlight, a flag byte, the cursor and the first visible entry (`pending`). The screens set the following options on their tables.

| Table | Capacity | Page size | Table flags | `altPageSize` |
| --- | --- | --- | --- | --- |
| Shop top menu | 10 | 10 | 0x48 | 0x100 |
| Shop item list | 512 | 10, 8 or 7 | 0x4C | 0x30 in item modes, 0x20 in equipment modes |
| Shop slot kinds | 8 | 10 | none set | 0x188 |
| Shop party members | 10 | 10 | none set | 0 |
| Equipment page slot menu | 6 | 5 or 6 | none set | 0x88 (LEFT and RIGHT, CIRCLE ignored) is set in mode 4 and cleared in mode 3. 0x40 (pad ignored) is set when CROSS leaves mode 4 and cleared once the item list has faded out |
| Equipment page item list | 256 | 10 | 0x04, set by `equipMenuTableFill` on every fill | 0x20, plus 0x80 (CIRCLE ignored) that `equipMenuTableFill` adds, because the page reads CIRCLE itself |
| Scene list | 8 | 3 | 0x16 | 0 |

The bits of the table flags that these screens use are 0x01 (the cursor entry fades like the others), 0x02 (indices are not relative to the page), 0x04 (the first visible entry follows the cursor, a scrolling window), 0x08 (the table plays the sounds 1, 2, 3 and 8 by itself) 0x10 (the wave phase of the cursor is held at 0) and 0x40 (no confirm sound). The bits of `altPageSize` that the update function `pagedTableUpdateCursorFromStatus` reads are 0x01 (no wrap at the ends), 0x04 (the cursor stays inside the page), 0x08 (the table moves with LEFT and RIGHT instead of UP and DOWN), 0x10 (the other axis pages through a long list), 0x20 (a button group pages through a long list) and 0x40 (the table does not read the pad). The bit 0x80 makes the table ignore CIRCLE and the bit 0x100 makes it ignore CROSS, so the screen reads that button itself. The top menu (0x100) and the slot kind tabs (0x188, which also moves with LEFT and RIGHT) use them that way. The drawing rules of the tables are on the page of the windows.

The key flags used are 0x100 (greyed, never chosen), 0x200 (a gap follows the entry) and 0x8000 (the frame ignores the fade). A table update returns the navigation status in a second variable: the cursor plus 1 after CIRCLE, minus the cursor minus 1 after CROSS and 0 otherwise. A greyed entry makes the status 0 and, when the table flag 0x08 is set, plays sound 3.

## What the screens borrow

| Function or group | File | Use here |
| --- | --- | --- |
| `itemCountGet`, `itemCountSet`, `inventoryMoneyAdd` | `src/main/gameLoopRuntime.c`, `src/main/mcSaveImage.c` | The count of an item (category 10 is the money) and its clamped setter. The money is limited to 99,999,999 and a count to 99 |
| `itemDataGet`, `itemPriceGet`, `itemTextGet` | `src/main/equipSkill.c` | The record, the price and the texts of an item of a category |
| `equipSlotGet`, `equipSlotItemSet`, `equipSlotCommand`, `equipItemWearerCount`, `equipItemIsWorn`, `equipMenuTableFill`, `unitSkillsClear`, `equipPairSlotOpen` | `src/main/equipSkill.c` | The equipment of a character and its change |
| `battleRosterEntryIdCountGet`, `battleRosterEntryIdGet` | `src/main/partyRoster.c` | The members of the two party rosters |
| `choicePromptInit`, `choicePromptUpdate`, `choicePromptDraw` | `src/main/partyRoster.c` | The yes and no prompt of the shop and of the scene list |
| `keyGuideSetStandard`, `keyGuideUpdate`, `keyGuideDrawAt` | `src/main/keyGuide.c` | The button guide at the bottom. The code is a set of bits that turn on one button each: 1 TRIANGLE, 2 CROSS, 4 CIRCLE, 8 L1 and R1, 0x10 and 0x20 L2 and R2. The second argument is the text of the SQUARE entry |
| `helpLineSetText`, `helpLineUpdate`, `helpLineDrawRow` | `src/main/helpLine.c` | The help window, which shows one text at a time |
| `sheetFrame*`, `pagedTableDrawPage`, `pagedTableDrawCellRow` | `src/main/sheetFrame.c` (`pagedTableDrawCellRow` too), `src/main/menuStatusWindows.c` (`pagedTableDrawPage`) | The item frame and the rows of a table |
| `xglFont*`, `fontQueue*` | `src/main/xglFontDraw.c`, `src/main/fontQueue.c` | Text, digits, boxes and sprites (see [Fonts and text](../libraries/fonts-and-text.md)) |
| `menuTransitionBegin`, `menuTransitionEnd`, `filterGlobalFadeAwayStart`, `filterGlobalFadeInStart`, `slotSetupMode0` | `src/main/padStatus.c`, `src/main/filter.c` | The screen transition and the tint (see [Screen effects](../libraries/screen-effects.md)) |
| `xglCdReadFile`, `xglCdServiceIfPending`, `xglCdSetReadTag` | `src/main/xgl_cd.c` | File reads (see [Files and resources](../architecture/files-and-resources.md)) |
| `xglJpegDecode` | `src/main/xgl_jpeg.c` | The JPEG decoder. It writes 4 bytes per pixel (see [Save data](../architecture/save-data.md)) |
| `sceneEnterWithReturn`, `sceneReturnRestore` | `src/main/optionsSceneReturn.c` | The temporary place of the scene list |

## Values

| Value | Where | Meaning |
| --- | --- | --- |
| 0x980000, 0x100000 | Both entry points | The base and the size of the private memory pool |
| 0x9D0, 0x214 | Shop | The sizes of the state and of the table block |
| 0x7E3C0 | Scene list | The size of the state block |
| 99,999,999 | Shop | The largest amount of money |
| 99 | Shop | The largest count of an item. Item 56 of category 0 has 10 |
| 108 (0x6C) | Shop | The first number of the E.S. weapons in category 1 |
| 75 | Field object | Frames before the object accepts the button |
| 48, 80, 255 | Shop | The start, the pad repeat change and the end of the fade level |
| 0x670 | Scene list | The pitch of a panel in sixteenths of a pixel, 103 pixels |
| 8 | Scene list | The number of entries. The entries that are listed need a story progress from 0 up to 314 |
| 199 | Scene list | The story progress at which the fourth listed panel unlocks |

## Summary of the two screens

| | Shop | Scene list |
| --- | --- | --- |
| Opened by | `Shop_P` object (index 3) or the native `OpenShop` | `Evs_P` object (index 1) |
| Source | `src/main/shopScreen.c` | `src/main/sceneList.c` |
| Data read | `mnu\shop\NN.shp`, 0x214 bytes at most | `mnu\umn\1.jpg` to `mnu\umn\8.jpg`, 0xE000 bytes at most each |
| State block | 0x9D0 bytes plus 0x214 | 0x7E3C0 bytes |
| Memory pool | 1 MiB at 0x980000 | 1 MiB at 0x980000 |
| Opening sound | 0xB | 0xB |
| Result | 1 when something was bought or sold, otherwise 0 (the -1 path for a failed allocation is never taken) | 0 (the -1 path is never taken). A chosen entry also changes the place |
| Leaves by | Entry 107, CROSS in the top menu, TRIANGLE anywhere, the soft reset | CROSS, TRIANGLE, a chosen entry, the soft reset |
