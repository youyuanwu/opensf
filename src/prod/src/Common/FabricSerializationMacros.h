// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define CheckReadFieldSuccess(_status) \
    if (FabricSerializationStatus::IsError(_status) || FabricSerializationStatus::ScopeEnd == _status) \
    { \
        return _status; \
    }

#define DEFINE_AS_BLITTABLE(TYPE)           \
template <>                                 \
struct FabricSerializationTraits<TYPE>      \
{                                           \
    static const bool IsBlittable = true;   \
};                                          \

#define FABRIC_SERIALIZE_AS_(USER_TYPE, PRIMITIVE_TYPE)                                         \
template <> struct FabricSerializableTraits<USER_TYPE>                                          \
{                                                                                               \
    static const bool IsSerializable = true;                                                    \
                                                                                                \
    static NTSTATUS FabricSerialize(FabricSerializationHelper * helper, USER_TYPE & t)          \
    {                                                                                           \
        return helper->Write(static_cast<PRIMITIVE_TYPE>(t));                                   \
    }                                                                                           \
                                                                                                \
    static NTSTATUS FabricDeserialize(FabricSerializationHelper * helper, USER_TYPE & t)        \
    {                                                                                           \
        PRIMITIVE_TYPE temp;                                                                    \
        NTSTATUS _status = helper->Read(temp);                                                   \
        CheckReadFieldSuccess(_status);                                                          \
        t = static_cast<USER_TYPE>(temp);                                                       \
        return _status;                                                                          \
    }                                                                                           \
};                                                                                              \

#define FABRIC_SERIALIZE_AS_CHAR(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, CHAR);
#define FABRIC_SERIALIZE_AS_UCHAR(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, UCHAR);

#define FABRIC_SERIALIZE_AS_SHORT(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, SHORT);
#define FABRIC_SERIALIZE_AS_USHORT(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, USHORT);

#define FABRIC_SERIALIZE_AS_LONG(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, LONG);
#define FABRIC_SERIALIZE_AS_ULONG(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, ULONG);

#define FABRIC_SERIALIZE_AS_LONG64(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, LONG64);
#define FABRIC_SERIALIZE_AS_ULONG64(USER_TYPE) FABRIC_SERIALIZE_AS_(USER_TYPE, ULONG64);

#define FABRIC_SERIALIZE_AS_BYTEARRAY(USER_TYPE)                                                \
DEFINE_AS_BLITTABLE(USER_TYPE)                                                                  \
template <> struct FabricSerializableTraits<USER_TYPE>                                          \
{                                                                                               \
    static const bool IsSerializable = true;                                                    \
                                                                                                \
    static NTSTATUS FabricSerialize(FabricSerializationHelper * helper, USER_TYPE & t)          \
    {                                                                                           \
        return helper->WriteByteArray(&t, sizeof(USER_TYPE));                                   \
    }                                                                                           \
                                                                                                \
    static NTSTATUS FabricDeserialize(FabricSerializationHelper * helper, USER_TYPE & t)        \
    {                                                                                           \
        return helper->ReadByteArray(&t, sizeof(USER_TYPE));                                    \
    }                                                                                           \
};                                                                                              \

#define DEFINE_USER_ARRAY_UTILITY(TYPE)                                                                         \
template <> struct ArrayUtility<TYPE>                                                                           \
{                                                                                                               \
    static NTSTATUS WriteArray(Serialization::IFabricSerializableStream * stream, TYPE * data, ULONG count)        \
    {                                                                                                           \
        Serialization::IFabricSerializable ** ptrArray = new Serialization::IFabricSerializable*[count];        \
                                                                                                                \
        if (ptrArray == nullptr)                                                                                \
        {                                                                                                       \
            return FabricSerializationStatus::InsufficientResources;                                            \
        }                                                                                                       \
                                                                                                                \
        for (ULONG i = 0; i < count; ++i)                                                                       \
        {                                                                                                       \
            ptrArray[i] = &(data[i]);                                                                           \
        }                                                                                                       \
                                                                                                                \
        NTSTATUS _status = stream->WriteSerializableArray(ptrArray, count);                                      \
                                                                                                                \
        delete [] ptrArray;                                                                                     \
        ptrArray = nullptr;                                                                                     \
                                                                                                                \
        return _status;                                                                                          \
    }                                                                                                           \
                                                                                                                \
    static NTSTATUS ReadArray(Serialization::IFabricSerializableStream * stream, TYPE * data, ULONG & count)       \
    {                                                                                                           \
        if (count == 0)                                                                                         \
        {                                                                                                       \
            return stream->ReadSerializableArray(nullptr, count);                                               \
        }                                                                                                       \
                                                                                                                \
        Serialization::IFabricSerializable ** ptrArray = new Serialization::IFabricSerializable*[count];        \
                                                                                                                \
        if (ptrArray == nullptr)                                                                                \
        {                                                                                                       \
            return FabricSerializationStatus::InsufficientResources;                                            \
        }                                                                                                       \
                                                                                                                \
        for (ULONG i = 0; i < count; ++i)                                                                       \
        {                                                                                                       \
            ptrArray[i] = &(data[i]);                                                                           \
        }                                                                                                       \
                                                                                                                \
        NTSTATUS _status = stream->ReadSerializableArray(ptrArray, count);                                       \
                                                                                                                \
        delete [] ptrArray;                                                                                     \
        ptrArray = nullptr;                                                                                     \
                                                                                                                \
        return _status;                                                                                          \
    }                                                                                                           \
};                                                                                                              \

