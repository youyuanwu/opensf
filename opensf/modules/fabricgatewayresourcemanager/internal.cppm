module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>

export module opensf.fabricgatewayresourcemanager.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;

export extern "C++" {
#include "midl-FabricGatewayResourceManager_.h"
}
