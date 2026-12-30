module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>

export module opensf.fabriccommon.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;

export extern "C++" {
#include "midl-FabricCommon_.h"
}
