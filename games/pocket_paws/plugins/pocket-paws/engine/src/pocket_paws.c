#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "art.h"

#define FLOOR 116
#define HP 80
#define FONT 144
#define XT(t) ((t) < 0 ? -(t) : (t))

typedef struct {
    int16_t x, y;
    int8_t vy;
    uint8_t hp, attack, recovery, guard, stun, pose, left, walk;
} Fighter;

static Fighter paw[2];
static uint8_t frame, previous, cpuClock, cpuIntent, wins[2], roundTime, secondsTick;
static uint8_t state, waitFrames, result, clashX, clashY, clashTime;
static uint8_t chosen, oldHp[2], oldTime, oldWins[2];
static uint16_t noise = 0xc325;
static const uint8_t glyphs[] = {
    0,0,0,0,0,0,0, 14,17,17,31,17,17,17, 30,17,17,30,17,17,30,
    14,17,16,16,16,17,14, 30,17,17,17,17,17,30, 31,16,16,30,16,16,31,
    31,16,16,30,16,16,16, 14,17,16,23,17,17,15, 17,17,17,31,17,17,17,
    14,4,4,4,4,4,14, 1,1,1,1,17,17,14, 17,18,20,24,20,18,17,
    16,16,16,16,16,16,31, 17,27,21,21,17,17,17, 17,25,21,19,17,17,17,
    14,17,17,17,17,17,14, 30,17,17,30,16,16,16, 14,17,17,17,21,18,13,
    30,17,17,30,20,18,17, 15,16,16,14,1,1,30, 31,4,4,4,4,4,4,
    17,17,17,17,17,17,14, 17,17,17,17,17,10,4, 17,17,17,21,21,21,10,
    17,17,10,4,10,17,17, 17,17,10,4,4,4,4, 31,1,2,4,8,16,31,
    14,17,19,21,25,17,14, 4,12,4,4,4,4,14, 14,17,1,6,8,16,31,
    30,1,1,14,1,1,30, 2,6,10,18,31,2,2, 31,16,16,30,1,1,30,
    14,16,16,30,17,17,14, 31,1,2,4,4,8,8, 14,17,17,14,17,17,14,
    14,17,17,15,1,1,14, 0,4,4,0,4,4,0, 4,4,4,4,4,0,4,
    0,0,0,31,0,0,0, 0,4,14,31,14,4,0, 0,0,0,0,0,0,4
};
static const uint8_t sparkTile[16] = {0,0,8,8,42,42,28,28,127,127,28,28,42,42,8,8};
static const uint8_t shadowTile[16] = {0,0,0,0,0,0,28,28,127,127,255,255,127,127,0,0};

static uint8_t random_byte(void) {
    noise ^= noise << 7;
    noise ^= noise >> 9;
    noise ^= noise << 8;
    return (uint8_t)noise;
}

static uint8_t font_id(char ch) {
    if (ch >= 'A' && ch <= 'Z') return FONT + ch - 'A' + 1;
    if (ch >= '0' && ch <= '9') return FONT + ch - '0' + 27;
    if (ch == ':') return FONT + 37;
    if (ch == '!') return FONT + 38;
    if (ch == '-') return FONT + 39;
    if (ch == '*') return FONT + 40;
    if (ch == '.') return FONT + 41;
    return FONT;
}

static void label(uint8_t x, uint8_t y, const char *str) {
    while (*str) set_bkg_tile_xy(x++, y, font_id(*str++));
}

static void clear_line(uint8_t y) {
    label(0, y, "                    ");
}

