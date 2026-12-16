#include "world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define MIN_LEAF 11
#define MAX_DEPTH 4
#define MAX_LEAVES 64

#define PLAYER_HALF 5.0f
#define ENEMY_HALF 5.0f
#define BOSS_HALF 9.0f
#define PLAYER_SPEED 100.0f
#define ENEMY_SPEED 78.0f
#define AGGRO_RANGE 104.0f
#define ARROW_SPEED 250.0f
#define BOSS_ORB_SPEED 130.0f
#define PI2_F 6.2831853f

/* ********************************* seed and RNG ************************************** */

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

static void set_toast(World *w, const char *msg, float duration)
{
    snprintf(w->toast, sizeof(w->toast), "%s", msg);
    w->toast_timer = duration;
}

/* ********************************* tiles & collision ********************************** */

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

/* ----------------------------- BSP generation --------------------------------------- */

typedef struct {
    int x, y, w, h;
    int left, right;
    int rx, ry, rw, rh;
} Leaf;

static Leaf leaves[MAX_LEAVES];
static int leaf_count;
static int rooms[MAX_LEAVES];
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

    bool horizontal;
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

static void carve_room(Level *lv, const Leaf *l)
{
    for (int y = l->ry; y < l->ry + l->rh; y++) {
        for (int x = l->rx; x < l->rx + l->rw; x++) {
            lv->tiles[y][x] = TILE_FLOOR;
        }
    }
}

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

static void room_center(int id, int *cx, int *cy)
{
    while (leaves[id].left >= 0) {
        id = (rng_range(0, 1) == 1) ? leaves[id].left : leaves[id].right;
    }
    *cx = leaves[id].rx + leaves[id].rw / 2;
    *cy = leaves[id].ry + leaves[id].rh / 2;
}

