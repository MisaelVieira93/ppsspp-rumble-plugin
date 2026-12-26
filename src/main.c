/*
 * rumble.prx - adds controller vibration to PSP games in PPSSPP.
 *
 * The PSP has no vibration motor, so a plugin cannot reach the host
 * controller by itself. PPSSPP's cheat engine has a PPSSPP-only code that
 * reads two motor strengths from emulated RAM:
 *
 *     _L 0xA1000000 0x<address of g_mailbox>
 *
 *     +0 u16 strong (left) motor, +2 u16 weak (right) motor,
 *     +4 u8 strong dropout, +6 u8 weak dropout (per-vblank decay /256).
 *
 * This plugin runs one thread that wakes every vblank, reads game values
 * described by rules in an ini file (an address, optionally through a
 * pointer chain), turns rule triggers into motor strengths and writes them
 * to g_mailbox. It also keeps the cheat line with the mailbox's address in
 * PPSSPP's cheat file for the game (ms0:/PSP/Cheats/<GAMEID>.ini).
 *
 * Files (ms0:/PSP/PLUGINS/rumble/):
 *     rules/<GAMEID>.ini   rules for one game, e.g. rules/ULUS10160.ini
 *     rules/default.ini    used when no file matches the game
 *     rumble.log           written when [main] log = 1, 2 or 3
 *
 * Copyright (c) 2026 MisaelVieira93. MIT License, see LICENSE.
 */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psputils.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("rumble", PSP_MODULE_USER, 1, 6);   /* 1.6.4: only major and minor fit here */
PSP_HEAP_SIZE_KB(128);

#define PLUGIN_DIR "ms0:/PSP/PLUGINS/rumble/"
#define MAX_RULES 160
#define MAX_CONDS 3
#define MAX_OFFSETS 8

/* ---- Mailbox read by PPSSPP's 0xA1 cheat ------------------------------ */

typedef struct {
    volatile unsigned short strong, weak;
    volatile unsigned char strongDropout, pad0, weakDropout, pad1;
} __attribute__((aligned(16))) Mailbox;

Mailbox g_mailbox = { 0, 0, 200, 0, 200, 0 };

/* ---- Configuration ----------------------------------------------------- */

enum { T_U8, T_S8, T_U16, T_S16, T_U32, T_S32, T_FLOAT };
enum { TR_DECREASE, TR_INCREASE, TR_CHANGE, TR_NONZERO, TR_ABOVE, TR_BELOW, TR_LEVEL };
enum { M_STRONG = 1, M_WEAK = 2, M_BOTH = 3 };

typedef struct {
    int has;
    unsigned address;
    int offsetCount;
    int offsets[MAX_OFFSETS];
    int type;
    unsigned mask;
    int hasAbsAbove;
    float absAbove;
    int hasAbsBelow;    /* abs_below: true when the value (or vector length) is below */
    float absBelow;
    int vector;
    int hasMinus;       /* minus_address / minus_offsets: with vector, use the */
    unsigned minusAddress; /* difference of the two vectors, i.e. the distance */
    int minusOffsetCount;  /* between two points (e.g. explosion and player) */
    int minusOffsets[MAX_OFFSETS];
    int valueCount;
    int valueNot;
    unsigned values[8];
} Cond;

typedef struct {
    char name[32];
    unsigned address;
    int offsetCount;
    int offsets[MAX_OFFSETS];
    int type, trigger, motors;
    float threshold, minDelta, maxDelta;
    float strength;   /* 0..1 */
    float scale;      /* > 0: strength = delta * scale (capped at 1) */
    float minStrength;  /* with scale: never weaker than this (0..1) */
    float maxStrength;  /* never stronger than this (0..1), -1 = [main]'s */
    int hasIgnoreBelow;
    float ignoreBelow;  /* edge triggers: ignore changes starting below this */
    int hasIgnoreAbove;
    int ifTrack;        /* 1: while the condition is off, keep following the
                         * value (no reset), so a change in the frame the
                         * condition turns on still counts */
    int delayFrames;    /* > 0: the pulse starts this many frames after the trigger */
    int delayLeft;      /* frames until a delayed pulse starts */
    int delayPulse;     /* frames left of a delayed pulse */
    float delayLevel;
    float ignoreAbove;  /* edge triggers: ignore changes starting above this */
    int frames;       /* how long an edge trigger rumbles */
    int enabled;
    int versionOk;    /* "version" key: 0 when it names another disc version */
    /* runtime state */
    int hasPrev;
    unsigned prevAddr;
    float prev;
    int timer;
    float active;     /* strength while timer runs */
    int settle;       /* frames left of watching without firing */
    int settled;      /* frames spent settling since the address appeared */
    int settleCfg;    /* this rule's settle_frames, or -1 for [main]'s */
    /* Optional conditions (if_*, if2_* and if3_*): the rule only runs while
     * all of them hold. Each holds while its value is nonzero (or, with if_mask,
     * while (value & if_mask) != 0). Same address syntax. */
    Cond cond[MAX_CONDS];
    Cond cancel;        /* with delay_frames: the delayed pulse is dropped if
                         * this value changes between the trigger and the
                         * pulse (cancel_address / cancel_offsets / cancel_type) */
    int cancelState;    /* value readable at the trigger */
    unsigned cancelRaw;
    /* if_value = 30, 31 (run only for these values) or !30, 31 (run for
     * every value but these); compared after if_mask, when one is set. */
    /* repeat_frames = N: only fire when the previous trigger of this rule was
     * at most N frames ago, so the first shot of a burst does not fire. */
    int repeatFrames;
    /* group = name: when two or more rules of a group fire on the same
     * frame (e.g. a weapons cheat filling every slot), none of them does. */
    char group[24];
    unsigned firedTick;
    float curLevel;
    /* ignore_new_below = X: no rumble when the new value is below X (e.g. a
     * weapon slot that empties). */
    int hasIgnoreNewBelow;
    float ignoreNewBelow;
    unsigned lastEvent;
    int hasEvent;
    /* if_abs_above = X: the condition holds while |value| > X (read as
     * if_type), e.g. a wheel turning in either direction. */
    /* if_vector = 2 or 3: with if_abs_above, use the length of 2 or 3
     * consecutive floats at the condition address (e.g. a speed vector). */
} Rule;

static Rule rules[MAX_RULES];
static int ruleCount;

/* [patch] blocks: small changes to the game's code (e.g. a hook that saves
 * the player's current vehicle to a fixed address, as some CWCheat codes do).
 * A block is applied only if every "check" matches, so a different game
 * version is left alone. */
#define MAX_PATCHES 8
#define MAX_PATCH_CHECKS 16
#define MAX_PATCH_WORDS 400
typedef struct {
    char name[32];
    int checkCount, writeCount;
    unsigned checkAddr[MAX_PATCH_CHECKS], checkVal[MAX_PATCH_CHECKS];
    unsigned writeAddr[MAX_PATCH_WORDS], writeVal[MAX_PATCH_WORDS];
    int state;   /* 0 pending, 1 applied, -1 refused */
    int versionOk;
} Patch;
static Patch patches[MAX_PATCHES];
static int patchCount;
static void ApplyPatches(void);
static int mainEnabled = 1, logLevel = 0, autoCheat = 1, testMode = 0;
/* [main] dump = N: each time N changes while the game runs, the game RAM is
 * saved to ram_N.bin, to find addresses with a PC tool. */
