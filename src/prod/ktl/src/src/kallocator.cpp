/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kallocator.cpp

    Description:
        Interfaces and routines related to memory allocation.

    History:
      Peng Li (pengli)  30-September-2010         Initial version.

--*/

module;

#include <cstdint>

module opensf.ktl.memory;
import std;

std::atomic<bool> KAllocatorSupport::gs_AllocCountsDisabled{false};
alignas(16) std::atomic<std::int32_t> KAllocatorSupport::gs_AllocCounts[gs_AllocCountsSize]{};

std::size_t
KAllocatorSupport::GetAllocatedSize(/* [in] */ void* Mem)
{
    return (static_cast<Preamble*>(Mem) - 1)->AllocatedSize;
}

void*
KAllocatorSupport::GetAllocationCaller(/* [in] */ void* Mem)
{
    return (static_cast<Preamble*>(Mem) - 1)->AllocationCaller;
}

KAllocator&
KAllocatorSupport::GetAllocator(/* [in] */ void const * ApplicationObject)
{
    auto result = (static_cast<const Preamble*>(ApplicationObject) - 1)->Allocator;
    ktl::Invariant(result != nullptr, "result != nullptr");
    return *result;
}

std::uint32_t
KAllocatorSupport::GetAllocationTag(/* [in] */ void const * ApplicationObject)
{
    return (static_cast<const Preamble*>(ApplicationObject) - 1)->Tag;
}

void
KAllocatorSupport::AssertValidLength(/* [in] */ void* Obj, /* [in] */ std::size_t Size)
{
    ktl::Invariant(GetAllocatedSize(Obj) == Size, "GetAllocatedSize(Obj) == Size");
}

std::uint32_t
KAllocatorSupport::GetArrayElementCount(/* [in] */ void* Obj)
{
    auto preamble = static_cast<Preamble*>(Obj) - 1;
    std::uint32_t result = preamble->ArrayElementCount;
    ktl::Invariant(result > 0, "result > 0");

    return result;
}

void
operator delete(void* memory, std::uint32_t, KAllocator&) noexcept
{
    KAllocatorSupport::Free(memory);
}

void
operator delete[](void* memory, std::uint32_t, KAllocator&) noexcept
{
    KAllocatorSupport::Free(memory);
}

// BUG: This method s/b be forced inline for perf reasons in retail build BUT there is a bug in the VS c++ where
//      bogus indexing code is gen'ed when maintaining the gs_AllocCounts[] values - until then it is here
//
void*
KAllocatorSupport::Allocate(
	/* [in] */ KAllocator& Allocator,
	/* [in] */ std::size_t Size,
	/* [in] */ std::uint32_t Tag,
	/* [in] */ void* Caller,
	/* [in] */ std::uint32_t NumberOfElements)
{
	if (Size > SIZE_MAX - sizeof(Preamble)) { return nullptr; }
	void* base;
	try { base = Allocator.AllocWithTag(sizeof(Preamble) + Size, Tag); }
	catch (std::bad_alloc const&) { return nullptr; }

	if (base == nullptr)
	{
		return nullptr;
	}

	if (!gs_AllocCountsDisabled)
	{
		// NOTE: The low order 4 bits of heap allocated objects are on 16 bytes boundaries (hence the >> 4) and so the most random
		//       bits to be usd as a counter index start at the 5th bit.

		++gs_AllocCounts[(reinterpret_cast<std::uintptr_t>(base) >> 4) & (gs_AllocCountsSize - 1)];
	}

	Preamble* preamble = reinterpret_cast<Preamble*>(base);
	preamble->Allocator = &Allocator;

	preamble->Tag = Tag;

	preamble->ArrayElementCount = NumberOfElements;
	preamble->AllocationCaller = Caller;
	preamble->AllocatedSize = Size;

	return (void*)(preamble + 1);
}
// #pragma optimize( "", on )

