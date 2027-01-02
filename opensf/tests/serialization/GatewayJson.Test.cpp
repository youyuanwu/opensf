#include "api/definitions/InterfacePointers.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.faultanalysis;
import opensf.servicemodel.queryresults;
import opensf.servicemodel.upgrades;

#include "httpgateway/ComposeDeploymentData.h"
#include "httpgateway/ContainerApiCall.h"
#include "httpgateway/ErrorCodeMessageBody.h"
#include "httpgateway/InvokeDataLossProgress.h"
#include "httpgateway/InvokeQuorumLossProgress.h"
#include "httpgateway/NodeTransitionProgress.h"
#include "httpgateway/RestartPartitionProgress.h"

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace HttpGateway;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto names = JsonSerializerFlags::EnumInStringFormat;

    void check(auto & model, std::wstring_view input, JsonSerializerFlags flags = names)
    {
        expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(model, text, flags).IsSuccess() && text == input);
        IFabricJsonSerializable & body = model;
        expect(opensf::serialize_json(body, text, flags).IsSuccess() && text == input);
    }

    boost::ut::suite<"GatewayJson"> const tests = []
    {
        "GatewayJson/ComposeAliasesMergeInDeclarationOrder"_test = []
        {
            for (auto input : {
                LR"({"RepositoryCredential":{"RepositoryUserName":"old","RegistryUserName":"ignored"},"RegistryCredential":{"RegistryUserName":"new","RepositoryPassword":"p","RegistryPassword":"ignored","PasswordEncrypted":true}})",
                LR"({"RegistryCredential":{"RegistryPassword":"ignored","RepositoryPassword":"p","PasswordEncrypted":true},"RepositoryCredential":{"RegistryUserName":"ignored","RepositoryUserName":"old"}})"})
            {
                CreateComposeDeploymentData request;
                expect(opensf::deserialize_json(request, input).IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(request, text).IsSuccess()) << fatal;
                expect(text == LR"({"DeploymentName":"","ComposeFileContent":"","RegistryCredential":{"RegistryUserName":"old","RegistryPassword":"p","PasswordEncrypted":true,"RepositoryUserName":"old","RepositoryPassword":"p"},)"
                               LR"("RepositoryCredential":{"RegistryUserName":"old","RegistryPassword":"p","PasswordEncrypted":true,"RepositoryUserName":"old","RepositoryPassword":"p"}})");
                expect(opensf::deserialize_json(request,
                    LR"({"RepositoryCredential":{"RegistryUserName":"","PasswordEncrypted":false},"RegistryCredential":{"RepositoryUserName":"new","RegistryPassword":null}})").IsSuccess());
                auto const & credential = request.get_RegistryCredential();
                expect(credential.get_RegistryUserName().empty() && credential.get_RegistryPassword() == L"p" && !credential.get_PasswordEncrypted());
                expect(!opensf::deserialize_json(request, LR"({"RegistryCredential":{"RegistryPassword":false},"RepositoryCredential":{"RegistryPassword":"p"}})").IsSuccess());
            }

            CreateComposeDeploymentData request;
            constexpr auto repeated = LR"({"RepositoryCredential":{"RepositoryUserName":"a","RegistryPassword":"b"},)"
                                      LR"("RepositoryCredential":{"RegistryUserName":"c","RepositoryPassword":null},"RegistryCredential":{"PasswordEncrypted":true}})";
            expect(opensf::deserialize_json(request, repeated).IsSuccess()) << fatal;
            auto const & credential = request.get_RegistryCredential();
            expect(credential.get_RegistryUserName() == L"c" && credential.get_RegistryPassword() == L"b" && credential.get_PasswordEncrypted());
            CreateComposeDeploymentData other;
            IFabricJsonSerializable & body = other;
            expect(opensf::deserialize_json(body, repeated).IsSuccess()) << fatal;
            std::wstring direct, dynamic;
            expect(opensf::serialize_json(request, direct).IsSuccess() && opensf::serialize_json(body, dynamic).IsSuccess() && direct == dynamic);
        };

        "GatewayJson/ComposeRollingFieldsReadBeforeUpgradeKind"_test = []
        {
            UpgradeComposeDeploymentData request;
            expect(opensf::deserialize_json(request,
                LR"({"DeploymentName":"app","ComposeFileContent":"a\nb","RepositoryCredential":{"RegistryPassword":"first"},)"
                LR"("RegistryCredential":{"RegistryPassword":"last"},"RollingUpgradeMode":"Monitored","ForceRestart":true,)"
                LR"("UpgradeReplicaSetCheckTimeoutInSeconds":"19.5","UpgradeKind":"Invalid"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(request, text, names).IsSuccess() && text.ends_with(LR"("UpgradeKind":"Invalid"})"));
            expect(!text.contains(L"ForceRestart") && request.get_RegistryCredential().get_RegistryPassword() == L"first");
            expect(opensf::deserialize_json(request, LR"({"UpgradeKind":"Rolling"})").IsSuccess());
            expect(opensf::serialize_json(request, text, names).IsSuccess()) << fatal;
            expect(text.contains(LR"("RollingUpgradeMode":"Monitored","UpgradeReplicaSetCheckTimeoutInSeconds":19,"ForceRestart":true,"MonitoringPolicy":)"));
            expect(!text.contains(L"ApplicationHealthPolicy"));
            expect(opensf::deserialize_json(request, LR"({"ApplicationHealthPolicy":{"ConsiderWarningAsError":true}})").IsSuccess());
            expect(opensf::serialize_json(request, text, names).IsSuccess() &&
                text.contains(LR"("ApplicationHealthPolicy":{"ConsiderWarningAsError":true)"));
            expect(!opensf::deserialize_json(request, LR"({"UpgradeReplicaSetCheckTimeoutInSeconds":-1})").IsSuccess());
        };

        "GatewayJson/ContainerHeadersDependOnBody"_test = []
        {
            ContainerApiCall call;
            expect(opensf::deserialize_json(call, LR"({"Content-Type":"text","UriPath":"logs"})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(call, text).IsSuccess() && text == LR"({"UriPath":"logs"})");
            expect(opensf::deserialize_json(call, LR"({"HttpVerb":"POST","Body":"payload"})").IsSuccess());
            expect(opensf::serialize_json(call, text).IsSuccess() &&
                text == LR"({"HttpVerb":"POST","UriPath":"logs","Content-Type":"text","Body":"payload"})");
            ErrorCodeMessageBody error;
            check(error, LR"({"Code":"E_FAIL","Message":"failed"})");
        };

        "GatewayJson/FaultProgressResultsKeepNumericErrorsAndOptionalTargets"_test = []
        {
            InvokeDataLossProgress loss;
            check(loss, LR"({"State":"Running"})");
            check(loss, LR"({"State":"Completed","InvokeDataLossResult":{"ErrorCode":0,"SelectedPartition":{"ServiceName":"fabric:\/app\/svc","PartitionId":"01234567-89ab-cdef-0123-456789abcdef"}}})");
            expect(!opensf::deserialize_json(loss, LR"({"InvokeDataLossResult":{"SelectedPartition":{"PartitionId":"bad"}}})").IsSuccess());
            InvokeQuorumLossProgress quorum;
            check(quorum, LR"({"State":"Faulted","InvokeQuorumLossResult":{"ErrorCode":-2147483648}})");
            expect(!opensf::deserialize_json(quorum, LR"({"InvokeQuorumLossResult":{"ErrorCode":2147483648}})").IsSuccess());
            RestartPartitionProgress restart;
            check(restart, LR"({"State":3,"RestartPartitionResult":{"ErrorCode":0}})", JsonSerializerFlags::Default);
            NodeTransitionProgress node;
            check(node, LR"({"State":"Completed","NodeTransitionResult":{"ErrorCode":0,"NodeResult":{"NodeName":"n","NodeInstanceId":"18446744073709551615"}}})");
            expect(!opensf::deserialize_json(node, LR"({"State":"unknown"})").IsSuccess());
            ServiceModel::TestCommandListQueryResult command;
            check(command, LR"({"OperationId":"01234567-89ab-cdef-0123-456789abcdef","State":3,"Type":1})", JsonSerializerFlags::Default);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&command, bytes).IsSuccess()) << fatal;
            ServiceModel::TestCommandListQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text).IsSuccess() &&
                text == LR"({"OperationId":"01234567-89ab-cdef-0123-456789abcdef","State":3,"Type":1})");
        };
    };
}
