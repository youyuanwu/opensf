/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    ktlbase.cpp

    Description:
      Kernel Tempate Library (KTL)

      Implements global allocators and other system-wide entry points.

    History:
      raymcc          20-Aug-2010         Initial version.

--*/

#include <ktl.h>

//
// Global data structures used by KSystem.
//


//* Grandfathered KtlSystemDefaultImp imp - may be removed
class KtlSystemImp : public KtlSystemBase
{
public:
    static NTSTATUS
    Create(
        KtlSystemImp*& ResultSystem
        );
    
    FAILABLE
    KtlSystemImp()
        :   KtlSystemBase(KGuid())
    {
    }

    ~KtlSystemImp()
    {
    }

    void Delete(std::uint32_t TimeoutInMs = 5000);

    
    std::uint8_t _EnableVNetworking;
};

KtlSystemImp* GrandFatheredKtlSystemSingleton = nullptr;


NTSTATUS
KtlSystemImp::Create(
    KtlSystemImp*& ResultSystem
    )
{
    ResultSystem = new (std::nothrow) KtlSystemImp();

    NTSTATUS status;
    if (ResultSystem == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
    }
    else
    {
        status = ResultSystem->Status();
        if (!NT_SUCCESS(status))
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
            if (!NT_SUCCESS(status))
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
    std::uint32_t TimeoutInMs
    )
{
    std::uint32_t       timeout = this->GetStrictAllocationChecks() ? TimeoutInMs : KtlSystem::InfiniteTime;
    this->Deactivate(timeout);
    delete this;
}

NTSTATUS
KtlSystem::Initialize(
    std::uint8_t EnableVNetworking,
    KtlSystem* *const OptResultSystem
    )
{
    KFatal(GrandFatheredKtlSystemSingleton == nullptr);
    NTSTATUS status = KtlSystemImp::Create(GrandFatheredKtlSystemSingleton);
    if (!NT_SUCCESS(status))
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

NTSTATUS
KtlSystem::Initialize(
    KtlSystem* *const OptResultSystem
    )
{
    return Initialize(true,
                      OptResultSystem);
}


void
KtlSystem::Shutdown(
    std::uint32_t TimeoutInMs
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
    KAssert(GrandFatheredKtlSystemSingleton != nullptr);
    return *GrandFatheredKtlSystemSingleton;
}

