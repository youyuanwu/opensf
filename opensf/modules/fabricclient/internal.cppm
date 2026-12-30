module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricClient.h>
#include <FabricTypes_.h>

export module opensf.fabricclient.internal;
export import opensf.fabriccommon;
export import opensf.fabricclient;
export import opensf.fabrictypes.internal;

export extern "C++" {
#include "midl-FabricClient_.h"
}
