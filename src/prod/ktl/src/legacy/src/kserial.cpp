/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    kserial.cpp

    Description:
      Kernel Tempate Library (KTL): Serialization Helpers

      Serialization implementations for cases where cases
      are too long to inline.

    History:
      raymcc          24-Mar-2011         First version

--*/

#include <ktl.h>

import std;

#define RETURN_ON_ERROR(Res) \
    if (!ktl::status::succeeded(Res))\
    {\
        return Res;\
    }



void KOutChannel::Log(
    /* [in] */ ktl::StatusCode Status
    ) const
{
    // TBD
    static_cast<void>(Status);
}

void KOutChannel::Enqueue(
    /* [in] */ KMemRef& Ref
    )
{
    Ref._Param = Ref._Size;
    try { _DeferredBlocks.push_back(Ref); }
    catch (std::bad_alloc const&) { SetStatus(ktl::status::insufficient_resources); }
}


void KInChannel::Log(
    /* [in] */ ktl::StatusCode Status
    )const
{
    // TBD
    static_cast<void>(Status);
}


void KInChannel::Enqueue(
    /* [in] */ KMemRef const & Ref
    )
{
    try { _DeferredBlocks.push_back(Ref); }
    catch (std::bad_alloc const&) { SetStatus(ktl::status::insufficient_resources); }
}





//
//  KIoBuffer serializer
//
KOutChannel& operator<<(
    /* [in] */ KOutChannel& Out,
    /* [in] */ KIoBuffer::SPtr& Buf
    )
{
    std::uint8_t IsNull = true;

    // Output a flag to indicate whether the pointer is null.
    //
    if (!Buf)
    {
        Out << IsNull;
        return Out;
    }
    else
    {
        IsNull = false;
        Out << IsNull;
    }

    KIoBufferElement* Elem = Buf->First();

    // Write out the number of elements
    //
    std::uint32_t BufCount = Buf->QueryNumberOfIoBufferElements();
    Out << BufCount;

    // Now write out each address.
    //
    while (BufCount--)
    {
        std::uint32_t Size = Elem->QuerySize();
        Out << Size;
        if (Size)
        {
            const void* Address = Elem->GetBuffer();
            KMemRef Ref(Size, const_cast<void*>(Address));

            // Enqueue
            //
            Out.Enqueue(Ref);
        }
        if (BufCount)
        {
            Elem = Buf->Next(*Elem);
        }
    }

    return Out;
}

//
//  KIoBuffer deserializer
//
KInChannel& operator>>(
    /* [in] */ KInChannel& In,
    /* [in] */ KIoBuffer::SPtr& Buf
    )
{
    ktl::StatusCode Res;
    std::uint8_t IsNull;

    // Check the null/non-null flag.
    //
    In >> IsNull;
    if (IsNull)
    {
        Buf = 0;
        return In;
    }

    // If here, there is a non-null KIoBuffer to get.
    //
    if (!Buf)
    {
        KIoBuffer::CreateEmpty(Buf, In.Allocator());
    }
    else
    {
        Buf->Clear();
    }

    std::uint32_t BufCount = 0;
    In >> BufCount;

    // Now write out each address.
    //
    while (BufCount--)
    {
        std::uint32_t Size = 0;
        In >> Size;
        if (Size)
        {
            KIoBufferElement::SPtr NewEl;
            void* RawBuf = 0;
            Res = KIoBufferElement::CreateNew(
                Size,
                NewEl,
                RawBuf,
                In.Allocator());

            if (!ktl::status::succeeded(Res))
            {
                Buf->Clear();
                In.SetStatus(Res);
                return In;
            }

            Buf->AddIoBufferElement(*NewEl);
            KMemRef Ref(Size, RawBuf);
            In.Enqueue(Ref);
        }
    }

    return In;
}


//
//  KBuffer serializer
//
KOutChannel& operator<<(
    /* [in] */ KOutChannel& Out,
    /* [in] */ KBuffer::SPtr& Buf
    )
{
    std::uint8_t IsNull = true;

    // Output a flag to indicate whether the pointer is null.
    //
    if (!Buf)
    {
        Out << IsNull;
        return Out;
    }
    else
    {
        IsNull = false;
        Out << IsNull;
    }

    // Query the size
    //
    std::uint32_t Size = Buf->QuerySize();
    Out << Size;

    // If there is a nonzero-sized buffer, enqueue it for later writing.
    //
    if (Size)
    {
        const void* Address = Buf->GetBuffer();
        KMemRef Ref(Size, const_cast<void*>(Address));

        // Enqueue
        //            
        Out.Enqueue(Ref);
    }

    return Out;
}

