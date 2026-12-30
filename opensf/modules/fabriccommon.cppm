module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricTypes.h>

export module opensf.fabriccommon;
export import opensf.fabrictypes;

export extern "C++" {
#include "midl-FabricCommon.h"
}