static int dumpRequest = 0;
static float master = 1.0f;
static float maxStrengthMain = 1.0f;   /* [main] max_strength: cap for every rule */
/* What 100% in a rules file means for the motors: everything the plugin
 * sends to the controller is scaled by this: 100% in a rules file is 50%
 * of the motor's full strength. */
#define PLUGIN_FULL_SCALE 0.5f
/* Up to 64 MB: with the PSP-2000/3000 model some games (GTA VCS EU among
 * them) put their heap, and the player, above 0x0A000000. */
static unsigned ramStart = 0x08800000, ramEnd = 0x0C000000;
static int dropoutStrong = 200, dropoutWeak = 200;
/* [main] fade_out = 0 (default): a motor stops right when its pulse ends.
 * PPSSPP's 0xA1 ignores a 0, so the plugin sends the lowest nonzero value
 * with full decay for a few frames, and the motor drops to 0 at once.
 * fade_out = 1: the old behaviour, the rumble fades by the dropout. */
static int fadeOut = 0;
/* After the value's address appears or changes (boot, a save loading, a new
 * ped), the game is still filling in the object: watch, don't fire. */
static int settleFrames = 300;

static char gameId[16];          /* e.g. ULUS10160 */
static char gameIdDashed[16];    /* e.g. ULUS-10160 */
static char discVersion[16];     /* DISC_VERSION from PARAM.SFO, e.g. 3.00 */

/* "version = 3.00" or "version = 1.05, 2.00": only those disc versions.
 * "version = !3.00": every version but those. An unknown version matches
 * only lists made of "!" entries. */
static int VersionMatches(const char *val)
{
    int anyPositive = 0, positiveHit = 0;
    while (*val) {
        while (*val == ' ' || *val == '\t' || *val == ',') ++val;
        if (!*val) break;
        int neg = *val == '!';
        if (neg) ++val;
        char item[16];
        int n = 0;
        while (*val && *val != ',' && *val != ' ' && *val != '\t' && n < 15) item[n++] = *val++;
        item[n] = 0;
        while (*val && *val != ',') ++val;
        if (!n) continue;
        int same = discVersion[0] && !strcmp(item, discVersion);
        if (neg) { if (same) return 0; }
        else { anyPositive = 1; if (same) positiveHit = 1; }
    }
    return anyPositive ? positiveHit : 1;
}
static char rulesPath[96];
static SceIoStat rulesStat;

/* ---- Small helpers ----------------------------------------------------- */

static unsigned tickFrame;   /* vblanks since the plugin started */

static void LogF(const char *fmt, ...)
{
    if (!logLevel) return;
    char line[256];
    int n = snprintf(line, sizeof(line) - 2, "[q%06u] ", tickFrame);
    va_list ap;
    va_start(ap, fmt);
    int m = vsnprintf(line + n, sizeof(line) - 2 - n, fmt, ap);
    va_end(ap);
    if (m < 0) return;
    n += m;
    if (n < 0) return;
    if (n > (int)sizeof(line) - 2) n = sizeof(line) - 2;
    line[n++] = '\n';
    SceUID f = sceIoOpen(PLUGIN_DIR "rumble.log", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
    if (f < 0) return;
    sceIoWrite(f, line, n);
    sceIoClose(f);
}

/* No heap: a plugin's newlib heap is empty, so files go in fixed buffers. */
#define FILE_CAP (96 * 1024)
static char fileBuf[FILE_CAP + 1];
static char outBuf[FILE_CAP + 512];

static char *ReadWholeFile(const char *path, int *sizeOut)
{
    char *buf = fileBuf;
    SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (f < 0) return NULL;
    int got = sceIoRead(f, buf, FILE_CAP);
    sceIoClose(f);
    if (got < 0) got = 0;
    buf[got] = 0;
    if (sizeOut) *sizeOut = got;
    return buf;
}

static int WriteWholeFile(const char *path, const char *data, int size)
{
    SceUID f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (f < 0) return -1;
    int w = sceIoWrite(f, data, size);
    sceIoClose(f);
    return w == size ? 0 : -1;
}

/* Formats v with 3 decimals without newlib's float printf (which needs the heap). */
static const char *Num(char *buf, float v)
{
    int neg = v < 0;
    if (neg) v = -v;
    if (v > 2000000000.0f) v = 2000000000.0f;
    unsigned whole = (unsigned)v;
    unsigned frac = (unsigned)((v - (float)whole) * 1000.0f + 0.5f);
    if (frac >= 1000) { frac -= 1000; ++whole; }
    snprintf(buf, 24, "%s%u.%03u", neg ? "-" : "", whole, frac);
    return buf;
}

static char *Trim(char *s)
{
    while (*s == ' ' || *s == '\t') ++s;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
    return s;
}

static int ParseInt(const char *s)
{
    return (int)strtol(s, NULL, 0);   /* accepts 0x.., decimal, -0x.. */
}

/* ---- Game ID ------------------------------------------------------------ */

/* Reads DISC_VERSION from the game's PARAM.SFO (PSF format). */
static void DetectDiscVersion(void)
{
    static unsigned char sfo[4096];
    discVersion[0] = 0;
    SceUID f = sceIoOpen("disc0:/PSP_GAME/PARAM.SFO", PSP_O_RDONLY, 0);
    if (f < 0) return;
    int n = sceIoRead(f, sfo, sizeof(sfo));
    sceIoClose(f);
    if (n < 20 || sfo[0] != 0 || sfo[1] != 'P' || sfo[2] != 'S' || sfo[3] != 'F') return;
    unsigned keys = sfo[8] | sfo[9] << 8 | sfo[10] << 16 | (unsigned)sfo[11] << 24;
    unsigned data = sfo[12] | sfo[13] << 8 | sfo[14] << 16 | (unsigned)sfo[15] << 24;
    unsigned count = sfo[16] | sfo[17] << 8 | sfo[18] << 16 | (unsigned)sfo[19] << 24;
    for (unsigned i = 0; i < count && 20 + i * 16 + 16 <= (unsigned)n; ++i) {
        const unsigned char *e = sfo + 20 + i * 16;
        unsigned ko = keys + (e[0] | e[1] << 8);
        unsigned len = e[4] | e[5] << 8;
        unsigned dofs = data + (e[12] | e[13] << 8 | e[14] << 16 | (unsigned)e[15] << 24);
        if (ko + 13 > (unsigned)n || strcmp((const char *)sfo + ko, "DISC_VERSION")) continue;
        if (dofs + len > (unsigned)n) return;
        unsigned k = 0;
        while (k < len && k < sizeof(discVersion) - 1 && sfo[dofs + k]) { discVersion[k] = sfo[dofs + k]; ++k; }
        discVersion[k] = 0;
        return;
    }
}

static void DetectGameId(void)
{
    char buf[32];
    gameId[0] = gameIdDashed[0] = 0;
    SceUID f = sceIoOpen("disc0:/UMD_DATA.BIN", PSP_O_RDONLY, 0);
    if (f < 0) return;
    int n = sceIoRead(f, buf, sizeof(buf) - 1);
    sceIoClose(f);
    if (n < 10) return;
    buf[n] = 0;
    /* "ULUS-10160|..." */
    int j = 0, k = 0;
    for (int i = 0; i < n && buf[i] != '|' && j < 15; ++i) {
        gameIdDashed[j++] = buf[i];
        if (buf[i] != '-' && k < 15) gameId[k++] = buf[i];
    }
    gameIdDashed[j] = 0;
    gameId[k] = 0;
}

/* ---- Rules file ---------------------------------------------------------- */

static void RuleDefaults(Rule *r)
{
    memset(r, 0, sizeof(*r));
    r->type = T_S32;
    r->trigger = TR_DECREASE;
    r->motors = M_STRONG;
    r->minDelta = 1.0f;
    r->strength = 1.0f;
    r->frames = 10;
    r->enabled = 1;
    r->versionOk = 1;
    r->settleCfg = -1;
    r->maxStrength = -1;
    for (int i = 0; i < MAX_CONDS; ++i) r->cond[i].type = T_U32;
    r->cancel.type = T_U32;
}

static int ParseOffsets(char *val, int *out)
{
    int count = 0;
    char *p = val;
    while (*p && count < MAX_OFFSETS) {
        char *end;
        long v = strtol(p, &end, 0);
        if (end == p) break;
        out[count++] = (int)v;
        p = end;
        while (*p == ',' || *p == ' ' || *p == '\t') ++p;
    }
    return count;
}

static int ParseType(const char *val, int fallback)
{
    if (!strcmp(val, "u8")) return T_U8;
    if (!strcmp(val, "s8")) return T_S8;
    if (!strcmp(val, "u16")) return T_U16;
    if (!strcmp(val, "s16")) return T_S16;
    if (!strcmp(val, "u32")) return T_U32;
    if (!strcmp(val, "s32")) return T_S32;
    if (!strcmp(val, "float")) return T_FLOAT;
    return fallback;
}

static void ApplyMainKey(const char *key, char *val)
{
    if (!strcmp(key, "enabled")) mainEnabled = ParseInt(val) != 0;
    else if (!strcmp(key, "strength")) master = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "max_strength")) maxStrengthMain = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "log")) logLevel = ParseInt(val);
    else if (!strcmp(key, "test")) testMode = ParseInt(val) != 0;
    else if (!strcmp(key, "dump")) dumpRequest = ParseInt(val);
    else if (!strcmp(key, "auto_cheat")) autoCheat = ParseInt(val) != 0;
    else if (!strcmp(key, "ram_start")) ramStart = (unsigned)strtoul(val, NULL, 0);
    else if (!strcmp(key, "ram_end")) ramEnd = (unsigned)strtoul(val, NULL, 0);
    else if (!strcmp(key, "fade_out")) fadeOut = ParseInt(val) != 0;
    else if (!strcmp(key, "dropout_strong")) dropoutStrong = ParseInt(val);
    else if (!strcmp(key, "dropout_weak")) dropoutWeak = ParseInt(val);
    else if (!strcmp(key, "settle_frames")) settleFrames = ParseInt(val);
    else if (!strcmp(key, "game_id")) {
        /* For homebrew or testing: name the game when there is no UMD_DATA.BIN. */
        if (!gameId[0]) {
            strncpy(gameId, val, sizeof(gameId) - 1);
            strncpy(gameIdDashed, val, sizeof(gameIdDashed) - 1);
        }
    }
}