//
// This serializer for KBuffer copies the data into the out channel so that the KBuffer object can go away immediately after this call returns.
//

KOutChannel& 
_KSerializeBuffer(
    /* [in] */ KOutChannel& Out,
    /* [in] */ KBuffer::SPtr& Buf
    )
{
    std::uint8_t IsNull = true;

    // Output a flag to indicate whether the pointer is null.
    //
    if (!Buf)
    {
        Out << IsNull;
        return Out;
    }
    else
    {
        IsNull = false;
        Out << IsNull;
    }

    // Query the size
    //
    std::uint32_t Size = Buf->QuerySize();
    Out << Size;    

    // If there is a nonzero-sized buffer, copy into the out channel.
    //
    if (Size)
    {
        const void* Address = Buf->GetBuffer();
        KMemRef Ref(Size, const_cast<void*>(Address));
        
        // Copy the data
        //
        Out << Ref;
    }

    return Out;
}


//
//  KBuffer deserializer
//
KInChannel& operator>>(
    /* [in] */ KInChannel& In,
    /* [in] */ KBuffer::SPtr& Buf
    )
{
    std::uint8_t IsNull;

    // Check the null/non-null flag.
    //
    In >> IsNull;
    if (IsNull)
    {
        Buf = 0;
        return In;
    }

    // Query the size
    //
    std::uint32_t Size = 0;
    In >> Size;

    // If there is a nonzero-sized buffer, enqueue it for later reading in pass 2
    //
    if (Size)
    {
        if (!Buf)
        {
            KBuffer::Create(Size, Buf, In.Allocator());
        }
        else
        {
            Buf->SetSize(Size);
        }
        const void* Address = Buf->GetBuffer();
        KMemRef Ref(Size, const_cast<void*>(Address));

        // Enqueue
        //
        In.Enqueue(Ref);            
    }

    return In;
}

//
// This deserializer for KBuffer should be paired with a KBuffer serialized using _KSerializeBuffer().
//

KInChannel& 
_KDeserializeBuffer(
    /* [in] */ KInChannel& In,
    /* [in] */ KBuffer::SPtr& Buf
    )
{
    std::uint8_t IsNull;

    // Check the null/non-null flag.
    //
    In >> IsNull;
    if (IsNull)
    {
        Buf = 0;
        return In;
    }

    // Query the size
    //
    std::uint32_t Size = 0;
    In >> Size;

    // If there is a nonzero-sized buffer, copy the data out.
    //
    if (Size)
    {
        if (!Buf)
        {
            KBuffer::Create(Size, Buf, In.Allocator());
        }
        else
        {
            Buf->SetSize(Size);
        }
        const void* Address = Buf->GetBuffer();
        KMemRef Ref(Size, const_cast<void*>(Address));

        // Copy data
        //
        In >> Ref;
    }

    return In;
}

//
//  Serializer for KVariant
//
KMemChannel& operator <<(
    /* [in] */ KMemChannel& Ch,
    /* [in] */ KVariant const & Var
    )
{
    // Write out the type field.
    //
    Ch << Var.Type();

    // Write out the data.
    //
    switch (Var.Type())
    {
        default:
        case KVariant::Type_EMPTY:
            break;

        case KVariant::Type_LONG:
            Ch << std::int32_t(Var);
            break;

        case KVariant::Type_ULONG:
            Ch << std::uint32_t(Var);
            break;

        case KVariant::Type_ULONGLONG:
            Ch << std::uint64_t(Var);
            break;

        case KVariant::Type_GUID:
            Ch << opensf::guid(Var);
            break;

        case KVariant::Type_KString_SPtr:
            {
               opensf::utf16::counted_string Tmp = Var;
               Ch << &Tmp;
               break;
            }
        case KVariant::Type_KMemRef:
             //TBD
            break;
    };

    return Ch;
}

