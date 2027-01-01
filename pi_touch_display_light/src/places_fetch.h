/* What places.c and places_fetch.c share; nothing else includes it. places_fetch.c talks to the servers and
 * reads their answers, places.c keeps what came and decides what is asked for. */
#ifndef PTDL_PLACES_FETCH_H
#define PTDL_PLACES_FETCH_H

#include "ptdl.h"

#define NSERVERS   2            /* built-in map servers */

typedef struct { int wiki; int cat; double lat, lon; int radius_km; char tag[96]; } job_t;

/* What a search of the map came to */
typedef struct {
    bool ok, skipped;           /* skipped: a further server was not asked, no places widget being shown */
    bool stopped;               /* broken off because of places_stop(); not a failure */
    ptdl_place_t * items;
    int n;
    float full_km;              /* as in ptdl_places_t */
    bool too_large;             /* the last server asked could not finish the search */
    char note[NSERVERS][320];   /* for the log: host and reason of each server that gave no list */
    char country[4];
    char err[80];
    char server[64];
} places_result_t;

/* places_fetch.c. Both are called by the worker thread and wait for the network. */
void places_fetch_map(const job_t * j, places_result_t * r);
char * places_fetch_article(const job_t * j, char * why, size_t whylen);   /* free with free(); NULL: none, why says why */

/* places_fetch.c: also used by places.c */
void put(char * dst, size_t size, const char * src);
int by_rank(const void * a, const void * b);

/* places.c: what the worker asks while it is at work */
bool places_stop(void);         /* the request is no longer needed */
bool places_shown(void);        /* a places widget is shown */

#endif
