#pragma once

#include <winnt.h>

#if defined(PLATFORM_UNIX)
// Implemented by opensf/threadpool/Work.cpp.
extern "C" {
void CloseThreadpool(PTP_POOL);
BOOL SetThreadpoolThreadMinimum(PTP_POOL, DWORD);
void SetThreadpoolThreadMaximum(PTP_POOL, DWORD);
PTP_WORK CreateThreadpoolWork(PTP_WORK_CALLBACK, void *, PTP_CALLBACK_ENVIRON);
void SubmitThreadpoolWork(PTP_WORK);
void WaitForThreadpoolWorkCallbacks(PTP_WORK, BOOL);
void CloseThreadpoolWork(PTP_WORK);
}
#endif
