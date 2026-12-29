// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Common;
using namespace Data::Utilities;
using namespace Data::TStore;


FilePropertySection::FilePropertySection()
{
}

FilePropertySection::~FilePropertySection()
{
}

void FilePropertySection::Write(BinaryWriter&)
{
    // Base class has no properties to write.
}

void FilePropertySection::ReadProperty(
    BinaryReader& reader,
    std::uint32_t property,
    std::uint32_t valueSize)
{
    static_cast<void>(property);

    // Unknown property - skip over the value.
    reader.Position += valueSize;
}
