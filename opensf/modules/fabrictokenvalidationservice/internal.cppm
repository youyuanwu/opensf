module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricCommon_.h>
#include <FabricRuntime.h>

export module opensf.fabrictokenvalidationservice.internal;
export import opensf.fabriccommon;
export import opensf.fabriccommon.internal;
export import opensf.fabricruntime;

export extern "C++" {
#include "midl-FabricTokenValidationService_.h"
}
