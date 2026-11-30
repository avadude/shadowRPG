#ifndef TYPES_H
#define TYPES_H

/* Shared types and constants. Header contract: change only with all three members agreeing. */

#include <stdbool.h>
#include <stdint.h>

#define TILE_SIZE 16
#define MAP_W 60
#define MAP_H 34
#define VIEW_W 320 /* virtual resolution, scaled 4x to 1280x720 */
#define VIEW_H 180

#define MAX_ENEMIES 12
#define MAX_PARTICLES 192
#define MAX_TORCHES 24

#define PLAYER_MAX_HP 5
#define ENEMY_MAX_HP 3
#define ATTACK_TIME 0.18f

typedef struct {
    float x, y;
} Vec2;

typedef enum { TILE_WALL = 0, TILE_FLOOR = 1, TILE_EXIT = 2 } TileType;
typedef enum { STATE_TITLE, STATE_PLAY, STATE_PAUSE, STATE_OVER, STATE_WIN } GameState;
typedef enum { ENEMY_IDLE, ENEMY_CHASE, ENEMY_ATTACK } EnemyState;

/* Event bits raised by the world, consumed by audio and screen shake. */
enum {
    EV_SWING = 1,
    EV_HIT = 2,
    EV_KILL = 4,
    EV_HURT = 8,
    EV_KEY = 16,
    EV_WIN = 32,
    EV_DEAD = 64,
    EV_LOCKED = 128
};

typedef struct {
    float move_x, move_y; /* -1..1 */
    bool attack;
} Input;

typedef struct {
    Vec2 pos;   /* centre of the 10x10 body box, world pixels */
    Vec2 face;  /* unit vector, last move direction */
    Vec2 knock; /* knockback velocity, px/s */
    int hp, max_hp;
    float iframes;
    float attack_timer;
    float attack_cd;
    bool moving;
    bool has_key;
    int kills;
} Player;

typedef struct {
    Vec2 pos;
    Vec2 knock;
    int hp;
    EnemyState state;
    float hurt;
    float attack_cd;
    bool alive;
} Enemy;

typedef struct {
    Vec2 pos, vel;
    float life, max_life;
    uint8_t r, g, b;
} Particle;

typedef struct {
    uint8_t tiles[MAP_H][MAP_W];
    Vec2 start;
    Vec2 key_pos;
    bool key_taken;
    Vec2 exit_pos;
    Vec2 torches[MAX_TORCHES]; /* centres of wall tiles holding a torch */
    int torch_count;
    int room_count;
    uint32_t seed;
} Level;

typedef struct {
    Level level;
    Player player;
    Enemy enemies[MAX_ENEMIES];
    int enemy_count;
    Particle particles[MAX_PARTICLES];
    float time;
    float hint_timer;
    uint32_t events;
    bool player_dead;
    bool won;
} World;

#endif
