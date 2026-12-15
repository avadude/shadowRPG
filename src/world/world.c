#include "world.h"

#include <math.h>
#include <string.h>

#define MIN_LEAF 11
#define MAX_DEPTH 4
#define MAX_LEAVES 64

#define PLAYER_HALF 5.0f
#define ENEMY_HALF 5.0f
#define PLAYER_SPEED 100.0f
#define ENEMY_SPEED 80.0f
#define AGGRO_RANGE 96.0f
#define PI2_F 6.2831853f

/* ********************************* seed and random no. generator ************************************** */

static uint32_t rng_state = 1u;

static void rng_seed(uint32_t seed)
{
    rng_state = seed * 2654435761u + 1013904223u;
    if (rng_state == 0u) {
        rng_state = 1u;
    }
}

static uint32_t rng_next(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static int rng_range(int lo, int hi) /* inclusive */
{
    return lo + (int)(rng_next() % (uint32_t)(hi - lo + 1));
}

static float rng_float(void) /* 0..1 */
{
    return (float)(rng_next() & 0xFFFFu) / 65535.0f;
}

static int min_i(int a, int b)
{
    return a < b ? a : b;
}

/* ********************************* ***5tile****************************************** */

static bool tile_solid(const Level *lv, int tx, int ty)
{
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) {
        return true;
    }
    return lv->tiles[ty][tx] == TILE_WALL;
}

bool world_solid_px(const Level *lv, float x, float y)
{
    if (x < 0.0f || y < 0.0f) {
        return true;
    }
    return tile_solid(lv, (int)(x / TILE_SIZE), (int)(y / TILE_SIZE));
}

static bool box_blocked(const Level *lv, float cx, float cy, float half)
{
    return world_solid_px(lv, cx - half, cy - half) || world_solid_px(lv, cx + half, cy - half) ||
           world_solid_px(lv, cx - half, cy + half) || world_solid_px(lv, cx + half, cy + half);
}

/* Axis-separated movement gives wall sliding for free. */
static void move_box(const Level *lv, Vec2 *p, float dx, float dy, float half)
{
    if (!box_blocked(lv, p->x + dx, p->y, half)) {
        p->x += dx;
    }
    if (!box_blocked(lv, p->x, p->y + dy, half)) {
        p->y += dy;
    }
}

static bool line_clear(const Level *lv, Vec2 a, Vec2 b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist / 4.0f) + 1;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        if (world_solid_px(lv, a.x + dx * t, a.y + dy * t)) {
            return false;
        }
    }
    return true;
}

/* -----------------------------BSP generation ********************************************* */

typedef struct {
    int x, y, w, h;     /*parameters: TR corner x, y , width , height */
    int left, right;    /* child leaf ids, -1 for a leaf - means no child*/
    int rx, ry, rw, rh; /* room parametersinside the leaf gen randomly by constraints */
} Leaf;

static Leaf leaves[MAX_LEAVES];
static int leaf_count;
static int rooms[MAX_LEAVES]; /* leaf ids that hold a room - used later*/
static int room_n;

static void make_room(int id)
{
    Leaf *l = &leaves[id];
    l->rw = rng_range(5, min_i(l->w - 2, 14));
    l->rh = rng_range(4, min_i(l->h - 2, 9));
    l->rx = l->x + rng_range(1, l->w - l->rw - 1);
    l->ry = l->y + rng_range(1, l->h - l->rh - 1);
}