static void ApplyRuleKey(Rule *r, const char *key, char *val)
{
    if (!strcmp(key, "name")) strncpy(r->name, val, sizeof(r->name) - 1);
    else if (!strcmp(key, "address")) r->address = (unsigned)strtoul(val, NULL, 0);
    else if (!strcmp(key, "offsets")) r->offsetCount = ParseOffsets(val, r->offsets);
    else if (!strcmp(key, "type")) r->type = ParseType(val, r->type);
    else if (!strcmp(key, "if_track")) r->ifTrack = ParseInt(val) != 0;
    else if (!strncmp(key, "if_", 3) || !strncmp(key, "if2_", 4) || !strncmp(key, "if3_", 4)) {
        int n = key[2] == '2' ? 1 : key[2] == '3' ? 2 : 0;
        Cond *c = &r->cond[n];
        const char *k = key + (n ? 4 : 3);
        if (!strcmp(k, "address")) { c->address = (unsigned)strtoul(val, NULL, 0); c->has = 1; }
        else if (!strcmp(k, "offsets")) c->offsetCount = ParseOffsets(val, c->offsets);
        else if (!strcmp(k, "type")) c->type = ParseType(val, c->type);
        else if (!strcmp(k, "mask")) c->mask = (unsigned)strtoul(val, NULL, 0);
        else if (!strcmp(k, "abs_above")) { c->absAbove = strtof(val, NULL); c->hasAbsAbove = 1; }
        else if (!strcmp(k, "abs_below")) { c->absBelow = strtof(val, NULL); c->hasAbsBelow = 1; }
        else if (!strcmp(k, "minus_address")) { c->minusAddress = (unsigned)strtoul(val, NULL, 0); c->hasMinus = 1; }
        else if (!strcmp(k, "minus_offsets")) c->minusOffsetCount = ParseOffsets(val, c->minusOffsets);
        else if (!strcmp(k, "vector")) c->vector = ParseInt(val);
        else if (!strcmp(k, "value")) {
            const char *q = val;
            while (*q == ' ' || *q == '\t') ++q;
            c->valueNot = *q == '!';
            if (c->valueNot) ++q;
            c->valueCount = 0;
            while (*q && c->valueCount < 8) {
                char *end;
                unsigned long v = strtoul(q, &end, 0);
                if (end == q) break;
                c->values[c->valueCount++] = (unsigned)v;
                q = end;
                while (*q == ' ' || *q == '\t' || *q == ',') ++q;
            }
        }
    }
    else if (!strncmp(key, "cancel_", 7)) {
        const char *k = key + 7;
        if (!strcmp(k, "address")) { r->cancel.address = (unsigned)strtoul(val, NULL, 0); r->cancel.has = 1; }
        else if (!strcmp(k, "offsets")) r->cancel.offsetCount = ParseOffsets(val, r->cancel.offsets);
        else if (!strcmp(k, "type")) r->cancel.type = ParseType(val, r->cancel.type);
    }
    else if (!strcmp(key, "repeat_frames")) r->repeatFrames = ParseInt(val);
    else if (!strcmp(key, "group")) strncpy(r->group, val, sizeof(r->group) - 1);
    else if (!strcmp(key, "ignore_new_below")) { r->ignoreNewBelow = strtof(val, NULL); r->hasIgnoreNewBelow = 1; }
    else if (!strcmp(key, "trigger")) {
        if (!strcmp(val, "decrease")) r->trigger = TR_DECREASE;
        else if (!strcmp(val, "increase")) r->trigger = TR_INCREASE;
        else if (!strcmp(val, "change")) r->trigger = TR_CHANGE;
        else if (!strcmp(val, "nonzero")) r->trigger = TR_NONZERO;
        else if (!strcmp(val, "above")) r->trigger = TR_ABOVE;
        else if (!strcmp(val, "below")) r->trigger = TR_BELOW;
        else if (!strcmp(val, "level")) r->trigger = TR_LEVEL;
    }
    else if (!strcmp(key, "motor")) {
        if (!strcmp(val, "strong")) r->motors = M_STRONG;
        else if (!strcmp(val, "weak")) r->motors = M_WEAK;
        else if (!strcmp(val, "both")) r->motors = M_BOTH;
    }
    else if (!strcmp(key, "threshold")) r->threshold = strtof(val, NULL);
    else if (!strcmp(key, "min_delta")) r->minDelta = strtof(val, NULL);
    else if (!strcmp(key, "max_delta")) r->maxDelta = strtof(val, NULL);
    else if (!strcmp(key, "strength")) r->strength = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "scale")) r->scale = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "min_strength")) r->minStrength = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "max_strength")) r->maxStrength = strtof(val, NULL) / 100.0f;
    else if (!strcmp(key, "ignore_below")) { r->ignoreBelow = strtof(val, NULL); r->hasIgnoreBelow = 1; }
    else if (!strcmp(key, "delay_frames")) r->delayFrames = ParseInt(val);
    else if (!strcmp(key, "ignore_above")) { r->ignoreAbove = strtof(val, NULL); r->hasIgnoreAbove = 1; }
    else if (!strcmp(key, "frames")) r->frames = ParseInt(val);
    else if (!strcmp(key, "enabled")) r->enabled = ParseInt(val) != 0;
    else if (!strcmp(key, "version")) r->versionOk = VersionMatches(val);
    else if (!strcmp(key, "settle_frames")) r->settleCfg = ParseInt(val);
}

