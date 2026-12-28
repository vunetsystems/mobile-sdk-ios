//
//  VuDecideGuard.h
//  VuDecideGate
//
//  The fail-safe boundary for Objective-C hooks (PRD v1.7, NFR Safety, SAF-02). Swift cannot catch an
//  Objective-C exception, so every swizzled method routes its SDK work through this one plain-ObjC function.
//
//  Implemented in R1-35 (#181).
//

#ifndef VuDecideGuard_h
#define VuDecideGuard_h

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Runs one hook.
///
/// Contract for R1-35:
/// 1. `body` (the SDK's own work) runs inside `@try`. If it raises, the exception is caught here, the process goes
///    quiet (`vu_decide_set_quiet`), and the fault is counted so the next Decide check reports `fault = 1`.
/// 2. `original` (the host app's implementation) then runs exactly once, outside the `@try`, whatever `body` did.
///    An exception from `original` is the host app's and is not caught.
/// 3. When capture is not allowed (killed launch, quiet, or no consent), `body` is skipped and only `original` runs.
///
/// Returns YES when `body` ran to its end, NO when it raised (or was skipped).
// Spelled as plain block types: `dispatch_block_t` imports into Swift as `@Sendable`, which a main-actor hook cannot pass.
FOUNDATION_EXPORT BOOL vu_decide_run_hook(void (NS_NOESCAPE ^body)(void), void (NS_NOESCAPE ^original)(void));

NS_ASSUME_NONNULL_END

#endif /* VuDecideGuard_h */
