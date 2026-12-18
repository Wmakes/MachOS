#pragma once
#include <errno.h>
#include <limits.h>
#include <sched.h>
#include <stdint.h>

namespace machos {
inline bool duration_ns(const timespec &time, uint64_t &ns) {
    constexpr uint64_t second = 1000000000;
    if (time.tv_sec < 0 || time.tv_nsec < 0 || time.tv_nsec >= second) return false;
    if (uint64_t(time.tv_sec) > (UINT64_MAX - uint64_t(time.tv_nsec)) / second) return false;
    ns = uint64_t(time.tv_sec) * second + uint64_t(time.tv_nsec);
    return true;
}
inline int encode_scheduling(int policy, const sched_param *param, uint64_t (&words)[6]) {
    if (!param) return EINVAL;
    if (policy != SCHED_OTHER && policy != SCHED_FIFO && policy != SCHED_RR && policy != SCHED_SPORADIC) return EINVAL;
    if (param->sched_priority < 0 || param->sched_priority > 99 ||
            (policy == SCHED_OTHER ? param->sched_priority != 0 : param->sched_priority == 0)) return EINVAL;
    words[0] = policy;
    words[1] = param->sched_priority;
    words[2] = words[3] = words[4] = words[5] = 0;
    if (policy == SCHED_SPORADIC) {
        if (param->sched_ss_low_priority < 1 || param->sched_ss_low_priority >= param->sched_priority ||
                !duration_ns(param->sched_ss_repl_period, words[3]) ||
                !duration_ns(param->sched_ss_init_budget, words[4]) ||
                !words[4] || words[4] > words[3] ||
                param->sched_ss_max_repl < 1 || param->sched_ss_max_repl > SS_REPL_MAX) return EINVAL;
        words[2] = param->sched_ss_low_priority;
        words[5] = param->sched_ss_max_repl;
    }
    return 0;
}
inline void decode_scheduling(const uint64_t (&words)[6], sched_param &param) {
    param = {};
    param.sched_priority = words[1];
    if (words[0] == SCHED_SPORADIC) {
        param.sched_ss_low_priority = words[2];
        param.sched_ss_repl_period = {static_cast<time_t>(words[3] / 1000000000), static_cast<long>(words[3] % 1000000000)};
        param.sched_ss_init_budget = {static_cast<time_t>(words[4] / 1000000000), static_cast<long>(words[4] % 1000000000)};
        param.sched_ss_max_repl = words[5];
    } else {
        // Supply a usable template for switching an existing scheduling
        // configuration to SCHED_SPORADIC. These fields are ignored by
        // the other policies; the application still chooses its priority.
        param.sched_ss_low_priority = 1;
        param.sched_ss_repl_period = {1, 0};
        param.sched_ss_init_budget = {0, 100000000};
        param.sched_ss_max_repl = SS_REPL_MAX;
    }
}
}