static int RuleSettle(const Rule *r) { return r->settleCfg >= 0 ? r->settleCfg : settleFrames; }

static void ApplyPatchKey(Patch *p, const char *key, char *val)
{
    char *end;
    if (!strcmp(key, "name")) { strncpy(p->name, val, sizeof(p->name) - 1); return; }
    if (!strcmp(key, "version")) { p->versionOk = VersionMatches(val); return; }
    unsigned a = (unsigned)strtoul(val, &end, 0);
    unsigned v = (unsigned)strtoul(end, NULL, 0);
    if (!strcmp(key, "check") && p->checkCount < MAX_PATCH_CHECKS) {
        p->checkAddr[p->checkCount] = a; p->checkVal[p->checkCount++] = v;
    } else if (!strcmp(key, "write") && p->writeCount < MAX_PATCH_WORDS) {
        p->writeAddr[p->writeCount] = a; p->writeVal[p->writeCount++] = v;
    }
}

static int LoadRules(void)
{
    char *text = ReadWholeFile(rulesPath, NULL);
    if (!text) return 0;

    ruleCount = 0;
    patchCount = 0;
    mainEnabled = 1; master = 1.0f; maxStrengthMain = 1.0f; logLevel = 0; autoCheat = 1; testMode = 0;
    dumpRequest = 0;
    dropoutStrong = dropoutWeak = 200;
    fadeOut = 0;
    settleFrames = 300;
    int section = 0;               /* 0 none, 1 main, 2 rule */
    Rule *cur = NULL;

    char *line = text;
    while (line && *line) {
        char *next = strchr(line, '\n');
        if (next) *next++ = 0;
        char *s = Trim(line);
        char *comment = strchr(s, ';');
        if (comment) { *comment = 0; s = Trim(s); }
        if (*s == '[') {
            if (!strncmp(s, "[main]", 6)) { section = 1; cur = NULL; }
            else if (!strncmp(s, "[rule]", 6) && ruleCount >= MAX_RULES) {
                static int warned;
                if (!warned) { warned = 1; LogF("more than %d rules: the rest are ignored", MAX_RULES); }
                section = 0;
            }
            else if (!strncmp(s, "[rule]", 6) && ruleCount < MAX_RULES) {
                section = 2;
                cur = &rules[ruleCount++];
                RuleDefaults(cur);
            } else if (!strncmp(s, "[patch]", 7) && patchCount < MAX_PATCHES) {
                section = 3; cur = NULL;
                memset(&patches[patchCount], 0, sizeof(Patch));
                patches[patchCount].versionOk = 1;
                snprintf(patches[patchCount].name, sizeof(patches[patchCount].name), "patch%d", patchCount + 1);
                ++patchCount;
            } else { section = 0; cur = NULL; }
        } else if (*s) {
            char *eq = strchr(s, '=');
            if (eq) {
                *eq = 0;
                char *key = Trim(s), *val = Trim(eq + 1);
                if (section == 1) ApplyMainKey(key, val);
                else if (section == 2 && cur) ApplyRuleKey(cur, key, val);
                else if (section == 3) ApplyPatchKey(&patches[patchCount - 1], key, val);
            }
        }
        line = next;
    }

    if (dropoutStrong < 1) dropoutStrong = 1; if (dropoutStrong > 255) dropoutStrong = 255;
    if (dropoutWeak < 1) dropoutWeak = 1; if (dropoutWeak > 255) dropoutWeak = 255;
    g_mailbox.strongDropout = (unsigned char)dropoutStrong;
    g_mailbox.weakDropout = (unsigned char)dropoutWeak;

    for (int i = 0; i < ruleCount; ++i)
        { rules[i].settle = RuleSettle(&rules[i]); rules[i].settled = 0; }
    for (int i = 0; i < ruleCount; ++i)
        if (!rules[i].name[0]) snprintf(rules[i].name, sizeof(rules[i].name), "rule%d", i + 1);
    LogF("rules loaded from %s: %d rule(s), enabled=%d, strength=%d%%, log=%d, test=%d",
         rulesPath, ruleCount, mainEnabled, (int)(master * 100), logLevel, testMode);
    return 1;
}

static int PickRulesFile(void)
{
    if (gameId[0]) {
        snprintf(rulesPath, sizeof(rulesPath), PLUGIN_DIR "rules/%s.ini", gameId);
        if (sceIoGetstat(rulesPath, &rulesStat) >= 0) return 1;
    }
    snprintf(rulesPath, sizeof(rulesPath), PLUGIN_DIR "rules/default.ini");
    return sceIoGetstat(rulesPath, &rulesStat) >= 0;
}

static void ReloadIfChanged(void)
{
    SceIoStat st;
    if (sceIoGetstat(rulesPath, &st) < 0) return;
    if (st.st_size == rulesStat.st_size &&
        !memcmp(&st.sce_st_mtime, &rulesStat.sce_st_mtime, sizeof(st.sce_st_mtime))) return;
    rulesStat = st;
    LoadRules();
    ApplyPatches();
}