//
//   Deserializer for KVariant
//
KMemChannel& operator >>(
    /* [in] */ KMemChannel& In,
    /* [in] */ KVariant& Var
    )
{
    // Read the type field.
    //
    KVariant::KVariantType TheType;

    In >> TheType;

    // Write out the data.
    //
    switch (TheType)
    {
        default:
        case KVariant::Type_EMPTY:
            Var.Clear();
            break;

        case KVariant::Type_LONG:
        {
            std::int32_t Val = 0;
            In >> Val;
            Var = Val;
            break;
        }

        case KVariant::Type_ULONG:
        {
            std::uint32_t Val = 0;
            In >> Val;
            Var = Val;
            break;
        }

        case KVariant::Type_ULONGLONG:
        {
            std::uint64_t Val = 0;
            In >> Val;
            Var = Val;
            break;
        }

        case KVariant::Type_GUID:
        {
            opensf::guid Guid;
            std::memset(&Guid, 0, sizeof(opensf::guid));
            In >> Guid;
            Var = Guid;
            break;
        }

        case KVariant::Type_KString_SPtr:
        {
            opensf::utf16::counted_string Str{};
            opensf::utf16::counted_string* PStr = &Str;
            In >> PStr;     // BUGBUG: Don't know if this succeeded
            Var = KVariant::Create(*PStr, In.Allocator()    );
            _delete(PStr->Buffer);
            break;
        }

        case KVariant::Type_KMemRef:
             //TBD
            break;
    };

    return In;
}

//
// Serializer for KIDomNode and KIMutableDomNode
//

KOutChannel& operator<<(
    /* [in] */ KOutChannel& Out,
    /* [in] */ KSharedPtr<KIDomNode>& Dom
    )
{
    std::uint8_t ObjectPresent = false;
    if (Dom)
    {
       ObjectPresent = true;
    }
    Out << ObjectPresent;
    if (!ObjectPresent)
    {
        return Out;
    }
    
    ktl::StatusCode status = ktl::status::success;
    KSharedPtr<KDom::UnicodeOutputStream> outputStream;

    status = KDom::CreateOutputStream(outputStream, Out.Allocator(), KTL_TAG_DOM);
    if (!ktl::status::succeeded(status))
    {
        Out.Log(status);
        return Out;
    }
    
    status = KDom::ToStream(Dom, *outputStream);
    if (ktl::status::succeeded(status))
    {
        KBuffer::SPtr buffer = outputStream->GetBuffer();
        buffer->SetSize(outputStream->GetStreamSize(), true);
        
        _KSerializeBuffer(Out, buffer);
    }
    else
    {
        Out.Log(status);
    }
    
    return Out;
}

KOutChannel& operator<<(
    /* [in] */ KOutChannel& Out,
    /* [in] */ KSharedPtr<KIMutableDomNode>& Dom
    )
{
    std::uint8_t ObjectPresent = false;
    if (Dom)
    {
       ObjectPresent = true;
    }
    Out << ObjectPresent;
    if (!ObjectPresent)
    {
        return Out;
    }
    
    ktl::StatusCode status = ktl::status::success;
    KSharedPtr<KDom::UnicodeOutputStream> outputStream;

    status = KDom::CreateOutputStream(outputStream, Out.Allocator(), KTL_TAG_DOM);
    if (!ktl::status::succeeded(status))
    {
        Out.Log(status);
        return Out;
    }
    
    status = KDom::ToStream(Dom, *outputStream);
    if (ktl::status::succeeded(status))
    {
        KBuffer::SPtr buffer = outputStream->GetBuffer();        
        buffer->SetSize(outputStream->GetStreamSize(), true);
        
        _KSerializeBuffer(Out, buffer);
    }
    else
    {
        Out.Log(status);
    }
    
    return Out;
}

//
// Deserializer for KIDomNode and KIMutableDomNode
//

KInChannel& operator>>(
       /* [in] */ KInChannel& In,
    /* [in][out] */ KSharedPtr<KIDomNode>& Dom
    )
{    
    Dom.Reset();
    
    // Read the stream to see if there is an object there or not.
    std::uint8_t ObjectPresent = false;
    In >> ObjectPresent;
    if (!ObjectPresent)
    {        
        return In;
    }
    
    KBuffer::SPtr buffer;
    _KDeserializeBuffer(In, buffer);

    if (buffer)
    {
        ktl::StatusCode status = KDom::CreateReadOnlyFromBuffer(buffer, In.Allocator(), KTL_TAG_DOM, Dom);
        if (!ktl::status::succeeded(status))
        {
            In.Log(status);
        }
    }
    
    return In;
}

KInChannel& operator>>(
       /* [in] */ KInChannel& In,
    /* [in][out] */ KSharedPtr<KIMutableDomNode>& Dom
    )
{    
    Dom.Reset();
    
    // Read the stream to see if there is an object there or not.
    std::uint8_t ObjectPresent = false;
    In >> ObjectPresent;
    if (!ObjectPresent)
    {        
        return In;
    }
    
    KBuffer::SPtr buffer;
    _KDeserializeBuffer(In, buffer);

    if (buffer)
    {
        ktl::StatusCode status = KDom::CreateFromBuffer(buffer, In.Allocator(), KTL_TAG_DOM, Dom);
        if (!ktl::status::succeeded(status))
        {
            In.Log(status);
        }
    }
    
    return In;
}

