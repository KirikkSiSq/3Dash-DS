#include "levelconv.h"
static unsigned char grid_d[LV_MAXW * LVL_H];
static unsigned char grid_r[LV_MAXW * LVL_H];

void level_build(const LevelData *ld, Level *out) {
    int maxx = 0;
    for (int i = 0; i < LV_MAXW * LVL_H; i++) { grid_d[i] = 0; grid_r[i] = 0; }
    for (int i = 0; i < ld->objectCount; i++) {
        const LevelObject *o = &ld->objects[i];
        if (o->type == 0 || o->x >= LV_MAXW || o->y >= LVL_H) continue;
        int idx = o->x * LVL_H + o->y;
        int rot = ((o->rotation % 360) + 360) % 360;
        grid_d[idx] = o->type;
        grid_r[idx] = (unsigned char)(((rot + 45) / 90) & 3);
        if (o->x > maxx) maxx = o->x;
    }
    int endx = ld->endLineX ? ld->endLineX : maxx + 4;
    int w = (maxx > endx ? maxx : endx) + 8;
    if (w > LV_MAXW) w = LV_MAXW;
    out->d = grid_d; out->r = grid_r; out->w = w; out->endx = endx;
}

int level_difficulty(const LevelData *ld) {
    int score = 0, endx = ld->endLineX ? ld->endLineX : 1;
    for (int i = 0; i < ld->objectCount; i++) {
        switch (ld->objects[i].type) {
        case OBJ_SPIKE: score += 4; break;
        case OBJ_ORB_YELLOW: case OBJ_ORB_BLUE: case OBJ_ORB_GREEN: case OBJ_ORB_PINK: score += 6; break;
        case OBJ_PAD_YELLOW: case OBJ_PAD_BLUE: case OBJ_PAD_GREEN: case OBJ_PAD_PINK: score += 2; break;
        case OBJ_PORTAL_SHIP: case OBJ_GRAV_YELLOW: score += 1; break;
        default: break;
        }
    }
    int d = score * 10 / (endx > 20 ? endx : 20);       // "danger per 10 blocks"
    return d < 6 ? 0 : d < 10 ? 1 : d < 14 ? 2 : d < 18 ? 3 : d < 24 ? 4 : 5;
}
