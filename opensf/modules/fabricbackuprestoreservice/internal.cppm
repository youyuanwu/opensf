module;

#include <rpcndr.h>
#include <Unknwn.h>
#include <FabricCommon.h>
#include <FabricTypes_.h>
#include <FabricRuntime_.h>
#include <FabricClient_.h>

export module opensf.fabricbackuprestoreservice.internal;
export import opensf.fabriccommon;
export import opensf.fabrictypes.internal;
export import opensf.fabricruntime.internal;
export import opensf.fabricclient.internal;

export extern "C++" {
#include "midl-FabricBackupRestoreService_.h"
}
