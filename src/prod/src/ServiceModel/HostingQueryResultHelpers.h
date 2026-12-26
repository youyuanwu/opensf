// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedApplicationQueryResult, ServiceModel::QueryResultHelpers::DeployedApplication, FABRIC_DEPLOYED_APPLICATION_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_APPLICATION)
DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedServiceManifestQueryResult, ServiceModel::QueryResultHelpers::DeployedServiceManifest, FABRIC_DEPLOYED_SERVICE_PACKAGE_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_SERVICE_MANIFEST)
DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedServiceTypeQueryResult, ServiceModel::QueryResultHelpers::DeployedServiceType, FABRIC_DEPLOYED_SERVICE_TYPE_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_SERVICE_TYPE)
DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedCodePackageQueryResult, ServiceModel::QueryResultHelpers::DeployedCodePackage, FABRIC_DEPLOYED_CODE_PACKAGE_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_CODE_PACKAGE)
DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedNetworkQueryResult, ServiceModel::QueryResultHelpers::DeployedNetwork, FABRIC_DEPLOYED_NETWORK_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_NETWORK)
DEFINE_QUERY_RESULT_LIST_ITEM(ServiceModel::DeployedNetworkCodePackageQueryResult, ServiceModel::QueryResultHelpers::DeployedNetworkCodePackage, FABRIC_DEPLOYED_NETWORK_CODE_PACKAGE_QUERY_RESULT_ITEM, FABRIC_QUERY_RESULT_ITEM_KIND_DEPLOYED_NETWORK_CODE_PACKAGE)
DEFINE_QUERY_RESULT_INTERNAL_LIST_ITEM(ServiceModel::InternalDeletedApplicationsQueryObject, ServiceModel::QueryResultHelpers::InternalDeletedApplicationsQueryObject)
DEFINE_QUERY_RESULT_INTERNAL_LIST_ITEM(ServiceModel::InternalProvisionedApplicationTypeQueryResult, ServiceModel::QueryResultHelpers::InternalProvisionedApplicationTypeQueryResult)
