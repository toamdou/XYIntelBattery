#define LILU_CUSTOM_IOKIT_INIT
#include <Library/plugin_start.cpp>
#include <IOKit/IOSMBusController.h>
#include <sys/sysctl.h>
#include "charger.h"

namespace {
const char *paths[] = {"/Library/Extensions/SMCBatteryManager.kext/Contents/MacOS/SMCBatteryManager"};
KernelPatcher::KextInfo battery {"ru.usrsse2.SMCBatteryManager", paths, arrsize(paths), {true}, {}, 0};
static int eventWord;
SYSCTL_INT(_debug, OID_AUTO, xy_charger_event, CTLFLAG_RD | CTLFLAG_LOCKED, &eventWord, 0, "SMBus charge sequence and inhibit bit");
static IOSMBusStatus (*original)(void *, IOSMBusRequest *);
static_assert(kIOSMBusProtocolWriteWord == 8, "Unexpected SMBus ABI");
static_assert(offsetof(IOSMBusRequest,transaction) == 0x30, "Unexpected request ABI");

IOSMBusStatus observe(void *controller, IOSMBusRequest *request) {
    auto t = request ? request->transaction : nullptr;
    int hold = t ? chargerRequest(t->address,t->command,t->protocol,t->sendDataCount,t->sendData) : -1;
    // The original can queue the request for completion. Never dereference it afterwards.
    auto status = original(controller,request);
    if (status == kIOSMBusStatusOK && hold >= 0) {
        int old = __atomic_load_n(&eventWord,__ATOMIC_RELAXED);
        int next;
        do {
            next = (old >= 0x7ffffffe ? 2 : (old & ~1) + 2) | hold;
        } while (!__atomic_compare_exchange_n(&eventWord,&old,next,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED));
    }
    return status;
}

void loaded(void *, KernelPatcher &patcher, size_t id, mach_vm_address_t base, size_t size) {
    if (id != battery.loadIndex || original) return;
    KernelPatcher::RouteRequest route {"__ZN18SMCSMBusController12startRequestEP14IOSMBusRequest",observe,original};
    if (patcher.routeMultipleLong(id,&route,1,base,size))
        sysctl_register_oid(&sysctl__debug_xy_charger_event);
    else {
        patcher.clearError();
        SYSLOG("xybus", "SMCBatteryManager observer unavailable");
    }
}
void begin() {
    if (!checkKernelArgument("-xybusoff") && lilu.onKextLoad(&battery,1,loaded) != LiluAPI::Error::NoError)
        SYSLOG("xybus", "could not register SMBus observer");
}
}
PluginConfiguration ADDPR(config) {
    xStringify(PRODUCT_NAME), parseModuleVersion(xStringify(MODULE_VERSION)), LiluAPI::AllowNormal,
    nullptr,0,nullptr,0,nullptr,0,KernelVersion::Tahoe,KernelVersion::Tahoe,begin
};
