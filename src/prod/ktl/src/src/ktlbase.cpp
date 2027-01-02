/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    ktlbase.cpp

    Description:
      Kernel Tempate Library (KTL)

      Implements global allocators and other system-wide entry points.

    History:
      raymcc          20-Aug-2010         Initial version.

--*/

module opensf.ktl.runtime;
import std;

//
// Global data structures used by KSystem.
//


//* Grandfathered KtlSystemDefaultImp imp - may be removed
class KtlSystemImp : public KtlSystemBase
{
public:
    static ktl::StatusCode
    Create(
        /* [out] */ KtlSystemImp*& ResultSystem
        );
    
    KtlSystemImp()
        :   KtlSystemBase(KGuid())
    {
    }

    ~KtlSystemImp() override = default;

    void Delete(/* [in] */ std::uint32_t TimeoutInMs = 5000);

    
    bool _EnableVNetworking;
};

KtlSystemImp* GrandFatheredKtlSystemSingleton = nullptr;


ktl::StatusCode
KtlSystemImp::Create(
    /* [out] */ KtlSystemImp*& ResultSystem
    )
{
    ResultSystem = new (std::nothrow) KtlSystemImp();

    ktl::StatusCode status;
    if (ResultSystem == nullptr)
    {
        status = ktl::status::insufficient_resources;
    }
    else
    {
        status = ResultSystem->Status();
        if (!ktl::status::succeeded(status))
        {
            delete ResultSystem;
            ResultSystem = nullptr;
        }
        else
        {            
            // Grandfathered behavior
            ResultSystem->SetStrictAllocationChecks(false);
            ResultSystem->Activate(KtlSystem::InfiniteTime);
            status = ResultSystem->Status();
            if (!ktl::status::succeeded(status))
            {
                ResultSystem->Delete();
                ResultSystem = nullptr;
            }   
        }
    }

    return status;
}

void
KtlSystemImp::Delete(
    /* [in] */ std::uint32_t TimeoutInMs
    )
{
    std::uint32_t       timeout = this->GetStrictAllocationChecks() ? TimeoutInMs : KtlSystem::InfiniteTime;
    this->Deactivate(timeout);
    delete this;
}

extern "C++" {
ktl::StatusCode
KtlSystem::Initialize(
    /* [in] */ bool EnableVNetworking,
    /* [out][optional] */ KtlSystem* *const OptResultSystem
    )
{
    ktl::Invariant(GrandFatheredKtlSystemSingleton == nullptr, "GrandFatheredKtlSystemSingleton == nullptr");
    ktl::StatusCode status = KtlSystemImp::Create(GrandFatheredKtlSystemSingleton);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    if (OptResultSystem != nullptr)
    {
        *OptResultSystem = GrandFatheredKtlSystemSingleton;
    }
    GrandFatheredKtlSystemSingleton->_EnableVNetworking = EnableVNetworking;
    
    return status;
}

ktl::StatusCode
KtlSystem::Initialize(
    /* [out][optional] */ KtlSystem* *const OptResultSystem
    )
{
    return Initialize(true,
                      OptResultSystem);
}


void
KtlSystem::Shutdown(
    /* [in] */ std::uint32_t TimeoutInMs
    )
{
    if (GrandFatheredKtlSystemSingleton != nullptr)
    {
        GrandFatheredKtlSystemSingleton->Delete(TimeoutInMs);
        GrandFatheredKtlSystemSingleton = nullptr;
    }
}

KtlSystem&
KtlSystem::GetDefaultKtlSystem()
{
    ktl::DebugAssert([&] { return GrandFatheredKtlSystemSingleton != nullptr; });
    return *GrandFatheredKtlSystemSingleton;
}
}