static int build_leaf(int x, int y, int w, int h, int depth)
{
    int id = leaf_count++;
    leaves[id] = (Leaf){x, y, w, h, -1, -1, 0, 0, 0, 0};

    bool can_h = h >= MIN_LEAF * 2;
    bool can_v = w >= MIN_LEAF * 2;
    if (depth >= MAX_DEPTH || (!can_h && !can_v)) {
        make_room(id);
        return id;
    }

    bool horizontal; /* true: cut into a top-bottom parts and false: right-left parts */
    if (can_h && can_v) {
        horizontal = (h > w) ? true : (w > h) ? false : (rng_range(0, 1) == 1);
    } else {
        horizontal = can_h;
    }

    int a;
    int b;
    if (horizontal) {
        int cut = rng_range(MIN_LEAF, h - MIN_LEAF);
        a = build_leaf(x, y, w, cut, depth + 1);
        b = build_leaf(x, y + cut, w, h - cut, depth + 1);
    } else {
        int cut = rng_range(MIN_LEAF, w - MIN_LEAF);
        a = build_leaf(x, y, cut, h, depth + 1);
        b = build_leaf(x + cut, y, w - cut, h, depth + 1);
    }
    leaves[id].left = a;
    leaves[id].right = b;
    return id;
}
/*make tiles to floor in rooms*/
static void carve_room(Level *lv, const Leaf *l)
{
    for (int y = l->ry; y < l->ry + l->rh; y++) {
        for (int x = l->rx; x < l->rx + l->rw; x++) {
            lv->tiles[y][x] = TILE_FLOOR;
        }
    }
}
/*make tiles to floor in corridors*/
static void carve_h(Level *lv, int x1, int x2, int y) 
{
    int a = min_i(x1, x2);
    int b = (x1 > x2) ? x1 : x2;
    for (int x = a; x <= b; x++) {
        lv->tiles[y][x] = TILE_FLOOR;
    }
}

static void carve_v(Level *lv, int y1, int y2, int x)
{
    int a = min_i(y1, y2);
    int b = (y1 > y2) ? y1 : y2;
    for (int y = a; y <= b; y++) {
        lv->tiles[y][x] = TILE_FLOOR;
    }
}
/*For spawning player/hero*/
static void room_center(int id, int *cx, int *cy)
{
    while (leaves[id].left >= 0) {
        id = (rng_range(0, 1) == 1) ? leaves[id].left : leaves[id].right;
    }
    *cx = leaves[id].rx + leaves[id].rw / 2;
    *cy = leaves[id].ry + leaves[id].rh / 2;
}

/* jjoin the two half of every split with a corridor. */
static void connect_leaf(Level *lv, int id)
{
    if (leaves[id].left < 0) {
        return;
    }
    connect_leaf(lv, leaves[id].left);
    connect_leaf(lv, leaves[id].right);

    int ax;
    int ay;
    int bx;
    int by;
    room_center(leaves[id].left, &ax, &ay);
    room_center(leaves[id].right, &bx, &by);
    if (rng_range(0, 1) == 1) {
        carve_h(lv, ax, bx, ay);
        carve_v(lv, ay, by, bx);
    } else {
        carve_v(lv, ay, by, ax);
        carve_h(lv, ax, bx, by);
    }
}

