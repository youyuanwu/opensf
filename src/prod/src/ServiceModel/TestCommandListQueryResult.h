// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class TestCommandListQueryResult
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
        DENY_COPY(TestCommandListQueryResult)

    public:
    
        TestCommandListQueryResult();
        
        TestCommandListQueryResult(
            Common::Guid const & operationId,
            FABRIC_TEST_COMMAND_PROGRESS_STATE state,
            FABRIC_TEST_COMMAND_TYPE type);

        TestCommandListQueryResult(TestCommandListQueryResult && other);
        TestCommandListQueryResult & operator = (TestCommandListQueryResult && other);

        __declspec(property(get=get_OperationId)) Common::Guid const & OperationId;
        Common::Guid const & get_OperationId() const { return operationId_; }

        __declspec(property(get = get_TestCommandState)) FABRIC_TEST_COMMAND_PROGRESS_STATE TestCommandState;
        FABRIC_TEST_COMMAND_PROGRESS_STATE get_TestCommandState() const { return testCommandState_; }

        __declspec(property(get=get_TestCommandType)) FABRIC_TEST_COMMAND_TYPE TestCommandType;
        FABRIC_TEST_COMMAND_TYPE get_TestCommandType() const { return testCommandType_; }

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ TEST_COMMAND_QUERY_RESULT_ITEM & publicApplicationQueryResult) const ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

      
        FABRIC_FIELDS_03(operationId_, testCommandState_, testCommandType_)

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        Common::Guid operationId_;

        FABRIC_TEST_COMMAND_PROGRESS_STATE testCommandState_;
        FABRIC_TEST_COMMAND_TYPE testCommandType_;

    public:
        static constexpr auto json_fields = std::tuple{
            "OperationId", Common::JsonWireMember<&TestCommandListQueryResult::operationId_>{},
            "State", Common::JsonWireMember<&TestCommandListQueryResult::testCommandState_>{},
            "Type", Common::JsonWireMember<&TestCommandListQueryResult::testCommandType_>{}};
    };
}

