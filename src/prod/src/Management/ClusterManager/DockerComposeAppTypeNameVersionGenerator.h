// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace ClusterManager
    {
        class DockerComposeAppTypeNameVersionGenerator : public IApplicationDeploymentTypeNameVersionGenerator
        {
            DENY_COPY(DockerComposeAppTypeNameVersionGenerator);
        public:
            DockerComposeAppTypeNameVersionGenerator() { }
            virtual ~DockerComposeAppTypeNameVersionGenerator() { }

            virtual Common::ErrorCode GetTypeNameAndVersion(
                Store::StoreTransaction const &,
                Common::NamingUri const &,
                /* [out] */ ServiceModelTypeName &,
                /* [out] */ ServiceModelVersion &) override;

            virtual Common::ErrorCode GetNextVersion(
                Store::StoreTransaction const &,
                std::wstring const &,
                ServiceModelVersion const &,
                /* [out] */ ServiceModelVersion &) override;

        private:
            Common::ErrorCode GetPreviousTargetVersion(Store::StoreTransaction const &, std::wstring const &deploymentName, /* [out] */ ServiceModelVersion &);

        };
    }
}
