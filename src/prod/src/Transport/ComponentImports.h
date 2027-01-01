#pragma once

#ifdef PLATFORM_UNIX
#include <netinet/in.h>
#else
#include <winsock2.h>
#endif
#include <unordered_map>
#include "Common/ComponentImports.h"
#include "Common/TraceEventMacros.h"
#include "Common/TracePointer.h"

import opensf.servicemodel.security;
