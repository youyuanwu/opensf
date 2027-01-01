#include "Common/Atomics.h"
#include "Common/Win32Types.h"
#include "Transport/SecurityStatus.h"

import std;
import opensf.win32.scalars;

static_assert(sizeof(Common::atomic_long::value_type) == sizeof(LONG));
static_assert(std::is_same_v<Common::Win32Long, LONG>);
static_assert(std::is_same_v<Common::Win32ULong, ULONG>);
static_assert(std::is_same_v<Common::Win32ULong, DWORD>);
static_assert(std::is_same_v<Common::SfStatus, NTSTATUS>);
static_assert(std::is_same_v<Common::SfResult, HRESULT>);
static_assert(std::is_same_v<Transport::SecurityStatus, LONG>);
