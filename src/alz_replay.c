/* Load and release legacy token traces for optional encoder replay.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz_priv.h"
#include "alz_replay_internal.h"

/* ===== [RE oracle-replay] Force le parse EXACT du legacy (token-trace decodé)
 * pour PROUVER si NOTRE emission est un clone bit-exact (isole le +47 sur la
 * regle de parse). Gated UHA_ORACLE=fichier-trace. NUL effet defaut.
 * Encodeur-only : ne touche jamais l'emission hors mode oracle. */


alz_oracle *g_oracle = NULL;

void alz_replay_trace_free(alz_oracle *o)
{
    if (!o)
        return;
    free(o->kind);
    free(o->tok);
    free(o->dist);
    free(o->cnt);
    free(o);
}

/* Construit une table indexee par position de DEPART a partir du token-trace
 * du decodeur (format ligne LIT / ligne TOKk dD cC). Les positions couvertes
 * par un match ne sont jamais consultees (on saute de cnt). */
alz_oracle *alz_replay_trace_load(const char *path, uint32_t usize)
{
    FILE *f = fopen(path, "r");
    alz_oracle *o;
    char line[160];

    if (!f)
        return NULL;
    o = calloc(1, sizeof *o);
    if (!o) { fclose(f); return NULL; }
    o->n = usize;
    o->kind = calloc(usize, 1);
    o->tok  = calloc(usize, 1);
    o->dist = calloc(usize, sizeof(uint32_t));
    o->cnt  = calloc(usize, sizeof(uint32_t));
    if (!o->kind || !o->tok || !o->dist || !o->cnt) {
        alz_replay_trace_free(o); fclose(f); return NULL;
    }
    while (fgets(line, sizeof line, f)) {
        unsigned pos, dv = 0, cv = 0;
        char tag[16];
        int k;
        if (sscanf(line, "[T] %u %15s", &pos, tag) != 2)
            continue;
        if (pos >= usize)
            continue;
        if (strcmp(tag, "LIT") == 0) {
            o->kind[pos] = 0;
        } else if (tag[0] == 'T' && tag[1] == 'O' && tag[2] == 'K' && tag[3]) {
            char ds[32], cs[32];
            k = tag[3] - '0';
            if (sscanf(line, "[T] %*u %*15s %31s %31s", ds, cs) == 2) {
                dv = (unsigned)strtoul(ds + 1, NULL, 10);
                cv = (unsigned)strtoul(cs + 1, NULL, 10);
            }
            if (k >= 1 && k <= 3 && cv >= 2 && pos + cv <= usize) {
                o->kind[pos] = 1;
                o->tok[pos]  = (int8_t)k;
                o->dist[pos] = dv;
                o->cnt[pos]  = cv;
            }
        }
    }
    fclose(f);
    return o;
}

