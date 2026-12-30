// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class Helper
        {
        public:
            enum Component
            {
                StateManager = 0,
                CheckpointManager = 1,
                CheckpointFile = 2,
                MetadataManager =3,
                NamedOperationDataStream = 4
            };

            // Helper function used to cast stateProviderId from LONG64 to KString::SPtr
            static KString::SPtr StateProviderIDToKStringSPtr(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ Component component,
                /* [in] */ KAllocator& allocator);

            static ktl::StatusCode CreateFolder(/* [in] */ KStringView const & folderPath);
            static ktl::StatusCode CreateFolder(
                /* [in] */ KStringView const & folderPath,
                /* [in] */ Common::Guid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId) noexcept;

            static ktl::StatusCode DeleteFolder(/* [in] */ KStringView const & folderPath);

            static void ThrowIfNecessary(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ Common::Guid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ std::wstring message,
                /* [in] */ Component component);

            static void ThrowIfNecessary(
                /* [in] */ Common::ErrorCode errorCode,
                /* [in] */ Common::Guid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ std::wstring message,
                /* [in] */ Component component);

            static void TraceErrors(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ Common::Guid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ Component component,
                /* [in] */ std::wstring message);

            static void TraceErrors(
                /* [in] */ Common::ErrorCode errorCode,
                /* [in] */ Common::Guid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ Component component,
                /* [in] */ std::wstring message);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0,
                /* [in] */ Common::VariableArgument const & arg1);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0,
                /* [in] */ Common::VariableArgument const & arg1,
                /* [in] */ Common::VariableArgument const & arg2);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0,
                /* [in] */ Common::VariableArgument const & arg1,
                /* [in] */ Common::VariableArgument const & arg2,
                /* [in] */ Common::VariableArgument const & arg3);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0,
                /* [in] */ Common::VariableArgument const & arg1,
                /* [in] */ Common::VariableArgument const & arg2,
                /* [in] */ Common::VariableArgument const & arg3,
                /* [in] */ Common::VariableArgument const & arg4);

            static std::wstring StringFormat(
                /* [in] */ Common::StringLiteral format,
                /* [in] */ Common::VariableArgument const & arg0,
                /* [in] */ Common::VariableArgument const & arg1,
                /* [in] */ Common::VariableArgument const & arg2,
                /* [in] */ Common::VariableArgument const & arg3,
                /* [in] */ Common::VariableArgument const & arg4,
                /* [in] */ Common::VariableArgument const & arg5);
        };
    }
}
