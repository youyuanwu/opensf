#include <opensf/com.h>
#include <FabricCommon.h>
#include <boost/test/unit_test.hpp>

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

    BOOST_AUTO_TEST_CASE(VersionedInterfaceSharesItsBase)
    {
        auto extended = opensf::make<ExtendedResult>();
        auto base = extended.as<IFabricStringResult>();
        BOOST_CHECK(base.get() == static_cast<IFabricStringResult *>(extended.get()));
        opensf::com_ptr<IFabricStringResult> copy;
        BOOST_REQUIRE_EQUAL(base.copy_to(copy.put()), S_OK);
        extended.reset();
        base.reset();
        auto queried = copy.try_as<IExtendedResult>();
        BOOST_REQUIRE(queried);
        BOOST_CHECK_EQUAL(queried->Length(), 4u);
    }

    BOOST_AUTO_TEST_CASE(QueryAcrossInterfacesPreservesIdentity)
    {
        int destroyed = 0;
        auto result = opensf::make<Result>(destroyed);
        opensf::com_ptr<IFabricAsyncOperationCallback> callback;
        BOOST_REQUIRE_EQUAL(result->QueryInterface(IID_IFabricAsyncOperationCallback, callback.put_void()), S_OK);
        BOOST_CHECK(callback.as<IUnknown>().get() == result.as<IUnknown>().get());
        BOOST_CHECK(callback.as<IFabricStringResult>().get() == result.get());

        result.reset();
        BOOST_CHECK_EQUAL(destroyed, 0);
        callback->Invoke(nullptr);
        BOOST_CHECK(callback.as<IFabricStringResult>()->get_String()[0] == L'd');
        callback.reset();
        BOOST_CHECK_EQUAL(destroyed, 1);
    }

    BOOST_AUTO_TEST_CASE(QueryFailureClearsOutputAndPreservesHRESULT)
    {
        int destroyed = 0;
        auto result = opensf::make<Result>(destroyed);
        void * raw = result.get();
        BOOST_CHECK_EQUAL(result->QueryInterface(IID_IFabricStringListResult, &raw), E_NOINTERFACE);
        BOOST_CHECK(raw == nullptr);
        BOOST_CHECK_EQUAL(result->QueryInterface(IID_IFabricStringResult, nullptr), E_POINTER);
        BOOST_CHECK(!result.try_as<IFabricStringListResult>());
        BOOST_CHECK_EXCEPTION((void)result.as<IFabricStringListResult>(), opensf::hresult_error,
            [](opensf::hresult_error const & error) { return error.code() == E_NOINTERFACE; });
        opensf::com_ptr<IUnknown> empty;
        BOOST_CHECK_EQUAL(empty.query_to(result), E_POINTER);
        BOOST_CHECK(!result);
        BOOST_CHECK_EQUAL(destroyed, 1);
    }

    BOOST_AUTO_TEST_CASE(ReferenceTransfersAndAliasedOutput)
    {
        int destroyed = 0;
        auto self = opensf::make_self<Result>(destroyed);
        opensf::com_ptr<IFabricAsyncOperationCallback> callback = self;
        callback->Invoke(nullptr);
        BOOST_CHECK(self->invoked);
        self.reset();
        callback.copy_from(callback.get());
        BOOST_REQUIRE_EQUAL(callback.query_to(callback), S_OK);
        auto copy = callback;
        opensf::com_ptr<IUnknown> moved = std::move(copy);
        BOOST_CHECK(!copy);
        callback.reset();
        BOOST_CHECK_EQUAL(destroyed, 0);

        opensf::com_ptr<IUnknown> owner;
        owner.attach(moved.detach());
        BOOST_CHECK(!moved);
        auto replacement = opensf::make<Result>(destroyed);
        *owner.put() = replacement.detach();
        BOOST_CHECK_EQUAL(destroyed, 1);
        owner.reset();
        BOOST_CHECK_EQUAL(destroyed, 2);
    }
}