/* every walkable tile must be reached. */
static bool fully_connected(const Level *lv, int sx, int sy)
{
    static uint8_t seen[MAP_H][MAP_W];
    static int qx[MAP_W * MAP_H];
    static int qy[MAP_W * MAP_H];
    memset(seen, 0, sizeof(seen));

    int total = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (lv->tiles[y][x] != TILE_WALL) {
                total++;
            }
        }
    }

    int head = 0;
    int tail = 0;
    int reached = 0;
    qx[tail] = sx;
    qy[tail] = sy;
    tail++;
    seen[sy][sx] = 1;
    while (head < tail) {
        int x = qx[head];
        int y = qy[head];
        head++;
        reached++;
        static const int dx[4] = {1, -1, 0, 0};
        static const int dy[4] = {0, 0, 1, -1};
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (tile_solid(lv, nx, ny) || seen[ny][nx]) {
                continue;
            }
            seen[ny][nx] = 1;
            qx[tail] = nx;
            qy[tail] = ny;
            tail++;
        }
    }
    return reached == total;
}
/*for placing objects in the world like torches, keys*/
static Vec2 tile_center(int tx, int ty)
{
    return (Vec2){(float)(tx * TILE_SIZE + TILE_SIZE / 2), (float)(ty * TILE_SIZE + TILE_SIZE / 2)};
}
/*spawning enemies*/
static Vec2 random_tile_in_room(int leaf_id)
{
    const Leaf *l = &leaves[leaf_id];
    return tile_center(l->rx + rng_range(0, l->rw - 1), l->ry + rng_range(0, l->rh - 1));
}
/*light in the room*/
static void add_torch(Level *lv, int tx, int ty)
{
    if (lv->torch_count >= MAX_TORCHES) {
        return;
    }
    /* Only on a wall tile whose south neighbour is floorso the torch is visibl. */
    if (tile_solid(lv, tx, ty) && !tile_solid(lv, tx, ty + 1)) {
        lv->torches[lv->torch_count++] = tile_center(tx, ty);
    }
}
/*combines everything calls function*/
static bool try_generate(World *w, uint32_t seed)
{
    memset(w, 0, sizeof(*w));
    rng_seed(seed);
    Level *lv = &w->level;
    lv->seed = seed;

    leaf_count = 0;
    build_leaf(1, 1, MAP_W - 2, MAP_H - 2, 0);

    room_n = 0;
    for (int i = 0; i < leaf_count; i++) {
        if (leaves[i].left < 0) {
            carve_room(lv, &leaves[i]);
            rooms[room_n++] = i;
        }
    }
    connect_leaf(lv, 0);
    if (room_n < 4) {
        return false;
    }
    lv->room_count = room_n;

    /* start first room, exit in second, key third... */
    const Leaf *sr = &leaves[rooms[0]];
    int sx = sr->rx + sr->rw / 2;
    int sy = sr->ry + sr->rh / 2;

    int exit_i = 1;
    int best = -1;
    for (int i = 1; i < room_n; i++) {
        const Leaf *r = &leaves[rooms[i]];
        int dx = (r->rx + r->rw / 2) - sx;
        int dy = (r->ry + r->rh / 2) - sy;
        int d2 = dx * dx + dy * dy;
        if (d2 > best) {
            best = d2;
            exit_i = i;
        }
    }
    int key_i = exit_i;
    while (key_i == exit_i || key_i == 0) {
        key_i = rng_range(1, room_n - 1);
    }

    const Leaf *er = &leaves[rooms[exit_i]];
    int ex = er->rx + er->rw / 2;
    int ey = er->ry + er->rh / 2;
    lv->tiles[ey][ex] = TILE_EXIT;
    lv->exit_pos = tile_center(ex, ey);
    lv->start = tile_center(sx, sy);
    lv->key_pos = random_tile_in_room(rooms[key_i]);

    if (!fully_connected(lv, sx, sy)) {
        return false; /* caller retries with the next seed */
    }

    for (int i = 0; i < room_n; i++) {
        const Leaf *r = &leaves[rooms[i]];
        add_torch(lv, r->rx + 1, r->ry - 1);
        add_torch(lv, r->rx + r->rw - 2, r->ry - 1);
        if (r->rw >= 9) {
            add_torch(lv, r->rx + r->rw / 2, r->ry - 1);
        }
    }

    for (int i = 1; i < room_n && w->enemy_count < MAX_ENEMIES; i++) {
        int n = (i == exit_i) ? 2 : (rng_range(0, 2) == 0 ? 2 : 1);
        for (int k = 0; k < n && w->enemy_count < MAX_ENEMIES; k++) {
            Enemy *e = &w->enemies[w->enemy_count++];
            e->pos = random_tile_in_room(rooms[i]);
            e->hp = ENEMY_MAX_HP;
            e->alive = true;
        }
    }

    w->player.pos = lv->start;
    w->player.face = (Vec2){0.0f, 1.0f};
    w->player.hp = PLAYER_MAX_HP;
    w->player.max_hp = PLAYER_MAX_HP;
    return true;
}