static void connect_leaf(Level *lv, int id)
{
    if (leaves[id].left < 0) {
        return;
    }
    connect_leaf(lv, leaves[id].left);
    connect_leaf(lv, leaves[id].right);

    int ax, ay, bx, by;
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

static Vec2 tile_center(int tx, int ty)
{
    return (Vec2){(float)(tx * TILE_SIZE + TILE_SIZE / 2), (float)(ty * TILE_SIZE + TILE_SIZE / 2)};
}

static Vec2 random_tile_in_room(int leaf_id)
{
    const Leaf *l = &leaves[leaf_id];
    return tile_center(l->rx + rng_range(0, l->rw - 1), l->ry + rng_range(0, l->rh - 1));
}

static void add_torch(Level *lv, int tx, int ty)
{
    if (lv->torch_count >= MAX_TORCHES) {
        return;
    }
    if (tile_solid(lv, tx, ty) && !tile_solid(lv, tx, ty + 1)) {
        lv->torches[lv->torch_count++] = tile_center(tx, ty);
    }
}

static void add_prop(Level *lv, int tx, int ty, PropType type)
{
    if (lv->prop_count >= MAX_PROPS) {
        return;
    }
    lv->props[lv->prop_count++] = (Prop){tile_center(tx, ty), (uint8_t)type};
}

static bool near_any_chest(const Level *lv, Vec2 p)
{
    for (int i = 0; i < lv->chest_count; i++) {
        float dx = lv->chests[i].pos.x - p.x;
        float dy = lv->chests[i].pos.y - p.y;
        if (dx * dx + dy * dy < 20.0f * 20.0f) {
            return true;
        }
    }
    return false;
}

static Vec2 pick_chest_spot(const Level *lv, int leaf_id)
{
    const Leaf *l = &leaves[leaf_id];
    for (int attempt = 0; attempt < 24; attempt++) {
        int tx = l->rx + rng_range(0, l->rw - 1);
        int ty = l->ry + rng_range(0, l->rh - 1);
        if (lv->tiles[ty][tx] != TILE_FLOOR) {
            continue;
        }
        Vec2 p = tile_center(tx, ty);
        float ex = p.x - lv->exit_pos.x;
        float ey = p.y - lv->exit_pos.y;
        if (ex * ex + ey * ey < 24.0f * 24.0f) {
            continue;
        }
        if (!near_any_chest(lv, p)) {
            return p;
        }
    }
    return tile_center(l->rx, l->ry);
}

static void place_floor1_props(Level *lv)
{
    for (int i = 0; i < room_n; i++) {
        const Leaf *r = &leaves[rooms[i]];
        int wall_y = r->ry - 1;
        /* Wall decals on north wall where tile below is floor */
        if (r->rw >= 6 && tile_solid(lv, r->rx + 2, wall_y) && !tile_solid(lv, r->rx + 2, wall_y + 1)) {
            PropType dec = (i % 3 == 0) ? PROP_FOUNTAIN_BLUE : ((i % 2 == 0) ? PROP_BANNER_BLUE : PROP_BANNER_YELLOW);
            add_prop(lv, r->rx + 2, wall_y, dec);
        }
        if (r->rw >= 8 && tile_solid(lv, r->rx + r->rw - 3, wall_y) && !tile_solid(lv, r->rx + r->rw - 3, wall_y + 1)) {
            add_prop(lv, r->rx + r->rw - 3, wall_y, (rng_range(0, 1) == 0) ? PROP_WALL_HOLE : PROP_BANNER_RED);
        }
        /* Corner floor props (visual clutter near edges, non-blocking) */
        if (i > 0 && rng_range(0, 1) == 1) {
            int sx = r->rx;
            int sy = r->ry + r->rh - 1;
            if (lv->tiles[sy][sx] == TILE_FLOOR) {
                add_prop(lv, sx, sy, (rng_range(0, 1) == 0) ? PROP_SKULL : PROP_CRATE);
            }
        }
    }
}

static bool try_generate(World *w, uint32_t seed)
{
    memset(w, 0, sizeof(*w));
    rng_seed(seed);
    Level *lv = &w->level;
    lv->seed = seed;
    lv->floor = 1;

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

    const Leaf *er = &leaves[rooms[exit_i]];
    int ex = er->rx + er->rw / 2;
    int ey = er->ry + er->rh / 2;
    lv->tiles[ey][ex] = TILE_EXIT;
    lv->exit_pos = tile_center(ex, ey);
    lv->start = tile_center(sx, sy);

    if (!fully_connected(lv, sx, sy)) {
        return false;
    }

    /* Place 3 chests across non-start rooms: Boss Key, Extra Life, Long-Range Bow */
    int room_pool[MAX_LEAVES];
    int pool_n = 0;
    for (int i = 1; i < room_n; i++) {
        room_pool[pool_n++] = rooms[i];
    }
    for (int i = pool_n - 1; i > 0; i--) {
        int j = rng_range(0, i);
        int tmp = room_pool[i];
        room_pool[i] = room_pool[j];
        room_pool[j] = tmp;
    }
    static const ChestReward rewards[3] = {CHEST_BOSS_KEY, CHEST_BOW, CHEST_LIFE};
    for (int c = 0; c < 3; c++) {
        int leaf_id = room_pool[c % pool_n];
        lv->chests[lv->chest_count++] = (Chest){pick_chest_spot(lv, leaf_id), rewards[c], false, 0.0f};
    }

    for (int i = 0; i < room_n; i++) {
        const Leaf *r = &leaves[rooms[i]];
        add_torch(lv, r->rx + 1, r->ry - 1);
        add_torch(lv, r->rx + r->rw - 2, r->ry - 1);
        if (r->rw >= 9) {
            add_torch(lv, r->rx + r->rw / 2, r->ry - 1);
        }
    }
    place_floor1_props(lv);

    for (int i = 1; i < room_n && w->enemy_count < 12; i++) {
        int n = (i == exit_i) ? 2 : (rng_range(0, 2) == 0 ? 2 : 1);
        for (int k = 0; k < n && w->enemy_count < 12; k++) {
            Enemy *e = &w->enemies[w->enemy_count++];
            e->pos = random_tile_in_room(rooms[i]);
            e->hp = ENEMY_MAX_HP;
            e->max_hp = ENEMY_MAX_HP;
            e->kind = (uint8_t)rng_range(0, 2);
            e->alive = true;
        }
    }

    w->player.pos = lv->start;
    w->player.face = (Vec2){0.0f, 1.0f};
    w->player.hp = PLAYER_MAX_HP;
    w->player.max_hp = PLAYER_MAX_HP;
    set_toast(w, "FLOOR 1: OPEN CHESTS FOR THE BOSS KEY & BOW", 4.0f);
    return true;
}

void world_generate(World *w, uint32_t seed)
{
    for (uint32_t attempt = 0; attempt < 64u; attempt++) {
        if (try_generate(w, seed + attempt)) {
            return;
        }
    }
}

/* ----------------------------- Floor 2: Boss Arena ---------------------------------- */

void world_enter_boss_floor(World *w)
{
    Player saved_p = w->player;
    float saved_time = w->time;
    uint32_t saved_seed = w->level.seed;

    memset(w, 0, sizeof(*w));
    rng_seed(saved_seed + 999u);

    Level *lv = &w->level;
    lv->seed = saved_seed;
    lv->floor = 2;
    lv->room_count = 1;

    /* Symmetric grand arena: x = 18..41 (24 tiles), y = 8..25 (18 tiles) */
    const int ax0 = 18, ax1 = 41;
    const int ay0 = 8, ay1 = 25;
    for (int y = ay0; y <= ay1; y++) {
        for (int x = ax0; x <= ax1; x++) {
            lv->tiles[y][x] = TILE_FLOOR;
        }
    }

    /* Four tactical stone pillars for cover */
    static const int px[4] = {24, 35, 24, 35};
    static const int py[4] = {13, 13, 20, 20};
    for (int i = 0; i < 4; i++) {
        lv->tiles[py[i]][px[i]] = TILE_WALL;
        add_prop(lv, px[i], py[i], PROP_COLUMN);
    }

    /* Main Exit Door at north center (initially locked until Boss drops the Exit Key) */
    int ex = 30;
    int ey = ay0;
    lv->tiles[ey][ex] = TILE_EXIT;
    lv->exit_pos = tile_center(ex, ey);
    lv->start = tile_center(30, ay1 - 2);

    /* Torches, crimson fountains & red banners along north wall */
    for (int x = ax0 + 2; x <= ax1 - 2; x += 4) {
        add_torch(lv, x, ay0 - 1);
    }
    add_prop(lv, 22, ay0 - 1, PROP_BANNER_RED);
    add_prop(lv, 26, ay0 - 1, PROP_FOUNTAIN_RED);
    add_prop(lv, 33, ay0 - 1, PROP_FOUNTAIN_RED);
    add_prop(lv, 37, ay0 - 1, PROP_BANNER_RED);
    add_prop(lv, ax0 + 1, ay0 + 1, PROP_SKULL);
    add_prop(lv, ax1 - 1, ay0 + 1, PROP_SKULL);
    add_prop(lv, ax0 + 1, ay1 - 1, PROP_CRATE);
    add_prop(lv, ax1 - 1, ay1 - 1, PROP_CRATE);

    /* Spawn Big Demon Boss guarding the exit key */
    Enemy *boss = &w->enemies[w->enemy_count++];
    boss->pos = tile_center(30, ay0 + 5);
    boss->hp = BOSS_MAX_HP;
    boss->max_hp = BOSS_MAX_HP;
    boss->alive = true;
    boss->is_boss = true;
    boss->special_cd = 2.6f;

    /* Restore player stats & gear carried up from Floor 1 */
    w->player = saved_p;
    w->player.pos = lv->start;
    w->player.face = (Vec2){0.0f, -1.0f};
    w->player.knock = (Vec2){0.0f, 0.0f};
    w->player.has_key = false;
    w->player.iframes = 0.8f;
    w->time = saved_time;
    w->events = EV_DOOR_OPEN | EV_BOSS_ENTER;
    set_toast(w, "FLOOR 2: DEFEAT MALAKOR FOR THE EXIT KEY!", 4.0f);
}

/* ----------------------------- particles -------------------------------------------- */

static void spawn_burst(World *w, Vec2 pos, int n, int r, int g, int b)
{
    for (int i = 0; i < MAX_PARTICLES && n > 0; i++) {
        Particle *q = &w->particles[i];
        if (q->life > 0.0f) {
            continue;
        }
        float a = rng_float() * PI2_F;
        float s = 30.0f + rng_float() * 75.0f;
        q->pos = pos;
        q->vel = (Vec2){cosf(a) * s, sinf(a) * s};
        q->life = 0.25f + rng_float() * 0.35f;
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

/* ----------------------------- combat & projectiles --------------------------------- */

static void damage_enemy(World *w, Enemy *e, int dmg, Vec2 dir, float knock_spd)
{
    e->hp -= dmg;
    e->hurt = 0.16f;
    float mult = e->is_boss ? 0.45f : 1.0f;
    e->knock.x = dir.x * knock_spd * mult;
    e->knock.y = dir.y * knock_spd * mult;
    spawn_burst(w, e->pos, 8, 255, 200, 90);

    if (e->hp <= 0) {
        e->alive = false;
        w->player.kills++;
        spawn_burst(w, e->pos, e->is_boss ? 36 : 18, 255, e->is_boss ? 90 : 225, e->is_boss ? 70 : 235);
        w->events |= EV_KILL;
        if (e->is_boss) {
            w->level.key_pos = e->pos;
            w->level.key_spawned = true;
            w->level.key_taken = false;
            set_toast(w, "ABYSSAL FIEND SLAIN! GRAB THE EXIT KEY!", 4.5f);
        }
    } else {
        w->events |= EV_HIT;
    }
}

static void spawn_projectile(World *w, Vec2 pos, Vec2 dir, float speed, float max_dist, bool from_enemy)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pr = &w->projectiles[i];
        if (pr->active) {
            continue;
        }
        pr->pos = pos;
        pr->vel = (Vec2){dir.x * speed, dir.y * speed};
        pr->life = 2.0f;
        pr->dist_left = max_dist;
        pr->fall_timer = 0.0f;
        pr->falling = false;
        pr->active = true;
        pr->from_enemy = from_enemy;
        return;
    }
}

static void player_swing(World *w, Vec2 aim)
{
    Player *p = &w->player;
    float alen = sqrtf(aim.x * aim.x + aim.y * aim.y);
    if (alen > 0.05f) {
        p->face = (Vec2){aim.x / alen, aim.y / alen};
    }
    p->attack_timer = ATTACK_TIME;
    p->attack_cd = 0.32f;
    p->use_bow = false;
    w->events |= EV_SWING;

    Vec2 c = {p->pos.x + p->face.x * 13.0f, p->pos.y + p->face.y * 13.0f};
    for (int i = 0; i < w->enemy_count; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->alive) {
            continue;
        }
        float hit_r = e->is_boss ? 22.0f : 17.0f;
        float dx = e->pos.x - c.x;
        float dy = e->pos.y - c.y;
        if (dx * dx + dy * dy <= hit_r * hit_r) {
            damage_enemy(w, e, 1, p->face, 170.0f);
        }
    }
}

