module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricTypes.h>
#include <FabricCommon.h>
#include <FabricRuntime.h>

export module opensf.fabricdata.internal;
export import opensf.fabrictypes;
export import opensf.fabriccommon;
export import opensf.fabricruntime;

export extern "C++" {
#include "midl-FabricData_.h"
}
