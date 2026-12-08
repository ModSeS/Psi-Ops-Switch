// newlib/libnx hooks the SDK runtime needs on Horizon.
#include <switch.h>

#include <cstdio>

// libsysbase's pthread_detach (std::thread::detach too) calls __syscall_thread_detach, which libnx leaves out.
// The detached runtime threads live for the process, so not reclaiming a finished one is fine.
extern "C" int __syscall_thread_detach(struct __pthread_t*) { return 0; }

// libnx's own exit returns into the loader inside this process with the guest threads still running and the
// guest's code aliases still mapped. End the process instead; Horizon releases its threads and memory.
extern "C" void NX_NORETURN __libnx_exit(int) {
    std::fflush(stdout);
    std::fflush(stderr);
    svcExitProcess();
}