static void player_shoot(World *w, Vec2 aim)
{
    Player *p = &w->player;
    Vec2 dir = p->face;
    float alen = sqrtf(aim.x * aim.x + aim.y * aim.y);
    if (alen > 0.05f) {
        dir = (Vec2){aim.x / alen, aim.y / alen};
        p->face = dir;
    }
    p->shoot_cd = 0.36f;
    p->use_bow = true;
    w->events |= EV_BOW;
    Vec2 start = {p->pos.x + dir.x * 8.0f, p->pos.y + dir.y * 8.0f};
    spawn_projectile(w, start, dir, ARROW_SPEED, 115.0f, false);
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

    if (p->iframes > 0.0f) p->iframes -= dt;
    if (p->hurt_timer > 0.0f) p->hurt_timer -= dt;
    if (p->attack_timer > 0.0f) p->attack_timer -= dt;
    if (p->attack_cd > 0.0f) p->attack_cd -= dt;
    if (p->shoot_cd > 0.0f) p->shoot_cd -= dt;

    if (in->attack && p->attack_cd <= 0.0f) {
        player_swing(w, in->aim);
    }
    if (in->shoot && p->has_bow && p->shoot_cd <= 0.0f) {
        player_shoot(w, in->aim);
    }
}

static void update_projectiles(World *w, float dt)
{
    Player *p = &w->player;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pr = &w->projectiles[i];
        if (!pr->active) {
            continue;
        }
        if (pr->falling) {
            pr->fall_timer -= dt;
            if (pr->fall_timer > 0.18f) {
                pr->pos.x += pr->vel.x * dt;
                pr->pos.y += pr->vel.y * dt;
                pr->vel.y += 140.0f * dt;
            }
            if (pr->fall_timer <= 0.0f) {
                pr->active = false;
            }
            continue;
        }
        pr->life -= dt;
        if (pr->life <= 0.0f) {
            pr->active = false;
            continue;
        }
        float dx_step = pr->vel.x * dt;
        float dy_step = pr->vel.y * dt;
        pr->pos.x += dx_step;
        pr->pos.y += dy_step;
        pr->dist_left -= sqrtf(dx_step * dx_step + dy_step * dy_step);

        if (world_solid_px(&w->level, pr->pos.x, pr->pos.y)) {
            pr->active = false;
            spawn_burst(w, pr->pos, 6, pr->from_enemy ? 255 : 220, pr->from_enemy ? 70 : 210,
                        pr->from_enemy ? 60 : 180);
            if (!pr->from_enemy) {
                w->events |= EV_ARROW_WALL;
            }
            continue;
        }

        if (pr->dist_left <= 0.0f) {
            if (!pr->from_enemy) {
                pr->falling = true;
                pr->fall_timer = 0.38f;
                pr->vel = (Vec2){pr->vel.x * 0.12f, 24.0f};
                spawn_burst(w, pr->pos, 3, 180, 175, 165);
            } else {
                pr->active = false;
            }
            continue;
        }

        if (!pr->from_enemy) {
            float plen = sqrtf(pr->vel.x * pr->vel.x + pr->vel.y * pr->vel.y);
            Vec2 dir = plen > 0.1f ? (Vec2){pr->vel.x / plen, pr->vel.y / plen} : (Vec2){1.0f, 0.0f};
            for (int e_i = 0; e_i < w->enemy_count; e_i++) {
                Enemy *e = &w->enemies[e_i];
                if (!e->alive) {
                    continue;
                }
                float hit_r = e->is_boss ? 13.0f : 9.0f;
                float dx = e->pos.x - pr->pos.x;
                float dy = e->pos.y - pr->pos.y;
                if (dx * dx + dy * dy <= hit_r * hit_r) {
                    damage_enemy(w, e, 1, dir, 140.0f);
                    pr->active = false;
                    break;
                }
            }
        } else if (p->iframes <= 0.0f) {
            float dx = p->pos.x - pr->pos.x;
            float dy = p->pos.y - pr->pos.y;
            if (dx * dx + dy * dy <= 9.0f * 9.0f) {
                float plen = sqrtf(pr->vel.x * pr->vel.x + pr->vel.y * pr->vel.y);
                Vec2 dir = plen > 0.1f ? (Vec2){pr->vel.x / plen, pr->vel.y / plen} : (Vec2){0.0f, 1.0f};
                p->hp -= 1;
                p->iframes = 1.0f;
                p->hurt_timer = 0.25f;
                p->knock.x = dir.x * 160.0f;
                p->knock.y = dir.y * 160.0f;
                spawn_burst(w, p->pos, 10, 255, 80, 90);
                w->events |= EV_HURT;
                pr->active = false;
            }
        }
    }
}

