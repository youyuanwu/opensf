// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.management;

using namespace Common;

using namespace Management::CentralSecretService;

std::wstring const ServiceModelConstants::SecretResourceNameSeparator(L"::");
std::wstring const ServiceModelConstants::SecretResourceNameFormat(L"{0}" + ServiceModelConstants::SecretResourceNameSeparator + L"{1}");