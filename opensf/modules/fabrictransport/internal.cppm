module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>

export module opensf.fabrictransport.internal;
export import opensf.fabriccommon;

export extern "C++" {
#include "midl-FabricTransport_.h"
}
