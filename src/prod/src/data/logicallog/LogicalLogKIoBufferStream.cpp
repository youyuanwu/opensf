// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogicalLogKIoBufferStream.h"

import std;

using namespace Data::Log;

LogicalLogKIoBufferStream::LogicalLogKIoBufferStream() {}

LogicalLogKIoBufferStream::LogicalLogKIoBufferStream(
    /* [in] */ KIoBuffer& underlyingIoBuffer,
    /* [in] */ std::uint32_t initialOffset) :
    KIoBufferStream(underlyingIoBuffer, initialOffset),
    underlyingIoBuffer_(&underlyingIoBuffer)
{
}

bool
LogicalLogKIoBufferStream::Reuse(
    /* [in] */ KIoBuffer& underlyingIoBuffer,
    /* [in] */ std::uint32_t initialOffset)
{
    underlyingIoBuffer_ = &underlyingIoBuffer;
    return KIoBufferStream::Reuse(underlyingIoBuffer, initialOffset);
}