/* ----------------------------- enemies & Boss AI ------------------------------------ */

static void boss_summon_minions(World *w, const Enemy *boss)
{
    int living_minions = 0;
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive && !w->enemies[i].is_boss) {
            living_minions++;
        }
    }
    if (living_minions >= 3) {
        return;
    }
    static const float ox[2] = {-36.0f, 36.0f};
    for (int s = 0; s < 2 && w->enemy_count < MAX_ENEMIES; s++) {
        Vec2 sp = {boss->pos.x + ox[s], boss->pos.y + 12.0f};
        if (box_blocked(&w->level, sp.x, sp.y, ENEMY_HALF)) {
            continue;
        }
        Enemy *m = &w->enemies[w->enemy_count++];
        memset(m, 0, sizeof(*m));
        m->pos = sp;
        m->hp = 2;
        m->max_hp = 2;
        m->kind = ENEMY_CHORT;
        m->alive = true;
        spawn_burst(w, sp, 12, 180, 60, 255);
    }
}

static void update_boss(World *w, Enemy *e, float dt)
{
    Player *p = &w->player;
    bool phase2 = e->hp <= e->max_hp / 2;

    float dx = p->pos.x - e->pos.x;
    float dy = p->pos.y - e->pos.y;
    float dist = sqrtf(dx * dx + dy * dy);
    float nd = dist > 0.5f ? dist : 1.0f;

    if (e->special_cd > 0.0f) e->special_cd -= dt;

    if (e->charge_timer > 0.0f) {
        e->charge_timer -= dt;
        float spd = phase2 ? 185.0f : 155.0f;
        move_box(&w->level, &e->pos, e->charge_dir.x * spd * dt, e->charge_dir.y * spd * dt, BOSS_HALF);
        e->state = ENEMY_CHASE;
        if (rng_range(0, 2) == 0) {
            spawn_burst(w, e->pos, 1, 255, 70, 50);
        }
    } else {
        e->state = (dist < 17.0f) ? ENEMY_ATTACK : ENEMY_CHASE;
        if (e->state == ENEMY_CHASE && e->hurt <= 0.0f) {
            float spd = phase2 ? 78.0f : 58.0f;
            move_box(&w->level, &e->pos, dx / nd * spd * dt, dy / nd * spd * dt, BOSS_HALF);
        }
        if (e->special_cd <= 0.0f && dist > 20.0f) {
            if (phase2 && rng_range(0, 1) == 0) {
                /* Phase 2: 3-orb fire volley + occasional skeleton summon */
                float base_ang = atan2f(dy, dx);
                for (int k = -1; k <= 1; k++) {
                    float a = base_ang + (float)k * 0.28f;
                    Vec2 d = {cosf(a), sinf(a)};
                    spawn_projectile(w, e->pos, d, BOSS_ORB_SPEED, 260.0f, true);
                }
                boss_summon_minions(w, e);
                e->special_cd = 2.4f;
            } else {
                /* Charge dash toward player */
                e->charge_dir = (Vec2){dx / nd, dy / nd};
                e->charge_timer = 0.48f;
                e->special_cd = phase2 ? 2.2f : 3.0f;
                spawn_burst(w, e->pos, 10, 255, 110, 60);
            }
        }
    }

    if (dist < 17.0f && e->attack_cd <= 0.0f && p->iframes <= 0.0f) {
        p->hp -= 1;
        p->iframes = 1.0f;
        p->hurt_timer = 0.25f;
        e->attack_cd = 0.85f;
        p->knock.x = dx / nd * 220.0f;
        p->knock.y = dy / nd * 220.0f;
        spawn_burst(w, p->pos, 12, 255, 80, 90);
        w->events |= EV_HURT;
    }
}

