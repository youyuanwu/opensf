

/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    knetworkendpoint.cpp

    Description:
      Kernel Tempate Library (KTL): KNetworkEndpoint

    History:
      raymcc          15-May-2012         Initial version.

    Notes:


--*/

#include <ktl.h>

KNetworkEndpoint::KNetworkEndpoint()
{
}

KNetworkEndpoint::~KNetworkEndpoint()
{
}

KHttpNetworkEndpoint::KHttpNetworkEndpoint()
{
}

KHttpNetworkEndpoint::~KHttpNetworkEndpoint()
{
}



ktl::StatusCode
KHttpNetworkEndpoint::Create(
     /* [in] */ KUriView&   HttpUri,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KNetworkEndpoint::SPtr& NewEp
    )
{
    if (HttpUri.IsEmpty() || !HttpUri.IsValid())
    {
        return ktl::status::object_path_syntax_bad;
    }

    // Verify that the scheme is HTTP/HTTPS and that the
    // authority/host is present.
    //
    KStringView Scheme = HttpUri.Get(KUri::eScheme);
    if (Scheme.CompareNoCase(KStringView(L"http")) != 0
        && Scheme.CompareNoCase(KStringView(L"https")) != 0)
    {
        return ktl::status::object_path_syntax_bad;
    }

    KStringView Auth = HttpUri.Get(KUri::eAuthority);
    if (Auth.Length() == 0)
    {
        return ktl::status::object_path_syntax_bad;
    }

    KUri::SPtr NewUrl;
    ktl::StatusCode Res = KUri::Create(HttpUri, Allocator, NewUrl);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    KHttpNetworkEndpoint::SPtr Ep = _new(KTL_TAG_NETWORK_ENDPOINT, Allocator) KHttpNetworkEndpoint();
    if (!Ep)
    {
        return ktl::status::insufficient_resources;
    }

    Ep->_Url = NewUrl;
    NewEp = up_cast<KNetworkEndpoint, KHttpNetworkEndpoint>(Ep);

    return ktl::status::success;
}



KRvdTcpNetworkEndpoint::KRvdTcpNetworkEndpoint()
{
}

KRvdTcpNetworkEndpoint::~KRvdTcpNetworkEndpoint()
{
}

ktl::StatusCode
KRvdTcpNetworkEndpoint::Create(
     /* [in] */ KUriView&   ProposedUri,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KNetworkEndpoint::SPtr& NewEp
    )
{
    NewEp = 0;

    // The scheme should eventually be rvd.tcp once we have RDMA in place
    //
    if (!ProposedUri.IsValid() ||
         ProposedUri.Get(KUriView::eScheme).Compare(KStringView(L"rvd")) != 0)
    {
        return ktl::status::invalid_parameter;
    }

    KUri::SPtr TmpUri;
    ktl::StatusCode Res = KUri::Create(ProposedUri, Allocator, TmpUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    KRvdTcpNetworkEndpoint::SPtr TmpEp = _new(KTL_TAG_NETWORK_ENDPOINT, Allocator) KRvdTcpNetworkEndpoint();
    if (!TmpEp)
    {
        return ktl::status::insufficient_resources;
    }

    TmpEp->_Uri = TmpUri;
    NewEp = (KNetworkEndpoint::SPtr&) TmpEp;

    return ktl::status::success;
}