/* ---- Cheat line ---------------------------------------------------------- */

#define CHEAT_NAME "Vibracao (plugin rumble)"

static void __attribute__((unused)) WriteRetroArchCht(unsigned addr)
{
    char text[256];
    int n = snprintf(text, sizeof(text),
        "cheats = 1\n\n"
        "cheat0_desc = \"" CHEAT_NAME "\"\n"
        "cheat0_code = \"A1000000 %08X\"\n"
        "cheat0_enable = true\n", addr);
    WriteWholeFile(PLUGIN_DIR "rumble.cht", text, n);
}

/* Keeps one up-to-date copy of our cheat at the end of the game's PPSSPP
 * cheat file. PPSSPP reads that file when the game boots, before plugins
 * start, so a new or changed address takes effect on the next boot. */
static void UpdatePpssppCheatFile(unsigned addr)
{
    if (!gameId[0]) return;
    char path[96], want[64];
    snprintf(path, sizeof(path), "ms0:/PSP/Cheats/%s.ini", gameId);
    snprintf(want, sizeof(want), "_L 0xA1000000 0x%08X", addr);

    int size = 0;
    char *old = ReadWholeFile(path, &size);
    if (old && strstr(old, want) && strstr(old, "_C1 " CHEAT_NAME)) {
        LogF("cheat already in %s", path);
        return;
    }

    int cap = sizeof(outBuf);
    char *out = outBuf;
    int len = 0, hasSection = 0;

    /* Copy every line except an older block of ours. */
    if (old) {
        int skipping = 0;
        char *line = old;
        while (line && *line) {
            char *next = strchr(line, '\n');
            int lineLen = next ? (int)(next - line) + 1 : (int)strlen(line);
            if (!strncmp(line, "_C", 2))
                skipping = strstr(line, CHEAT_NAME) != NULL && (next == NULL || strstr(line, CHEAT_NAME) < next);
            else if (!strncmp(line, "_S", 2))
                skipping = 0;
            if (!strncmp(line, "_S", 2)) hasSection = 1;
            if (!skipping && len + lineLen < cap) { memcpy(out + len, line, lineLen); len += lineLen; }
            line = next ? next + 1 : NULL;
        }
        if (len > 0 && out[len - 1] != '\n') out[len++] = '\n';
    }
    if (!hasSection)
        len += snprintf(out + len, cap - len, "_S %s\n_G %s\n", gameIdDashed, gameIdDashed);
    len += snprintf(out + len, cap - len, "_C1 " CHEAT_NAME "\n%s\n", want);

    sceIoMkdir("ms0:/PSP/Cheats", 0777);
    if (WriteWholeFile(path, out, len) == 0)
        LogF("cheat written to %s (active from the next boot)", path);
}

/* ---- Reading game memory -------------------------------------------------- */

static int Valid(unsigned a, unsigned size)
{
    a &= 0x3FFFFFFF;  /* uncached/kernel mirrors map to the same RAM */
    return a >= ramStart && a + size <= ramEnd && a + size > a;
}

static unsigned Read32(unsigned a) { return *(volatile unsigned *)(a & 0x3FFFFFFF); }

/* Set once a rule follows a pointer above 0x0A000000: the game has 64 MB.
 * Kept across reloads of the rules file (used by dump). */
static int highRamSeen;

static int ResolveChain(unsigned a, int count, const int *offsets, unsigned *out)
{
    if (count == 0) { *out = a; return 1; }
    if (!Valid(a, 4)) return 0;
    unsigned p = Read32(a);
    for (int i = 0; i < count - 1; ++i) {
        if (!p || !Valid(p + offsets[i], 4)) return 0;
        p = Read32(p + offsets[i]);
    }
    if (!p) return 0;
    *out = p + offsets[count - 1];
    if (*out >= 0x0A000000 && Valid(*out, 4)) highRamSeen = 1;
    return 1;
}

static int Resolve(const Rule *r, unsigned *out)
{
    return ResolveChain(r->address, r->offsetCount, r->offsets, out);
}

/* Length of the condition's vector (a = its resolved address); with
 * minus_address, of the difference to a second vector: a distance. */
static int CondVectorLength(const Cond *r, unsigned a, float *out)
{
    unsigned b = 0;
    if (!Valid(a, 4 * r->vector) || (a & 3)) return -1;
    if (r->hasMinus) {
        if (!ResolveChain(r->minusAddress, r->minusOffsetCount, r->minusOffsets, &b)) return -1;
        if (!Valid(b, 4 * r->vector) || (b & 3)) return -1;
        b &= 0x3FFFFFFF;
    }
    a &= 0x3FFFFFFF;
    float sum = 0;
    for (int k = 0; k < r->vector; ++k) {
        union { unsigned u; float f; } c, m;
        c.u = *(volatile unsigned *)(a + 4 * k);
        m.f = 0;
        if (r->hasMinus) m.u = *(volatile unsigned *)(b + 4 * k);
        if (c.f != c.f || m.f != m.f) return 0;
        float d = c.f - m.f;
        sum += d * d;
    }
    float len = 0;
    if (sum > 0) { /* sqrt by Newton steps: no libm */
        len = sum > 1 ? sum : 1;
        for (int i = 0; i < 30; ++i) len = 0.5f * (len + sum / len);
    }
    *out = len;
    return 1;
}

/* The rule's condition: 1 = run the rule, 0 = skip it, -1 = unreadable. */
static int CondEval(const Cond *r, unsigned *rawOut)
{
    static const unsigned sizes[] = { 1, 1, 2, 2, 4, 4, 4 };
    unsigned a, raw;
    if (!r->has) return 1;
    if (!ResolveChain(r->address, r->offsetCount, r->offsets, &a)) return -1;
    unsigned size = sizes[r->type];
    if (!Valid(a, size) || (size > 1 && (a & (size - 1)))) return -1;
    a &= 0x3FFFFFFF;
    raw = size == 1 ? *(volatile unsigned char *)a :
          size == 2 ? *(volatile unsigned short *)a : *(volatile unsigned *)a;
    if (rawOut) *rawOut = raw;
    if ((r->hasAbsAbove || r->hasAbsBelow) && r->vector >= 2 && r->vector <= 3) {
        float len;
        int ok = CondVectorLength(r, a, &len);
        if (ok != 1) return ok;
        if (r->hasAbsAbove && !(len > r->absAbove)) return 0;
        if (r->hasAbsBelow && !(len < r->absBelow)) return 0;
        return 1;
    }
    if (r->hasAbsAbove || r->hasAbsBelow) {
        float f;
        switch (r->type) {
        case T_U8: f = (float)(unsigned char)raw; break;
        case T_S8: f = (float)(signed char)raw; break;
        case T_U16: f = (float)(unsigned short)raw; break;
        case T_S16: f = (float)(short)raw; break;
        case T_S32: f = (float)(int)raw; break;
        case T_FLOAT: { union { unsigned u; float f; } c; c.u = raw; f = c.f; break; }
        default: f = (float)raw; break;
        }
        if (f != f) return 0;
        if (f < 0) f = -f;
        if (r->hasAbsAbove && !(f > r->absAbove)) return 0;
        if (r->hasAbsBelow && !(f < r->absBelow)) return 0;
        return 1;
    }
    if (r->valueCount) {
        unsigned v = r->mask ? (raw & r->mask) : raw;
        int hit = 0;
        for (int i = 0; i < r->valueCount; ++i)
            if (v == r->values[i]) hit = 1;
        return r->valueNot ? !hit : hit;
    }
    return r->mask ? (raw & r->mask) != 0 : raw != 0;
}

