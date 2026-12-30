// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "FileTypes.h"

import std;

using namespace Data::Utilities;

FileProperties::FileProperties()
    : KObject()
    , KShared()
{
}

FileProperties::~FileProperties()
{
}

void FileProperties::Write(/* [in] */ BinaryWriter & binaryWriter)
{
    static_cast<void>(binaryWriter);

    // Base class has no properties to write
}

void FileProperties::ReadProperty(
    /* [in] */ BinaryReader & reader,
    /* [in] */ KStringView const & property,
    /* [in] */ std::uint32_t valueSize)
{
    static_cast<void>(property);

    reader.Position = reader.get_Position() + static_cast<std::uint32_t>(valueSize);
}
