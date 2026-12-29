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
                Data::Utilities::PartitionedReplicaId const & traceId,
                std::int64_t stateProviderId,
                Component component,
                KAllocator& allocator);

            static ktl::StatusCode CreateFolder(KStringView const & folderPath);
            static ktl::StatusCode CreateFolder(
                KStringView const & folderPath,
                Common::Guid partitionId,
                FABRIC_REPLICA_ID replicaId) noexcept;

            static ktl::StatusCode DeleteFolder(KStringView const & folderPath);

            static void ThrowIfNecessary(
                ktl::StatusCode status,
                Common::Guid partitionId,
                FABRIC_REPLICA_ID replicaId,
                std::wstring message,
                Component component);

            static void ThrowIfNecessary(
                Common::ErrorCode errorCode,
                Common::Guid partitionId,
                FABRIC_REPLICA_ID replicaId,
                std::wstring message,
                Component component);

            static void TraceErrors(
                ktl::StatusCode status,
                Common::Guid partitionId,
                FABRIC_REPLICA_ID replicaId,
                Component component,
                std::wstring message);

            static void TraceErrors(
                Common::ErrorCode errorCode,
                Common::Guid partitionId,
                FABRIC_REPLICA_ID replicaId,
                Component component,
                std::wstring message);

            static std::wstring StringFormat(
                Common::StringLiteral format);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0,
                Common::VariableArgument const & arg1);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0,
                Common::VariableArgument const & arg1,
                Common::VariableArgument const & arg2);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0,
                Common::VariableArgument const & arg1,
                Common::VariableArgument const & arg2,
                Common::VariableArgument const & arg3);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0,
                Common::VariableArgument const & arg1,
                Common::VariableArgument const & arg2,
                Common::VariableArgument const & arg3,
                Common::VariableArgument const & arg4);

            static std::wstring StringFormat(
                Common::StringLiteral format,
                Common::VariableArgument const & arg0,
                Common::VariableArgument const & arg1,
                Common::VariableArgument const & arg2,
                Common::VariableArgument const & arg3,
                Common::VariableArgument const & arg4,
                Common::VariableArgument const & arg5);
        };
    }
}
