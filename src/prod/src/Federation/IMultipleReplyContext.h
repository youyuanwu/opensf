// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Federation
{
    struct IMultipleReplyContext
    {
        virtual Common::AsyncOperationSPtr BeginReceive(Common::TimeSpan timeout, Common::AsyncCallback const & callback, Common::AsyncOperationSPtr const & parent) = 0;

        // empty message if all replies have been received
        virtual Common::ErrorCode EndReceive(Common::AsyncOperationSPtr const & operation, Transport::MessageUPtr & message, NodeInstance & replySender) = 0;

        // Success or broadcast failed
        virtual void Close() = 0;

        virtual ~IMultipleReplyContext() {};
    };
}
