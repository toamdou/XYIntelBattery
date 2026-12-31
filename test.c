#include "policy.h"
#include "charger.h"
#include <assert.h>
int main(void) {
    uint8_t data[2];
    for (unsigned i=0; i<65536; ++i) {
        data[0] = i & 255; data[1] = i >> 8;
        assert(chargerRequest(9,20,8,2,data) == (i==0 ? 1 : i==6000 ? 0 : -1));
    }
    data[0]=data[1]=0;
    assert(chargerRequest(9,20,8,2,0)==-1);
    assert(chargerRequest(9,20,8,1,data)==-1);
    assert(chargerRequest(11,20,8,2,data)==-1);
    assert(chargerRequest(9,21,8,2,data)==-1);
    assert(chargerRequest(9,20,7,2,data)==-1);
    ChargerSession s = {-1,-1};
    assert(chargerSignal(&s,1,3)==-1);
    assert(chargerSignal(&s,1,5)==1);
    assert(chargerSignal(&s,1,5)==1);
    assert(chargerSignal(&s,1,6)==0);
    assert(chargerSignal(&s,0,9)==-1);
    assert(chargerSignal(&s,1,9)==-1);
    assert(chargerSignal(&s,1,-1)==-1);
    assert(chargerSignal(&s,1,11)==-1);
    const OBCState idle = {0,100}, engaged = {1,80}, unknown = {-1,-1};
    assert(requestedHold(1,-1,idle) == 0);
    assert(requestedHold(1,-1,engaged) == 1);
    assert(requestedHold(0,1,engaged) == 0);
    assert(requestedHold(-1,1,engaged) == -1);
    assert(requestedHold(1,1,idle) == 1);
    assert(requestedHold(1,0,engaged) == 0);
    assert(requestedHold(1,-1,unknown) == -1);
    for (int n=0; n<=100; n++) {
        if (n!=80) assert(requestedHold(1,-1,(OBCState){1,n}) == -1);
        if (n!=100) assert(requestedHold(1,-1,(OBCState){0,n}) == -1);
    }
    Policy sim = {.previous = -1};
    assert(decide(&sim,1,0) == -1);
    assert(decide(&sim,1,-1) == -1);
    assert(decide(&sim,1,0) == -1);
    assert(decide(&sim,1,0) == 80);
    sim.owned = true;
    assert(decide(&sim,0,80) == -1);
    assert(decide(&sim,-1,80) == -1);
    assert(decide(&sim,0,80) == -1);
    assert(decide(&sim,0,80) == 0);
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
