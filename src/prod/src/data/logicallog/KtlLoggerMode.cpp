// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import opensf.data.log;

using namespace Data::Log;

bool Data::Log::IsValidKtlLoggerMode(/* [in] */ KtlLoggerMode const & ktlLoggerMode)
{
    return ktlLoggerMode == KtlLoggerMode::Default || ktlLoggerMode == KtlLoggerMode::InProc || ktlLoggerMode == KtlLoggerMode::OutOfProc;
}
