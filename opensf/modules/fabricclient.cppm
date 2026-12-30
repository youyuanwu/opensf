module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricTypes.h>
#include <FabricCommon.h>

export module opensf.fabricclient;
export import opensf.fabrictypes;
export import opensf.fabriccommon;

export extern "C++" {
#include "midl-FabricClient.h"
}
