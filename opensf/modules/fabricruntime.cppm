module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricTypes.h>
#include <FabricCommon.h>

export module opensf.fabricruntime;
export import opensf.fabrictypes;
export import opensf.fabriccommon;

export extern "C++" {
#include "midl-FabricRuntime.h"
}
