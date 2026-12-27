// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"

import std;
import opensf.servicemodel.storage;

using namespace std;
using namespace Common;
using namespace Management::ImageStore;

GlobalWString Constants::NativeImageStoreSchemaTag = make_global<wstring>(L"fabric:ImageStore");