static void update_enemies(World *w, float dt)
{
    Player *p = &w->player;
    for (int i = 0; i < w->enemy_count; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->alive) {
            continue;
        }
        if (e->hurt > 0.0f) e->hurt -= dt;
        if (e->attack_cd > 0.0f) e->attack_cd -= dt;

        float half = e->is_boss ? BOSS_HALF : ENEMY_HALF;
        if (e->is_boss) {
            update_boss(w, e, dt);
        } else {
            float dx = p->pos.x - e->pos.x;
            float dy = p->pos.y - e->pos.y;
            float dist = sqrtf(dx * dx + dy * dy);

            if (dist < 13.0f) {
                e->state = ENEMY_ATTACK;
            } else if (dist < AGGRO_RANGE && (w->level.floor == 2 || line_clear(&w->level, e->pos, p->pos))) {
                e->state = ENEMY_CHASE;
            } else {
                e->state = ENEMY_IDLE;
            }

            if (e->state == ENEMY_CHASE && e->hurt <= 0.0f) {
                float step = ENEMY_SPEED * dt;
                move_box(&w->level, &e->pos, dx / dist * step, dy / dist * step, half);
            }

            if (e->state == ENEMY_ATTACK && e->hurt <= 0.0f && e->attack_cd <= 0.0f && p->iframes <= 0.0f) {
                p->hp -= 1;
                p->iframes = 1.0f;
                p->hurt_timer = 0.25f;
                e->attack_cd = 0.8f;
                float nd = dist > 0.5f ? dist : 1.0f;
                p->knock.x = dx / nd * 200.0f;
                p->knock.y = dy / nd * 200.0f;
                spawn_burst(w, p->pos, 10, 255, 80, 90);
                w->events |= EV_HURT;
            }
        }

        move_box(&w->level, &e->pos, e->knock.x * dt, e->knock.y * dt, half);
        float decay = 1.0f - 9.0f * dt;
        if (decay < 0.0f) decay = 0.0f;
        e->knock.x *= decay;
        e->knock.y *= decay;

        for (int j = i + 1; j < w->enemy_count; j++) {
            Enemy *o = &w->enemies[j];
            if (!o->alive) {
                continue;
            }
            float ox = o->pos.x - e->pos.x;
            float oy = o->pos.y - e->pos.y;
            float od = sqrtf(ox * ox + oy * oy);
            float min_sep = (e->is_boss || o->is_boss) ? 14.0f : 9.0f;
            if (od < min_sep && od > 0.01f) {
                float push = (min_sep - od) * 0.5f;
                move_box(&w->level, &e->pos, -ox / od * push, -oy / od * push, half);
                move_box(&w->level, &o->pos, ox / od * push, oy / od * push, o->is_boss ? BOSS_HALF : ENEMY_HALF);
            }
        }
    }
}