void world_generate(World *w, uint32_t seed)
{
    /* Flood fill failed.. Try the next seed */
    for (uint32_t attempt = 0; attempt < 64u; attempt++) {
        if (try_generate(w, seed + attempt)) {
            return;
        }
    }
}

/* particles code ************************************************************************ */

static void spawn_burst(World *w, Vec2 pos, int n, int r, int g, int b)
{
    for (int i = 0; i < MAX_PARTICLES && n > 0; i++) {
        Particle *q = &w->particles[i];
        if (q->life > 0.0f) {
            continue;
        }
        float a = rng_float() * PI2_F;
        float s = 30.0f + rng_float() * 70.0f;
        q->pos = pos;
        q->vel = (Vec2){cosf(a) * s, sinf(a) * s};
        q->life = 0.25f + rng_float() * 0.3f;
        q->max_life = q->life;
        q->r = (uint8_t)r;
        q->g = (uint8_t)g;
        q->b = (uint8_t)b;
        n--;
    }
}

static void update_particles(World *w, float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *q = &w->particles[i];
        if (q->life <= 0.0f) {
            continue;
        }
        q->life -= dt;
        q->pos.x += q->vel.x * dt;
        q->pos.y += q->vel.y * dt;
        q->vel.x *= 1.0f - 4.0f * dt;
        q->vel.y *= 1.0f - 4.0f * dt;
    }
}

/* - player code ********************************************************************** */

static void player_swing(World *w)
{
    Player *p = &w->player;
    p->attack_timer = ATTACK_TIME;
    p->attack_cd = 0.32f;
    w->events |= EV_SWING;

    Vec2 c = {p->pos.x + p->face.x * 13.0f, p->pos.y + p->face.y * 13.0f};
    for (int i = 0; i < w->enemy_count; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->alive) {
            continue;
        }
        float dx = e->pos.x - c.x;
        float dy = e->pos.y - c.y;
        if (dx * dx + dy * dy > 17.0f * 17.0f) {
            continue;
        }
        e->hp -= 1;
        e->hurt = 0.18f;
        e->knock.x = p->face.x * 170.0f;
        e->knock.y = p->face.y * 170.0f;
        spawn_burst(w, e->pos, 8, 255, 200, 90);
        w->events |= EV_HIT;
        if (e->hp <= 0) {
            e->alive = false;
            p->kills++;
            spawn_burst(w, e->pos, 18, 200, 225, 235);
            w->events |= EV_KILL;
        }
    }
}

static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    float mx = in->move_x;
    float my = in->move_y;
    float len = sqrtf(mx * mx + my * my);
    p->moving = len > 0.1f;
    if (p->moving) {
        mx /= len;
        my /= len;
        p->face.x = mx;
        p->face.y = my;
        move_box(&w->level, &p->pos, mx * PLAYER_SPEED * dt, my * PLAYER_SPEED * dt, PLAYER_HALF);
    }

    move_box(&w->level, &p->pos, p->knock.x * dt, p->knock.y * dt, PLAYER_HALF);
    float decay = 1.0f - 9.0f * dt;
    if (decay < 0.0f) {
        decay = 0.0f;
    }
    p->knock.x *= decay;
    p->knock.y *= decay;

    if (p->iframes > 0.0f) {
        p->iframes -= dt;
    }
    if (p->attack_timer > 0.0f) {
        p->attack_timer -= dt;
    }
    if (p->attack_cd > 0.0f) {
        p->attack_cd -= dt;
    }
    if (in->attack && p->attack_cd <= 0.0f) {
        player_swing(w);
    }
}

/* - enemies code ****************************************************************** */

