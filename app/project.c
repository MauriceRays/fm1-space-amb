/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* SPACE-AMB project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i) { return en_piece_name(i); }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI; }

static void recipe(int i, slot_t *s) { en_piece(i, s->par, &s->pool); }

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
}

static void keep(void)                           /* the piece playing, into its slot */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
}

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < NPIECES; i++)
        recipe(i, &proj.slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info(i)->def;
    take(&proj.slot[0]);
    proj.leds = 1;
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static int project_valid(void)                  /* an older format: the recipes again */
{
    int i;
    if (proj.magic != PROJ_MAGIC || !pool_ok(proj.pool) || !pars_ok(proj.par))
        return 0;
    if (proj.format != PROJ_FORMAT || proj.piece >= NPIECES)
        return 0;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(proj.slot[i].pool) || !pars_ok(proj.slot[i].par))
            return 0;
    return 1;
}

/* format 3 (0.9 before the layer pages): 23 settings a piece. Carried over: each piece's own, the
 * new ones from its recipe */
#define V3_NPARAMS (P_PADTONE + 1)
#define P_REVERB_OLD 10                          /* the old Reverb and Size knobs: 3 and 4 had them where they were */
#define P_SIZE_OLD 11
typedef struct {
    int16_t par[V3_NPARAMS];
    uint16_t pool;
} slot_v3_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V3_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v3_t slot[NPIECES];
    uint8_t rsv[16];
} project_v3_t;

/* an older project, formats 3 (23 settings a piece), 4 (28) and 5 (36): the layout is the same but for the count. Carried
 * over: each piece's own settings, the Reverb page's Level and Size from the old Reverb and Size knobs (3 and 4); what is
 * new, and what changed its meaning (the echo's mode, rate and intensity, the texture where Swing was, the bass's Attack
 * where Glide was), from the recipe */
#define V4_NPARAMS (P_GLITCH + 1)
static int changed_meaning(int p, int fmt)       /* fmt: the old project's format */
{
    if (p == P_BATTACK)                          /* Glide's place, in every older format */
        return 1;
    return fmt < 5 && (p == P_EMODE || p == P_ERATE || p == P_EINT || p == P_TEXTURE);
}

static void from_old(const uint8_t *b, int np, int fmt)
{
    slot_t r;
    int16_t op[P_NPARAMS];
    uint16_t pool;
    int i, p;
    const uint8_t *q = b + 8 + 2 * np;              /* after magic, format and the settings: pool, leds, piece */
    uint8_t leds, piece;
    memcpy(&pool, q, 2);
    leds = q[2];
    piece = q[3];
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = pool;
    proj.leds = leds;
    proj.piece = piece < NPIECES ? piece : 0;
    for (i = -1; i < NPIECES; i++) {                /* -1: the piece playing, then every slot */
        const uint8_t *sp = i < 0 ? b + 8 : b + 8 + 2 * np + 6 + i * (2 * np + 2);
        int16_t *out = i < 0 ? proj.par : proj.slot[i].par;
        recipe(i < 0 ? proj.piece : i, &r);
        memset(op, 0, sizeof op);
        memcpy(op, sp, (size_t)(2 * np));
        for (p = 0; p < P_NPARAMS; p++)
            out[p] = p < np && !changed_meaning(p, fmt) ? op[p] : r.par[p];
        if (fmt < 5 && np > P_SIZE_OLD) {
            out[P_RVLVL] = op[P_REVERB_OLD];
            out[P_RVSIZE] = op[P_SIZE_OLD];
        }
        if (i >= 0) {
            memcpy(&pool, sp + 2 * np, 2);
            proj.slot[i].pool = pool;
        }
    }
}

int project_load(void)
{
    static union {
        project_t now;
        uint8_t raw[sizeof(project_t)];
        project_v3_t v3;
    } buf;
    int n;
    memset(&buf, 0, sizeof buf);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u)
        from_old(buf.raw, V3_NPARAMS, 3);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 4u)
        from_old(buf.raw, V4_NPARAMS, 4);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 5u)
        from_old(buf.raw, P_NPARAMS, 5);
    else
        proj = buf.now;
    if (n >= 8 && project_valid())
        return 0;
    project_defaults();
    return -1;
}

int project_save(void)
{
    keep();
    return plat_store_save(OBJ_PROJ, &proj, sizeof proj);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    recipe(proj.piece, &s);
    take(&s);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
}
