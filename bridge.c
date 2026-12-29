#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <sys/sysctl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "policy.h"

static const char *limitName = "debug.xingyao_charge_limit";
static volatile sig_atomic_t quitting;
static void finish(int signo) { (void)signo; quitting = 1; }

static int readInt(const char *name) {
    int value = -1;
    size_t size = sizeof(value);
    return sysctlbyname(name, &value, &size, NULL, 0) == 0 && size == sizeof(value) ? value : -1;
}

static int flag(io_service_t s, CFStringRef key) {
    CFTypeRef obj = IORegistryEntryCreateCFProperty(s, key, NULL, 0);
    if (!obj) return -1;
    int result = -1;
    if (CFGetTypeID(obj) == CFBooleanGetTypeID()) result = CFBooleanGetValue(obj);
    if (CFGetTypeID(obj) == CFNumberGetTypeID() && !CFNumberGetValue(obj, kCFNumberIntType, &result)) result = -1;
    CFRelease(obj);
    return result == 0 || result == 1 ? result : -1;
}

static int request(void) {
    io_service_t manager = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("AppleSmartBatteryManager"));
    io_service_t battery = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("AppleSmartBattery"));
    int inhibit = manager ? flag(manager, CFSTR("Charging Inhibited")) : -1;
    int ac = battery ? flag(battery, CFSTR("ExternalConnected")) : -1;
    if (manager) IOObjectRelease(manager);
    if (battery) IOObjectRelease(battery);
    if (ac != 1) return ac;
    return inhibit;
}

static bool apply(int before, int target) {
    if (readInt(limitName) != before) return false;
    int error = sysctlbyname(limitName, NULL, NULL, &target, sizeof(target));
    int actual = readInt(limitName);
    fprintf(stderr, "PMC2 %d -> %d, result %d, readback %d\n", before, target, error, actual);
    return actual == target;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--check")) {
        printf("BDVT=%d CH0C=%d hold=%d limit=%d (-1 表示未知或尚未收到请求)\n",
            readInt("debug.xy_bdvt"), readInt("debug.xy_ch0c"), request(), readInt(limitName));
        return 0;
    }
    if (argc != 1 || geteuid() != 0) return 1;
    signal(SIGTERM, finish);
    signal(SIGINT, finish);
    Policy p = {.previous = -1};
    while (!quitting) {
        int hold = request();
        if (hold < 0) p.previous = -1;
        if (hold >= 0 && (p.owned || hold)) {
            int current = readInt(limitName);
            int target = decide(&p, hold, current);
            if (target >= 0) {
                if (apply(current, target)) p.owned = target == 80;
                else { p.blocked = true; if (!quitting) sleep(60); }
            }
        } else if (!hold) { p.blocked = false; p.previous = 0; }
        if (!quitting) sleep(15);
    }
    if (p.owned) apply(80, 0);
    return 0;
}