/* ----------------------------- chests, keys & exit ---------------------------------- */

static void open_chest(World *w, Chest *c)
{
    Player *p = &w->player;
    c->opened = true;
    w->events |= EV_CHEST;

    switch (c->reward) {
    case CHEST_BOSS_KEY:
        p->has_boss_key = true;
        w->events |= EV_KEY;
        spawn_burst(w, c->pos, 18, 255, 95, 110);
        set_toast(w, "BOSS ROOM KEY FOUND! REACH THE STAIRS!", 3.5f);
        break;
    case CHEST_LIFE:
        if (p->max_hp < 6) {
            p->max_hp++;
        }
        p->hp += 2;
        if (p->hp > p->max_hp) {
            p->hp = p->max_hp;
        }
        w->events |= EV_HEAL;
        spawn_burst(w, c->pos, 18, 120, 255, 140);
        set_toast(w, "EXTRA LIFE! +1 MAX HEART & HEALED!", 3.5f);
        break;
    case CHEST_BOW:
        p->has_bow = true;
        p->use_bow = true;
        w->events |= EV_BOW;
        spawn_burst(w, c->pos, 18, 120, 225, 255);
        set_toast(w, "LONG-RANGE BOW! PRESS K OR RIGHT-CLICK!", 4.0f);
        break;
    }
}

