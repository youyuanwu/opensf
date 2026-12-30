module;

#include <FabricCommon_.h>

export module opensf.common.internal;
export import opensf.common.contracts;

export using ::FabricClearLastErrorMessage;
export using ::FabricGetConfigStore;
export using ::FabricGetConfigStoreEnvironmentVariable;
export using ::FabricGetCrashLeasingApplicationCallback;
export using ::FabricGetLastErrorMessage;
export using ::FabricSetCrashLeasingApplicationCallback;
export using ::FabricSetLastErrorMessage;
export using ::IFabricConfigStore;
export using ::IFabricConfigStore2;
export using ::IFabricConfigStoreUpdateHandler;
export using ::IFabricStringMapResult;
export using ::IID_IFabricConfigStore;
export using ::IID_IFabricConfigStore2;
export using ::IID_IFabricConfigStoreUpdateHandler;
export using ::IID_IFabricStringMapResult;
