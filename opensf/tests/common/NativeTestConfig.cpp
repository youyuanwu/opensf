#include <memory>
#include <string>
#include "Common/Environment.h"
#include "Common/FabricEnvironment.h"
#include "Common/File.h"
#include "Common/FileConfigStore.h"
#include "Common/Global.h"
#include "Common/ComBaseImports.h"

import opensf.fabriccommon.internal;
import opensf.win32.errors;
import opensf.common.com.config;

using namespace Common;

static std::wstring const & TestConfigPath()
{
    static auto const path = Environment::GetExecutableFileName() + L".exe.cfg";
    return path;
}

// The standalone test host uses the file store, without the cluster manifest loader.
HRESULT FabricGetConfigStore(
    REFIID riid, IFabricConfigStoreUpdateHandler * handler, void ** result)
{
    if (!result) { return E_POINTER; }

    if (!File::Exists(TestConfigPath())) { return opensf::win32::FromWin32(opensf::win32::FileNotFound); }
    static auto settings = std::make_shared<FileConfigStore>(TestConfigPath());
    ComPointer<IFabricConfigStoreUpdateHandler> updateHandler;
    if (handler) { updateHandler.SetAndAddRef(handler); }
    auto store = make_com<ComConfigStore>(settings, updateHandler);
    return store->QueryInterface(riid, result);
}

HRESULT FabricGetConfigStoreEnvironmentVariable(IFabricStringResult ** name, IFabricStringResult ** value)
{
    if (!name || !value) { return E_POINTER; }

    *name = make_com<ComStringResult, IFabricStringResult>(*FabricEnvironment::FileConfigStoreEnvironmentVariable).DetachNoRelease();
    *value = make_com<ComStringResult, IFabricStringResult>(TestConfigPath()).DetachNoRelease();
    return S_OK;
}
