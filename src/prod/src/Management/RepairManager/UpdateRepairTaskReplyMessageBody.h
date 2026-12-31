// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <cstdint>

namespace Management
{
    namespace RepairManager
    {
        class UpdateRepairTaskReplyMessageBody : public ServiceModel::ClientServerMessageBody
        {
        public:
            UpdateRepairTaskReplyMessageBody() : commitVersion_(0) { }

            UpdateRepairTaskReplyMessageBody(std::int64_t commitVersion) : commitVersion_(commitVersion) { }

            __declspec(property(get=get_CommitVersion)) std::int64_t CommitVersion;

            std::int64_t get_CommitVersion() { return commitVersion_; }

            FABRIC_FIELDS_01(commitVersion_);

        private:
            std::int64_t commitVersion_;
        };
    }
}
