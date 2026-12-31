// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include "Constants.h"
#include "Common/Directory.h"
#include "Common/Global.h"
#include "Common/Path.h"
#include "Common/StringUtility.h"

#include "EseStoreTestHelper.h"

import std;
import opensf.common.tracing;

using namespace Common;

namespace Naming
{
    namespace TestHelper
    {
        Common::GlobalWString EseStoreTestHelper::EseDirectoryPrefix = Common::make_global<std::wstring>(L"EseStoreTestFiles_");

        void EseStoreTestHelper::CreateDirectories(int count)
        {
            for (int ix = 0; ix < count; ++ix)
            {
                Directory::Create(GetEseDirectory(ix));
            }
        }

        void EseStoreTestHelper::DeleteDirectories(int count)
        {
            bool succeeded = false;
            int attempts = 0;
            while (!succeeded && attempts < 10)
            {
                succeeded = true;
                ++attempts;
                for (int ix = 0; ix < count; ++ix)
                {
                    std::wstring directory = GetEseDirectory(ix);

                    if (Directory::Exists(directory))
                    {
                        Trace.WriteInfo(Constants::TestSource, "Deleting directory '{0}'", directory);

                        auto error = Directory::Delete(directory, true);
                        if(!error.IsSuccess())
                        {
                            Trace.WriteWarning(Constants::TestSource, "Couldn't delete directory '{0}' due to {1}", directory, error);
                            succeeded = false;
                            std::this_thread::sleep_for(std::chrono::seconds(2));
                            break;
                        }
                    }
                }
            }
        }

        std::wstring EseStoreTestHelper::GetEseDirectory(int index)
        {
            std::wstring directory;
            StringWriter writer(directory);
            writer.Write(EseDirectoryPrefix);
            writer.Write(index);
            //writer.Write(L"\\");

            std::wstring rootPath;
            Environment::GetEnvironmentVariable(
                std::wstring(L"TEMP"),
                rootPath,
                Environment::GetExecutablePath());

            return Path::Combine(rootPath, directory);
        }
    }
}
