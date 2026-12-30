module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>

export module opensf.fabricservicecommunication.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;

export extern "C++" {
#include "midl-FabricServiceCommunication_.h"
}
