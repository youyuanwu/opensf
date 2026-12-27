// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import opensf.transport.buffers;

namespace Transport
{
    ByteBique EmptyByteBique;
    extern const ByteBiqueRange EmptyByteBiqueRange(EmptyByteBique.begin(), EmptyByteBique.end(), false);
}
