#include "ServiceModel/PublicFabricTypes.h"
#include <FabricCommon.h>

import boost.ut;
import opensf.com;

namespace
{
    struct Result final : opensf::implements<IFabricStringResult, IFabricAsyncOperationCallback>
    {
        explicit Result(int & destroyed) : destroyed_(destroyed) {}
        ~Result() override { ++destroyed_; }

        LPCWSTR STDMETHODCALLTYPE get_String() override { return invoked ? L"done" : L"waiting"; }
        void STDMETHODCALLTYPE Invoke(IFabricAsyncOperationContext *) override { invoked = true; }

        int & destroyed_;
        bool invoked = false;
    };

    struct DECLSPEC_UUID("05053534-5bae-4c2e-8708-a94abe76653f") IExtendedResult : IFabricStringResult
    {
        virtual ULONG STDMETHODCALLTYPE Length() = 0;
    };

    struct ExtendedResult final : opensf::implements<IExtendedResult, IFabricStringResult>
    {
        LPCWSTR STDMETHODCALLTYPE get_String() override { return L"done"; }
        ULONG STDMETHODCALLTYPE Length() override { return 4; }
    };
}

int main()
{
    using namespace boost::ut;

    "VersionedInterfaceSharesItsBase"_test = []
    {
        auto extended = opensf::make<ExtendedResult>();
        auto base = extended.as<IFabricStringResult>();
        expect(base.get() == static_cast<IFabricStringResult *>(extended.get()));
        opensf::com_ptr<IFabricStringResult> copy;
        expect(fatal(eq(base.copy_to(copy.put()), S_OK)));
        extended.reset();
        base.reset();
        auto queried = copy.try_as<IExtendedResult>();
        expect(fatal(queried != nullptr));
        expect(eq(queried->Length(), 4u));
    };

    "QueryAcrossInterfacesPreservesIdentity"_test = []
    {
        constexpr IID unknownId{0, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
        expect(__uuidof(IUnknown) == unknownId);
        int destroyed = 0;
        auto result = opensf::make<Result>(destroyed);
        opensf::com_ptr<IFabricAsyncOperationCallback> callback;
        expect(fatal(eq(result->QueryInterface(IID_IFabricAsyncOperationCallback, callback.put_void()), S_OK)));
        expect(callback.as<IUnknown>().get() == result.as<IUnknown>().get());
        expect(callback.as<IFabricStringResult>().get() == result.get());

        result.reset();
        expect(eq(destroyed, 0));
        callback->Invoke(nullptr);
        expect(callback.as<IFabricStringResult>()->get_String()[0] == L'd');
        callback.reset();
        expect(eq(destroyed, 1));
    };

    "QueryFailureClearsOutputAndPreservesHRESULT"_test = []
    {
        int destroyed = 0;
        auto result = opensf::make<Result>(destroyed);
        void * raw = result.get();
        expect(eq(result->QueryInterface(IID_IFabricStringListResult, &raw), E_NOINTERFACE));
        expect(raw == nullptr);
        expect(eq(result->QueryInterface(IID_IFabricStringResult, nullptr), E_POINTER));
        expect(!result.try_as<IFabricStringListResult>());
        try
        {
            (void)result.as<IFabricStringListResult>();
            expect(false) << "Expected hresult_error for unsupported interface";
        }
        catch (opensf::hresult_error const & error)
        {
            expect(eq(error.code(), E_NOINTERFACE));
        }
        opensf::com_ptr<IUnknown> empty;
        expect(eq(empty.query_to(result), E_POINTER));
        expect(!result);
        expect(eq(destroyed, 1));
    };

    "ReferenceTransfersAndAliasedOutput"_test = []
    {
        int destroyed = 0;
        auto self = opensf::make_self<Result>(destroyed);
        opensf::com_ptr<IFabricAsyncOperationCallback> callback = self;
        callback->Invoke(nullptr);
        expect(self->invoked);
        self.reset();
        callback.copy_from(callback.get());
        expect(fatal(eq(callback.query_to(callback), S_OK)));
        auto copy = callback;
        opensf::com_ptr<IUnknown> moved = std::move(copy);
        expect(!copy);
        callback.reset();
        expect(eq(destroyed, 0));

        opensf::com_ptr<IUnknown> owner;
        owner.attach(moved.detach());
        expect(!moved);
        auto replacement = opensf::make<Result>(destroyed);
        *owner.put() = replacement.detach();
        expect(eq(destroyed, 1));
        owner.reset();
        expect(eq(destroyed, 2));
    };
}