// _KIoChannelTransfer
//
//
ktl::StatusCode
_KIoChannelTransfer(
    /* [in] */ KInChannel&  Dest,
    /* [in] */ KOutChannel& Src,
    /* [in] */ KAllocator&
    )
{
    RETURN_ON_ERROR(Src.Status());
    RETURN_ON_ERROR(Src.Meta.Status());
    for (auto const& ref : Src._DeferredBlocks)
    {
        auto status = Src.Data.Write(ref._Size, ref._Address);
        RETURN_ON_ERROR(status);
    }
    auto status = Dest.Data.TakeBlocks(Src.Data);
    RETURN_ON_ERROR(status);
    Src._DeferredBlocks.clear();
    return Dest.Meta.TakeBlocks(Src.Meta);
}

// KSerializer::GetSizes
//
ktl::StatusCode
KSerializer::GetSizes(
    /* [out] */ std::uint32_t& MetaBytes,
    /* [out] */ std::uint32_t& DataBytes,
    /* [out] */ std::uint32_t& DeferredBytes
   )
{
    if (_OutChannel.Meta.GetBlockCount() == 0 &&
        _OutChannel.Data.GetBlockCount() == 0 &&
        _OutChannel._DeferredBlocks.empty())
    {
        return ktl::status::no_data_detected;
    }

    MetaBytes = _OutChannel.Meta.Size();
    DataBytes = _OutChannel.Data.Size();

    DeferredBytes = 0;
    for (auto const& BlockRef : _OutChannel._DeferredBlocks)
    {
        DeferredBytes += BlockRef._Size;
    }

    return ktl::status::success;
}

// KSerializer::Reset
//
ktl::StatusCode
KSerializer::Reset(
    /* [in] */ SerialBlockType Filter
   )
{
    _Iterator = 0;
    _MetaBlockCount = _OutChannel.Meta.GetBlockCount();
    _DataBlockCount = _OutChannel.Data.GetBlockCount();

    if (Filter == eBlockTypeMeta || Filter == eBlockTypeDeferred || Filter == eBlockTypeData)
    {
        _FilterType = Filter;
        return ktl::status::success;
    }

    return ktl::status::invalid_parameter_1;
}

//  KSerializer::HasDeferredBlocks
//
//
bool
KSerializer::HasDeferredBlocks()
{
    return !_OutChannel._DeferredBlocks.empty();
}


// KSerializer::NextBlock
//
// Retrieves the next block of memory in the serialzation sequence.
// The caller must COPY this memory to a network transport, file
// or other medium.
//
ktl::StatusCode
KSerializer::NextBlock(
    /* [out] */ KMemRef& BlockRef
    )
{
    ktl::StatusCode Result;

    if (_FilterType == eBlockTypeMeta)
    {
        if (_Iterator == _MetaBlockCount)
        {
            return ktl::status::no_more_entries;
        }
        Result = _OutChannel.Meta.GetBlock(_Iterator, BlockRef);
        if (!ktl::status::succeeded(Result))
        {
            return ktl::status::no_more_entries;
        }
        _Iterator++;
        return ktl::status::success;
   }
    else if (_FilterType == eBlockTypeData)
    {
        if (_Iterator == _DataBlockCount)
        {
            return ktl::status::no_more_entries;
        }
        Result = _OutChannel.Data.GetBlock(_Iterator, BlockRef);
        if (!ktl::status::succeeded(Result))
        {
            return ktl::status::no_more_entries;
        }
        _Iterator++;
        return ktl::status::success;
    }
    else if (_FilterType == eBlockTypeDeferred)
    {
       if (_Iterator >= _OutChannel._DeferredBlocks.size())
       {
           return ktl::status::no_more_entries;
       }
       BlockRef = _OutChannel._DeferredBlocks[_Iterator++];
       return ktl::status::success;
    }
    return ktl::status::internal_error;
}

KSerializer::KSerializer()
    :   _OutChannel(GetThisAllocator())
{
    _Iterator = 0;
    _MetaBlockCount = 0;
    _DataBlockCount = 0;
}

KSerializer::~KSerializer()
{
}



///////////////////////////////////////////////////////////////////////////////
//
// KDeserializer
//

