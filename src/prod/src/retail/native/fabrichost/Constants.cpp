// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace FabricHost;

std::wstring const Constants::ServiceName = L"FabricHostSvc";
std::wstring const Constants::ServiceDisplayName = L"Fabric Host Service";

std::wstring const Constants::CommandLineOptionService = L"--service";
std::wstring const Constants::CommandLineOptionServiceShort = L"-s";
std::wstring const Constants::CommandLineOptionConsole = L"--console";
std::wstring const Constants::CommandLineOptionActivateHidden = L"--activatehidden";
std::wstring const Constants::CommandLineOptionActivateHiddenShort = L"-activatehidden";
std::wstring const Constants::CommandLineOptionSkipFabricSetup = L"--skipfabricsetup";
std::wstring const Constants::CommandLineOptionSkipFabricSetupShort = L"-skipfabricsetup";
std::wstring const Constants::CommandLineOptionConsoleShort = L"-c";
std::wstring const Constants::CommandLineOptionInstall = L"--install";
std::wstring const Constants::CommandLineOptionInstallShort = L"-i";
std::wstring const Constants::CommandLineOptionUninstall = L"--uninstall";
std::wstring const Constants::CommandLineOptionUninstallShort = L"-u";
std::wstring const Constants::CommandLineOptionHelp = L"--help";
std::wstring const Constants::CommandLineOptionHelpShort = L"-h";
