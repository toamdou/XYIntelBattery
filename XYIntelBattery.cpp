#include <VirtualSMCSDK/kern_vsmcapi.hpp>
#include <IOKit/pwr_mgt/RootDomain.h>
#include <sys/sysctl.h>

// VirtualSMC invokes update inside a simple lock. Never sleep or access PMC2 here.
static int bdvt = -1, ch0c = -1;
SYSCTL_INT(_debug, OID_AUTO, xy_bdvt, CTLFLAG_RD | CTLFLAG_LOCKED, &bdvt, 0, "Last BDVT request");
SYSCTL_INT(_debug, OID_AUTO, xy_ch0c, CTLFLAG_RD | CTLFLAG_LOCKED, &ch0c, 0, "Last CH0C request");

class Request final : public VirtualSMCValue {
    int *state;
public:
    explicit Request(int *slot) : state(slot) {}
    SMC_RESULT update(const SMC_DATA *src) override {
        if (!src || src[0] > 1) return SmcBadParameter;
        data[0] = src[0];
        __atomic_store_n(state, int(src[0]), __ATOMIC_RELEASE);
        return SmcSuccess;
    }
};

class XYIntelBattery final : public IOService {
    OSDeclareDefaultStructors(XYIntelBattery)
    VirtualSMCAPI::Plugin plugin {"XYIntelBattery", 100, VirtualSMCAPI::Version};
    IONotifier *notifier;
    bool submitted = false;
    static bool submit(void *ctx, void *, IOService *smc, IONotifier *) {
        auto self = static_cast<XYIntelBattery *>(ctx);
        if (!smc || self->submitted) return false;
        auto ret = smc->callPlatformFunction(VirtualSMCAPI::SubmitPlugin, true, self, &self->plugin, nullptr, nullptr);
        if (ret != kIOReturnSuccess) return false;
        self->submitted = true;
        self->retain(); // VirtualSMC keeps the key storage for the entire boot.
        sysctl_register_oid(&sysctl__debug_xy_bdvt);
        sysctl_register_oid(&sysctl__debug_xy_ch0c);
        self->setProperty("KeysSubmitted", kOSBooleanTrue);
        return true;
    }
public:
    bool start(IOService *provider) override {
        if (!IOService::start(provider)) return false;
        constexpr auto rw = SMC_KEY_ATTRIBUTE_READ | SMC_KEY_ATTRIBUTE_WRITE;
        if (!VirtualSMCAPI::addKey(SMC_MAKE_IDENTIFIER('B','D','V','T'), plugin.data,
            VirtualSMCAPI::valueWithFlag(false, new Request(&bdvt), rw)) ||
            !VirtualSMCAPI::addKey(SMC_MAKE_IDENTIFIER('C','H','0','C'), plugin.data,
            VirtualSMCAPI::valueWithFlag(false, new Request(&ch0c), rw))) return false;
        notifier = VirtualSMCAPI::registerHandler(submit, this);
        if (!notifier && !submitted) return false;
        registerService();
        return true;
    }
};
OSDefineMetaClassAndStructors(XYIntelBattery, IOService)
