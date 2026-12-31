// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Serializable.h"
#include "Common/ServiceInfoUtility.h"
import opensf.common.json;
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceGroup.Runtime.h"
#include "ServiceGroup.InternalPublic.h"
#include "ServiceGroup.OperationExtendedBuffer.h"
#include "ServiceGroup.StatelessService.h"
#include "Common/FabricSerializer.h"
#include "Common/ParameterValidator.h"
#include "Common/StringUtility.h"
#include "Common/WaitHandle.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/ServiceGroup.Serialization.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceGroupTests
{
    using namespace Common;
    using namespace ServiceGroup;
    using namespace ServiceModel;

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
            /* [in] */ FABRIC_REPLICA_OPEN_MODE openMode,
            /* [in] */ IFabricStatefulServicePartition *partition,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [out] */ IFabricAsyncOperationContext **context)
        {
             (void)openMode;
             (void)partition;
             (void)callback;
             (void)context;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndOpen( 
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [out] */ IFabricReplicator **replicator
            ) 
        {
             (void)context;
             (void)replicator;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginChangeRole( 
            /* [in] */ FABRIC_REPLICA_ROLE newRole,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [out] */ IFabricAsyncOperationContext **context)
        {
             (void)newRole;
             (void)callback;
             (void)context;
             return E_NOTIMPL;
        }
        
        HRESULT STDMETHODCALLTYPE EndChangeRole( 
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [out] */ IFabricStringResult **serviceAddress)
        {
            (void)context;
            (void)serviceAddress;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginClose( 
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [out] */ IFabricAsyncOperationContext **context)
        {
             (void)callback;
             (void)context;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndClose( 
            /* [in] */ IFabricAsyncOperationContext *context)
        {
             (void)context;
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
            /* [in] */ IFabricStatelessServicePartition *partition,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [out] */ IFabricAsyncOperationContext **context)
        {
             (void)partition;
             (void)callback;
             (void)context;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndOpen( 
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [out] */ IFabricStringResult **serviceAddress)
        {
             (void)context;
             (void)serviceAddress;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginClose( 
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [out] */ IFabricAsyncOperationContext **context)
        {
             (void)callback;
             (void)context;
             return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndClose( 
            /* [in] */ IFabricAsyncOperationContext *context)
        {
             (void)context;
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
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in] */ const byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_INSTANCE_ID instanceId,
            /* [out] */ IFabricStatelessServiceInstance **serviceInstance)
         {
             (void)serviceName;
             (void)initializationDataLength;
             (void)initializationData;
             (void)partitionId;
             (void)instanceId;

             if (std::wstring(serviceType) == std::wstring(L"E_FAIL"))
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
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in] */ const byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [out] */ IFabricStatefulServiceReplica **serviceReplica)
         {
             (void)serviceName;
             (void)initializationDataLength;
             (void)initializationData;
             (void)partitionId;
             (void)replicaId;

             if (std::wstring(serviceType) == std::wstring(L"E_FAIL"))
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatelessFactory->CreateInstance(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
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

        std::vector<std::byte> initData;
        expect(FabricSerializer::Serialize(&description, initData).IsSuccess()) << fatal;

        hr = outerStatefulFactory->CreateReplica(
            L"GroupType",
            L"fabric:/app/group",
            (ULONG)initData.size(),
            reinterpret_cast<unsigned char const *>(initData.data()),
            partitionId.AsGUID(),
            0,
            replica.InitializationAddress());

        expect(!(SUCCEEDED(hr))) << fatal;
    }

    static const boost::ut::suite<"ServiceGroupFactoryTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceGroupFactoryTestSuite/MetadataRequiresOneMoreBuffer"_test = []
        {
            struct FullOperation : COutgoingOperationDataExtendedBuffer
            {
                HRESULT STDMETHODCALLTYPE GetData(ULONG * count, FABRIC_OPERATION_DATA_BUFFER const ** buffers) override
                {
                    *count = UINT32_MAX;
                    *buffers = nullptr;
                    return S_OK;
                }
            };

            auto inner = make_com<FullOperation>();
            auto outer = make_com<COutgoingOperationDataExtendedBuffer>();
            auto hr = outer->FinalConstruct(FABRIC_OPERATION_TYPE_NORMAL, 0, inner.GetRawPointer(), Guid::Empty(), false);
            expect(hr == opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow));
        };
        "ServiceGroupFactoryTestSuite/LoadMetricSumDoesNotWrap"_test = []
        {
            struct Group : CStatelessServiceGroup
            {
                Group() : CStatelessServiceGroup(1) {}
                using CBaseServiceGroup::UpdateLoadMetrics;
            };

            auto group = make_com<Group>();
            FABRIC_LOAD_METRIC metric{L"load", UINT32_MAX, nullptr};
            FABRIC_LOAD_METRIC * result = nullptr;
            expect(group->UpdateLoadMetrics(Guid::Empty().AsGUID(), 1, &metric, &result) == S_OK) << fatal;
            expect(result[0].Value == UINT32_MAX);
            delete[] result;
            result = nullptr;
            metric.Value = 1;
            expect(group->UpdateLoadMetrics(Guid::NewGuid().AsGUID(), 1, &metric, &result) == E_INVALIDARG);
            expect(result == nullptr);
        };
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
