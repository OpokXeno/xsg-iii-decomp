/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_BATTLE_H
#define INCLUDE_OV02_ROBO_BATTLE_H

#include "shared.h"

typedef unsigned int u32;

#include "ov02/robo_map.h"

struct BattleActor;
struct BattleUnit;

/* The enemy unit slots: ROBO_BATTLE_UNIT_COUNT less ROBO_BATTLE_PLAYER_COUNT of robo_battle_table.h. */
#define ROBO_ENEMY_SLOT_COUNT 9

/* The enemy ids of the battle about to start (0xAC7DD0, right after gRoboBattleTable): one per enemy unit slot. */
typedef struct RoboEnemyList {
    int ids[ROBO_ENEMY_SLOT_COUNT];
    int count;
} RoboEnemyList;

extern RoboEnemyList gRoboEnemyList;

void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line);
/* The battle actor of the unit, or 0. */
struct BattleActor *roboBattleActorFindByUnit(struct BattleUnit *entry);
RoboBattleState *roboBattleStateBlockGet(void);
/* The actor's slot in the battle table, or -1. */
int roboBattleUnitSlot(struct BattleActor *actor);
int roboCurrentIsPlayer(struct BattleActor *actor);
int roboCurrentIsEnemy(struct BattleActor *actor);
void roboBattleStart(void);
/* Brings the reserve actor into the battle if it is flagged for it. */
void roboBattleReserveReplace(struct BattleActor *actor);

s32 roboBattleFrameCountGet(void);
s32 roboSerialGet(void);

#endif /* INCLUDE_OV02_ROBO_BATTLE_H */