// Below code was generated by a tool

#define CheckStatus(_status)         \
    if (FabricSerializationStatus::IsError(_status)) \
    {                               \
        return _status;              \
    }                               \



#define FABRIC_FIELDS_01(ARG0) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_02(ARG0, ARG1) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_03(ARG0, ARG1, ARG2) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_04(ARG0, ARG1, ARG2, ARG3) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_05(ARG0, ARG1, ARG2, ARG3, ARG4) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_06(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_07(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_08(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_09(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_10(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_11(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_12(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_13(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_14(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_15(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_16(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_17(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_18(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_19(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_20(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_21(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_22(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_23(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_24(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_25(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_26(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \


#define FABRIC_FIELDS_27(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \

    #define FABRIC_FIELDS_28(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26, ARG27) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG27);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG27);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }

    #define FABRIC_FIELDS_29(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26, ARG27, ARG28) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG27);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG28);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG27);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG28);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \

    #define FABRIC_FIELDS_30(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26, ARG27, ARG28, ARG29) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG27);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG28);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG29);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG27);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG28);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG29);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }

    #define FABRIC_FIELDS_31(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26, ARG27, ARG28, ARG29, ARG30) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG27);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG28);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG29);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG30);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG27);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG28);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG29);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG30);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \

    #define FABRIC_FIELDS_30(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24, ARG25, ARG26, ARG27, ARG28, ARG29) \
    virtual NTSTATUS Write(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Write(stream);              \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.WriteStartType();                \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG0);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG1);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG2);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG3);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG4);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG5);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG6);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG7);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG8);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG9);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG10);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG11);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG12);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG13);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG14);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG15);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG16);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG17);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG18);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG19);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG20);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG21);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG22);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG23);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG24);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG25);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG26);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG27);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG28);                    \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Write(ARG29);                    \
        CheckStatus(_status);                                   \
                                                                \
        return streamHelper.WriteEndType();                     \
    }                                                           \
                                                                \
    virtual NTSTATUS Read(Serialization::IFabricSerializableStream * stream) \
    {                                                           \
        NTSTATUS _status = __super::Read(stream);               \
        CheckStatus(_status);                                   \
                                                                \
        FabricSerializationHelper streamHelper(stream);         \
                                                                \
        _status = streamHelper.ReadStartType();                 \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG0);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG1);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG2);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG3);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG4);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG5);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG6);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG7);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG8);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG9);                      \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG10);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG11);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG12);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG13);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG14);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG15);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG16);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG17);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG18);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG19);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG20);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG21);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG22);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG23);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG24);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG25);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG26);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG27);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG28);                     \
        CheckStatus(_status);                                   \
                                                                \
        _status = streamHelper.Read(ARG29);                     \
        CheckStatus(_status);                                   \
                                                                \
        return stream->ReadEndType();                           \
    }                                                           \

#define FABRIC_PRIMITIVE_FIELDS_01(ARG0)                    \
NTSTATUS FabricSerialize(FabricSerializationHelper * helper)\
{                                                           \
    NTSTATUS _status = helper->Write(ARG0);                 \
    return _status;                                         \
}                                                           \
                                                            \
NTSTATUS FabricDeserialize(FabricSerializationHelper * helper) \
{                                                           \
    NTSTATUS _status = helper->Read(ARG0);                  \
    return _status;                                         \
}                                                           \

#define FABRIC_PRIMITIVE_FIELDS_02(ARG0, ARG1)              \
NTSTATUS FabricSerialize(FabricSerializationHelper * helper)\
{                                                           \
    NTSTATUS _status = helper->Write(ARG0);                 \
    CheckStatus(_status);                                   \
    _status = helper->Write(ARG1);                          \
    return _status;                                         \
}                                                           \
                                                            \
NTSTATUS FabricDeserialize(FabricSerializationHelper * helper) \
{                                                           \
    NTSTATUS _status = helper->Read(ARG0);                  \
    CheckStatus(_status);                                   \
    _status = helper->Read(ARG1);                           \
    return _status;                                         \
}                                                           \

#define FABRIC_PRIMITIVE_FIELDS_03(ARG0, ARG1, ARG2)        \
NTSTATUS FabricSerialize(FabricSerializationHelper * helper)\
{                                                           \
    NTSTATUS _status = helper->Write(ARG0);                 \
    CheckStatus(_status);                                   \
    _status = helper->Write(ARG1);                          \
    CheckStatus(_status);                                   \
    _status = helper->Write(ARG2);                          \
    return _status;                                         \
}                                                           \
                                                            \
NTSTATUS FabricDeserialize(FabricSerializationHelper * helper) \
{                                                           \
    NTSTATUS _status = helper->Read(ARG0);                  \
    CheckStatus(_status);                                   \
    _status = helper->Read(ARG1);                           \
    CheckStatus(_status);                                   \
    _status = helper->Read(ARG2);                           \
    return _status;                                         \
}
