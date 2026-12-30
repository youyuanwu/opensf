module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>
#include <FabricRuntime.h>
#include <FabricClient_.h>

export module opensf.fabricupgradeorchestrationservice.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;
export import opensf.fabricruntime;
export import opensf.fabricclient.internal;

export extern "C++" {
#include "midl-FabricUpgradeOrchestrationService_.h"
}
