// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/EnumJsonSerializer.h"
#include "Common/ServiceInfoUtility.h"
#include "Common/ComUnknownBase.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceGroup.Runtime.h"
#include "ServiceGroup.InternalPublic.h"
#include "Common/ComUtility.h"
#include "Common/FabricSerializer.h"
#include "Common/ParameterValidator.h"
#include "Common/StringUtility.h"
#include "Common/WaitHandle.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/ServiceGroup.Serialization.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceGroupTests
{
    using namespace std;
    using namespace Common;
    using namespace ServiceGroup;
    using namespace ServiceModel;
    using ::byte;

    class DummyStatefulService : public IFabricStatefulServiceReplica,
                                 private ComUnknownBase
    {
        DENY_COPY(DummyStatefulService)

        BEGIN_COM_INTERFACE_LIST(DummyStatefulService)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatefulServiceReplica)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServiceReplica, IFabricStatefulServiceReplica)
        END_COM_INTERFACE_LIST()
        
    public:
        DummyStatefulService()
        {
        }

        ~DummyStatefulService()
        {
        }

        HRESULT STDMETHODCALLTYPE BeginOpen( 
            __in FABRIC_REPLICA_OPEN_MODE openMode,
            __in IFabricStatefulServicePartition *partition,
            __in IFabricAsyncOperationCallback *callback,
            __out IFabricAsyncOperationContext **context) 
        {
             UNREFERENCED_PARAMETER(openMode);
             UNREFERENCED_PARAMETER(partition);
             UNREFERENCED_PARAMETER(callback);
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndOpen( 
            __in IFabricAsyncOperationContext *context,
            __out IFabricReplicator **replicator
            ) 
        {
             UNREFERENCED_PARAMETER(context);
             UNREFERENCED_PARAMETER(replicator);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginChangeRole( 
            __in FABRIC_REPLICA_ROLE newRole,
            __in IFabricAsyncOperationCallback *callback,
            __out IFabricAsyncOperationContext **context) 
        {
             UNREFERENCED_PARAMETER(newRole);
             UNREFERENCED_PARAMETER(callback);
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }
        
        HRESULT STDMETHODCALLTYPE EndChangeRole( 
            __in IFabricAsyncOperationContext *context,
            __out IFabricStringResult **serviceAddress)
        {
            UNREFERENCED_PARAMETER(context);
            UNREFERENCED_PARAMETER(serviceAddress);
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginClose( 
            __in IFabricAsyncOperationCallback *callback,
            __out IFabricAsyncOperationContext **context) 
        {
             UNREFERENCED_PARAMETER(callback);
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndClose( 
            __in IFabricAsyncOperationContext *context) 
        {
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        void STDMETHODCALLTYPE Abort( void) 
        {
        }
    };

    class DummyStatelessService : public IFabricStatelessServiceInstance,
                                  private ComUnknownBase
    {
        DENY_COPY(DummyStatelessService)

        BEGIN_COM_INTERFACE_LIST(DummyStatelessService)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatelessServiceInstance)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServiceInstance, IFabricStatelessServiceInstance)
        END_COM_INTERFACE_LIST()
        
    public:

        DummyStatelessService()
        {
        }

        ~DummyStatelessService()
        {
        }

        HRESULT STDMETHODCALLTYPE BeginOpen( 
            __in IFabricStatelessServicePartition *partition,
            __in IFabricAsyncOperationCallback *callback,
            __out IFabricAsyncOperationContext **context) 
        {
             UNREFERENCED_PARAMETER(partition);
             UNREFERENCED_PARAMETER(callback);
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndOpen( 
            __in IFabricAsyncOperationContext *context,
            __out IFabricStringResult **serviceAddress) 
        {
             UNREFERENCED_PARAMETER(context);
             UNREFERENCED_PARAMETER(serviceAddress);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginClose( 
            __in IFabricAsyncOperationCallback *callback,
            __out IFabricAsyncOperationContext **context) 
        {
             UNREFERENCED_PARAMETER(callback);
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndClose( 
            __in IFabricAsyncOperationContext *context) 
        {
             UNREFERENCED_PARAMETER(context);
             return E_NOTIMPL;
        }

        void STDMETHODCALLTYPE Abort( void) 
        {
        }
    };

    class DummyFactory : public IFabricStatelessServiceFactory,
                         public IFabricStatefulServiceFactory,
                         private ComUnknownBase
    {
        DENY_COPY(DummyFactory)

        BEGIN_COM_INTERFACE_LIST(DummyFactory)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatelessServiceFactory)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServiceFactory, IFabricStatelessServiceFactory)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServiceFactory, IFabricStatefulServiceFactory)
        END_COM_INTERFACE_LIST()
        
    public:
        DummyFactory()
        {
        }

        ~DummyFactory()
        {
        }

        //
        // IFabricStatelessServiceFactory members
        //
         HRESULT STDMETHODCALLTYPE CreateInstance( 
            __in LPCWSTR serviceType,
            __in FABRIC_URI serviceName,
            __in ULONG initializationDataLength,
            __in const byte *initializationData,
            __in FABRIC_PARTITION_ID partitionId,
            __in FABRIC_INSTANCE_ID instanceId,
            __out IFabricStatelessServiceInstance **serviceInstance)
         {
             UNREFERENCED_PARAMETER(serviceName);
             UNREFERENCED_PARAMETER(initializationDataLength);
             UNREFERENCED_PARAMETER(initializationData);
             UNREFERENCED_PARAMETER(partitionId);
             UNREFERENCED_PARAMETER(instanceId);

             if (wstring(serviceType) == wstring(L"E_FAIL"))
             {
                 return E_FAIL;
             }
             
             ComPointer<IFabricStatelessServiceInstance> instance = make_com<DummyStatelessService, IFabricStatelessServiceInstance>();
             *serviceInstance = instance.DetachNoRelease();

             return S_OK;
         }

         //
         // IFabricStatefulServiceFactory members
         //
         HRESULT STDMETHODCALLTYPE CreateReplica( 
            __in LPCWSTR serviceType,
            __in FABRIC_URI serviceName,
            __in ULONG initializationDataLength,
            __in const byte *initializationData,
            __in FABRIC_PARTITION_ID partitionId,
            __in FABRIC_REPLICA_ID replicaId,
            __out IFabricStatefulServiceReplica **serviceReplica)
         {
             UNREFERENCED_PARAMETER(serviceName);
             UNREFERENCED_PARAMETER(initializationDataLength);
             UNREFERENCED_PARAMETER(initializationData);
             UNREFERENCED_PARAMETER(partitionId);
             UNREFERENCED_PARAMETER(replicaId);

             if (wstring(serviceType) == wstring(L"E_FAIL"))
             {
                 return E_FAIL;
             }
             
             ComPointer<IFabricStatefulServiceReplica> replica = make_com<DummyStatefulService, IFabricStatefulServiceReplica>();
             *serviceReplica = replica.DetachNoRelease();

             return S_OK;
         }
    };

    class ServiceGroupFactoryTest
    {
    };

    namespace ServiceGroupFactoryTestSuite
    {
    struct Cases : ServiceGroupFactoryTest
    {
        void CreateStatelessFactory();
        void CreateStatefulFactory();
        void CreateMixedStatefulFactory();
        void CreateStatelessFactoryDuplicateName();
        void CreateStatefulFactoryDuplicateName();
        void CreateMixedStatefulFactoryDuplicateName();
        void CreateWithInvalidNames();
        void CreateWithInvalidFactories();
        void CreateEmpty();
        void CreateStatelessFactoryThenRemove();
        void CreateStatefulFactoryThenRemove();
        void CreateMixedStatefulFactoryThenRemove();
        void CreateMixedStatefulFactoryThenRemoveTwice();
        void CreateMixedStatefulFactoryThenRemoveNonExisting();
        void CreateStatelessFactoryThenCreateInstance();
        void CreateStatefulFactoryThenCreateReplica();
        void CreateStatelessFactoryThenCreateInstanceAndFail();
        void CreateStatefulFactoryThenCreateReplicaAndFail();
        void CreateStatelessFactoryThenCreateInstanceNoFactory();
        void CreateStatefulFactoryThenCreateReplicaNoFactory();
    };

    void Cases::CreateStatelessFactory()
    {
        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceFactory> outerStatelessFactory;
        hr = groupFactory->QueryInterface(IID_InternalStatelessServiceGroupFactory, outerStatelessFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatefulFactory()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type2", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceFactory> outerStatefulFactory;
        hr = groupFactory->QueryInterface(IID_InternalIStatefulServiceGroupFactory, outerStatefulFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateMixedStatefulFactory()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceFactory> outerStatefulFactory;
        hr = groupFactory->QueryInterface(IID_InternalIStatefulServiceGroupFactory, outerStatefulFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatelessFactoryDuplicateName()
    {
        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateStatefulFactoryDuplicateName()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateMixedStatefulFactoryDuplicateName()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateWithInvalidNames()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"", innerStatefulFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->AddStatelessServiceFactory(L"", innerStatelessFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->AddStatefulServiceFactory(nullptr, innerStatefulFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->AddStatelessServiceFactory(nullptr, innerStatelessFactory.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateWithInvalidFactories()
    {
        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Test1", nullptr);
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Test2", nullptr);
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateEmpty()
    {
        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateStatelessFactoryThenRemove()
    {
        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type1");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatefulFactoryThenRemove()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type2", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type1");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateMixedStatefulFactoryThenRemove()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type1");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateMixedStatefulFactoryThenRemoveTwice()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type1");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type1");
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateMixedStatefulFactoryThenRemoveNonExisting()
    {
        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type3");
        expect(!(SUCCEEDED(hr))) << fatal;

        hr = builder->RemoveServiceFactory(L"Type4");
        expect(!(SUCCEEDED(hr))) << fatal;

         hr = builder->RemoveServiceFactory(L"Type1");
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->RemoveServiceFactory(L"Type2");
        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatelessFactoryThenCreateInstance()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceFactory> outerStatelessFactory;
        hr = groupFactory->QueryInterface(IID_InternalStatelessServiceGroupFactory, outerStatelessFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceInstance> instance;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"Type1";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"Type2";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            instance.InitializationAddress());

        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatefulFactoryThenCreateReplica()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type2", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceFactory> outerStatefulFactory;
        hr = groupFactory->QueryInterface(IID_InternalIStatefulServiceGroupFactory, outerStatefulFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceReplica> replica;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"Type1";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"Type2";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            replica.InitializationAddress());

        expect(SUCCEEDED(hr)) << fatal;
    }

    void Cases::CreateStatelessFactoryThenCreateInstanceAndFail()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"E_FAIL", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceFactory> outerStatelessFactory;
        hr = groupFactory->QueryInterface(IID_InternalStatelessServiceGroupFactory, outerStatelessFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceInstance> instance;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"E_FAIL";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"Type2";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            instance.InitializationAddress());

        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateStatefulFactoryThenCreateReplicaAndFail()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"E_FAIL", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type2", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceFactory> outerStatefulFactory;
        hr = groupFactory->QueryInterface(IID_InternalIStatefulServiceGroupFactory, outerStatefulFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceReplica> replica;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"E_FAIL";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"Type2";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            replica.InitializationAddress());

        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateStatelessFactoryThenCreateInstanceNoFactory()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatelessServiceFactory> innerStatelessFactory = make_com<DummyFactory, IFabricStatelessServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type1", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatelessServiceFactory(L"Type2", innerStatelessFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceFactory> outerStatelessFactory;
        hr = groupFactory->QueryInterface(IID_InternalStatelessServiceGroupFactory, outerStatelessFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatelessServiceInstance> instance;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"TypeX";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"Type2";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            instance.InitializationAddress());

        expect(!(SUCCEEDED(hr))) << fatal;
    }

    void Cases::CreateStatefulFactoryThenCreateReplicaNoFactory()
    {
        Common::Guid partitionId = Common::Guid::NewGuid();

        ComPointer<IFabricStatefulServiceFactory> innerStatefulFactory = make_com<DummyFactory, IFabricStatefulServiceFactory>();

        ComPointer<IFabricServiceGroupFactoryBuilder> builder;

        //
        // CServiceGroupFactoryBuilder does not friend make_com(T&)
        //
        CServiceGroupFactoryBuilder* builderRaw = new CServiceGroupFactoryBuilder(nullptr);
        HRESULT hr = builderRaw->QueryInterface(IID_IFabricServiceGroupFactoryBuilder, builder.VoidInitializationAddress());
        builderRaw->Release();
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type1", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        hr = builder->AddStatefulServiceFactory(L"Type2", innerStatefulFactory.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricServiceGroupFactory> groupFactory;
        hr = builder->ToServiceGroupFactory(groupFactory.InitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceFactory> outerStatefulFactory;
        hr = groupFactory->QueryInterface(IID_InternalIStatefulServiceGroupFactory, outerStatefulFactory.VoidInitializationAddress());
        expect(SUCCEEDED(hr)) << fatal;

        ComPointer<IFabricStatefulServiceReplica> replica;

        CServiceGroupMemberDescription member1;
        member1.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member1.ServiceName = L"fabric:/app/group#m1";
        member1.ServiceType = L"Type1";
        member1.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupMemberDescription member2;
        member2.ServiceDescriptionType = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        member2.ServiceName = L"fabric:/app/group#m2";
        member2.ServiceType = L"TypeX";
        member2.Identifier = Common::Guid::NewGuid().AsGUID();

        CServiceGroupDescription description;
        description.ServiceGroupMemberData.push_back(member1);
        description.ServiceGroupMemberData.push_back(member2);

        vector<byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            initData.data(),
            partitionId.AsGUID(),
            0,
            replica.InitializationAddress());

        expect(!(SUCCEEDED(hr))) << fatal;
    }

    static const boost::ut::suite<"ServiceGroupFactoryTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceGroupFactoryTestSuite/CreateStatelessFactory"_test = [] { Cases().CreateStatelessFactory(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactory"_test = [] { Cases().CreateStatefulFactory(); };
        "ServiceGroupFactoryTestSuite/CreateMixedStatefulFactory"_test = [] { Cases().CreateMixedStatefulFactory(); };
        "ServiceGroupFactoryTestSuite/CreateStatelessFactoryDuplicateName"_test = [] { Cases().CreateStatelessFactoryDuplicateName(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactoryDuplicateName"_test = [] { Cases().CreateStatefulFactoryDuplicateName(); };
        "ServiceGroupFactoryTestSuite/CreateMixedStatefulFactoryDuplicateName"_test = [] { Cases().CreateMixedStatefulFactoryDuplicateName(); };
        "ServiceGroupFactoryTestSuite/CreateWithInvalidNames"_test = [] { Cases().CreateWithInvalidNames(); };
        "ServiceGroupFactoryTestSuite/CreateWithInvalidFactories"_test = [] { Cases().CreateWithInvalidFactories(); };
        "ServiceGroupFactoryTestSuite/CreateEmpty"_test = [] { Cases().CreateEmpty(); };
        "ServiceGroupFactoryTestSuite/CreateStatelessFactoryThenRemove"_test = [] { Cases().CreateStatelessFactoryThenRemove(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactoryThenRemove"_test = [] { Cases().CreateStatefulFactoryThenRemove(); };
        "ServiceGroupFactoryTestSuite/CreateMixedStatefulFactoryThenRemove"_test = [] { Cases().CreateMixedStatefulFactoryThenRemove(); };
        "ServiceGroupFactoryTestSuite/CreateMixedStatefulFactoryThenRemoveTwice"_test = [] { Cases().CreateMixedStatefulFactoryThenRemoveTwice(); };
        "ServiceGroupFactoryTestSuite/CreateMixedStatefulFactoryThenRemoveNonExisting"_test = [] { Cases().CreateMixedStatefulFactoryThenRemoveNonExisting(); };
        "ServiceGroupFactoryTestSuite/CreateStatelessFactoryThenCreateInstance"_test = [] { Cases().CreateStatelessFactoryThenCreateInstance(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactoryThenCreateReplica"_test = [] { Cases().CreateStatefulFactoryThenCreateReplica(); };
        "ServiceGroupFactoryTestSuite/CreateStatelessFactoryThenCreateInstanceAndFail"_test = [] { Cases().CreateStatelessFactoryThenCreateInstanceAndFail(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactoryThenCreateReplicaAndFail"_test = [] { Cases().CreateStatefulFactoryThenCreateReplicaAndFail(); };
        "ServiceGroupFactoryTestSuite/CreateStatelessFactoryThenCreateInstanceNoFactory"_test = [] { Cases().CreateStatelessFactoryThenCreateInstanceNoFactory(); };
        "ServiceGroupFactoryTestSuite/CreateStatefulFactoryThenCreateReplicaNoFactory"_test = [] { Cases().CreateStatefulFactoryThenCreateReplicaNoFactory(); };
    };
    }
}
