// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/RealConsole.Linux.h"
#include "Common/ProcessTerminationService.h"
#include "StatelessHostTypes.h"
#if defined(PLATFORM_UNIX)
#include "retail/native/ShutdownSignal.h"
#include <sys/stat.h>
#endif

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;
using namespace FabricTypeHost;


GlobalWString HelpOption1 = make_global<std::wstring>(L"/?");
GlobalWString HelpOption2 = make_global<std::wstring>(L"-?");
GlobalWString TypeOption1 = make_global<std::wstring>(L"/type:");
GlobalWString TypeOption2 = make_global<std::wstring>(L"-type:");

std::shared_ptr<StatelessServiceTypeHost> host_;
RealConsole console_;

void PrintUsage()
{
    console_.WriteLine();
    console_.WriteLine("Usage: FabricTypeHost.exe /type:<ServiceTypeName> [/type:<ServiceTypeName>]");
    console_.WriteLine();
}

bool OpenServiceHost()
{
    console_.WriteLine("Opening StatelessServiceTypeHost ...");

    auto error = host_->Open();
    if (!error.IsSuccess())
    {
        console_.WriteLine("Failed. ErrorCode={0}", error);
        return false;
    }

    console_.WriteLine("StatelessServiceTypeHost Opened, waiting for Microsoft Azure Service Fabric to place services ...");
    console_.WriteLine("Press [Enter] to exit.");
    return true;
}

bool CloseServiceHost()
{
    console_.WriteLine("Closing StatelessServiceTypeHost ...");
    auto error = host_->Close();
    if (!error.IsSuccess())
    {
        console_.WriteLine("Failed. ErrorCode={0}", error);
        return false;
    }
    else
    {
        console_.WriteLine("StatelessServiceTypeHost Closed.");
    }

    return true;
}

#if !defined(PLATFORM_UNIX)

bool ParseArguments(/* [in] */ int argc, /* [in][size_is(argc)] */ wchar_t* argv[], /* [out] */ std::vector<std::wstring> & typesToHost)
{
	if (argc < 2)
	{
		PrintUsage();
		return false;
	}

	std::wstring argument = std::wstring(argv[1]);
	if ((StringUtility::CompareCaseInsensitive(argument, *HelpOption1) == 0) ||
		(StringUtility::CompareCaseInsensitive(argument, *HelpOption2) == 0))
	{
		PrintUsage();
		return false;
	}

	for (int i = 1; i < argc; i++)
	{
		argument = std::wstring(argv[i]);
		if (StringUtility::StartsWithCaseInsensitive(argument, *TypeOption1) ||
			StringUtility::StartsWithCaseInsensitive(argument, *TypeOption2))
		{
			std::wstring value = argument.substr(TypeOption1->size());
			if (!value.empty())
			{
				typesToHost.push_back(value);
			}
		}
		else
		{
			// unknown argument
			return false;
		}
	}

	return !typesToHost.empty();
}

BOOL WINAPI CtrlHandler(DWORD fdwCtrlType)
{
    switch (fdwCtrlType)
    {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
        CloseServiceHost();
        ProcessTerminationService::ExitWithCode(ERROR_CONTROL_C_EXIT);

    default:
        return FALSE;
    }
}

int __cdecl wmain(int argc, /* [in][size_is(argc)] */ wchar_t* argv[])
{
    HeapSetInformation(GetProcessHeap(), HeapEnableTerminationOnCorruption, NULL, 0);

    ::FabricDisableIpcLeasing(); 

    std::vector<std::wstring> typesToHost;
    auto success = ParseArguments(argc, argv, typesToHost);
    if (!success) return -1;

    host_ = std::make_shared<StatelessServiceTypeHost>(std::move(typesToHost));
    success = OpenServiceHost();
    if (!success) return -1;
    SetConsoleCtrlHandler(CtrlHandler, true);

    wchar_t singleChar;
    std::wcin.getline(&singleChar, 1);

    success = CloseServiceHost();
    if (!success) return -1;

    return 0;
}


#else

bool ParseArguments(/* [in] */ int argc, char* argv[], /* [out] */ std::vector<std::wstring> & typesToHost)
{
    if (argc < 2)
    {
        PrintUsage();
        return false;
    }

    std::string arg = argv[1];
    std::wstring argument;
    StringUtility::Utf8ToUtf16(arg, argument);
    if ((StringUtility::CompareCaseInsensitive(argument, *HelpOption1) == 0) ||
        (StringUtility::CompareCaseInsensitive(argument, *HelpOption2) == 0))
    {
        PrintUsage();
        return false;
    }
    for(int i = 1; i < argc; i++)
    {
        arg = argv[i];
        StringUtility::Utf8ToUtf16(arg, argument);
        if (StringUtility::StartsWithCaseInsensitive(argument, *TypeOption1) ||
            StringUtility::StartsWithCaseInsensitive(argument, *TypeOption2))
        {
            std::wstring value = argument.substr(TypeOption1->size());
            if (!value.empty())
            {
                typesToHost.push_back(value);
            }
        }
        else
        {
            // unknown argument
            return false;
        }
    }

    return !typesToHost.empty();
}

int main(int argc, char* argv[])
{
    ::FabricDisableIpcLeasing(); 

    std::vector<std::wstring> typesToHost;
    auto success = ParseArguments(argc, argv, typesToHost);
    if (!success) return -1;

    if (!ShutdownSignal::Install())
    {
        perror("FabricTypeHost shutdown handler");
        return EXIT_FAILURE;
    }

    umask(0002);

    host_ = std::make_shared<StatelessServiceTypeHost>(std::move(typesToHost));
    success = OpenServiceHost();
    if (!success) return -1;
        
    if (!ShutdownSignal::Wait())
    {
        perror("FabricTypeHost shutdown wait");
        CloseServiceHost();
        return EXIT_FAILURE;
    }

    success = CloseServiceHost();
    if (!success) return -1;

    return 0;
}

#endif
