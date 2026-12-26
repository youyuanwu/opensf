// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/VersionRange.h"
#include "Common/CommonEventSource.h"
#include "Common/FabricSerializer.h"
#include "Common/Formatter.h"
#include "Common/IntegerTypes.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/TextWriter.h"

using namespace std;
using namespace Common;

INITIALIZE_SIZE_ESTIMATION( VersionRange )

void VersionRange::WriteTo(TextWriter& w, FormatOptions const&) const
{
    w.Write("[{0}, {1})", startVersion_, endVersion_);
}

void VersionRange::WriteToEtw(uint16 contextSequenceId) const
{
    CommonEventSource::Events->VersionRange(contextSequenceId, startVersion_, endVersion_);
}
