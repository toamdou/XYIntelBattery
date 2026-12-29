#pragma once
#include <stdbool.h>

// A manual 80% limit or an unknown firmware policy belongs to someone else.
typedef struct { bool owned, blocked; int previous; } Policy;
static int decide(Policy *p, int hold, int limit) {
    if (limit < 0 || hold < 0) return -1;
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
