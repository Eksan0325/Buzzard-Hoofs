#ifndef BUZZARD_THREAD_ATTR_HPP
#define BUZZARD_THREAD_ATTR_HPP

#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#include <sys/mman.h>

namespace buzzard::thread {

inline int setThreadSchedFIFO(unsigned int priority) {
    struct sched_param param; param.sched_priority = priority; return pthread_setschedparam(::pthread_self(), SCHED_FIFO, &param);
}
inline int setThreadSchedRR(unsigned int priority) {
    struct sched_param param; param.sched_priority = priority; return pthread_setschedparam(::pthread_self(), SCHED_RR, &param);
}
inline int setThreadSchedOther(unsigned int priority) {
    struct sched_param param; param.sched_priority = priority; return pthread_setschedparam(::pthread_self(), SCHED_OTHER, &param);
}

inline int setMemoryLock(unsigned int flags) {
    return mlockall(flags == 0 ? (MCL_CURRENT | MCL_FUTURE) : flags);
}

inline int bindCPU(const int* cpus, int count) noexcept {
    cpu_set_t cpu_setter;
    CPU_ZERO(&cpu_setter);
    for (int i = 0; i < count; ++i) { if (cpus[i] >= 0) CPU_SET(cpus[i], &cpu_setter); }
    return pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpu_setter);
}

inline void cpuRelax()  {
#if defined(__x86_64__)
    __builtin_ia32_pause();
#elif defined(__aarch64__)
    asm volatile("yield" ::: "memory");
#else
    std::atomic_signal_fence(std::memory_order_seq_cst);
#endif

}


}

#endif