/* Every condition must hold; the first one that fails decides (its raw
 * value goes to rawOut, for the log). */
static int Condition(const Rule *r, unsigned *rawOut)
{
    int c = 1;
    for (int i = 0; i < MAX_CONDS && c == 1; ++i) c = CondEval(&r->cond[i], rawOut);
    return c;
}

static int ReadValue(const Rule *r, unsigned a, float *v)
{
    static const unsigned sizes[] = { 1, 1, 2, 2, 4, 4, 4 };
    if (!Valid(a, sizes[r->type])) return 0;
    if (r->type != T_U8 && r->type != T_S8 && (a & (sizes[r->type] - 1))) return 0;
    a &= 0x3FFFFFFF;
    switch (r->type) {
    case T_U8:  *v = *(volatile unsigned char *)a; break;
    case T_S8:  *v = *(volatile signed char *)a; break;
    case T_U16: *v = *(volatile unsigned short *)a; break;
    case T_S16: *v = *(volatile short *)a; break;
    case T_U32: *v = (float)*(volatile unsigned *)a; break;
    case T_S32: *v = (float)*(volatile int *)a; break;
    default:    *v = *(volatile float *)a; break;
    }
    return *v == *v;  /* rejects NaN */
}

/* log = 3: once a second, show every step of each rule's address, even
 * when it fails, so a wrong pointer can be seen in rumble.log. */
static void DumpRule(const Rule *r)
{
    char line[200], num[24];
    if (r->cond[0].has || r->cond[1].has || r->cond[2].has) {
        unsigned raw = 0;
        int c = Condition(r, &raw);
        if (c != 1) {
            LogF("[%s] condition %s (value %08X)", r->name, c < 0 ? "unreadable" : "off", raw);
            return;
        }
    }
    int n = snprintf(line, sizeof(line), "[%s] %08X", r->name, r->address);
    unsigned a = r->address;
    if (r->offsetCount > 0) {
        unsigned p = 0;
        for (int i = 0; i < r->offsetCount; ++i) {
            unsigned from = i == 0 ? a : p + r->offsets[i - 1];
            if (!Valid(from, 4)) {
                snprintf(line + n, sizeof(line) - n, " -> %08X fora da RAM (%08X-%08X)", from, ramStart, ramEnd);
                LogF("%s", line);
                return;
            }
            p = Read32(from);
            n += snprintf(line + n, sizeof(line) - n, " -> [%08X]=%08X", from, p);
            if (!p) { snprintf(line + n, sizeof(line) - n, " ponteiro nulo"); LogF("%s", line); return; }
        }
        a = p + r->offsets[r->offsetCount - 1];
        n += snprintf(line + n, sizeof(line) - n, " +%X = %08X", r->offsets[r->offsetCount - 1], a);
    }
    float v;
    if (ReadValue(r, a, &v)) snprintf(line + n, sizeof(line) - n, " valor %s", Num(num, v));
    else snprintf(line + n, sizeof(line) - n, " ilegivel");
    LogF("%s", line);
}

static int WordOk(unsigned a)
{
    return (a & 3) == 0 && (a & 0x3FFFFFFF) >= 0x08800000 && (a & 0x3FFFFFFF) + 4 <= ramEnd;
}

static void ApplyPatches(void)
{
    for (int i = 0; i < patchCount; ++i) {
        Patch *p = &patches[i];
        if (p->state != 0 || !p->versionOk) continue;
        /* Already in place (e.g. the rules file was reloaded): the hook
         * words, the checked words the patch overwrites, hold the patched
         * values. Other words may be data the patched code changes. */
        int ok = 1, done = p->writeCount > 0, hooks = 0;
        for (int k = 0; k < p->writeCount; ++k) {
            if (!WordOk(p->writeAddr[k])) { ok = 0; done = 0; hooks = 0; break; }
            for (int c = 0; c < p->checkCount; ++c)
                if (p->checkAddr[c] == p->writeAddr[k]) {
                    ++hooks;
                    if (Read32(p->writeAddr[k]) != p->writeVal[k]) done = 0;
                }
        }
        if (!hooks) {
            for (int k = 0; ok && k < p->writeCount; ++k)
                if (Read32(p->writeAddr[k]) != p->writeVal[k]) done = 0;
        }
        for (int k = 0; ok && k < p->checkCount; ++k)
            if (!WordOk(p->checkAddr[k]) || Read32(p->checkAddr[k]) != p->checkVal[k]) ok = 0;
        if (done) { p->state = 1; LogF("[%s] already in place", p->name); continue; }
        if (!ok) {
            p->state = -1;
            LogF("[%s] not applied: the game's code is not what this patch expects (other version?)", p->name);
            continue;
        }
        /* Write everything but the checked words first, so a hook only
         * goes live once the code it jumps to is complete. */
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < p->writeCount; ++k) {
                int isChecked = 0;
                for (int c = 0; c < p->checkCount; ++c)
                    if (p->checkAddr[c] == p->writeAddr[k]) isChecked = 1;
                if (isChecked != pass) continue;
                volatile unsigned *w = (volatile unsigned *)(p->writeAddr[k] & 0x3FFFFFFF);
                *w = p->writeVal[k];
                sceKernelDcacheWritebackRange((const void *)w, 4);
                sceKernelIcacheInvalidateRange((const void *)w, 4);
            }
        p->state = 1;
        LogF("[%s] applied (%d words)", p->name, p->writeCount);
    }
}

/* ---- Per-frame work ----------------------------------------------------- */

