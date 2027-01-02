// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <optional>
#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class AzureInternalMonitoringPipelineSink
        : public DiagnosticsSinkBase
        {
        public:
            AzureInternalMonitoringPipelineSink() = default;

            DEFAULT_MOVE_ASSIGNMENT(AzureInternalMonitoringPipelineSink)
            DEFAULT_MOVE_CONSTRUCTOR(AzureInternalMonitoringPipelineSink)
            DEFAULT_COPY_ASSIGNMENT(AzureInternalMonitoringPipelineSink)
            DEFAULT_COPY_CONSTRUCTOR(AzureInternalMonitoringPipelineSink)

            __declspec(property(get=get_AccountName, put=put_AccountName)) std::wstring const & AccountName;
            std::wstring const & get_AccountName() const { return accountName_; }
            void put_AccountName(std::wstring const & value) { accountName_ = value; }

            __declspec(property(get=get_Namespace, put=put_Namespace)) std::wstring const & Namespace;
            std::wstring const & get_Namespace() const { return namespace_; }
            void put_Namespace(std::wstring const & value) { namespace_ = value; }

            __declspec(property(get=get_MAConfigUrl, put=put_MAConfigUrl)) std::wstring const & MAConfigUrl;
            std::wstring const & get_MAConfigUrl() const { return maConfigUrl_; }
            void put_MAConfigUrl(std::wstring const & value) { maConfigUrl_ = value; }

            __declspec(property(get=get_AutoKeyConfigUrl, put=put_AutoKeyConfigUrl)) std::wstring const & AutoKeyConfigUrl;
            std::wstring const & get_AutoKeyConfigUrl() const { return autoKeyConfigUrl_; }
            void put_AutoKeyConfigUrl(std::wstring const & value) { autoKeyConfigUrl_ = value; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_05(accountName_, namespace_, maConfigUrl_, fluentdConfigUrl_, autoKeyConfigUrl_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(accountName_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(namespace_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(maConfigUrl_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(fluentdConfigUrl_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(autoKeyConfigUrl_)
            END_DYNAMIC_SIZE_ESTIMATION()

            virtual Common::ErrorCode TryValidate(std::wstring const &traceId) const override
            {
                (void)traceId;
                return Common::ErrorCodeValue::Success;
            }

        protected:
            std::wstring accountName_;
            std::wstring namespace_;
            std::wstring maConfigUrl_;
            std::wstring fluentdConfigUrl_;
            std::wstring autoKeyConfigUrl_;

        private:
            // The legacy writer emits both sets of fields. Each input key
            // updates both copies, while absent keys leave them independent.
            struct Input
            {
                AzureInternalMonitoringPipelineSink & sink;
                std::optional<std::wstring> account, ns, ma, fluentd, autoKey;

                static constexpr auto json_fields = std::tuple{
                    "kind", [](auto & input) -> auto & { return input.sink.kind_; },
                    "name", [](auto & input) -> auto & { return input.sink.name_; },
                    "description", [](auto & input) -> auto & { return input.sink.description_; },
                    "accountName", &Input::account,
                    "namespace", &Input::ns,
                    "maConfigUrl", &Input::ma,
                    "fluentdConfigUrl", &Input::fluentd,
                    "autoKeyConfigUrl", &Input::autoKey};

                void apply()
                {
                    if (account) { sink.accountName_ = sink.DiagnosticsSinkBase::accountName_ = *account; }
                    if (ns) { sink.namespace_ = sink.DiagnosticsSinkBase::namespace_ = *ns; }
                    if (ma) { sink.maConfigUrl_ = sink.DiagnosticsSinkBase::maConfigUrl_ = *ma; }
                    if (fluentd) { sink.fluentdConfigUrl_ = sink.DiagnosticsSinkBase::fluentdConfigUrl_ = *fluentd; }
                    if (autoKey) { sink.autoKeyConfigUrl_ = sink.DiagnosticsSinkBase::autoKeyConfigUrl_ = *autoKey; }
                }
            };

        public:
            auto json_input() { return Input{*this, {}, {}, {}, {}, {}}; }

            static constexpr auto json_fields = std::tuple_cat(DiagnosticsSinkBase::json_fields, std::tuple{
                "accountName", &AzureInternalMonitoringPipelineSink::accountName_,
                "namespace", &AzureInternalMonitoringPipelineSink::namespace_,
                "maConfigUrl", &AzureInternalMonitoringPipelineSink::maConfigUrl_,
                "fluentdConfigUrl", &AzureInternalMonitoringPipelineSink::fluentdConfigUrl_,
                "autoKeyConfigUrl", &AzureInternalMonitoringPipelineSink::autoKeyConfigUrl_});
        };

        DEFINE_DIAGNOSTICS_SINK_ACTIVATOR(AzureInternalMonitoringPipelineSink, DiagnosticsSinkKind::Enum::AzureInternalMonitoringPipeline)
    }
}