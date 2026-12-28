// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class ComApplicationHostCodePackageActivator;
    class ComFabricNodeContextResult;

    class ApplicationHostContainer :
        Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
       DENY_COPY(ApplicationHostContainer)

    public:
        ~ApplicationHostContainer();

        static ApplicationHostContainer & GetApplicationHostContainer();
        ApplicationHostSPtr GetApplicationHost();

        Common::AsyncOperationSPtr BeginCreateComFabricRuntime(
            Common::ComPointer<IFabricProcessExitHandler> const & fabricExitHandler,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndCreateComFabricRuntime(
            Common::AsyncOperationSPtr const & operation,
            Common::ComPointer<ComFabricRuntime> & comFabricRuntime);

        Common::AsyncOperationSPtr BeginRegisterCodePackageHost(
            Common::ComPointer<IFabricCodePackageHost> const & codePackageHost,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndRegisterCodePackageHost(
            Common::AsyncOperationSPtr const & operation);

        Common::AsyncOperationSPtr BeginGetComCodePackageActivationContext(
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndGetComCodePackageActivationContext(
            Common::AsyncOperationSPtr const & operation,
            Common::ComPointer<ComCodePackageActivationContext> & comCodePackageActivationContextCPtr);

        Common::AsyncOperationSPtr BeginGetComCodePackageActivator(
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndGetComCodePackageActivator(
            Common::AsyncOperationSPtr const & operation,
            Common::ComPointer<ComApplicationHostCodePackageActivator> & comCodePackageActivatorCPtr);

        Common::AsyncOperationSPtr BeginGetFabricNodeContext(
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndGetFabricNodeContext(
            Common::AsyncOperationSPtr const & operation,
            Common::ComPointer<ComFabricNodeContextResult> & comNodeContextCPtr);

        HRESULT CreateBackupRestoreAgent(
            REFIID riid,
            void **backupRestoreAgent);

    public:
         static /* [entry] */ HRESULT FabricBeginCreateRuntime(
        /* [in] */ REFIID riid,
        /* [in] */ IFabricProcessExitHandler *exitHandler,
        /* [in] */ DWORD timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback *callback,
        /* [retval][out] */ IFabricAsyncOperationContext **context);

        static /* [entry] */ HRESULT FabricEndCreateRuntime( 
        /* [in] */ IFabricAsyncOperationContext *context,
        /* [retval][out] */ void **fabricRuntime);

        static /* [entry] */ HRESULT FabricCreateRuntime( 
        /* [in] */ REFIID riid,
        /* [retval][out] */ void **fabricRuntime);

        static /* [entry] */ HRESULT FabricBeginGetActivationContext( 
        /* [in] */ REFIID riid,
        /* [in] */ DWORD timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback *callback,
        /* [retval][out] */ IFabricAsyncOperationContext **context);

        static /* [entry] */ HRESULT FabricEndGetActivationContext( 
        /* [in] */ IFabricAsyncOperationContext *context,
        /* [retval][out] */ void **activationContext);

        static /* [entry] */ HRESULT FabricGetActivationContext( 
        /* [in] */ REFIID riid,
        /* [retval][out] */ void **activationContext);

        static /* [entry] */ HRESULT FabricRegisterCodePackageHost( 
        /* [in] */ IUnknown *codePackageHost);

         static /* [entry] */ HRESULT FabricBeginGetNodeContext( 
        /* [in] */ DWORD timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback *callback,
        /* [retval][out] */ IFabricAsyncOperationContext **context);

        static /* [entry] */ HRESULT FabricEndGetNodeContext( 
        /* [in] */ IFabricAsyncOperationContext *context,
        /* [retval][out] */ void ** nodeContext);

        static /* [entry] */ HRESULT FabricGetNodeContext( 
        /* [retval][out] */ void ** nodeContext);

        static /* [entry] */ HRESULT FabricCreateBackupRestoreAgent(
        /* [in] */ REFIID riid,
        /* [retval][out] */ void **backupRestoreAgent);

        static /* [entry] */ HRESULT FabricBeginGetCodePackageActivator(
            /* [in] */ REFIID riid,
            /* [in] */ DWORD timeoutMilliseconds,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        static /* [entry] */ HRESULT FabricEndGetCodePackageActivator(
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [retval][out] */ void **activator);

        static /* [entry] */ HRESULT FabricGetCodePackageActivator(
            /* [in] */ REFIID riid,
            /* [retval][out] */ void **activator);

        void Test_CloseApplicationHost();

    private:
        friend Common::Global<ApplicationHostContainer> Common::make_global<ApplicationHostContainer>();
        ApplicationHostContainer();

        // ensures a valid application host by either getting an already created and opened
        // application host or creates and open the application host
        Common::AsyncOperationSPtr BeginEnsureApplicationHost(
            ApplicationHostContext const & hostContext,
            Common::ComPointer<IFabricCodePackageHost> const & codePackageHost,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndEnsureApplicationHost(
            Common::AsyncOperationSPtr const & operation,
            ApplicationHostSPtr & host);

        Common::ErrorCode GetNodeContext(FabricNodeContextResultImplSPtr & result);
        void NodeHostProcessClosedEventHandler(NodeHostProcessClosedEventArgs const & eventArgs);

        bool ClearApplicationHost(std::wstring const & hostId);
        
        static Common::ErrorCode CreateApplicationHost(
            ApplicationHostContext const & hostContext,
            Common::ComPointer<IFabricCodePackageHost> const & codePackageHost,
            ApplicationHostSPtr & host);

        static Common::ErrorCode ApplicationHostContainer::GetRuntimeInformationFromEnv(
            Common::EnvironmentMap const & envMap,
            ApplicationHostContext const & hostContext,
            std::wstring & runtimeServiceAddress,
            Common::PCCertContext & certContextPtr,
            std::wstring & thumbprint);

        static Common::ErrorCode GetApplicationHostContext(
            ApplicationHostContext & hostContext);

        static Common::ErrorCode GetApplicationHostContext(
            Common::EnvironmentMap const & envMap,
            ApplicationHostContext & hostContext);

        static Common::ErrorCode GetCodePackageContext(
            Common::EnvironmentMap const & envMap,
            CodePackageContext & codeContext);

        static Common::ErrorCode StartTraceSessionInsideContainer();

    private:
        class CreateFabricRuntimeComAsyncOperationContext;
        friend class CreateFabricRuntimeComAsyncOperationContext;

        class CreateComFabricRuntimeAsyncOperation;
        friend class CreateComFabricRuntimeAsyncOperation;

        class GetActivationContextComAsyncOperationContext;
        friend class GetActivationContextComAsyncOperationContext;

        class GetCodePackageActivatorComAsyncOperationContext;
        friend class GetCodePackageActivatorComAsyncOperationContext;

        class GetComCodePackageActivationContextAsyncOperation;
        friend class GetComCodePackageActivationContextAsyncOperation;

        class GetComCodePackageActivatorAsyncOperation;
        friend class GetComCodePackageActivatorAsyncOperation;

        class RegisterCodePackageHostAsyncOperation;
        friend class RegisterCodePackageHostAsyncOperation;

        class EnsureApplicationHostAsyncOperation;
        friend class EnsureApplicationHostAsyncOperation;

        class OpenApplicationHostLinkedAsyncOperation;
        friend class OpenApplicationHostLinkedAsyncOperation;

        class GetNodeContextAsyncOperation;
        friend class GetNodeContextAsyncOperation;

        class GetNodeContextComAsyncOperationContext;
        friend class GetNodeContextComAsyncOperationContext;

    private:
        Common::RwLock lock_;
        ApplicationHostSPtr host_;
        Common::AsyncOperationSPtr pendingHostCreateOperation_;
    };
}
