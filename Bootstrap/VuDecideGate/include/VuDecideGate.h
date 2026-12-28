//
//  VuDecideGate.h
//  VuDecideGate
//
//  The only piece of the Decide module that must be readable before the Swift runtime and before the main SDK:
//  "is this launch killed?" and "is this process quiet?". Plain C/ObjC, no dependencies, safe to call from a
//  `+load`, a constructor or a swizzle, from any thread.
//
//  - Killed launch: a kill marker file existed when the process first asked. Fail-closed: the file only has to
//    exist, so a corrupt or unreadable marker still means killed.
//  - Quiet: a kill arrived during this process. Hooks that are already installed turn into pass-through calls.
//

#ifndef VuDecideGate_h
#define VuDecideGate_h

#import <Foundation/Foundation.h>
#import "VuDecideGuard.h"

NS_ASSUME_NONNULL_BEGIN

/// Directory that holds every file the Decide module writes (Application Support/VuDecide). Not created here.
FOUNDATION_EXPORT NSString *_Nullable vu_decide_directory(void);

/// Full path of the kill marker. Its existence alone means "killed".
FOUNDATION_EXPORT NSString *_Nullable vu_decide_kill_marker_path(void);

/// True when the marker exists right now.
FOUNDATION_EXPORT BOOL vu_decide_kill_marker_exists(void);

/// Plain-C answer for C sources (no ObjC types): 1 when this launch is killed. Same value as `vu_decide_is_killed_launch`.
FOUNDATION_EXPORT int vu_decide_killed_launch_flag(void);

/// True when the marker existed the first time this was called in the process. The answer never changes for the
/// life of the process, so every entry point agrees on whether this launch installs anything.
FOUNDATION_EXPORT BOOL vu_decide_is_killed_launch(void);

/// Asks the disk again. Only for an app update, which deletes the kill state of the old version after the answer for
/// this launch was already given.
FOUNDATION_EXPORT void vu_decide_recheck_killed_launch(void);

/// True after a kill signal was handled in this process. One atomic load.
FOUNDATION_EXPORT BOOL vu_decide_is_quiet(void);

/// Plain-C answer for C sources, safe in a signal handler: 1 when this process is quiet.
FOUNDATION_EXPORT int vu_decide_quiet_flag(void);

/// Sets the quiet flag (idempotent).
FOUNDATION_EXPORT void vu_decide_set_quiet(void);

/// Clears the quiet flag (recovery, at a new session).
FOUNDATION_EXPORT void vu_decide_clear_quiet(void);

/// Records a fault inside the SDK (PRD v1.7, NFR Safety): the process goes quiet, the fault is counted so the next
/// Decide check reports `fault=1`, and one line is appended to `fault.log` in the Decide directory (best effort).
/// `where` is a short label such as the fault point or the exception name. Safe from any thread.
FOUNDATION_EXPORT void vu_decide_note_fault(const char *where);

/// Called by `vu_decide_note_fault`, after the gate is closed, on the thread that faulted. One handler: the last one
/// set wins. This is how a fault in a hook reaches the Decide controller, which stops the SDK's threads.
FOUNDATION_EXPORT void vu_decide_set_fault_handler(dispatch_block_t _Nullable handler);

/// Number of faults recorded in this process.
FOUNDATION_EXPORT int vu_decide_fault_count(void);

/// True when consent allows the main SDK to capture. The Decide module sets it; nothing is read from the disk here.
FOUNDATION_EXPORT BOOL vu_decide_consent_allows_capture(void);

/// The one first-line check for hooks and public calls: not a killed launch, not quiet, and consent allows capture.
/// Plain C, atomic loads only, safe from any thread.
FOUNDATION_EXPORT BOOL vu_decide_capture_allowed(void);

/// 0 withholds consent, 1 grants it, -1 is "not known yet" (allowed). For the Decide module and for tests.
FOUNDATION_EXPORT void vu_decide_set_consent(int state);

/// Called after a flag behind `vu_decide_capture_allowed` changes value: the quiet flag (kill, opt-out, fault,
/// recovery), consent, or the killed-launch answer after an app update. On the thread that changed it, never from a
/// signal handler. The caller may hold locks of the Decide module, so the handler must return at once and must not call
/// the module: hand the work to a queue. One handler: the last one set wins. The SDK uses it to tell listeners whether
/// it records.
FOUNDATION_EXPORT void vu_decide_set_capture_change_handler(dispatch_block_t _Nullable handler);

/// Early start (PRD v1.7 §3.7, ADR R1-06 option B2). Before `main()` the SDK may install its hooks and crash handlers,
/// but only when everything the Decide module stored from earlier launches allows it. Reads the saved state only:
/// no network, and the one thing it writes is its own early-start counter.
///
/// Returns NULL when an early start is allowed for the app described by `info` (the main bundle's Info.plist), else
/// a short reason: "killed", "first_launch", "updated", "build_files", "consent", "crash_loop" or "early_unfinished".
/// No side effects. Allowed only when ALL of these hold:
/// - the kill marker is absent;
/// - `versions.json` exists and holds this app version and build (a first launch after install or update is not early);
/// - `build_files_usable` exists: the last launch of this version found usable Decide build files;
/// - consent (`VuConsentMode`): REQUIRED, or any value but NOT_REQUIRED, needs a stored `telemetry: true` for the
///   consent version named by `VuConsentVersion`; NOT_REQUIRED needs a readable record that is not opted out, or no record;
/// - `crash_loop_guard.json` holds fewer than 2 unfinished launches;
/// - `early_start.count` holds fewer than 2 early starts that never finished.
FOUNDATION_EXPORT const char *_Nullable vu_decide_early_start_refusal(NSDictionary<NSString *, id> *_Nullable info);

/// The one answer every pre-main install site uses. Asks `vu_decide_early_start_refusal` for the main bundle once per
/// process, adds one to the early-start counter before saying yes (a counter that cannot be written is a no), and
/// starts the clock that clears the counter. The answer never changes for the life of the process.
FOUNDATION_EXPORT BOOL vu_decide_early_start_allowed(void);

/// Plain-C answer for C sources: 1 when `vu_decide_early_start_allowed`.
FOUNDATION_EXPORT int vu_decide_early_start_flag(void);

/// YES when this process was allowed to start early. Asks nothing and counts nothing: NO when nobody asked the gate yet.
FOUNDATION_EXPORT BOOL vu_decide_started_early(void);

/// The launch finished: the process reached its first foreground, or an early start lived long enough.
/// - It started early: clears the counter.
/// - The counter alone refused it: sets the counter to one below the limit, so the next launch gets one more try.
/// - Anything else: does nothing.
/// Idempotent.
FOUNDATION_EXPORT void vu_decide_early_start_finished(void);

/// Tests only: `vu_decide_early_start_allowed` for a made-up Info.plist (the answer is cached, so reset first).
FOUNDATION_EXPORT BOOL vu_decide_early_start_allowed_for_testing(NSDictionary<NSString *, id> *info);

/// Tests only: redirects the directory (nil restores the default) and resets the cached launch answer and the quiet flag.
FOUNDATION_EXPORT void vu_decide_reset_for_testing(NSString *_Nullable directory);

NS_ASSUME_NONNULL_END

#endif /* VuDecideGate_h */
