// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <cstdint>

namespace Management
{
    namespace InfrastructureService
    {
        class ReportTaskMessageBody : public ServiceModel::ClientServerMessageBody
        {
        public:
            ReportTaskMessageBody() : taskId_(), instanceId_(0) { }

            ReportTaskMessageBody(std::wstring const & taskId, std::uint64_t instanceId) : taskId_(taskId), instanceId_(instanceId) { }

            __declspec(property(get=get_TaskId)) std::wstring const & TaskId;
            __declspec(property(get=get_InstanceId)) std::uint64_t InstanceId;

            std::wstring const & get_TaskId() const { return taskId_; }
            std::uint64_t get_InstanceId() const { return instanceId_; }

            FABRIC_FIELDS_02(taskId_, instanceId_);

        private:
            std::wstring taskId_;
            std::uint64_t instanceId_;
        };
    }
}
