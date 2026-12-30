module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricRuntime.h>
#include <FabricTypes_.h>

export module opensf.fabricruntime.internal;
export import opensf.fabriccommon;
export import opensf.fabricruntime;
export import opensf.fabrictypes.internal;

export extern "C++" {
#include "midl-FabricRuntime_.h"
}
