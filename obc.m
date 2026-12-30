#import <Foundation/Foundation.h>
#include <dlfcn.h>
#include <string.h>
#include "policy.h"

@protocol XYPowerReader
- (instancetype)initWithClientName:(NSString *)name;
- (BOOL)isOBCEngaged:(BOOL *)active chargeLimit:(NSUInteger *)target
    chargingOverrideAllowed:(BOOL *)canOverride withError:(NSError **)error;
@end

// Only query the PowerUI selector whose argument layout was verified on Intel Tahoe.
OBCState readOBC(void) {
    const OBCState unknown = {-1, -1};
    @autoreleasepool {
        @try {
            static id<XYPowerReader> reader;
            static dispatch_once_t once;
            dispatch_once(&once, ^{
                if (!dlopen("/System/Library/PrivateFrameworks/PowerUI.framework/PowerUI", RTLD_LOCAL|RTLD_LAZY)) return;
                Class cls = NSClassFromString(@"PowerUISmartChargeClient");
                SEL query = @selector(isOBCEngaged:chargeLimit:chargingOverrideAllowed:withError:);
                NSMethodSignature *sig = [cls instanceMethodSignatureForSelector:query];
                if (![cls instancesRespondToSelector:@selector(initWithClientName:)] ||
                    !sig || sig.numberOfArguments != 6 || strcmp(sig.methodReturnType, @encode(BOOL)) ||
                    strcmp([sig getArgumentTypeAtIndex:2], @encode(BOOL *)) ||
                    strcmp([sig getArgumentTypeAtIndex:3], @encode(NSUInteger *)) ||
                    strcmp([sig getArgumentTypeAtIndex:4], @encode(BOOL *)) ||
                    strcmp([sig getArgumentTypeAtIndex:5], "^@")) return;
                reader = [(id<XYPowerReader>)[cls alloc] initWithClientName:@"XYIntelBattery"];
            });
            if (!reader) return unknown;
            BOOL active = NO, canOverride = NO;
            NSUInteger target = NSUIntegerMax;
            NSError *error = nil;
            if (![reader isOBCEngaged:&active chargeLimit:&target chargingOverrideAllowed:&canOverride withError:&error]
                || error || target > 100) return unknown;
            return (OBCState){active ? 1 : 0, (int)target};
        } @catch (NSException *exception) {
            return unknown;
        }
    }
}
