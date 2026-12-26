// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

// PAL, serialization, tracing and error handling have ordering dependencies.
#pragma warning(push)
#pragma warning(disable: 4201) // nameless struct/union
#include <ntdef.h>
#include <nt.h>
#include <ntrtl.h>
#include <bldver.h>
#include <ntrtl_x.h>
#include <nturtl.h>
#include <ntregapi.h>
#pragma warning(pop)

#include <winsock2.h>
#include <windef.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <psapi.h>

#undef max
#undef min

namespace Common
{
    struct NOTHROW {};
    struct NOCLEAR {};
}

#include <wincrypt.h>

#if defined(PLATFORM_UNIX)

#include <sal.h>
#include <aio.h>
#include <pwd.h>
#include <grp.h>
#include <sys/epoll.h>
#include <signal.h>
#include "PAL.h"

#undef __in    // is used in stdlib
#undef __out   // is used in stdlib
#undef __null  // is used in stdlib

#else

#include <KtmW32.h>
typedef int pid_t;

#endif

#include <algorithm>
#include <deque>
#include <functional>
#include <exception>
#include <list>
#include <map>
#include <iterator>
#include <unordered_set>
#include <unordered_map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <initializer_list>

#if defined(PLATFORM_UNIX)
#define __in
#define __out
#define __null 0

// Keep the legacy unqualified names without bringing std::byte into the RPC headers.
using std::enable_shared_from_this;
using std::move;
using std::shared_ptr;
using std::string;
using std::vector;
using std::wstring;
#endif

#include <strsafe.h>
#include <Unknwn.h>
#include <windows.h>
#if !defined(PLATFORM_UNIX)
#include <Softpub.h>
#include <wincrypt.h>
#include <wintrust.h>
#endif
#include <evntprov.h>
#include <evntrace.h>
#include <lm.h>
#include <pdh.h>
#include <pla.h>
#include <comutil.h>
#include <profinfo.h>
#include <userenv.h>
#include <sddl.h>
#include <accctrl.h>
#include <aclapi.h>
#include <fwpvi.h>
#include <fwpmu.h>
#include <fwpmtypes.h>
#include <xmllite.h>
#include <Shlwapi.h>
#include <shlobj.h>
#include <system_error>
#include <limits>
#include <tuple>
#include <locale>

#include <perflib.h>
#include "FabricTypes.h"
#include "resources/Resources.h"
#include "Common/WinErrorCategory.h"
#include "Common/macro.h"
#include "Common/Types.h"
#include "Common/TextWriter.h"
#include "serialization/inc/Serialization.h"
#include "ServiceModel/federation/Lease.h"
#include "Common/LogLevel.h"
#include "Common/TraceKeywords.h"
#include "Common/TraceChannelType.h"
#include "Common/TraceTaskCodes.h"
#include "Common/TraceFilterDescription.h"
#include "Common/TraceSinkFilter.h"
#include "Common/FabricSerializationHelper.h"
#include "Common/TimeSpan.h"
#include "Common/DateTime.h"
#include "Common/StopwatchTime.h"
#include "Common/Utility.h"
#include "Common/VariableArgument.h"
#include "Common/Parse.h"
#include "Common/StringUtility.h"
#include "Common/IConfigUpdateSink.h"
#include "Common/TraceSinkType.h"
#include "Common/Serialization.h"
#include "Common/Guid.h"
#include "Common/Throw.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/TraceManifestGenerator.h"
#include "Common/RwLock.h"
#include "Common/Trace.h"
#include "Common/TraceTextFileSink.h"
#include "Common/TraceEvent.h"
#include "Common/TextTraceWriter.h"
#include "Common/ConfigStore.h"
#include "Common/SecureString.h"
#include "Common/FabricCodeVersion.h"
#include "Common/FabricConfigVersion.h"
#include "Common/FabricVersion.h"
#include "Common/FabricVersionInstance.h"
#include "Common/TraceEventContext.h"
#include "Common/ExtendedEventMetadata.h"
#include "Common/TraceEventWriter.h"
#include "Common/ThreadErrorMessages.h"
#include "Common/ErrorCodeValue.h"
#include "Common/ErrorCode.h"
#include "Common/X509StoreLocation.h"
#include "Common/Config.h"
#include "Common/AssertWF.h"
#include "Common/ITextWritable.h"
#include "Common/TextWritableTypes.h"