static void update_enemies(World *w, float dt)
{
    Player *p = &w->player;
    for (int i = 0; i < w->enemy_count; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->alive) {
            continue;
        }
        if (e->hurt > 0.0f) {
            e->hurt -= dt;
        }
        if (e->attack_cd > 0.0f) {
            e->attack_cd -= dt;
        }

        float dx = p->pos.x - e->pos.x;
        float dy = p->pos.y - e->pos.y;
        float dist = sqrtf(dx * dx + dy * dy);

        /* Idle / Chase / Attack state machine. Chase needs line of sight. */
        if (dist < 13.0f) {
            e->state = ENEMY_ATTACK;
        } else if (dist < AGGRO_RANGE && line_clear(&w->level, e->pos, p->pos)) {
            e->state = ENEMY_CHASE;
        } else {
            e->state = ENEMY_IDLE;
        }

        if (e->state == ENEMY_CHASE && e->hurt <= 0.0f) {
            float step = ENEMY_SPEED * dt;
            move_box(&w->level, &e->pos, dx / dist * step, dy / dist * step, ENEMY_HALF);
        }

        move_box(&w->level, &e->pos, e->knock.x * dt, e->knock.y * dt, ENEMY_HALF);
        float decay = 1.0f - 9.0f * dt;
        if (decay < 0.0f) {
            decay = 0.0f;
        }
        e->knock.x *= decay;
        e->knock.y *= decay;

        /* keeep enemies from stacking on top of each other. */
        for (int j = i + 1; j < w->enemy_count; j++) {
            Enemy *o = &w->enemies[j];
            if (!o->alive) {
                continue;
            }
            float ox = o->pos.x - e->pos.x;
            float oy = o->pos.y - e->pos.y;
            float od = sqrtf(ox * ox + oy * oy);
            if (od < 9.0f && od > 0.01f) {
                float push = (9.0f - od) * 0.5f;
                move_box(&w->level, &e->pos, -ox / od * push, -oy / od * push, ENEMY_HALF);
                move_box(&w->level, &o->pos, ox / od * push, oy / od * push, ENEMY_HALF);
            }
        }

        /* contact damage with enemy cooldown and player i-frames. */
        if (e->state == ENEMY_ATTACK && e->hurt <= 0.0f && e->attack_cd <= 0.0f && p->iframes <= 0.0f) {
            p->hp -= 1;
            p->iframes = 1.0f;
            e->attack_cd = 0.8f;
            float nd = dist > 0.5f ? dist : 1.0f;
            p->knock.x = dx / nd * 200.0f;
            p->knock.y = dy / nd * 200.0f;
            spawn_burst(w, p->pos, 10, 255, 80, 90);
            w->events |= EV_HURT;
        }
    }
}

/* - pickups & exit code ************************************************************* */

static void update_pickups(World *w, float dt)
{
    Player *p = &w->player;
    Level *lv = &w->level;
    if (w->hint_timer > 0.0f) {
        w->hint_timer -= dt;
    }
/*key pickup done or not*/
    if (!lv->key_taken) {
        float dx = p->pos.x - lv->key_pos.x;
        float dy = p->pos.y - lv->key_pos.y;
        if (dx * dx + dy * dy < 11.0f * 11.0f) {
            lv->key_taken = true;
            p->has_key = true;
            spawn_burst(w, lv->key_pos, 16, 255, 215, 90);
            w->events |= EV_KEY;
        }
    }
/*exit the game or not*/
    float ex = p->pos.x - lv->exit_pos.x;
    float ey = p->pos.y - lv->exit_pos.y;
    if (ex * ex + ey * ey < 10.0f * 10.0f) {
        if (p->has_key) {
            w->won = true;
            w->events |= EV_WIN;
        } else if (w->hint_timer <= 0.0f) {
            w->hint_timer = 2.5f;
            w->events |= EV_LOCKED;
        }
    }
}

void world_update(World *w, const Input *in, float dt)
{
    if (w->player_dead || w->won) {
        return;
    }
    w->time += dt;
    update_player(w, in, dt);
    update_enemies(w, dt);
    update_particles(w, dt);
    update_pickups(w, dt);
    if (w->player.hp <= 0) {
        w->player_dead = true;
        w->events |= EV_DEAD;
    }
}
