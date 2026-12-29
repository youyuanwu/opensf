#pragma once

#if defined(PLATFORM_UNIX)
// Implemented by opensf/threadpool/Work.cpp.
using TP_CALLBACK_INSTANCE = struct _TP_CALLBACK_INSTANCE;
using TP_WORK = struct _TP_WORK;
using PTP_CALLBACK_INSTANCE = TP_CALLBACK_INSTANCE *;
using PTP_WORK = TP_WORK *;
using PTP_CALLBACK_ENVIRON = struct _TP_CALLBACK_ENVIRON_V3 *;
using PTP_WORK_CALLBACK = void (*)(PTP_CALLBACK_INSTANCE, void *, PTP_WORK);

extern "C" {
PTP_WORK CreateThreadpoolWork(PTP_WORK_CALLBACK, void *, PTP_CALLBACK_ENVIRON);
void SubmitThreadpoolWork(PTP_WORK);
void WaitForThreadpoolWorkCallbacks(PTP_WORK, int);
void CloseThreadpoolWork(PTP_WORK);
}
#else
#include <windows.h>
#endif
