// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.transport.messages;

using namespace Transport;
using namespace Common;

ClaimsMessage::ClaimsMessage()
{
}

ClaimsMessage::ClaimsMessage(std::wstring const & claims) : claims_(claims)
{
}

void ClaimsMessage::WriteTo(TextWriter & w, FormatOptions const &) const
{ 
    w.Write("{0}", claims_);
}

std::wstring const & ClaimsMessage::Claims() const
{
    return claims_;
}

MessageUPtr ClaimsMessage::CreateClaimsMessage(std::wstring const& claims)
{
    return std::make_unique<Message>(ClaimsMessage(claims));
}
