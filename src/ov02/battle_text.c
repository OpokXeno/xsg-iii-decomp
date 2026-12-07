/*
 * Battle text accessors: the names and help texts of the battle data tables. Original TU 10,
 * 0x00a84998..0x00a852d8 (19 functions). A text record holds two s16 offsets (name and description),
 * relative to the start of its sectionTable; the accessors return the string they point to.
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"


/* Section ids of battleDataSectionTable, the same ids as ov02/battle_data_records.c. */
#define SECTION_STRING 0x64

/* Entry numbers and strides of the text tables. */
#define UNIT_NAME_OFFSET 0x16           /* s16 name offset of a unit record; BattleStats leaves it unmodeled */
#define COMMAND_TEXT_SIZE 0x20
#define ARTS_TEXT_SIZE 0x28
#define ETHER_TEXT_SIZE 0x20
#define SPECIAL_TEXT_SIZE 0x28
#define ITEM_TEXT_SIZE 0x28
#define POOL_TEXT_SIZE 0x14
#define ACCESSORY_TEXT_SIZE 0x14
#define WEAPON_TEXT_SIZE 0x1C
#define ARMOR_TEXT_SIZE 0x18
#define ES_FRAME_TEXT_SIZE 0x14
#define ES_GENERATOR_TEXT_SIZE 0x14
#define ES_CPU_TEXT_SIZE 0x14
#define ES_DISK_TEXT_SIZE 0x18

/* Kinds of battleCommandNameByKind and battleRecordNameByKind. */
#define COMMAND_KIND_ETHER 1
#define COMMAND_KIND_ARTS 2
#define COMMAND_KIND_SPECIAL 3
#define COMMAND_KIND_POOL 4
#define RECORD_KIND_ITEM 1
#define RECORD_KIND_WEAPON 2
#define RECORD_KIND_ARMOR 3
#define RECORD_KIND_ACCESSORY 4
#define RECORD_KIND_ES_FRAME 5
#define RECORD_KIND_ES_GENERATOR 6
#define RECORD_KIND_ES_CPU 7
#define RECORD_KIND_ES_DISK 8
#define RECORD_KIND_SMALL 9

/* A pool text record: the name and description offsets, then the unmodeled rest of the 0x14 bytes. */
typedef struct PoolTextRecord {
    s16 nameOffset;
    s16 descriptionOffset;
    u8 unmodeled_04[0x10];
} PoolTextRecord;

/* A text pair of 8 bytes, the record of the pair and small tables. */
typedef struct TextPairRecord {
    s16 nameOffset;
    s16 descriptionOffset;
    u8 unmodeled_04[4];
} TextPairRecord;

/* The name of a unit: the entry 0 unit name is "Null", entries past UNIT_RECORD_END have none. */
char *batUnitNameGet(s32 entryNumber)
{
    s32 entryIndex;
    s32 section;
    u8 *sectionTable;

    if (entryNumber == 0) {
        return "Null";
    }
    if (entryNumber < BATTLE_UNIT_COUNT) {
        entryIndex = entryNumber - 1;
        section = SECTION_UNIT_STATS_LOW;
    } else {
        if (entryNumber >= UNIT_RECORD_END) {
            return 0;
        }
        entryIndex = entryNumber - BATTLE_UNIT_COUNT;
        section = SECTION_UNIT_STATS_HIGH;
    }
    sectionTable = battleDataSectionGet(section);
    return (char *) sectionTable + *(s16 *) (sectionTable + entryIndex * UNIT_STATS_SIZE + UNIT_NAME_OFFSET);
}

/* The name or description of a command record (the low sectionTable holds entries 1..98, the high one the rest). */
char *battleChunkedEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;
    s32 section;

    if (entryNumber == 0) {
        return 0;
    }
    if (entryNumber >= COMMAND_HIGH_FIRST) {
        section = SECTION_COMMAND_HIGH;
        entryNumber -= COMMAND_HIGH_FIRST;
    } else {
        section = SECTION_COMMAND_LOW;
        entryNumber--;
    }
    sectionTable = battleDataSectionGet(section);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + entryNumber * COMMAND_TEXT_SIZE), textField);
}

/* The name or description of an Arts record (section 0x24). */
char *battleArtsEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ARTS);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ARTS_TEXT_SIZE), textField);
}

