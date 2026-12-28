#pragma once

#include "../src/Threadpool/Interlock.h"

using KtlThreadpool::InterlockedCompareExchange;
using KtlThreadpool::InterlockedCompareExchange64;
using KtlThreadpool::InterlockedCompareExchangePointer;
using KtlThreadpool::InterlockedDecrement;
using KtlThreadpool::InterlockedDecrement64;
using KtlThreadpool::InterlockedExchange;
using KtlThreadpool::InterlockedExchange64;
using KtlThreadpool::InterlockedExchangeAdd;
using KtlThreadpool::InterlockedExchangeAdd64;
using KtlThreadpool::InterlockedExchangePointer;
using KtlThreadpool::InterlockedIncrement;
using KtlThreadpool::InterlockedIncrement64;
using KtlThreadpool::MemoryBarrier;

#define _InterlockedCompareExchange InterlockedCompareExchange
#define _InterlockedIncrement InterlockedIncrement
#define _InterlockedDecrement InterlockedDecrement