static void load_video(void) {
    uint8_t buffer[16];
    uint8_t i, j, fill, pos;
    DISPLAY_OFF;
    VBK_REG = 0;
    set_bkg_data(0, ARENA_TILES, arenaTiles);
    set_bkg_tiles(0, 0, 20, 18, arenaMap);
    for (i = 0; i != sizeof(glyphs) / 7; ++i) {
        for (j = 0; j != 7; ++j) {
            buffer[j*2] = buffer[j*2+1] = glyphs[i*7+j] << 2;
        }
        buffer[14] = buffer[15] = 0;
        set_bkg_data(FONT+i, 1, buffer);
    }
    for (fill = 0; fill <= 8; ++fill) {
        for (j = 0; j != 8; ++j) {
            uint8_t mask = 0;
            for (pos = 0; pos < fill; ++pos) mask |= 0x80 >> pos;
            buffer[j*2] = j < 2 || j > 5 ? 0 : (j == 2 ? mask : 0);
            buffer[j*2+1] = j < 2 || j > 5 ? 0 : mask;
        }
        set_bkg_data(FONT+42+fill, 1, buffer);
    }
    VBK_REG = 1;
    set_bkg_tiles(0, 0, 20, 18, arenaAttrs);
    for (i = 0; i < 8; ++i) {
        set_bkg_tile_xy(i, 1, 5);
        set_bkg_tile_xy(i+12, 1, 6);
    }
    VBK_REG = 0;
    set_bkg_palette(0, 7, arenaPalette);
    set_sprite_palette(0, 2, fighterPalette);
    set_sprite_palette(2, 1, arenaPalette + 16);
    set_sprite_palette(3, 1, arenaPalette);
    set_sprite_data(0, FIGHTER_TILES, fighterTiles);
    set_sprite_data(FIGHTER_TILES, 1, sparkTile);
    set_sprite_data(FIGHTER_TILES+1, 1, shadowTile);
    SCX_REG = 0;
    SCY_REG = 0;
    SPRITES_8x8;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void hud(void) {
    uint8_t i, left, right;
    if (oldHp[0] != paw[0].hp || oldHp[1] != paw[1].hp) {
        for (i = 0; i != 8; ++i) {
            left = paw[0].hp > i * 10 ? paw[0].hp - i * 10 : 0;
            right = paw[1].hp > i * 10 ? paw[1].hp - i * 10 : 0;
            set_bkg_tile_xy(i, 1, FONT+42+(left > 10 ? 8 : (left*4+4)/5));
            set_bkg_tile_xy(12+i, 1, FONT+42+(right > 10 ? 8 : (right*4+4)/5));
        }
        oldHp[0] = paw[0].hp;
        oldHp[1] = paw[1].hp;
    }
    if (oldTime != roundTime) {
        set_bkg_tile_xy(9, 0, FONT+27+roundTime/10);
        set_bkg_tile_xy(10, 0, FONT+27+roundTime%10);
        oldTime = roundTime;
    }
    if (oldWins[0] != wins[0] || oldWins[1] != wins[1]) {
        label(1, 2, wins[0] ? (wins[0] == 2 ? "**" : "*.") : "..");
        label(17, 2, wins[1] ? (wins[1] == 2 ? "**" : ".*") : "..");
        oldWins[0] = wins[0];
        oldWins[1] = wins[1];
    }
}

static void draw_fighter(uint8_t id) {
    Fighter *f = &paw[id];
    uint8_t species = id ^ chosen;
    const uint8_t *tiles = &poses[(species*6u+f->pose)*16u];
    uint8_t i, column, slot, props;
    uint8_t x = (uint8_t)(f->x + 8 - 16);
    uint8_t y = (uint8_t)(FLOOR - f->y + 16 - 32);
    props = (f->left ? S_FLIPX : 0) | species;
    for (i = 0; i != 16; ++i) {
        slot = id*16 + i;
        if (!tiles[i] || (f->stun && (frame & 2))) {
            move_sprite(slot, 0, 0);
        } else {
            column = i & 3;
            if (f->left) column = 3-column;
            set_sprite_tile(slot, tiles[i]);
            set_sprite_prop(slot, props);
            move_sprite(slot, x+column*8, y+(i>>2)*8);
        }
    }
    set_sprite_tile(32+id, FIGHTER_TILES+1);
    set_sprite_prop(32+id, 2);
    move_sprite(32+id, (uint8_t)(f->x+4), FLOOR+11);
}

static void effects(void) {
    if (clashTime) {
        set_sprite_tile(34, FIGHTER_TILES);
        set_sprite_prop(34, 3);
        move_sprite(34, clashX+4, clashY+12);
        --clashTime;
    } else {
        move_sprite(34, 0, 0);
    }
}

static void sound(uint8_t type) {
    NR41_REG = 0x22;
    NR42_REG = type == 0 ? 0x32 : type == 1 ? 0x72 : 0xc3;
    NR43_REG = type == 0 ? 0x33 : type == 1 ? 0x45 : 0x56;
    NR44_REG = 0xc0;
}

static void reset_round(void) {
    uint8_t i;
    for (i = 0; i != 2; ++i) {
        memset(&paw[i], 0, sizeof(Fighter));
        paw[i].x = i ? 112 : 48;
        paw[i].left = i;
        paw[i].hp = HP;
    }
    cpuClock = 0;
    roundTime = 45;
    secondsTick = 0;
    clashTime = 0;
}

static void start_round(void) {
    reset_round();
    clear_line(16);
    clear_line(17);
    label(6, 16, "GET READY");
    label(2, 17, "A JAB   B KICK");
    state = 1;
    waitFrames = 54;
}

static void fighter_names(void) {
    label(1, 0, chosen ? "FOX" : "BUN");
    label(16, 0, chosen ? "BUN" : "FOX");
}

static void show_title(void) {
    reset_round();
    state = 0;
    fighter_names();
    label(4, 16, "POCKET PAWS");
    label(1, 17, "L-R PICK   START");
}

static uint8_t cpu_input(int16_t distance) {
    uint8_t toward = paw[1].left ? J_LEFT : J_RIGHT;
    uint8_t away = paw[1].left ? J_RIGHT : J_LEFT;
    uint8_t roll;
    if (cpuClock) {
        --cpuClock;
        return cpuIntent == 1 ? J_DOWN : cpuIntent == 2 ? away :
               cpuIntent == 3 ? toward : 0;
    }
    roll = random_byte();
    cpuClock = 5 + (roll & 15);
    cpuIntent = 0;
    if (distance > 38) {
        cpuIntent = 3;
        return toward | ((roll < 37) ? J_UP : 0);
    }
    if (paw[0].attack && roll < 87) {
        cpuIntent = 1;
        return J_DOWN;
    }
    if (distance < 24 && roll < 40) {
        cpuIntent = 2;
        return away;
    }
    if (distance > 29 && roll < 147) {
        cpuIntent = 3;
        return toward;
    }
    return roll & 1 ? J_A : J_B;
}

static void update_fighter(Fighter *f, uint8_t held, uint8_t pressed) {
    f->walk = 0;
    f->guard = 0;
    if (f->stun) {
        --f->stun;
        f->pose = 0;
    } else if (f->attack) {
        --f->attack;
        if (!f->attack) f->recovery = f->pose == 2 ? 6 : 11;
    } else if (f->recovery) {
        --f->recovery;
        f->pose = f->y ? 4 : 0;
    } else if ((held & J_DOWN) && !f->y) {
        f->guard = 1;
        f->pose = 5;
    } else {
        if ((held & J_UP) && !f->y) {
            f->vy = 6;
            f->y = 1;
        }
        if (held & J_LEFT) {
            f->x -= (f->y || !f->left) ? 1 : 2;
            f->walk = 1;
        }
        if (held & J_RIGHT) {
            f->x += (f->y || f->left) ? 1 : 2;
            f->walk = 1;
        }
        f->pose = f->y ? 4 : (f->walk ? (frame >> 2) & 1 : (frame >> 5) & 1);
        if (pressed & J_A) {
            f->attack = 9;
            f->pose = 2;
            sound(0);
        } else if (pressed & J_B) {
            f->attack = 15;
            f->pose = 3;
            sound(0);
        }
    }
    if (f->y) {
        f->y += f->vy;
        if ((frame & 1) == 0) --f->vy;
        if (f->y < 1) {
            f->vy = 0;
            f->y = 0;
        }
    }
}

static uint8_t impact(Fighter *from, Fighter *to, int16_t distance) {
    uint8_t kick = from->pose == 3;
    if (from->attack != (kick ? 5 : 4) || distance > (kick ? 33 : 25)
        || XT(from->y - to->y) > (kick ? 14 : 19)) return 0;
    if ((from->x > to->x) != !!from->left) return 0;
    if (to->guard) return kick ? 2 : 1;
    return kick ? 18 : 11;
}

static void take_hit(Fighter *f, uint8_t damage, int8_t direction) {
    if (!damage) return;
    f->hp = damage > f->hp ? 0 : f->hp - damage;
    f->x += direction * (damage > 2 ? 7 : 2);
    if (damage > 2) {
        f->stun = 10;
        f->attack = 0;
    }
    clashX = (uint8_t)((f->x + (f->left ? -9 : 9)));
    clashY = (uint8_t)(FLOOR-f->y-16);
    clashTime = 7;
    sound(damage > 2 ? 2 : 1);
}

static void clamp_fighter(Fighter *f) {
    if (f->x < 15) f->x = 15;
    if (f->x > 145) f->x = 145;
}

static void separate(void) {
    Fighter *left = paw[0].x <= paw[1].x ? &paw[0] : &paw[1];
    Fighter *right = left == &paw[0] ? &paw[1] : &paw[0];
    clamp_fighter(left);
    clamp_fighter(right);
    if (XT(left->y-right->y) > 27 || right->x-left->x >= 19) return;
    right->x = left->x + 19;
    if (right->x > 145) {
        right->x = 145;
        left->x = 126;
    }
}

static void fight(uint8_t held, uint8_t pressed) {
    int16_t gap = paw[1].x - paw[0].x;
    uint8_t cpu;
    uint8_t toBun, toFox;
    if (!paw[0].attack) paw[0].left = gap < 0;
    if (!paw[1].attack) paw[1].left = gap >= 0;
    cpu = cpu_input(XT(gap));
    update_fighter(&paw[0], held, pressed);
    update_fighter(&paw[1], cpu, cpu);
    separate();
    gap = paw[1].x - paw[0].x;
    toBun = impact(&paw[1], &paw[0], XT(gap));
    toFox = impact(&paw[0], &paw[1], XT(gap));
    take_hit(&paw[0], toBun, gap < 0 ? 1 : -1);
    take_hit(&paw[1], toFox, gap < 0 ? -1 : 1);
    separate();
    if (++secondsTick >= 60) {
        secondsTick = 0;
        --roundTime;
    }
    if (paw[0].hp && paw[1].hp && roundTime) return;
    state = 3;
    waitFrames = 90;
    result = paw[0].hp == paw[1].hp ? 2 : paw[0].hp > paw[1].hp ? 0 : 1;
    if (result < 2) ++wins[result];
    clear_line(16);
    clear_line(17);
    label(7, 16, roundTime ? "K.O.!" : "TIME!");
    label(5, 17, result == 2 ? "ROUND DRAW" : (result ^ chosen) == 0 ? "BUN WINS" : "FOX WINS");
}

void paws_run(void) BANKED {
    uint8_t held, pressed;
    cpu_fast();
    oldTime = oldWins[0] = 255;
    NR52_REG = 0x80;
    NR51_REG = 0x88;
    NR50_REG = 0x77;
    load_video();
    show_title();
    while (1) {
        wait_vbl_done();
        ++frame;
        held = joypad();
        pressed = held & (uint8_t)~previous;
        previous = held;
        if (state == 0 || state == 4) {
            paw[0].pose = paw[1].pose = (frame >> 4) & 1;
            if (pressed & (J_LEFT | J_RIGHT)) {
                chosen ^= 1;
                fighter_names();
                if (state == 4) show_title();
            }
            if (pressed & J_START) {
                noise ^= frame;
                wins[0] = wins[1] = 0;
                start_round();
            }
        } else if (state == 1) {
            if (--waitFrames == 0) {
                state = 2;
                clear_line(16);
                label(2, 16, "UP HOP  DOWN GUARD");
            }
        } else if (state == 2) {
            fight(held, pressed);
        } else if (--waitFrames == 0) {
            if (wins[0] == 2 || wins[1] == 2) {
                state = 4;
                clear_line(16);
                clear_line(17);
                label(4, 16, (wins[0] == 2) != chosen ? "BUN CHAMPION" : "FOX CHAMPION");
                label(1, 17, "L-R PICK   START");
            } else {
                start_round();
            }
        }
        hud();
        draw_fighter(0);
        draw_fighter(1);
        effects();
    }
}
