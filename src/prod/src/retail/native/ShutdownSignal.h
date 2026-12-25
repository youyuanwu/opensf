#pragma once

#include <cerrno>
#include <semaphore.h>
#include <signal.h>

// Notify the main thread; asynchronous Fabric shutdown is not signal-safe.
namespace ShutdownSignal
{
    inline sem_t requested;

    inline void Request(int)
    {
        int saved = errno;
        sem_post(&requested);
        errno = saved;
    }

    inline bool Install()
    {
        struct sigaction act = {};
        sigemptyset(&act.sa_mask);
        act.sa_handler = Request;
        return sem_init(&requested, 0, 0) == 0 &&
            sigaction(SIGINT, &act, nullptr) == 0 &&
            sigaction(SIGTERM, &act, nullptr) == 0;
    }

    inline bool Wait()
    {
        while (sem_wait(&requested) != 0)
        {
            if (errno != EINTR)
            {
                return false;
            }
        }
        return true;
    }
}
