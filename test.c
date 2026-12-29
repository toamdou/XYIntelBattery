#include "policy.h"
#include <assert.h>
int main(void) {
    Policy p = {.previous = -1};
    for (int i=0; i<30; i++) assert(decide(&p, 0, 80) == -1);
    assert(decide(&p, 1, 0) == -1);
    assert(decide(&p, 1, 0) == 80);
    p.owned = true;
    for (int i=0; i<30; i++) assert(decide(&p, 1, 80) == -1);
    assert(decide(&p, 0, 80) == -1);
    assert(decide(&p, 0, 80) == 0);
    assert(decide(&p, 1, 0) == -1);
    assert(decide(&p, 1, 0) == -1);
    assert(decide(&p, 0, 0) == -1);
    assert(decide(&p, 1, -1) == -1);
    assert(decide(&p, 1, 80) == -1);
    assert(decide(&p, 1, 80) == -1);
}
