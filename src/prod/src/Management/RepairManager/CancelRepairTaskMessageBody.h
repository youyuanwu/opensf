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
        class CancelRepairTaskMessageBody : public ServiceModel::ClientServerMessageBody
        {
        public:
            CancelRepairTaskMessageBody()
                : taskId_()
                , version_(0)
                , requestAbort_(false)
                , scope_()
            {
            }
            
            __declspec(property(get=get_Scope)) RepairScopeIdentifierBaseConstSPtr Scope;
            __declspec(property(get=get_TaskId)) std::wstring const & TaskId;
            __declspec(property(get=get_Version)) std::int64_t Version;
            __declspec(property(get=get_RequestAbort)) bool RequestAbort;

            RepairScopeIdentifierBaseConstSPtr get_Scope() const { return scope_; }
            std::wstring const & get_TaskId() const { return taskId_; }
            std::int64_t get_Version() const { return version_; }
            bool get_RequestAbort() const { return requestAbort_; }

            void ReplaceScope(RepairScopeIdentifierBaseSPtr const & newScope) { scope_ = newScope; }

            Common::ErrorCode FromPublicApi(FABRIC_REPAIR_CANCEL_DESCRIPTION const & publicDescription)
            {
                if (publicDescription.Scope == NULL) { return Common::ErrorCodeValue::InvalidArgument; }
                auto error = RepairScopeIdentifierBase::CreateSPtrFromPublicApi(*publicDescription.Scope, scope_);
                if (!error.IsSuccess()) { return error; }

                auto const hr = Common::StringUtility::LpcwstrToWstring(
                    publicDescription.RepairTaskId,
                    false,
                    taskId_);
                if (hr < 0) { return Common::ErrorCode::FromHResult(hr); }

                version_ = static_cast<std::uint64_t>(publicDescription.Version);
                requestAbort_ = publicDescription.RequestAbort ? true : false;

                return Common::ErrorCode::Success();
            }

            FABRIC_FIELDS_04(scope_, taskId_, version_, requestAbort_);

            BEGIN_JSON_SERIALIZABLE_PROPERTIES()
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::Scope, scope_)
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::TaskId, taskId_)
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::Version, version_)
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::RequestAbort, requestAbort_)
            END_JSON_SERIALIZABLE_PROPERTIES()

        private:
            RepairScopeIdentifierBaseSPtr scope_;
            std::wstring taskId_;
            std::int64_t version_;
            bool requestAbort_;
        };
    }
}