static void update_pickups(World *w, float dt)
{
    Player *p = &w->player;
    Level *lv = &w->level;
    if (w->hint_timer > 0.0f) w->hint_timer -= dt;
    if (w->toast_timer > 0.0f) w->toast_timer -= dt;

    /* Chest opening on proximity */
    for (int i = 0; i < lv->chest_count; i++) {
        Chest *c = &lv->chests[i];
        if (c->opened) {
            if (c->open_anim < 1.0f) {
                c->open_anim += dt * 4.5f;
                if (c->open_anim > 1.0f) c->open_anim = 1.0f;
            }
            continue;
        }
        float dx = p->pos.x - c->pos.x;
        float dy = p->pos.y - c->pos.y;
        if (dx * dx + dy * dy < 13.0f * 13.0f) {
            open_chest(w, c);
        }
    }

    /* Main Exit Key pickup (dropped by Boss on Floor 2) */
    if (lv->key_spawned && !lv->key_taken) {
        float dx = p->pos.x - lv->key_pos.x;
        float dy = p->pos.y - lv->key_pos.y;
        if (dx * dx + dy * dy < 12.0f * 12.0f) {
            lv->key_taken = true;
            p->has_key = true;
            spawn_burst(w, lv->key_pos, 18, 255, 215, 90);
            w->events |= EV_KEY;
            set_toast(w, "MAIN EXIT KEY! ESCAPE THROUGH THE NORTH DOOR!", 3.5f);
        }
    }

    /* Stairs / Exit Door interaction */
    float ex = p->pos.x - lv->exit_pos.x;
    float ey = p->pos.y - lv->exit_pos.y;
    if (ex * ex + ey * ey < 11.0f * 11.0f) {
        if (lv->floor == 1) {
            if (p->has_boss_key) {
                world_enter_boss_floor(w);
                return;
            } else if (w->hint_timer <= 0.0f) {
                w->hint_timer = 2.5f;
                w->events |= EV_LOCKED;
            }
        } else {
            if (p->has_key) {
                w->won = true;
                w->events |= EV_WIN;
            } else if (w->hint_timer <= 0.0f) {
                w->hint_timer = 2.5f;
                w->events |= EV_LOCKED;
            }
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
    update_projectiles(w, dt);
    update_enemies(w, dt);
    update_particles(w, dt);
    update_pickups(w, dt);
    if (w->player.hp <= 0) {
        w->player_dead = true;
        w->events |= EV_DEAD;
    }
}