static float Clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static void Tick(void)
{
    float strong = 0, weak = 0;
    ++tickFrame;
    if (logLevel >= 3 && tickFrame % 60 == 0)
        for (int i = 0; i < ruleCount; ++i) if (rules[i].enabled) DumpRule(&rules[i]);
    /* test = 1: half a second on, 2.5 s off, both motors, ignoring the rules.
     * Checks the path plugin -> cheat -> core -> RetroArch -> controller. */
    if (mainEnabled && testMode) {
        unsigned t = tickFrame % 180;
        strong = t < 30 ? 1.0f : 0;
        weak = t >= 15 && t < 45 ? 0.6f : 0;
    }
    for (int i = 0; mainEnabled && i < ruleCount; ++i) {
        Rule *r = &rules[i];
        if (!r->enabled || !r->versionOk) continue;
        unsigned a;
        float v, level = 0;
        int cond = Condition(r, NULL);
        if (cond == 0 && r->ifTrack && r->settle == 0 && Resolve(r, &a) && ReadValue(r, a, &v)) {
            /* if_track: the condition is off, but the value is still
             * followed, so the next comparison uses the real last value. */
            if (logLevel >= 2 && r->hasPrev && a == r->prevAddr && v != r->prev) {
                char n1[24], n2[24];
                LogF("[%s] %08X: %s -> %s (condition off)", r->name, a, Num(n1, r->prev), Num(n2, v));
            }
            r->prev = v; r->prevAddr = a; r->hasPrev = 1;
            if (r->timer > 0) { --r->timer; r->curLevel = r->active; }
            continue;
        }
        if (cond != 1) {
            /* Condition off (e.g. not in a vehicle): forget the old value so
             * that coming back starts a fresh comparison. */
            r->hasPrev = 0; r->timer = 0; r->settle = RuleSettle(r); r->settled = 0;
            continue;
        }
        if (!Resolve(r, &a) || !ReadValue(r, a, &v)) {
            r->hasPrev = 0; r->timer = 0; r->settle = RuleSettle(r); r->settled = 0;
            continue;
        }
        if (r->hasPrev && a != r->prevAddr) { r->settle = RuleSettle(r); r->settled = 0; }
        if (r->settle > 0) {
            /* Still settling: follow the value without reacting to it. A
             * save being applied changes values in steps, so any change
             * starts the wait again: it ends only after a quiet stretch. */
            if (logLevel >= 2 && !r->hasPrev) {
                char n1[24];
                LogF("[%s] watching %08X = %s (waiting %d frames)", r->name, a, Num(n1, v), r->settle);
            }
            if (r->hasPrev && v != r->prev) {
                /* Only a change the rule would never fire on (a refill, the
                 * save's values going in) restarts the wait. Shots and hits
                 * while waiting are ignored but don't make it longer, and
                 * the wait never runs past 4x settle_frames in total. */
                int against = r->trigger == TR_DECREASE ? v > r->prev :
                              r->trigger == TR_INCREASE ? v < r->prev : 1;
                int restart = against && r->settled < 4 * RuleSettle(r);
                if (logLevel >= 2) {
                    char n1[24], n2[24];
                    LogF("[%s] %08X: %s -> %s (ignored, settling%s)", r->name, a,
                         Num(n1, r->prev), Num(n2, v), restart ? ", wait restarted" : "");
                }
                if (restart) r->settle = RuleSettle(r);
            }
            ++r->settled;
            --r->settle;
            if (r->settle == 0 && logLevel >= 2) LogF("[%s] ready", r->name);
            r->prev = v; r->prevAddr = a; r->hasPrev = 1;
            continue;
        }

        if (r->trigger == TR_LEVEL) {
            /* The value itself is the strength (|value| * scale), for as long
             * as it keeps changing: "frames" without a change (the game is
             * paused, for example) stop it. A [patch] can flip the sign on
             * every frame to say that the value is still current. */
            float cap = r->maxStrength >= 0 ? r->maxStrength : maxStrengthMain;
            if (r->hasPrev && v != r->prev) r->timer = r->frames > 0 ? r->frames : 1;
            if (r->timer > 0) { --r->timer; level = Clamp01((v < 0 ? -v : v) * r->scale); }
            if (level > cap) level = cap;
            if (level > 0 && !r->hasEvent) {
                r->hasEvent = 1;
                r->firedTick = tickFrame;
                r->active = 0;
                if (logLevel) LogF("[%s] on, %d%%", r->name, (int)(level * 100 + 0.5f));
            } else if (level <= 0 && r->hasEvent) {
                r->hasEvent = 0;
                if (logLevel) LogF("[%s] off after %u frames, highest %d%%", r->name,
                                   tickFrame - r->firedTick, (int)(r->active * 100 + 0.5f));
            }
            if (level > r->active) r->active = level;
            r->prev = v; r->prevAddr = a; r->hasPrev = 1;
            r->curLevel = level;
            continue;
        }
        if (r->trigger == TR_NONZERO || r->trigger == TR_ABOVE || r->trigger == TR_BELOW) {
            int on = r->trigger == TR_NONZERO ? v != 0 : r->trigger == TR_ABOVE ? v > r->threshold : v < r->threshold;
            if (on) level = r->strength;
        } else {
            /* Edge triggers compare with last frame. A new address (a new
             * ped, a new vehicle) restarts the comparison instead of firing. */
            if (r->hasPrev && a == r->prevAddr) {
                float d = r->trigger == TR_DECREASE ? r->prev - v :
                          r->trigger == TR_INCREASE ? v - r->prev :
                          (v > r->prev ? v - r->prev : r->prev - v);
                if (d >= r->minDelta && (r->maxDelta <= 0 || d <= r->maxDelta) &&
                    !(r->hasIgnoreBelow && r->prev < r->ignoreBelow) &&
                    !(r->hasIgnoreAbove && r->prev > r->ignoreAbove) &&
                    !(r->hasIgnoreNewBelow && v < r->ignoreNewBelow)) {
                  int fire = 1;
                  if (r->repeatFrames > 0) {
                      fire = r->hasEvent && tickFrame - r->lastEvent <= (unsigned)r->repeatFrames;
                      r->lastEvent = tickFrame;
                      r->hasEvent = 1;
                      if (!fire && logLevel >= 2) LogF("[%s] first in a sequence: no rumble", r->name);
                  }
                  if (fire) {
                    r->active = r->scale > 0 ? Clamp01(d * r->scale) : r->strength;
                    if (r->scale > 0 && r->active < r->minStrength) r->active = Clamp01(r->minStrength);
                    if (r->delayFrames > 0) {
                        /* Delayed: the pulse starts later, whatever the
                         * value or the condition does meanwhile. */
                        r->delayLeft = r->delayFrames;
                        r->delayLevel = r->active;
                        if (r->cancel.has) {
                            r->cancelRaw = 0;
                            r->cancelState = CondEval(&r->cancel, &r->cancelRaw) >= 0;
                        }
                    } else {
                        r->timer = r->frames > 0 ? r->frames : 1;
                        r->firedTick = tickFrame;
                    }
                    if (logLevel) {
                        char n1[24], n2[24], n3[24];
                        LogF("[%s] %s: %s -> %s (delta %s, %d%%)", r->name,
                             r->trigger == TR_DECREASE ? "decrease" : r->trigger == TR_INCREASE ? "increase" : "change",
                             Num(n1, r->prev), Num(n2, v), Num(n3, d), (int)(r->active * 100));
                        for (int c = 0; c < MAX_CONDS; ++c) {
                            const Cond *cd = &r->cond[c];
                            unsigned ca; float len;
                            if (cd->has && cd->hasMinus && cd->vector >= 2 && cd->vector <= 3 &&
                                ResolveChain(cd->address, cd->offsetCount, cd->offsets, &ca) &&
                                CondVectorLength(cd, ca, &len) == 1)
                                LogF("[%s] distance %s", r->name, Num(n1, len));
                        }
                    }
                  }
                }
            } else if (logLevel >= 2) {
                char n1[24];
                LogF("[%s] watching %08X = %s", r->name, a, Num(n1, v));
            }
            if (logLevel >= 2 && r->hasPrev && a == r->prevAddr && v != r->prev) {
                char n1[24], n2[24];
                LogF("[%s] %08X: %s -> %s", r->name, a, Num(n1, r->prev), Num(n2, v));
            }
            r->prev = v;
            r->prevAddr = a;
            r->hasPrev = 1;
            if (r->timer > 0) { --r->timer; level = r->active; }
        }
        {
            float cap = r->maxStrength >= 0 ? r->maxStrength : maxStrengthMain;
            if (level > cap) level = cap;
        }
        r->curLevel = level;
    }
    /* Groups: two or more rules of one group firing together cancel. */
    for (int i = 0; i < ruleCount; ++i) {
        Rule *r = &rules[i];
        if (!r->group[0] || r->firedTick != tickFrame || r->timer < 0) continue;
        int n = 0;
        for (int k = 0; k < ruleCount; ++k)
            if (rules[k].group[0] && rules[k].firedTick == tickFrame && !strcmp(rules[k].group, r->group)) ++n;
        if (n < 2) continue;
        for (int k = 0; k < ruleCount; ++k) {
            Rule *q = &rules[k];
            if (q->group[0] && q->firedTick == tickFrame && !strcmp(q->group, r->group)) {
                q->timer = 0; q->curLevel = 0; q->firedTick = 0;
            }
        }
        if (logLevel) LogF("[group %s] %d rules at once: no rumble", r->group, n);
    }
    for (int i = 0; i < ruleCount; ++i) {
        Rule *r = &rules[i];
        float level = r->curLevel;
        if (r->delayLeft > 0 && --r->delayLeft == 0) {
            unsigned raw = 0;
            int ok = r->cancel.has ? CondEval(&r->cancel, &raw) >= 0 : 0;
            if (r->cancel.has && (ok != r->cancelState || raw != r->cancelRaw)) {
                if (logLevel) LogF("[%s] delayed pulse cancelled (%08X -> %08X)", r->name, r->cancelRaw, raw);
            } else {
                r->delayPulse = r->frames > 0 ? r->frames : 1;
                if (logLevel) LogF("[%s] delayed pulse (%d frames after the trigger)", r->name, r->delayFrames);
            }
        }
        if (r->delayPulse > 0) {
            float d = r->delayLevel;
            float cap = r->maxStrength >= 0 ? r->maxStrength : maxStrengthMain;
            if (d > cap) d = cap;
            if (d > level) level = d;
            --r->delayPulse;
        }
        if ((r->motors & M_STRONG) && level > strong) strong = level;
        if ((r->motors & M_WEAK) && level > weak) weak = level;
        r->curLevel = 0;
    }
    strong = Clamp01(strong * master) * PLUGIN_FULL_SCALE;
    weak = Clamp01(weak * master) * PLUGIN_FULL_SCALE;
    {
        static int stopStrong, stopWeak;
        static unsigned short lastStrong, lastWeak;
        unsigned short s = (unsigned short)(strong * 65535.0f);
        unsigned short w = (unsigned short)(weak * 65535.0f);
        unsigned char ds = (unsigned char)dropoutStrong, dw = (unsigned char)dropoutWeak;
        if (!fadeOut) {
            if (s == 0 && lastStrong > 1) stopStrong = 4;
            if (w == 0 && lastWeak > 1) stopWeak = 4;
            if (s) stopStrong = 0;
            if (w) stopWeak = 0;
            if (stopStrong > 0) { --stopStrong; s = 1; ds = 1; }
            if (stopWeak > 0) { --stopWeak; w = 1; dw = 1; }
        }
        lastStrong = s; lastWeak = w;
        g_mailbox.strongDropout = ds;
        g_mailbox.weakDropout = dw;
        g_mailbox.strong = s;
        g_mailbox.weak = w;
    }
}

