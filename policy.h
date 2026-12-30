#pragma once
#include <stdbool.h>

typedef struct { int active, target; } OBCState;
OBCState readOBC(void);

static inline int requestedHold(int ac, int inhibit, OBCState obc) {
    if (ac == 0) return 0;
    if (ac != 1) return -1;
    if (inhibit == 1) return 1;
    if (inhibit == 0) return 0;
    if (obc.active == 1 && obc.target == 80) return 1;
    if (obc.active == 0 && obc.target == 100) return 0;
    return -1;
}

// A manual 80% limit or an unknown firmware policy belongs to someone else.
typedef struct { bool owned, blocked; int previous; } Policy;
static inline int decide(Policy *p, int hold, int limit) {
    if ((limit != 0 && limit != 80) || (hold != 0 && hold != 1)) {
        p->previous = -1;
        return -1;
    }
    if (p->owned && limit != 80) {
        p->owned = false;
        p->blocked = true;
    }
    if (!hold) p->blocked = false;
    if (p->previous != hold) {
        p->previous = hold;
        return -1;
    }
    if (hold && !p->blocked && !p->owned && limit == 0) return 80;
    if (!hold && p->owned && limit == 80) return 0;
    return -1;
}
