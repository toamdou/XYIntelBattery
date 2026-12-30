#include <mach/mach_types.h>
#include <mach/kmod.h>
extern kern_return_t _start(kmod_info_t *, void *);
extern kern_return_t _stop(kmod_info_t *, void *);
KMOD_EXPLICIT_DECL(local.xingyao.XYBatteryProbe, "1.0.0", _start, _stop)
extern kern_return_t XYIntelBattery_kern_start(kmod_info_t *, void *);
extern kern_return_t XYIntelBattery_kern_stop(kmod_info_t *, void *);
kmod_start_func_t *_realmain = XYIntelBattery_kern_start;
kmod_stop_func_t *_antimain = XYIntelBattery_kern_stop;
int _kext_apple_cc = __APPLE_CC__;
