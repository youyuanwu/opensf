// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    class NodeDeactivationTaskId
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
        , public Common::ISizeEstimator
    {
        DEFAULT_COPY_CONSTRUCTOR(NodeDeactivationTaskId)
        DEFAULT_COPY_ASSIGNMENT(NodeDeactivationTaskId)

    public:

        NodeDeactivationTaskId();

        NodeDeactivationTaskId(
            std::wstring const& id,
            FABRIC_NODE_DEACTIVATION_TASK_TYPE type);

        NodeDeactivationTaskId(std::wstring const& batchId);

        NodeDeactivationTaskId(NodeDeactivationTaskId && other);

        NodeDeactivationTaskId & operator=(NodeDeactivationTaskId && other);

        virtual ~NodeDeactivationTaskId();

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_NODE_DEACTIVATION_TASK_ID & publicNodeDeactivationTaskId) const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_NODE_DEACTIVATION_TASK_ID const& publicNodeDeactivationTaskId);

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        FABRIC_FIELDS_02(
            id_,
            type_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::Id, id_);
            fields.Enum(Constants::NodeDeactivationTaskType, type_);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(id_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(type_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:

        std::wstring id_;
        FABRIC_NODE_DEACTIVATION_TASK_TYPE type_;
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class NodeDeactivationTask
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
        , public Common::ISizeEstimator
    {
        DEFAULT_COPY_CONSTRUCTOR(NodeDeactivationTask)
        DEFAULT_COPY_ASSIGNMENT(NodeDeactivationTask)

    public:
        NodeDeactivationTask();

        NodeDeactivationTask(
            NodeDeactivationTaskId const& taskId,
            FABRIC_NODE_DEACTIVATION_INTENT intent);

        NodeDeactivationTask(NodeDeactivationTask && other);

        NodeDeactivationTask & operator=(NodeDeactivationTask && other);

        virtual ~NodeDeactivationTask();

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_NODE_DEACTIVATION_TASK & publicNodeDeactivationTask) const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_NODE_DEACTIVATION_TASK const& publicNodeDeactivationTask);

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        FABRIC_FIELDS_02(
            taskId_,
            intent_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::NodeDeactivationTaskId, taskId_);
            fields.Enum(Constants::NodeDeactivationIntent, intent_);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(taskId_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(intent_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:

        NodeDeactivationTaskId taskId_;
        FABRIC_NODE_DEACTIVATION_INTENT intent_;
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class NodeDeactivationQueryResult
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
        , public Common::ISizeEstimator
    {
        DEFAULT_COPY_ASSIGNMENT(NodeDeactivationQueryResult)

    public:
        NodeDeactivationQueryResult();

        NodeDeactivationQueryResult(
            FABRIC_NODE_DEACTIVATION_INTENT effectiveIntent,
            FABRIC_NODE_DEACTIVATION_STATUS status,
            std::vector<NodeDeactivationTask> && tasks,
            std::vector<Reliability::SafetyCheckWrapper> const& pendingSafetyChecks);

        NodeDeactivationQueryResult(NodeDeactivationQueryResult && other);

        NodeDeactivationQueryResult & operator = (NodeDeactivationQueryResult && other);

        virtual ~NodeDeactivationQueryResult();

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_NODE_DEACTIVATION_QUERY_RESULT_ITEM & publicNodeDeactivationQueryResult) const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_NODE_DEACTIVATION_QUERY_RESULT_ITEM const& publicNodeDeactivationQueryResult);

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        FABRIC_FIELDS_04(
            effectiveIntent_,
            status_,
            tasks_,
            pendingSafetyChecks_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(Constants::NodeDeactivationIntent, effectiveIntent_);
            fields.Enum(Constants::NodeDeactivationStatus, status_);
            fields.Field(Constants::NodeDeactivationTask, tasks_);
            fields.Field(Constants::PendingSafetyChecks, pendingSafetyChecks_);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_ENUM_ESTIMATION_MEMBER(effectiveIntent_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(status_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(tasks_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(pendingSafetyChecks_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:

        FABRIC_NODE_DEACTIVATION_INTENT effectiveIntent_;
        FABRIC_NODE_DEACTIVATION_STATUS status_;
        std::vector<NodeDeactivationTask> tasks_;

        std::vector<Reliability::SafetyCheckWrapper> pendingSafetyChecks_;
    };

}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

DEFINE_USER_ARRAY_UTILITY(ServiceModel::NodeDeactivationTask);
DEFINE_USER_ARRAY_UTILITY(Reliability::SafetyCheck);