KDeserializer::KDeserializer()
    :   _InChannel(GetThisAllocator())
{

}

KDeserializer::~KDeserializer()
{

}


ktl::StatusCode
KDeserializer::UntypedDeserialize(
    /* [in] */ void* UserContext,
    /* [in] */ PfnKConstruct   ConstructorPtr,
    /* [in] */ PfnKDeserialize DeserializerPtr,
    /* [out] */ void*& TheObject
    )
{

    _InChannel.ResetCursors();
    _InChannel.UserContext = UserContext;
    TheObject = nullptr;
    ktl::StatusCode Result = ConstructorPtr(_InChannel, TheObject);
    if (!ktl::status::succeeded(Result))
    {
        return Result;
    }
    DeserializerPtr(_InChannel, TheObject);
    return _InChannel.Status();
}


ktl::StatusCode
KDeserializer::LoadBlock(
    /* [in] */ SerialBlockType Type,
    /* [in] */ KMemRef const& BlockRef
    )
{
    ktl::StatusCode Result;

    if (Type == eBlockTypeMeta)
    {
        Result = _InChannel.Meta.Write(BlockRef._Param, BlockRef._Address);
        return Result;
    }
    else if (Type == eBlockTypeData)
    {
        Result = _InChannel.Data.Write(BlockRef._Param, BlockRef._Address);
        return Result;
    }

    return ktl::status::invalid_parameter_1;
}

//  KDeserializer::HasDeferredBlocks
//
//
bool
KDeserializer::HasDeferredBlocks()
{
    _InChannel._DeferredCursor = 0;
    return !_InChannel._DeferredBlocks.empty();
}

// NextDeferredBlock
//

ktl::StatusCode
KDeserializer::NextDeferredBlock(
    KMemRef& Destination
    )
{
    if (_InChannel._DeferredCursor >= _InChannel._DeferredBlocks.size())
    {
        return ktl::status::no_more_entries;
    }

    Destination = _InChannel._DeferredBlocks[_InChannel._DeferredCursor++];
    return ktl::status::success;
}


///////////////////////////////////////////////////////////////////////////////
//
// _KTransferAgent
//


// _KTransferAgent::Read
//
// Reads all the data blocks from the serializer and makes
// internal copies.   The serializer can be deallocated once
// this completes.
//
ktl::StatusCode
_KTransferAgent::Read(
    /* [in] */ KSerializer& Ser
    )
{
    ktl::StatusCode Result;

    for (Ser.Reset(eBlockTypeMeta);;)
    {
        KMemRef Src;
        Result = Ser.NextBlock(Src);
        if (Result == ktl::status::no_more_entries)
        {
            break;
        }
        Result = _Meta.Write(Src._Param, Src._Address);
        if (!ktl::status::succeeded(Result))
        {
            return Result;
        }
    }

    for (Ser.Reset(eBlockTypeData);;)
    {
        KMemRef Src;
        Result = Ser.NextBlock(Src);
        if (Result == ktl::status::no_more_entries)
        {
            break;
        }
        Result = _Data.Write(Src._Param, Src._Address);
        if (!ktl::status::succeeded(Result))
        {
            return Result;
        }

    }

    for (Ser.Reset(eBlockTypeDeferred);;)
    {
        KMemRef Src;
        Result = Ser.NextBlock(Src);
        if (Result == ktl::status::no_more_entries)
        {
            break;
        }
        Result = _BlockData.Write(Src._Param, Src._Address);
        if (!ktl::status::succeeded(Result))
        {
            return Result;
        }
    }

    return ktl::status::success;
}


ktl::StatusCode
_KTransferAgent::GetMessageId(
    /* [out] */ KGuid& MsgId
    )
{
    ktl::StatusCode Result;

    // Read the GUID as the first 16 bytes of the InChannel
    //
    _Data.ResetCursor();
    std::uint32_t Size = _Data.Size();
    if (Size < sizeof(opensf::guid))
    {
        // This should not have happened.
        // Something went wrong well before this.
        //
        return ktl::status::internal_error;
    }

    // Read the GUID
    //
    std::uint32_t TotalRead = 0;
    Result = _Data.Read(sizeof(opensf::guid), &MsgId, &TotalRead);
    if (TotalRead != sizeof(opensf::guid))
    {
        return ktl::status::internal_error;
    }
    _Data.ResetCursor();
    return ktl::status::success;
}

// Destructor
//
//
_KTransferAgent::~_KTransferAgent()
{
    Cleanup();
}

