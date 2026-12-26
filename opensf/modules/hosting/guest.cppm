//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

module;

#include <string>
#include <vector>
#include <windows.h>
#include "Common/ComPointer.h"
#include "Common/TextTraceComponent.h"

struct IFabricAsyncOperationCallback;
struct IFabricAsyncOperationContext;
struct IFabricStatefulServiceFactory;
struct IFabricStatelessServiceFactory;
namespace Common { class ErrorCode; }
namespace ServiceModel { struct EndpointDescription; }
namespace Hosting2
{
    class IGuestServiceTypeHost;
    class ServicePackageInstanceIdentifier;
}

export module opensf.hosting.guest;

export namespace Hosting2
{
    Common::ComPointer<IFabricStatefulServiceFactory> CreateStatefulGuestServiceFactory(IGuestServiceTypeHost & host);
    Common::ComPointer<IFabricStatelessServiceFactory> CreateStatelessGuestServiceFactory(IGuestServiceTypeHost & host);

    class EndpointsHelper : Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
    public:
        static Common::ErrorCode ConvertToJsonString(
            std::wstring const & serviceInfo,
            std::vector<ServiceModel::EndpointDescription> const & endpointDescriptions,
            __out std::wstring & endpointsJsonString);

    private:
        class EndpointsJsonWrapper;
    };

    class ComCompletedOperationHelper
    {
    public:
        static HRESULT BeginCompletedComOperation(
            IFabricAsyncOperationCallback *callback,
            IFabricAsyncOperationContext **context);

        static HRESULT EndCompletedComOperation(
            IFabricAsyncOperationContext *context);
    };

    class HelperUtilities
    {
    public:
        static std::wstring GetSecondaryCodePackageEventName(
            ServicePackageInstanceIdentifier const & servicePackageId,
            bool forPrimary,
            bool completionEventName);
    };
}