/* The name or description of an Ether record (section 0x20). */
char *battleEtherEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ETHER);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ETHER_TEXT_SIZE), textField);
}

/* The name or description of a special move record (section 0x28). */
char *battleSpecialEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_SPECIAL);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * SPECIAL_TEXT_SIZE), textField);
}

/* The name or description of an item record (section 0x2C). */
char *battleItemRecordTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_BATTLE_ITEM);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ITEM_TEXT_SIZE), textField);
}

/* The name or description of a passive skill, the "pool item" of the code (the 0x14-byte text records). */
char *battlePoolEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_POOL);
    if (textField == 1) {
        return (char *) sectionTable + ((PoolTextRecord *) sectionTable)[entryNumber - 1].descriptionOffset;
    }
    return (char *) sectionTable + ((PoolTextRecord *) sectionTable)[entryNumber - 1].nameOffset;
}

/* The name or description of an accessory record. */
char *battleAccessoryEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ACCESSORY);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ACCESSORY_TEXT_SIZE), textField);
}

/* The name or description of a weapon record. */
char *battleWeaponEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_WEAPON);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * WEAPON_TEXT_SIZE), textField);
}

/* The name or description of an armor record. */
char *battleArmorEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ARMOR);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ARMOR_TEXT_SIZE), textField);
}

/* The name or description of an E.S. frame record. */
char *battleEsFrameEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ES_FRAME);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ES_FRAME_TEXT_SIZE), textField);
}

/* The name or description of an E.S. generator record. */
char *battleEsGeneratorEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ES_GENERATOR);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ES_GENERATOR_TEXT_SIZE), textField);
}

/* The name or description of an E.S. CPU record. */
char *battleEsCpuEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ES_CPU);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ES_CPU_TEXT_SIZE), textField);
}

/* The name or description of an E.S. disk record. */
char *battleEsDiskEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ES_DISK);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ES_DISK_TEXT_SIZE), textField);
}

/* Returns the string with the given id (0 for id 0); the sectionTable of s16 offsets sits at base + id * 2 - 2. */
char *stringTableGet(s32 stringId)
{
    u8 *stringTableBase;
    if (stringId == 0)
    {
        return 0;
    }
    stringTableBase = battleDataSectionGet(SECTION_STRING);
    return (char *) stringTableBase + ((s16 *) stringTableBase)[stringId - 1];
}

/* The name or description of a pair entry of pairSet 0 or 1; the pair table has PAIR_ENTRY_COUNT records. */
char *battlePairEntryTextGet(s32 pairSet, s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber >= PAIR_ENTRY_COUNT) {
        return 0;
    }
    sectionTable = battleDataSectionGet(pairSet == 1 ? SECTION_PAIR_B : SECTION_PAIR_A);
    if (textField == 1) {
        return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber].descriptionOffset;
    }
    return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber].nameOffset;
}

/* The name or description of a key item (section 0x74). */
char *battleKeyItemTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_SMALL_BLOCK);
    if (textField == 1) {
        return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber - 1].descriptionOffset;
    }
    return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber - 1].nameOffset;
}

/* The name of a command of the given textKind (COMMAND_KIND_*), 0 for an unknown textKind. */
char *battleCommandNameByKind(s32 textKind, s32 entryNumber)
{
    char *text;

    switch (textKind) {
    case COMMAND_KIND_ETHER:
        text = battleEtherEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_ARTS:
        text = battleArtsEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_SPECIAL:
        text = battleSpecialEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_POOL:
        text = battlePoolEntryTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    return text;
}

/* The name of a record of the given textKind (RECORD_KIND_*), 0 for an unknown textKind. */
char *battleRecordNameByKind(s32 textKind, s32 entryNumber)
{
    char *text;

    switch (textKind) {
    case RECORD_KIND_ITEM:
        text = battleItemRecordTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_WEAPON:
        text = battleWeaponEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ARMOR:
        text = battleArmorEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ACCESSORY:
        text = battleAccessoryEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ES_FRAME:
        text = battleEsFrameEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ES_GENERATOR:
        text = battleEsGeneratorEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ES_CPU:
        text = battleEsCpuEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_ES_DISK:
        text = battleEsDiskEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_SMALL:
        text = battleKeyItemTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    return text;
}