/* Saves the game RAM (0x08800000 up to 32 or 64 MB, whichever is in use) as
 * ram_N.bin next to the rules, in 1 MB writes straight from memory. */
static void DumpRam(int n)
{
    /* The plugin sits in the extra 32 MB only when the game has 64 MB. */
    unsigned start = 0x08800000;
    unsigned end = (unsigned)&g_mailbox >= 0x0A000000 ? 0x0C000000 : 0x0A000000;
    /* The plugin may sit low even when the game uses 64 MB: a pointer that
     * a rule followed above 0x0A000000 shows that memory is there. */
    if (highRamSeen) end = 0x0C000000;
    char path[96];
    snprintf(path, sizeof(path), PLUGIN_DIR "ram_%d.bin", n);
    SceUID f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (f < 0) { LogF("dump %d: could not create %s", n, path); return; }
    for (unsigned a = start; a < end; a += 0x100000)
        sceIoWrite(f, (const void *)a, 0x100000);
    sceIoClose(f);
    LogF("dump %d: RAM %08X-%08X saved to %s", n, start, end, path);
}

static int RumbleThread(SceSize args, void *argp)
{
    (void)args; (void)argp;
    /* Let the game finish booting before touching files or memory. */
    sceKernelDelayThread(2 * 1000 * 1000);

    DetectGameId();
    DetectDiscVersion();
    if (!PickRulesFile()) return 0;   /* no rules for this game: stay idle */
    LoadRules();
    ApplyPatches();
    const unsigned addr = (unsigned)&g_mailbox;
    LogF("game %s, disc version %s, mailbox at %08X", gameId[0] ? gameId : "(unknown)",
         discVersion[0] ? discVersion : "(unknown)", addr);
    /* A RetroArch .cht keeps whatever address it was made with, and a stale
     * one makes the controller rumble nonstop, so it is no longer written. */
    sceIoRemove(PLUGIN_DIR "rumble.cht");
    if (autoCheat) UpdatePpssppCheatFile(addr);

    unsigned frame = 0;
    int lastDump = dumpRequest;      /* the value at boot does not dump */
    for (;;) {
        sceDisplayWaitVblankStart();
        Tick();
        if (++frame % 60 == 0) {
            ReloadIfChanged();
            if (dumpRequest != lastDump) {
                lastDump = dumpRequest;
                if (dumpRequest > 0) DumpRam(dumpRequest);
            }
        }
    }
    return 0;
}

int module_start(SceSize args, void *argp)
{
    (void)args; (void)argp;
    SceUID th = sceKernelCreateThread("rumble", RumbleThread, 0x30, 0x4000, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
    return 0;
}

int module_stop(SceSize args, void *argp)
{
    (void)args; (void)argp;
    return 0;
}

/* newlib's abort() needs _exit; a plugin never exits the game. */
void _exit(int status)
{
    sceKernelExitDeleteThread(status);
    for (;;) sceKernelDelayThread(1000000);
}
