#ifndef LEVELCONV_H
#define LEVELCONV_H
#include "phys.h"
#include "LevelFormat.h"
#define LV_MAXW 2048
// Expands a LevelData (object list) into the tile grid used by the physics and the renderer.
void level_build(const LevelData *ld, Level *out);
// 0 (Easy) .. 5 (Demon), estimated from the hazard density of the level.
int level_difficulty(const LevelData *ld);
#endif
