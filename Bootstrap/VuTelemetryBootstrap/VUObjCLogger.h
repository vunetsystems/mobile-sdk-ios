//
//  VUObjCLogger.h
//  VuTelemetryBootstrap
//
//  Unified Objective-C logging framework matching VULogger standards.
//

#ifndef VUObjCLogger_h
#define VUObjCLogger_h

#import <Foundation/Foundation.h>

// C-level disabled flag — set by vu_mark_sdk_disabled() and checked by VUObjCLogger.
// Callable from Swift via the VuTelemetryBootstrap module's public headers.
#ifdef __cplusplus
extern "C" {
#endif
void vu_mark_sdk_disabled(void);

// Pure gate decisions, split out so tests can drive them with debugBuild = 0.
// 1 if a VU_LOG call with this format string must be formatted and handed to the logger.
int vu_log_should_format(const char *format, int debugBuild, int exportEnabled, int sdkDisabled);
// 1 if the one-time "config_read" boot record must be built and logged.
int vu_log_should_emit_boot_record(int debugBuild, int exportEnabled);
#ifdef __cplusplus
}
#endif

typedef NS_ENUM(NSInteger, VULogLevel) {
    VULogLevelDebug,
    VULogLevelInfo,
    VULogLevelWarning,
    VULogLevelError
};

@interface VUObjCLogger : NSObject

+ (void)setExportDebugLogsEnabled:(BOOL)enabled;
+ (BOOL)exportDebugLogsEnabled;

+ (void)logWithLevel:(VULogLevel)level
           component:(NSString *)component
               event:(NSString *)event
             message:(NSString *)message
    additionalFields:(NSDictionary<NSString *, id> *)additionalFields;

+ (void)logWithFormat:(const char *)format, ... NS_FORMAT_FUNCTION(1, 2);

@end

#define VU_LOG(fmt, ...) [VUObjCLogger logWithFormat:(fmt), ##__VA_ARGS__]

#endif /* VUObjCLogger_h */
