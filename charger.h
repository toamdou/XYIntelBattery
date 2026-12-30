#pragma once
#include <stdint.h>

// Tahoe 25G5511c SmbusHandler::inhibitCharging writes ChargingCurrent.
static inline int chargerRequest(unsigned address, unsigned command, unsigned protocol,
                                 unsigned count, const uint8_t *data) {
    if (address != 9 || command != 0x14 || protocol != 8 || count != 2 || !data) return -1;
    unsigned current = data[0] | ((unsigned)data[1] << 8);
    return current == 0 ? 1 : current == 6000 ? 0 : -1;
}

// Ignore events predating this service or the latest AC connection.
typedef struct { int last, hold; } ChargerSession;
static inline int chargerSignal(ChargerSession *s, int ac, int event) {
    if (ac != 1 || event <= 0 || s->last < 0) s->hold = -1;
    else if (event != s->last) s->hold = event & 1;
    s->last = event;
    return s->hold;
}
