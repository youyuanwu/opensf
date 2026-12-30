module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>
#include <FabricRuntime.h>

export module opensf.fabricinfrastructureservice.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;
export import opensf.fabricruntime;

export extern "C++" {
#include "midl-FabricInfrastructureService_.h"
}
