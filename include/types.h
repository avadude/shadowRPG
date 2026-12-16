#ifndef TYPES_H
#define TYPES_H

/* Shared types and constants. */

#include <stdbool.h>
#include <stdint.h>

#define TILE_SIZE 16
#define MAP_W 60
#define MAP_H 34
#define VIEW_W 320 /* virtual resolution, scaled 4x to 1280x720 */
#define VIEW_H 180

#define MAX_ENEMIES 16
#define MAX_PARTICLES 256
#define MAX_TORCHES 24
#define MAX_CHESTS 4
#define MAX_PROJECTILES 24
#define MAX_PROPS 64

#define PLAYER_MAX_HP 5
#define ENEMY_MAX_HP 3
#define BOSS_MAX_HP 18
#define ATTACK_TIME 0.18f

typedef struct {
    float x, y;
} Vec2;

typedef enum { TILE_WALL = 0, TILE_FLOOR = 1, TILE_EXIT = 2 } TileType;
typedef enum { STATE_TITLE, STATE_PLAY, STATE_PAUSE, STATE_OVER, STATE_WIN } GameState;
typedef enum { ENEMY_IDLE, ENEMY_CHASE, ENEMY_ATTACK } EnemyState;
typedef enum { ENEMY_CHORT = 0, ENEMY_MASKED_ORC = 1, ENEMY_NECRO = 2 } EnemyKind;
typedef enum { CHEST_BOSS_KEY = 0, CHEST_LIFE = 1, CHEST_BOW = 2 } ChestReward;

typedef enum {
    PROP_BANNER_RED = 0,
    PROP_BANNER_BLUE,
    PROP_BANNER_YELLOW,
    PROP_WALL_HOLE,
    PROP_FOUNTAIN_BLUE,
    PROP_FOUNTAIN_RED,
    PROP_SKULL,
    PROP_CRATE,
    PROP_COLUMN
} PropType;

/* Event bits raised by the world, consumed by audio and screen shake. */
enum {
    EV_SWING = 1u << 0,
    EV_HIT = 1u << 1,
    EV_KILL = 1u << 2,
    EV_HURT = 1u << 3,
    EV_KEY = 1u << 4,
    EV_WIN = 1u << 5,
    EV_DEAD = 1u << 6,
    EV_LOCKED = 1u << 7,
    EV_CHEST = 1u << 8,
    EV_HEAL = 1u << 9,
    EV_BOW = 1u << 10,
    EV_ARROW_WALL = 1u << 11,
    EV_BOSS_ENTER = 1u << 12,
    EV_DOOR_OPEN = 1u << 13
};

typedef struct {
    float move_x, move_y; /* -1..1 */
    bool attack;
    bool shoot;
    Vec2 aim; /* desired projectile direction; zero falls back to player.face */
} Input;

typedef struct {
    Vec2 pos;   /* centre of the 10x10 body box, world pixels */
    Vec2 face;  /* unit vector, last move direction */
    Vec2 knock; /* knockback velocity, px/s */
    int hp, max_hp;
    float iframes;
    float hurt_timer;
    float attack_timer;
    float attack_cd;
    float shoot_cd;
    bool moving;
    bool has_boss_key;
    bool has_key; /* Main Exit Key dropped by Boss on Floor 2 */
    bool has_bow;
    bool use_bow; /* last weapon fired, for held weapon display */
    int kills;
} Player;

typedef struct {
    Vec2 pos;
    Vec2 knock;
    Vec2 charge_dir;
    int hp, max_hp;
    EnemyState state;
    uint8_t kind;
    float hurt;
    float attack_cd;
    float special_cd;
    float charge_timer;
    bool alive;
    bool is_boss;
} Enemy;

typedef struct {
    Vec2 pos, vel;
    float life;
    float dist_left;
    float fall_timer;
    bool falling;
    bool active;
    bool from_enemy;
} Projectile;

typedef struct {
    Vec2 pos;
    ChestReward reward;
    bool opened;
    float open_anim; /* 0 = closed, 1 = opened */
} Chest;

typedef struct {
    Vec2 pos;
    uint8_t type;
} Prop;

typedef struct {
    Vec2 pos, vel;
    float life, max_life;
    uint8_t r, g, b;
} Particle;

typedef struct {
    uint8_t tiles[MAP_H][MAP_W];
    int floor; /* 1 = dungeon, 2 = boss lair */
    Vec2 start;
    Vec2 key_pos;
    bool key_spawned;
    bool key_taken;
    Vec2 exit_pos;
    Vec2 torches[MAX_TORCHES]; /* centres of wall tiles holding a torch */
    int torch_count;
    Chest chests[MAX_CHESTS];
    int chest_count;
    Prop props[MAX_PROPS];
    int prop_count;
    int room_count;
    uint32_t seed;
} Level;

typedef struct {
    Level level;
    Player player;
    Enemy enemies[MAX_ENEMIES];
    int enemy_count;
    Projectile projectiles[MAX_PROJECTILES];
    Particle particles[MAX_PARTICLES];
    float time;
    float hint_timer;
    char toast[64];
    float toast_timer;
    uint32_t events;
    bool player_dead;
    bool won;
} World;

#endif