// Cleanup
//
//
void
_KTransferAgent::Cleanup()
{
    _Meta.Reset();
    _Data.Reset();
    _BlockData.Reset();
}

//  _KTransferAgent::WritePass1
//
//
ktl::StatusCode
_KTransferAgent::WritePass1(
    /* [in] */ KDeserializer& Deser
    )
{
    ktl::StatusCode Res;

    // Process the metadata blocks.
    //
    std::uint32_t MetaBlocks = _Meta.GetBlockCount();
    KMemRef Mem;

    for (std::uint32_t i = 0; i < MetaBlocks; i++)
    {
        Res = _Meta.GetBlock(i, Mem);
        if (!ktl::status::succeeded(Res))
        {
            return Res;
        }
        Res = Deser.LoadBlock(
            eBlockTypeMeta,
            Mem
            );
        if (!ktl::status::succeeded(Res))
        {
            return Res;
        }
    }

    std::uint32_t DataBlocks = _Data.GetBlockCount();

    for (std::uint32_t i = 0; i < DataBlocks; i++)
    {
        Res = _Data.GetBlock(i, Mem);
        if (!ktl::status::succeeded(Res))
        {
            return Res;
        }
        Res = Deser.LoadBlock(
            eBlockTypeData,
            Mem
            );
        if (!ktl::status::succeeded(Res))
        {
            return Res;
        }
    }

    return ktl::status::success;
}

// _KTransferAgent::WritePass2
//
//
ktl::StatusCode
_KTransferAgent::WritePass2(
    /* [in] */ KDeserializer& Deser
    )
{
    // If there is no second pass required, we're done already.
    //
    if (Deser.HasDeferredBlocks() == false)
    {
        return ktl::status::success;
    }

    // Tranfer stuff from the _BlockData channel into the
    // object buffers
    //
    ktl::StatusCode Res;
    KMemRef Mem;
    _BlockData.ResetCursor();


    for (;;)
    {
       Res = Deser.NextDeferredBlock(Mem);
       if (Res == ktl::status::no_more_entries)
       {
           break;
       }
       if (!ktl::status::succeeded(Res))
       {
            return Res;
       }
       std::uint32_t TotalRead = 0;
       Res = _BlockData.Read(Mem._Size, Mem._Address, &TotalRead);
       if (!ktl::status::succeeded(Res) || TotalRead != Mem._Size)
       {
            return Res;
       }
    }
    return ktl::status::success;
}

//
// KMessageTypeInfo methods.
//

ktl::StatusCode
KMessageTypeInfo::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KMessageTypeInfo::SPtr& Result
    )
{
    Result = _new(AllocationTag, Allocator) KMessageTypeInfo();
    return (Result == nullptr )? ktl::status::insufficient_resources : ktl::status::success;
}

KMessageTypeInfo::KMessageTypeInfo()
{
    std::memset(&_MessageTypeId, 0, sizeof(_MessageTypeId));

    _KConstruct = nullptr;
    _KDeserializer = nullptr;
    _KSerializer = nullptr;
    _KDestruct = nullptr;
    _KCastToSharedBase = nullptr;

    _UserContext = nullptr;
}

KMessageTypeInfo::~KMessageTypeInfo()
{
}

//
// KMessageTypeInfoTable methods.
//

ktl::StatusCode
KMessageTypeInfoTable::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KMessageTypeInfoTable::SPtr& Result,
    /* [in] */ std::uint32_t HashTableSize
    )
{
    Result = _new(AllocationTag, Allocator) KMessageTypeInfoTable(AllocationTag, HashTableSize);
    if (!Result)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
    }

    return status;
}

KMessageTypeInfoTable::KMessageTypeInfoTable(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t HashTableSize
    ) :
    _AllocationTag(AllocationTag)
{
    try { _TypeTable.reserve(HashTableSize); }
    catch (std::bad_alloc const&) { SetConstructorStatus(ktl::status::insufficient_resources); }
}

ktl::StatusCode KMessageTypeInfoTable::Register(opensf::guid const& id, KMessageTypeInfo::SPtr entry, bool replace)
{
    K_LOCK_BLOCK(_TableLock)
    {
        try
        {
            auto [it, added] = _TypeTable.try_emplace(id, std::move(entry));
            if (added) { return ktl::status::success; }
            if (!replace) { return ktl::status::object_name_collision; }
            it->second = std::move(entry);
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }
    return ktl::status::object_name_exists;
}

KMessageTypeInfoTable::~KMessageTypeInfoTable()
{
}

