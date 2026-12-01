#ifndef GOLF_SESSION_H
#define GOLF_SESSION_H
#include "game.h"
#include <stdint.h>

typedef enum { ROUND_SINGLE, ROUND_PASS, ROUND_PRACTICE } RoundMode;
typedef enum { ROUND_INVALID, ROUND_REPEAT, ROUND_HANDOFF, ROUND_NEXT, ROUND_DONE } RoundResult;
typedef struct {
    unsigned valid,mode,course,hole,turn,sex[2],has_shot;
    uint8_t scores[2][18],pars[18];
    Golf shot; /* pointer and transient audio events are never serialized */
} GolfRound;
typedef struct {
    unsigned music,fx,player,unlocked,status_display;
    uint32_t holes,aces,best[3]; /* zero best = no completed round */
    GolfRound round;
} Profile;
void profile_init(Profile *p);
int round_start(Profile *p,unsigned mode,unsigned course,unsigned hole,unsigned sex1,unsigned sex2);
RoundResult round_finish(Profile *p,unsigned strokes,unsigned par,unsigned sunk);
unsigned round_total(const GolfRound *r,unsigned player);
unsigned round_par(const GolfRound *r);
int round_capture(GolfRound *r,const Golf *g);
int round_restore(const GolfRound *r,Golf *g);
/* Load: 1 valid file, 0 missing, -1 invalid or I/O error. Save: 0 success. */
int profile_load(Profile *p,const char *path);
int profile_save(const Profile *p,const char *path);
#endif
