// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include <cwchar>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ByteBuffer.h"
#include "Common/DateTime.h"
#include "Common/DateTimeInterop.h"
#include "Common/Guid.h"
#include "Common/Serializable.h"
import opensf.common.json;
#include "Common/TimeSpan.h"
#include "Common/Types.h"
#include "Common/Uri.h"
#include "Common/Utility.h"

#include "ServiceModel/QueryResultTypes.h"
#include "ServiceModel/ContainerInfoData.h"
#include "ServiceModel/LoadMetricInformation.h"
#include "ServiceModel/NodeLoadMetricInformation.h"
#include "ServiceModel/EntityHealthTypes.h"
#include "ServiceModel/ServiceTypeHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicy.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "ServiceModel/reliability/failover/AveragePartitionLoadScalingTrigger.h"
#include "ServiceModel/reliability/failover/InstanceCountScalingMechanism.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.win32.scalars;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace ServiceModel;
using namespace Naming;
using namespace Management::HealthManager;

namespace Common
{
    namespace ObjectKind
    {
        enum Enum
        {
            OBJECT_KIND_1 = 1,
            OBJECT_KIND_2 = 2,
            OBJECT_KIND_3 = 3,
            OBJECT_KIND_INVALID = 4
        };

        BEGIN_DECLARE_ENUM_JSON_SERIALIZER(Enum)
            ADD_ENUM_VALUE(OBJECT_KIND_1)
            ADD_ENUM_VALUE(OBJECT_KIND_2)
            ADD_ENUM_VALUE(OBJECT_KIND_3)
            ADD_ENUM_VALUE(OBJECT_KIND_INVALID)
        END_DECLARE_ENUM_SERIALIZER()

        void WriteToTextWriter(/* [in] */ Common::TextWriter & w, Enum const & val)
        {
            switch (val)
            {
            case OBJECT_KIND_1:
                w << L"OBJECT_KIND_1";
                return;
            case OBJECT_KIND_2:
                w << L"OBJECT_KIND_2";
                return;
            case OBJECT_KIND_3:
                w << L"OBJECT_KIND_3";
                return;
            case OBJECT_KIND_INVALID:
                w << L"OBJECT_KIND_INVALID";
                return;
            default:
                Common::Assert::CodingError("Unknown ObjectKind value {0}", static_cast<unsigned int>(val));
            }
        }
    }

    class TempObject;
    typedef std::shared_ptr<TempObject> TempObjectSPtr;
    class TempObject1;
    typedef std::shared_ptr<TempObject1> TempObject1SPtr;
    class ObjectBase;
    typedef std::shared_ptr<ObjectBase> ObjectBaseSPtr;

    class ObjectBase : public IFabricJsonSerializable
    {
    public:
        ObjectBase()
            : kind_(ObjectKind::OBJECT_KIND_INVALID)
        {
            StringUtility::GenerateRandomString(10, id_);
        }

        explicit ObjectBase(ObjectKind::Enum kind)
            : kind_(kind)
        {
            StringUtility::GenerateRandomString(10, id_);
        }

        ObjectBase(ObjectKind::Enum kind, std::wstring const &id)
            : kind_(kind)
            , id_(id)
        {
        }

        static ObjectBaseSPtr CreateSPtr(ObjectKind::Enum kind);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(L"Kind", kind_);
            fields.Field(L"ObjectId", id_);
        }

        JSON_TYPE_ACTIVATOR_METHOD(ObjectBase, ObjectKind::Enum, kind_, CreateSPtr)

        ObjectKind::Enum kind_;
        std::wstring id_;
    };

    class TempObject : public ObjectBase
    {
    public:
        TempObject()
            : ObjectBase(ObjectKind::OBJECT_KIND_1)
        {}

        TempObject(std::wstring name, int val)
            : ObjectBase(ObjectKind::OBJECT_KIND_1)
            , name_(name)
            , val_(val)
        {
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(L"ObjectName", name_);
            fields.Field(L"ObjectValue", (LONG&)val_);
        }

        bool operator == (TempObject const& other) const
        {
            if ((val_ == other.val_)
                && (name_ == other.name_)
                && (id_ == other.id_))
            {
                return true;
            }
            return false;
        }

        std::wstring name_;
        int val_;
    };

    // field val_ is of type wstring instead of int
    class SimilarToTempObject : public ObjectBase
    {
    public:
        SimilarToTempObject()
            : ObjectBase(ObjectKind::OBJECT_KIND_1)
        {}

        SimilarToTempObject(std::wstring name, std::wstring val)
            : ObjectBase(ObjectKind::OBJECT_KIND_1)
            , name_(name)
            , val_(val)
        {
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(L"ObjectName", name_);
            fields.Field(L"ObjectValue", val_);
        }

            bool operator == (SimilarToTempObject const& other) const
        {
                if ((val_ == other.val_)
                    && (name_ == other.name_)
                    && (id_ == other.id_))
                {
                    return true;
                }
                return false;
            }

        std::wstring name_;

        // field val_ is of type wstring instead of int
        std::wstring val_;
    };

    class TempObject1 : public ObjectBase
    {
    public:
        TempObject1()
            : ObjectBase(ObjectKind::OBJECT_KIND_2)
        {}

        TempObject1(bool state, int val)
            : ObjectBase(ObjectKind::OBJECT_KIND_2)
            , state_(state)
            , val_(val)
        {
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(L"ObjectState", state_);
            fields.Field(L"ObjectValue", (LONG&)val_);
        }

        bool operator == (TempObject1 const& other) const
        {
            if ((val_ == other.val_)
                && (state_ == other.state_)
                && (id_ == other.id_))
            {
                return true;
            }
            return false;
        }

        bool state_;
        int val_;
    };

    class TempObjectWithArray : public ObjectBase
    {
    public:
        TempObjectWithArray()
            : ObjectBase(ObjectKind::OBJECT_KIND_3)
        {}

        TempObjectWithArray(std::wstring id, std::vector<int> &&array)
            : ObjectBase(ObjectKind::OBJECT_KIND_3, id)
            , array_(std::move(array))
        {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(L"Array", array_);
        }

        bool operator == (TempObjectWithArray const& other) const
        {
            if (other.id_ != id_)
            {
                return false;
            }

            if (other.array_.size() != array_.size())
            {
                return false;
            }

            for (int i = 0; i < array_.size(); ++i)
            {
                if (array_[i] != other.array_[i])
                {
                    return false;
                }
            }

            return true;
        }

        std::vector<int> array_;
    };

    template<ObjectKind::Enum kind>
    class TypeActivator
    {
    public:
        static ObjectBaseSPtr CreateSPtr()
        {
            return std::make_shared<ObjectBase>(ObjectKind::OBJECT_KIND_INVALID);
        }
    };

    template<> class TypeActivator<ObjectKind::OBJECT_KIND_1>
    {
    public:
        static ObjectBaseSPtr CreateSPtr()
        {
            return std::make_shared<TempObject>();
        }
    };

    template<> class TypeActivator<ObjectKind::OBJECT_KIND_2>
    {
    public:
        static ObjectBaseSPtr CreateSPtr()
        {
            return std::make_shared<TempObject1>();
        }
    };

    template<> class TypeActivator<ObjectKind::OBJECT_KIND_3>
    {
    public:
        static ObjectBaseSPtr CreateSPtr()
        {
            return std::make_shared<TempObjectWithArray>();
        }
    };

    ObjectBaseSPtr ObjectBase::CreateSPtr(ObjectKind::Enum kind)
    {
        switch(kind)
        {
        case ObjectKind::OBJECT_KIND_1 : { return TypeActivator<ObjectKind::OBJECT_KIND_1>::CreateSPtr(); }
        case ObjectKind::OBJECT_KIND_2 : { return TypeActivator<ObjectKind::OBJECT_KIND_2>::CreateSPtr(); }
        case ObjectKind::OBJECT_KIND_3 : { return TypeActivator<ObjectKind::OBJECT_KIND_3>::CreateSPtr(); }
        default: return std::make_shared<ObjectBase>();
        }
    }

    class NestedObjectArray : public IFabricJsonSerializable
    {
    public:
        NestedObjectArray()
            : NestedObjectArray(0)
        {
        }

        NestedObjectArray(int elements)
        {
            for (int i = 0; i < elements; i++)
            {
                std::wstring str;
                Common::StringUtility::GenerateRandomString(10, str);
                TempObject obj(str, i);
                nestedArray_.push_back(obj);
                nestedArray1_.push_back(obj);
            }
            obj_.name_ = L"objectname";
            obj_.val_ = elements;

            delimiter_ = 12345;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Array", nestedArray_);
            fields.Field(L"Delimiter", delimiter_);
            fields.Field(L"Array1", nestedArray1_);
            fields.Field(L"TempObject", obj_);
        }

        bool operator == (NestedObjectArray const& other) const
        {
            if (nestedArray_.size() != other.nestedArray_.size())
            {
                return false;
            }

            for (std::size_t i = 0; i < nestedArray_.size(); i++)
            {
                if (!(nestedArray_[i] == other.nestedArray_[i])) { return false; }
            }

            return (obj_ == other.obj_);
        }

        std::vector<TempObject> nestedArray_;
        LONG delimiter_;
        TempObject obj_;
        std::vector<TempObject> nestedArray1_;
    };

    class ObjectSimilarToNestedObjectArray : public IFabricJsonSerializable
    {
    public:
        ObjectSimilarToNestedObjectArray(int elements)
        {
            for (int i = 0; i < elements; i++)
            {
                std::wstring temp_str;
                Common::StringUtility::GenerateRandomString(10, temp_str);
                TempObject obj(temp_str, i);
                nestedArray_.push_back(obj);
            }
            delimiter_ = 12345;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Array", nestedArray_);
            fields.Field(L"Delimiter", delimiter_);
            fields.Field(L"Array1", str);
        }

        bool operator == (NestedObjectArray const& other) const
        {
            if (nestedArray_.size() != other.nestedArray_.size())
            {
                return false;
            }

            for (std::size_t i = 0; i < nestedArray_.size(); i++)
            {
                if (!(nestedArray_[i] == other.nestedArray_[i])) { return false; }
            }
            return true;
        }

        std::vector<TempObject> nestedArray_;
        LONG delimiter_;
        std::wstring str;
    };

    class SimpleArray : public IFabricJsonSerializable
    {
    public:
        SimpleArray(int elements)
        {
            for (int i = 0; i < elements; i++)
            {
                std::wstring str;
                Common::StringUtility::GenerateRandomString(10, str);
                stringArray_.push_back(str);
                intArray_.push_back(i);
            }
            delimiter_ = 12345;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Array", stringArray_);
            fields.Field(L"Delimiter", delimiter_);
            fields.Field(L"Array1", intArray_);
        }

        bool operator == (SimpleArray const& other) const
        {
            if (stringArray_.size() != other.stringArray_.size() ||
                intArray_.size() != other.intArray_.size())
            {
                return false;
            }

            for (std::size_t i = 0; i < stringArray_.size(); i++)
            {
                if (!(stringArray_[i] == other.stringArray_[i])) { return false; }
            }

            for (std::size_t i = 0; i < intArray_.size(); i++)
            {
                if (!(intArray_[i] == other.intArray_[i])) { return false; }
            }
            return true;
        }

        std::vector<std::wstring> stringArray_;
        LONG delimiter_;
        std::vector<LONG> intArray_;;
    };

    class ObjectA : public IFabricJsonSerializable
    {
    public:
        ObjectA(int elements)
        {
            i_ = elements;
            b_ = true;
            s_ = L"String";

            for (int i = 0; i < elements; i++)
            {
                intArray_.push_back(i);
            }
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"i", i_);
            fields.Field(L"b", b_);
            fields.Field(L"s", s_);
            fields.Field(L"array", intArray_);
        }

        LONG i_;
        bool b_;
        std::wstring s_;
        std::vector<LONG> intArray_;;
    };

    class OutOfOrderObjectA : public IFabricJsonSerializable
    {
    public:
        OutOfOrderObjectA(int elements)
        {
            i_ = elements;
            b_ = true;
            s_ = L"String";

            for (int i = 0; i < elements; i++)
            {
                intArray_.push_back(i);
            }
        }

        bool operator == (ObjectA const& objA) const
        {
            if (intArray_.size() != objA.intArray_.size())
            {
                return false;
            }

            for (int i = 0; i < intArray_.size(); i++)
            {
                if (intArray_[i] != objA.intArray_[i]) { return false; }
            }

            if ((s_ != objA.s_) ||
                (b_ != objA.b_) ||
                (i_ != objA.i_))
            {
                return false;
            }

            return true;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"s", s_);
            fields.Field(L"i", i_);
            fields.Field(L"b", b_);
            fields.Field(L"array", intArray_);
        }

        LONG i_;
        bool b_;
        std::wstring s_;
        std::vector<LONG> intArray_;;
    };

    class NestedObject : public IFabricJsonSerializable
    {
    public:
        NestedObject()
        :objArray1_(0)
        {};

        NestedObject(std::wstring name, int val)
            : obj1_(name, val)
            , obj2_(name + L"1", val+1)
            , obj3_(name + L"2", val+2)
            , objArray1_(val)
        {
        }

        bool operator == (NestedObject const& other) const
        {
            return ((obj1_ == other.obj1_) &&
                    (obj2_ == other.obj2_) &&
                    (obj3_ == other.obj3_) &&
                    (objArray1_ == other.objArray1_) &&
                    (i_ == other.i_));
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Obj1", obj1_);
            fields.Field(L"ObjArray1", objArray1_);
            fields.Field(L"Obj2", obj2_);
            fields.Field(L"Int", i_);
            fields.Field(L"Obj3", obj3_);
        }

        TempObject obj1_;
        NestedObjectArray objArray1_;
        LONG i_;
        TempObject obj2_;
        TempObject obj3_;
    };

    class ObjectWithMap : public IFabricJsonSerializable
    {
    public:
        ObjectWithMap(int count)
        {
            i_ = count;
            for (int i = 0; i < count; i++)
            {
                std::wstring str;
                Common::StringUtility::GenerateRandomString(10, str);
                TempObject obj(str, i);
                NestedObject nestedObject(str, i);
                map1_.insert(std::make_pair(str, obj));
                map2_.insert(std::make_pair(i, nestedObject));
            }
        }

        bool operator == (ObjectWithMap const& obj) const
        {

            if ((i_ != obj.i_) ||
                (map1_.size() != obj.map1_.size()) ||
                (map2_.size() != obj.map2_.size()))
            {
                return false;
            }

            auto item1 = obj.map1_.begin();
            for (auto item = map1_.begin(); item != map1_.end(); ++item, ++item1)
            {
                if ((item->first != item1->first) || !(item->second == item1->second))
                {
                    return false;
                }
            }

            auto map2item1 = obj.map2_.begin();
            for (auto map2item = map2_.begin(); map2item != map2_.end(); ++map2item, ++map2item1)
            {
                if (!(map2item->first == map2item1->first) || !(map2item->second == map2item1->second))
                {
                    return false;
                }
            }

            return true;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"i", i_);
            fields.Field(L"Map", map1_);
            fields.Field(L"Map2", map2_);
        }

        LONG i_;
        std::map<std::wstring, TempObject> map1_;
        std::map<LONG, NestedObject> map2_;
    };


    class ObjectWithoutSPtr : public IFabricJsonSerializable
    {
    public:
        ObjectWithoutSPtr() {}

        ObjectWithoutSPtr(std::wstring name)
        {
            name_ = name;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"ObjectName", name_);
        }

        std::wstring name_;
    };

    class SimpleMapTestObject : public IFabricJsonSerializable
    {
        public:
            SimpleMapTestObject() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"StartMarkerObject", startMarkerObject_);
            fields.SimpleMap(L"TestMap", map1_);
            fields.Field(L"EndMarkerObject", endMarkerObject_);
        }

        ObjectWithoutSPtr startMarkerObject_;
        std::map<std::wstring, std::wstring> map1_;
        ObjectWithoutSPtr endMarkerObject_;
    };

    class SimpleMapTestObject2 : public IFabricJsonSerializable
    {
    public:
        SimpleMapTestObject2() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.SimpleMap(L"TestMap", map1_);
        }

        std::map<std::wstring, std::vector<std::wstring>> map1_;
    };

    class WStringMapTestObject : public IFabricJsonSerializable
    {
        public:
            WStringMapTestObject() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.SimpleMap(L"WStringMap", map1_);
        }

        std::map<std::wstring, std::wstring> map1_;
    };

    class ObjectWithConstProperty : public IFabricJsonSerializable
    {
    public:

        ObjectWithConstProperty(bool x) 
        {
            this->conditionalField = x;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Constant(L"ConditionalConstantProperty", L"TheValueIsTrue", conditionalField);
            fields.Constant(L"ConditionalConstantProperty", L"TheValueIsFalse", !conditionalField);
        }

    private:
        bool conditionalField;
    };

    class ObjectWithSPtr : public IFabricJsonSerializable
    {
    public:
        ObjectWithSPtr() {}

        ObjectWithSPtr(std::wstring name)
        {
            name_ = name;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"ObjectName", name_);
            fields.Field(L"SPtr", tempObjSPtr_);
        }

        std::wstring name_;
        std::shared_ptr<TempObject> tempObjSPtr_;
    };

    class ObjectWithSPtrArray : public Common::IFabricJsonSerializable
    {
    public:
        ObjectWithSPtrArray() {}
        ObjectWithSPtrArray(std::wstring name)
        {
            name_ = name;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"ObjectName", name_);
            fields.Field(L"SPtrArray", objectSPtrArray_);
        }

        std::wstring name_;
        std::vector<std::shared_ptr<ObjectBase>> objectSPtrArray_;
    };

    class TestObjectV1 : public Common::IFabricJsonSerializable
    {
        public:
            TestObjectV1() {}
            TestObjectV1(int i, int j)
            {
                i_ = i;
                j_ = j;
            }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"i", i_);
            fields.Field(L"j", j_);
        }

        int i_;
        int j_;
    };

    class TestObjectV2 : public Common::IFabricJsonSerializable
    {
        public:
            TestObjectV2() {}
            TestObjectV2(int i, int j, std::wstring foo)
            {
                i_ = i;
                j_ = j;
                foo_ = foo;
                nestedObjectArray_.push_back(std::make_shared<NestedObjectArray>(1));
            }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"i", i_);
            fields.Field(L"NestedObjectArray", nestedObjectArray_);
            fields.Field(L"j", j_);
            fields.Field(L"Foo", foo_);
            fields.Field(L"Map", map_);
        }

        std::vector<std::shared_ptr<NestedObjectArray>> nestedObjectArray_;
        int i_;
        int j_;
        std::wstring foo_;
        std::map<int, std::wstring> map_;
    };

    class TestObjectInt64AsNum : public Common::IFabricJsonSerializable
    {
    public:
        TestObjectInt64AsNum() {}
        TestObjectInt64AsNum(std::uint64_t v1, std::int64_t v2)
        {
            uint64_ = v1;
            int64_ = v2;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Number(L"UInt64", uint64_, true);
            fields.Number(L"Int64", int64_, true);
        }

        bool operator == (TestObjectInt64AsNum const& other) const
        {
            return int64_ == other.int64_ && uint64_ == other.uint64_;
        }

        std::uint64_t uint64_;
        std::int64_t int64_;
    };
    
    class ObjectWithNums : public Common::IFabricJsonSerializable
    {
    public:
        ObjectWithNums() {}
        ObjectWithNums(std::uint8_t i, int j, unsigned int k, LONG l, ULONG m, std::int64_t n, std::uint64_t o)
        {
            byte_ = i;
            int_ = j;
            uint_ = k;
            long_ = l;
            ulong_ = m;
            int64_ = n;
            uint64_ = o;
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Byte", byte_);
            fields.Field(L"Int", int_);
            fields.Field(L"UInt", uint_);
            fields.Field(L"LONG", long_);
            fields.Field(L"ULONG", ulong_);
            fields.Field(L"Int64", int64_);
            fields.Field(L"UInt64", uint64_);
        }

        bool operator == (ObjectWithNums const& other) const
        {
            return byte_ == other.byte_ &&
                int_ == other.int_ &&
                uint_ == other.uint_ &&
                long_ == other.long_ &&
                ulong_ == other.ulong_ &&
                int64_ == other.int64_ &&
                uint64_ == other.uint64_;
        }

        std::uint8_t byte_;
        int int_;
        unsigned int uint_;
        LONG long_;
        ULONG ulong_;
        std::int64_t int64_;
        std::uint64_t uint64_;
    };


    class JSonSerializationTest
    {
    };

    namespace JSonSerializationTestSuite
    {
    struct Cases : JSonSerializationTest
    {
        void SimpleMapWithVectorTest();
        void JsonTestNull();
        void PSDTest();
        void OutofOrderFieldsTest();
        void NestedObjectTest();
        void MapTest();
        void NestedObjectArraySerializationTest();
        void NestedObjectArraySerializationFailureTest();
        void SimpleArrayTest();
        void EmptyVector();
        void WrongDataTest();
        void NodesTest();
        void ApplicationsTest();
        void StatefulServicesTest();
        void StatelessServicesTest();
        void StatelessServicePartitionTest();
        void StatefulServicePartitionTest();
        void StatefulReplicaTest();
        void StatelessInstanceTest();
        void SerializationToWideCharTest();
        void HealthEventsTest();
        void SerializationOfObjectWithSPtr();
        void DynamicActivationWithSPtr();
        void DynamicActivationOfSPtr();
        void DynamicActivationWithSPtrRoot();
        void TestSerializeIntFromQuotedString();
        void CompatibilityTest();
        void SimpleMapTest();
        void WStringMapTest();
        void EnumToStringTest();
        void ConditionalConstantStringTest();
        void Int64AsNumTest();
        void NumValuesLowerBoundsTest();
        void NumValuesUpperBoundsTest();
        void LoadInformationTest();
        void NodeLoadInformationTest();
        void ControlCharactersEscapeTest();
        void VectorOfObjects();
    };

    void Cases::SimpleMapWithVectorTest()
    {
        SimpleMapTestObject2 test;
        test.map1_[L"random"].push_back(L"val1");
        test.map1_[L"random"].push_back(L"val2");
        test.map1_[L"random2"].push_back(L"val1");
        std::wstring jsonString;

        auto error = opensf::serialize_json(test, jsonString);
        expect(error.IsSuccess()) << fatal;

        SimpleMapTestObject2 test2;
        error = opensf::deserialize_json(test2, jsonString);
        expect(error.IsSuccess()) << fatal;
        expect(test.map1_ == test2.map1_) << fatal;
    }

    void Cases::JsonTestNull()
    {
        TestObjectV2 test;
        test.j_ = 2;
        std::wstring jsonInput = L"{\"NestedObjectArray\":null,\"i\":3,\"j\":null,\"Foo\":null,\"random\":null}";

        auto error = opensf::deserialize_json(test, jsonInput);

        expect(error.IsSuccess()) << fatal;
        expect(test.foo_ == L"") << fatal;
        expect(test.nestedObjectArray_.size() == 0) << fatal;
        expect(test.i_ == 3) << fatal;
        expect(test.j_ == 2) << fatal;

        ObjectWithSPtr test2;
        jsonInput = L"{\"ObjectName\":\"name\", \"SPtr\":{\"Kind\":null, \"ObjectName\":null, \"ObjectValue\":\"value\"}}";
        expect(opensf::deserialize_json(test2, jsonInput).IsError(ErrorCodeValue::SerializationError));

        jsonInput = L"{\"ObjectName\":\"name\", \"SPtr\":{\"Kind\":null, \"ObjectName\":null, \"ObjectValue\":\"0\"}}";
        error = opensf::deserialize_json(test2, jsonInput);
        expect(error.IsSuccess()) << fatal;
        expect(test2.name_ == L"name") << fatal;
        expect(test2.tempObjSPtr_->name_ == L"") << fatal;
        expect(test2.tempObjSPtr_->val_ == 0) << fatal;
        expect(test2.tempObjSPtr_->kind_ == ObjectKind::OBJECT_KIND_1) << fatal;
    }

    void Cases::PSDTest()
    {
        Reliability::ServiceCorrelationDescription correlation(L"temp", FABRIC_SERVICE_CORRELATION_SCHEME_AFFINITY);
        std::vector<Reliability::ServiceCorrelationDescription> correlations;

        correlations.push_back(correlation);
        correlations.push_back(correlation);

        Reliability::ServiceLoadMetricDescription slmd(L"three", FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH, 2, 3);
        std::vector<Reliability::ServiceLoadMetricDescription> slmVector;
        slmVector.push_back(slmd);
        slmVector.push_back(slmd);
        std::wstring appName = L"appName";
        std::wstring serviceName = L"serviceName";
        std::wstring typeName = L"serviceTypeName";
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"four");
        partitionNames.push_back(L"five");
        ByteBuffer data;
        data.push_back(std::byte{0x10});
        data.push_back(std::byte{0xff});

        auto averageLoadPolicy = std::make_shared<Reliability::AveragePartitionLoadScalingTrigger>(L"servicefabric:/_MemoryInMB", 0.5, 1.2, 50);
        auto instanceMechanism = std::make_shared<Reliability::InstanceCountScalingMechanism>(2, 5, 1);

        Reliability::ServiceScalingPolicyDescription scalingPolicy(averageLoadPolicy, instanceMechanism);
        std::vector<Reliability::ServiceScalingPolicyDescription> scalingPolicies;
        scalingPolicies.push_back(scalingPolicy);

        PartitionedServiceDescWrapper psdWrapper(
            FABRIC_SERVICE_KIND_STATEFUL,
            appName,
            serviceName,
            typeName,
            data,
            PartitionSchemeDescription::Named,
            2,
            3,
            4,
            partitionNames,
            5,
            6,
            7,
            true,
            L"constraints",
            correlations,
            slmVector,
            std::vector<ServiceModel::ServicePlacementPolicyDescription>(),
            static_cast<FABRIC_STATEFUL_SERVICE_FAILOVER_SETTINGS_FLAGS>(FABRIC_STATEFUL_SERVICE_SETTINGS_REPLICA_RESTART_WAIT_DURATION | FABRIC_STATEFUL_SERVICE_SETTINGS_QUORUM_LOSS_WAIT_DURATION | FABRIC_STATEFUL_SERVICE_SETTINGS_STANDBY_REPLICA_KEEP_DURATION),
            8,
            9,
            10,
            FABRIC_MOVE_COST_MEDIUM,
            ServicePackageActivationMode::SharedProcess,
            L"",
            scalingPolicies);

        PartitionedServiceDescriptor psd;
        PartitionedServiceDescriptor psd1;

        std::wstring serializedString;
        auto error = opensf::serialize_json(psdWrapper, serializedString);
        expect(error.IsSuccess()) << fatal;

        PartitionedServiceDescWrapper psdWrapper1;
        error = opensf::deserialize_json(psdWrapper1, serializedString);
        expect(error.IsSuccess()) << fatal;
        psd.FromWrapper(psdWrapper);
        psd1.FromWrapper(psdWrapper1);

        expect(StringUtility::AreEqualCaseInsensitive(psd.ToString(), psd1.ToString())) << fatal;
        expect(psd.Service.ScalingPolicies == psd1.Service.ScalingPolicies) << fatal;
    }

    void Cases::OutofOrderFieldsTest()
    {
        ObjectA objA(3);
        OutOfOrderObjectA oobjA(0);

        //
        // Verify successful Serialization.
        //
        std::wstring data;
        auto error = opensf::serialize_json(objA, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(oobjA, data);
        expect(error.IsSuccess()) << fatal;
        expect(oobjA == objA) << fatal;
    }

    void Cases::NestedObjectTest()
    {
        NestedObject obj1(L"NestedObject", 1);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(obj1, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Verify successful DeSerialization.
        //
        NestedObject obj2;
        error = opensf::deserialize_json(obj2, data);
        expect(error.IsSuccess()) << fatal;
        expect(obj1 == obj2) << fatal;
    }

    void Cases::MapTest()
    {
        ObjectWithMap obj1(2);

        //
        // Verify successful Serialization.
        //
        std::wstring data;
        auto error = opensf::serialize_json(obj1, data);
        expect(error.IsSuccess()) << fatal;

        ObjectWithMap obj2(0);

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(obj2, data);
        expect(error.IsSuccess()) << fatal;

        expect(obj1 == obj2) << fatal;
    }

    void Cases::NestedObjectArraySerializationTest()
    {
        NestedObjectArray objArray(2);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(objArray, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Verify successful DeSerialization.
        //
        NestedObjectArray objArray1(0);
        error = opensf::deserialize_json(objArray1, data);
        expect(error.IsSuccess()) << fatal;

        expect(objArray == objArray1) << fatal;
    }

    void Cases::NestedObjectArraySerializationFailureTest()
    {
        NestedObjectArray objArray(1);

        ByteBufferUPtr buffer;
        expect(opensf::serialize_json(objArray, buffer).IsSuccess()) << fatal;

        //
        // Trash the array and object end.
        //
        buffer->resize(buffer->size() - 2);
        NestedObjectArray objArray1(0);

        //
        // Verify Unsuccessful DeSerialization.
        //
        expect(opensf::deserialize_json(objArray1, buffer).IsError(ErrorCodeValue::SerializationError));
    }

    void Cases::SimpleArrayTest()
    {
        SimpleArray obj(2);
        std::wstring data;

        auto error = opensf::serialize_json(obj, data);
        expect(error.IsSuccess()) << fatal;

        SimpleArray objArray1(0);
        error = opensf::deserialize_json(objArray1, data);
        expect(error.IsSuccess()) << fatal;
        expect(obj == objArray1) << fatal;
    }

    void Cases::EmptyVector()
    {
        NestedObjectArray objArray(0);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(objArray, data);
        expect(error.IsSuccess()) << fatal;

        NestedObjectArray objArray1(0);
        error = opensf::deserialize_json(objArray1, data);
        expect(error.IsSuccess()) << fatal;
        expect(objArray1.nestedArray1_.size() == 0 && objArray1.nestedArray_.size() == 0) << fatal;
    }

    void Cases::WrongDataTest()
    {
        ObjectSimilarToNestedObjectArray obj(2);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(obj, data);

        //
        // Verify deserialization failure
        //
        NestedObjectArray objArray1(0);
        error = opensf::deserialize_json(objArray1, data);
        expect(!error.IsSuccess()) << fatal;
    }

    void Cases::NodesTest()
    {
        std::wstring name = L"Node1";
        std::wstring ip = L"localhost";
        std::wstring nodeType = L"TestNode";
        std::wstring codeVersion = L"1.0";
        std::wstring configVersion = L"1.0";
        std::int64_t nodeUpTimeInSeconds = 3600;
        std::int64_t nodeDownTimeInSeconds = 0;
        DateTime nodeUpAt = DateTime::Now();
        DateTime nodeDownAt = DateTime::Zero;
        bool isSeed = true;
        std::wstring upgradeDomain = L"TestUpgradeDomain";
        std::wstring faultDomain = L"TestFaultDomain";
        Federation::NodeId nodeId;

        NodeQueryResult nodeResult(
            name,
            ip,
            nodeType,
            codeVersion,
            configVersion,
            FABRIC_QUERY_NODE_STATUS_UP,
            nodeUpTimeInSeconds,
            nodeDownTimeInSeconds,
            nodeUpAt,
            nodeDownAt,
            isSeed,
            upgradeDomain,
            faultDomain,
            nodeId,
            0,
            NodeDeactivationQueryResult(),
            0);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(nodeResult, data);
        expect(error.IsSuccess()) << fatal;

        NodeQueryResult nodeResult2;
        error = opensf::deserialize_json(nodeResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(nodeResult2.ToString(), nodeResult.ToString())) << fatal;
    }

    void Cases::ApplicationsTest()
    {
        Uri uri(L"fabric:" L"tempName", L"tempPath");
        std::wstring appTypeName = L"appType1";
        std::wstring appTypeVersion = L"1.0";

        std::map<std::wstring, std::wstring> applicationParameters;
        ApplicationQueryResult appQueryResult(uri, appTypeName, appTypeVersion, ApplicationStatus::Ready, applicationParameters, FABRIC_APPLICATION_DEFINITION_KIND_SERVICE_FABRIC_APPLICATION_DESCRIPTION, L"", std::map<std::wstring, std::wstring>());
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(appQueryResult, data);
        expect(error.IsSuccess()) << fatal;

        ApplicationQueryResult appQueryResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(appQueryResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(appQueryResult2.ToString(), appQueryResult.ToString())) << fatal;
    }

    void Cases::StatefulServicesTest()
    {
        Uri uri(L"fabric:" L"tempName", L"tempPath");

        ServiceQueryResult statefulQueryResult =
            ServiceQueryResult::CreateStatefulServiceQueryResult(uri, L"Type1", L"1.0", true, FABRIC_QUERY_SERVICE_STATUS_ACTIVE);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statefulQueryResult, data);
        expect(error.IsSuccess()) << fatal;

        ServiceQueryResult statefulQueryResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statefulQueryResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statefulQueryResult2.ToString(), statefulQueryResult.ToString())) << fatal;
    }

    void Cases::StatelessServicesTest()
    {
        Uri uri(L"fabric:" L"tempName", L"tempPath");

        ServiceQueryResult statelessQueryResult =
            ServiceQueryResult::CreateStatelessServiceQueryResult(uri, L"Type1", L"1.0", FABRIC_QUERY_SERVICE_STATUS_ACTIVE);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statelessQueryResult, data);
        expect(error.IsSuccess()) << fatal;

        ServiceQueryResult statelessQueryResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statelessQueryResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statelessQueryResult2.ToString(), statelessQueryResult.ToString())) << fatal;
    }

    void Cases::StatelessServicePartitionTest()
    {
        Guid partitionId = Guid::NewGuid();
        ServicePartitionInformation int64Partition = ServicePartitionInformation(partitionId, -1, 1);
        ServicePartitionQueryResult statelessPartQueryResult = ServicePartitionQueryResult::CreateStatelessServicePartitionQueryResult(
            int64Partition, 2, FABRIC_QUERY_SERVICE_PARTITION_STATUS_READY);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statelessPartQueryResult, data);
        expect(error.IsSuccess()) << fatal;

        ServicePartitionQueryResult statelessPartQueryResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statelessPartQueryResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statelessPartQueryResult2.ToString(), statelessPartQueryResult.ToString())) << fatal;
    }

    void Cases::StatefulServicePartitionTest()
    {
        Guid partitionId = Guid::NewGuid();
        Reliability::Epoch primaryEpoch(2, 2);
        ServicePartitionInformation int64Partition = ServicePartitionInformation(partitionId, -1, 1);
        ServicePartitionQueryResult statefulPartQueryResult = ServicePartitionQueryResult::CreateStatefulServicePartitionQueryResult(
            int64Partition, 4, 2, FABRIC_QUERY_SERVICE_PARTITION_STATUS_READY, 0, primaryEpoch);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statefulPartQueryResult, data);
        expect(error.IsSuccess()) << fatal;

        ServicePartitionQueryResult statefulPartQueryResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statefulPartQueryResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statefulPartQueryResult2.ToString(), statefulPartQueryResult.ToString())) << fatal;
    }

    void Cases::StatefulReplicaTest()
    {
        ServiceReplicaQueryResult statefulReplicaResult = ServiceReplicaQueryResult::CreateStatefulServiceReplicaQueryResult(
            -1,
            FABRIC_REPLICA_ROLE::FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY,
            FABRIC_QUERY_SERVICE_REPLICA_STATUS::FABRIC_QUERY_SERVICE_REPLICA_STATUS_READY,
            L"Address",
            L"Node",
            0);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statefulReplicaResult, data);
        expect(error.IsSuccess()) << fatal;

        ServiceReplicaQueryResult statefulReplicaResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statefulReplicaResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statefulReplicaResult2.ToString(), statefulReplicaResult.ToString())) << fatal;
    }

    void Cases::StatelessInstanceTest()
    {
        ServiceReplicaQueryResult statelessInstanceResult = ServiceReplicaQueryResult::CreateStatelessServiceInstanceQueryResult(
            -1,
            FABRIC_QUERY_SERVICE_REPLICA_STATUS::FABRIC_QUERY_SERVICE_REPLICA_STATUS_READY,
            L"Address",
            L"Node",
            0);
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(statelessInstanceResult, data);
        expect(error.IsSuccess()) << fatal;

        ServiceReplicaQueryResult statelessInstanceResult2;

        //
        // Verify successful DeSerialization.
        //
        error = opensf::deserialize_json(statelessInstanceResult2, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(statelessInstanceResult2.ToString(), statelessInstanceResult.ToString())) << fatal;
    }

    void Cases::SerializationToWideCharTest()
    {
        std::wstring data;
        ObjectWithMap obj1(3);

        auto error = opensf::serialize_json(obj1, data);
        expect(error.IsSuccess()) << fatal;

        ObjectWithMap obj2(0);

        error = opensf::deserialize_json(obj2, data);
        expect(error.IsSuccess()) << fatal;
        expect(obj1 == obj2) << fatal;

        ApplicationHealthPolicy policy1;
        ApplicationHealthPolicy policy2;

        std::wstring policy1String = policy1.ToString();
        std::wstring policy2String = policy2.ToString();

        expect(!policy1String.empty()) << fatal;
        expect(!policy2String.empty()) << fatal;
        expect((policy1String == policy2String)) << fatal;

        error = ApplicationHealthPolicy::FromString(policy1String, policy1);
        expect(error.IsSuccess()) << fatal;
        error = ApplicationHealthPolicy::FromString(policy2String, policy2);
        expect(error.IsSuccess()) << fatal;
    }

    void Cases::HealthEventsTest()
    {
        std::wstring data;
        FILETIME time;
        time.dwHighDateTime = 1234;
        time.dwLowDateTime = 1234;
        auto dateTime = DateTimeInterop::FromFileTime(time);
        HealthEvent healthEvent(
            L"source1",
            L"property1",
            TimeSpan::MaxValue,
            FABRIC_HEALTH_STATE_INVALID,
            L"no description",
            123,
            dateTime,
            dateTime,
            false,
            false,
            dateTime,
            dateTime,
            dateTime);
        std::vector<HealthEvent> healthEvents;
        healthEvents.push_back(healthEvent);

        std::wstring appname = L"Name";

        ServiceAggregatedHealthState serviceAggregatedHealthState;
        std::vector<ServiceModel::ServiceAggregatedHealthState> serviceAggHealthStates;
        serviceAggHealthStates.push_back(serviceAggregatedHealthState);

        DeployedApplicationAggregatedHealthState deployedAppHealthState;
        std::vector<DeployedApplicationAggregatedHealthState> deployedAppHealthStates;
        deployedAppHealthStates.push_back(deployedAppHealthState);

        HealthEvent healthEventCopy = healthEvent;
        HealthEvaluation evaluationReason = HealthEvaluation(std::make_shared<EventHealthEvaluation>(FABRIC_HEALTH_STATE_WARNING, std::move(healthEventCopy), true));
        std::vector<HealthEvaluation> unhealthyEvaluations;
        unhealthyEvaluations.push_back(evaluationReason);

        auto healthStats = std::make_unique<HealthStatistics>();
        healthStats->Add(EntityKind::Replica, HealthStateCount(100, 10, 20));
        healthStats->Add(EntityKind::Partition, HealthStateCount(100, 10, 20));
        healthStats->Add(EntityKind::Service, HealthStateCount(100, 10, 20));
        healthStats->Add(EntityKind::DeployedApplication, HealthStateCount(100, 10, 20));
        healthStats->Add(EntityKind::DeployedServicePackage, HealthStateCount(100, 10, 20));

        ApplicationHealth obj1(
            appname,
            std::move(healthEvents),
            FABRIC_HEALTH_STATE_UNKNOWN,
            std::move(unhealthyEvaluations),
            std::move(serviceAggHealthStates),
            std::move(deployedAppHealthStates),
            std::move(healthStats));

        auto error = opensf::serialize_json(obj1, data);
        expect(error.IsSuccess()) << fatal;

        ApplicationHealth obj2;

        error = opensf::deserialize_json(obj2, data);
        expect(error.IsSuccess()) << fatal;

        std::wstring string1 = obj1.ToString();
        std::wstring string2 = obj2.ToString();
        expect(Common::StringUtility::AreEqualCaseInsensitive(string1, string2)) << fatal;

        string1 = obj1.Events[0].ToString();
        string2 = obj2.Events[0].ToString();
        expect(Common::StringUtility::AreEqualCaseInsensitive(string1, string2)) << fatal;
    }

    void Cases::SerializationOfObjectWithSPtr()
    {
        ObjectWithoutSPtr object1(L"objectOne");
        std::wstring data;
        auto error = opensf::serialize_json(object1, data);
        expect(error.IsSuccess()) << fatal;

        ObjectWithSPtr object2;
        error = opensf::deserialize_json(object2, data);
        expect(error.IsSuccess()) << fatal;
        expect(object1.name_ == object2.name_) << fatal;
        expect(object2.tempObjSPtr_ == nullptr) << fatal;

        std::wstring data1;
        error = opensf::serialize_json(object2, data1);
        expect(error.IsSuccess()) << fatal;
        expect(data == data1) << fatal;

        object2.tempObjSPtr_ = std::make_shared<TempObject>(L"object2", 1);

        error = opensf::serialize_json(object2, data);
        expect(error.IsSuccess()) << fatal;

        ObjectWithSPtr object3;
        error = opensf::deserialize_json(object3, data);
        expect(error.IsSuccess()) << fatal;
        expect(*object2.tempObjSPtr_ == *object3.tempObjSPtr_) << fatal;
    }

    void Cases::DynamicActivationWithSPtr()
    {
        ObjectWithSPtrArray object(L"ObjectWithSPtrArray");

        object.objectSPtrArray_.push_back(std::make_shared<TempObject>(L"1.TempObject", 0xA5A5));
        object.objectSPtrArray_.push_back(std::make_shared<TempObject1>(false, 0xDEADBEEF));
        object.objectSPtrArray_.push_back(std::make_shared<TempObject>(L"2.TempObject", 0xF00D));

        std::wstring data;
        auto error = opensf::serialize_json(object, data, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        ObjectWithSPtrArray object1;
        error = opensf::deserialize_json(object1, data, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        std::wstring data1;
        error = opensf::serialize_json(object1, data1, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        expect(data == data1) << fatal;
    }

    void Cases::DynamicActivationOfSPtr()
    {
        std::shared_ptr<TempObject> object = std::make_shared<TempObject>(L"1.TempObject", 0xA5A5);
        std::wstring data;
        auto error = opensf::serialize_json(*object, data, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        std::shared_ptr<ObjectBase> objectBase;
        error = opensf::deserialize_json(objectBase, data, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        std::shared_ptr<TempObject> tempObj = std::dynamic_pointer_cast<TempObject>(objectBase);
        expect(tempObj != nullptr) << fatal;

        std::wstring data1;
        error = opensf::serialize_json(*tempObj, data1, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;
        expect(data1 == data) << fatal;

        // Test if we are handling newlines correctly when parsing the object for dynamic activation.
        data = L"{\"Kind\":\"OBJECT_KIND_3\",\"ObjectId\":\"SpBYuHd0Mi\",\"Array\": \r\n[\r\n      1,\r\n 2,\r\n 3\r\n]\r\n}";
        error = opensf::deserialize_json(objectBase, data, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;

        std::vector<int> numbers{1, 2, 3};
        TempObjectWithArray tmpObjWithArray(L"SpBYuHd0Mi", std::move(numbers));
        std::shared_ptr<TempObjectWithArray> tempObj1 = std::dynamic_pointer_cast<TempObjectWithArray>(objectBase);

        expect(tmpObjWithArray == *tempObj1) << fatal;
    }

    void Cases::DynamicActivationWithSPtrRoot()
    {
        TempObject1 originalDerivedObject(false, 0xDEADBEEF);
        ObjectBase& baseRef = originalDerivedObject;

        std::wstring data;
        auto error = opensf::serialize_json(baseRef, data);
        expect(error.IsSuccess()) << fatal;

        TempObject1SPtr deserializedDerivedPtr;
        error = opensf::deserialize_json(deserializedDerivedPtr, data);
        expect(error.IsSuccess()) << fatal;

        expect(originalDerivedObject == *deserializedDerivedPtr) << fatal;
    }

    void Cases::TestSerializeIntFromQuotedString()
    {
        // Serialize instance of "SimilarToTempObject" which will produce json string where json property "ObjectValue" is a quoted string.
        // Then deserialize that json to instance of "TempObject" which will convert proptery "ObjectValue" to type int.
        SimilarToTempObject obj1WithString(L"testObject1", L"123");
        std::wstring jsonString;
        auto error = opensf::serialize_json(obj1WithString, jsonString);
        expect(error.IsSuccess()) << fatal;

        // DeSerialization of json to instance of "TempObject"
        TempObject obj2WithInt;
        error = opensf::deserialize_json(obj2WithInt, jsonString);
        expect(error.IsSuccess()) << fatal;

        // Compare field corresponding to json property "ObjectValue"
        // Assert that "123" was read as integer 123 was read correctly.
        expect(123 == obj2WithInt.val_) << fatal;

        // Compare all other fields.
        expect(obj1WithString.name_ == obj2WithInt.name_) << fatal;
        expect(obj1WithString.id_ == obj2WithInt.id_) << fatal;
        expect(obj1WithString.kind_ == obj2WithInt.kind_) << fatal;
    }

    void Cases::CompatibilityTest()
    {
        TestObjectV1 object1(1, 2);
        std::wstring jsonString;
        auto error = opensf::serialize_json(object1, jsonString);
        expect(error.IsSuccess()) << fatal;

        //
        // This tests if the new version of the object can deserialize
        // the old version of the object
        //
        TestObjectV2 object2;
        error = opensf::deserialize_json(object2, jsonString);
        expect(error.IsSuccess()) << fatal;

        TestObjectV2 object3(2, 3, L"Foo");
        error = opensf::serialize_json(object3, jsonString);
        expect(error.IsSuccess()) << fatal;

        //
        // This tests if the old version of the object can deserialize
        // the new version of the object.
        //
        error = opensf::deserialize_json(object1, jsonString);
        expect(error.IsSuccess()) << fatal;

        expect(object1.i_ == object3.i_) << fatal;
        expect(object1.j_ == object3.j_) << fatal;

        //
        // This is just a sanity test for the V2 object serialization.
        //
        TestObjectV2 object4;
        error = opensf::deserialize_json(object4, jsonString);
        expect(error.IsSuccess()) << fatal;

        std::wstring jsonString1;
        error = opensf::serialize_json(object4, jsonString1);
        expect(error.IsSuccess()) << fatal;

        expect(jsonString == jsonString1) << fatal;
    }

    void Cases::SimpleMapTest()
    {
        SimpleMapTestObject object;

        std::wstring jsonInput = L"{\"StartMarkerObject\":{\"ObjectName\":\"MyTest\"},\"TestMap\":{\"MyKey1\":\"MyValue1\",\"MyKey2\":\"MyValue2\",\"MyKey3\":\"MyValue3\"},\"EndMarkerObject\":{\"ObjectName\":\"MyTest\"}}";

        auto error = opensf::deserialize_json(object, jsonInput);
        expect(error.IsSuccess()) << fatal;

        expect(object.startMarkerObject_.name_ == L"MyTest") << fatal;
        expect(object.endMarkerObject_.name_ == L"MyTest") << fatal;
        expect(object.map1_.size() == 3) << fatal;
        expect(object.map1_[L"MyKey1"] == L"MyValue1") << fatal;
        expect(object.map1_[L"MyKey2"] == L"MyValue2") << fatal;
        expect(object.map1_[L"MyKey3"] == L"MyValue3") << fatal;

        std::wstring jsonOutput;
        error = opensf::serialize_json(object, jsonOutput);
        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo("SimpleMapTest", "input={0} output={1}", jsonInput, jsonOutput);

        expect(jsonInput == jsonOutput) << fatal;
    }

    void Cases::WStringMapTest()
    {
        WStringMapTestObject object;

        std::wstring jsonInput = L"{\"WStringMap\":{\"MyKey1\":\"MyValue1\",\"MyKey2\":\"MyValue2\",\"MyKey3\":\"MyValue3\"}}";

        auto error = opensf::deserialize_json(object, jsonInput);
        expect(error.IsSuccess()) << fatal;

        expect(object.map1_.size() == 3) << fatal;
        expect(object.map1_[L"MyKey1"] == L"MyValue1") << fatal;
        expect(object.map1_[L"MyKey2"] == L"MyValue2") << fatal;
        expect(object.map1_[L"MyKey3"] == L"MyValue3") << fatal;

        std::wstring jsonOutput;
        error = opensf::serialize_json(object, jsonOutput);
        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo("WStringMapTest", "input={0} output={1}", jsonInput, jsonOutput);

        expect(jsonInput == jsonOutput) << fatal;
    }

    void Cases::EnumToStringTest()
    {
        std::wstring jsonOutput;
        TempObject object(L"TempObject", 10);
        auto error = opensf::serialize_json(object, jsonOutput, JsonSerializerFlags::EnumInStringFormat);
        expect(error.IsSuccess()) << fatal;
        Trace.WriteInfo("EnumToStringTest", "output = {0}", jsonOutput);
        wprintf(L"%s", jsonOutput.c_str());

        TempObject object1;
        error = opensf::deserialize_json(object1, jsonOutput, JsonSerializerFlags::EnumInStringFormat);
        expect(object == object1) << fatal;
    }

    void Cases::ConditionalConstantStringTest()
    {
        {
            std::wstring jsonOutput;
            ObjectWithConstProperty object(false);
            auto error = opensf::serialize_json(
                object,
                jsonOutput);

            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("ConditionalConstantStringTest(false)", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"ConditionalConstantProperty\":\"TheValueIsFalse\"}")) << fatal;
        }
        {
            std::wstring jsonOutput;
            ObjectWithConstProperty object(true);
            auto error = opensf::serialize_json(
                object,
                jsonOutput);

            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("ConditionalConstantStringTest(true)", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"ConditionalConstantProperty\":\"TheValueIsTrue\"}")) << fatal;
        }
    }

    void Cases::Int64AsNumTest()
    {
        {
            std::wstring jsonOutput;
            std::uint64_t value1 = 5000000000;
            std::int64_t value2 = 5000000000;

            TestObjectInt64AsNum object(value1, value2);

            auto error = opensf::serialize_json(
                object,
                jsonOutput);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("Int64AsNumTest", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"UInt64\":5000000000,\"Int64\":5000000000}")) << fatal;

            TestObjectInt64AsNum object1;
            error = opensf::deserialize_json(object1, jsonOutput);
            Trace.WriteInfo("Int64AsNumTest", "deserialize = {0},{1}", object1.int64_, object1.uint64_);
            expect(object == object1) << fatal;
        }
        {
            std::wstring jsonOutput;
            std::uint64_t value1 = 10;
            std::int64_t value2 = 20;

            TestObjectInt64AsNum object(value1, value2);

            auto error = opensf::serialize_json(
                object,
                jsonOutput);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("Int64AsNumTest", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"UInt64\":10,\"Int64\":20}")) << fatal;

            TestObjectInt64AsNum object1;
            error = opensf::deserialize_json(object1, jsonOutput);
            Trace.WriteInfo("Int64AsNumTest", "deserialize = {0},{1}", object1.int64_, object1.uint64_);
            expect(object == object1) << fatal;
        }
        {
            std::wstring jsonOutput;
            std::uint64_t value1 = 18446744073709551615;
            std::int64_t value2 = -9223372036854775807 - 1;

            TestObjectInt64AsNum object(value1, value2);

            auto error = opensf::serialize_json(
                object,
                jsonOutput);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("Int64AsNumTest", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"UInt64\":18446744073709551615,\"Int64\":-9223372036854775808}")) << fatal;
            TestObjectInt64AsNum restored;
            expect(opensf::deserialize_json(restored, jsonOutput).IsSuccess()) << fatal;
            expect(restored == object);
        }
        {
            std::wstring jsonOutput;
            std::uint64_t value1 = 18446744073709551615;
            std::int64_t value2 = 9223372036854775807;

            TestObjectInt64AsNum object(value1, value2);

            auto error = opensf::serialize_json(
                object,
                jsonOutput);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("Int64AsNumTest", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"UInt64\":18446744073709551615,\"Int64\":9223372036854775807}")) << fatal;
            TestObjectInt64AsNum restored;
            expect(opensf::deserialize_json(restored, jsonOutput).IsSuccess()) << fatal;
            expect(restored == object);
            expect(!opensf::deserialize_json(restored, LR"({"Int64":9223372036854775808})").IsSuccess());
            expect(!opensf::deserialize_json(restored, LR"({"UInt64":-1})").IsSuccess());
        }
        {
            std::wstring jsonOutput;
            std::uint64_t value1 = 10;
            std::int64_t value2 = -20;

            TestObjectInt64AsNum object(value1, value2);

            auto error = opensf::serialize_json(
                object,
                jsonOutput);
            expect(error.IsSuccess()) << fatal;

            Trace.WriteInfo("Int64AsNumTest", "output = {0}", jsonOutput);
            expect(jsonOutput.contains(L"{\"UInt64\":10,\"Int64\":-20}")) << fatal;

            TestObjectInt64AsNum object1;
            error = opensf::deserialize_json(object1, jsonOutput);
            Trace.WriteInfo("Int64AsNumTest", "deserialize = {0},{1}", object1.int64_, object1.uint64_);
            expect(object == object1) << fatal;
        }
    }
    
    void Cases::NumValuesLowerBoundsTest()
    {
        {
            // All valid values
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            ObjectWithNums expected(1, 1, 1, 1, 1, 1, 1);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(error.IsSuccess()) << fatal;
            expect(object == expected) << fatal;
        }
        {
            // Byte out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": -1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // Int out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": -2147483649,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // UInt out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": -1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // LONG out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": -2147483649,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // ULONG out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": -1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // Int64 out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
#if !defined(PLATFORM_UNIX)
                L"\"Int64\": \"-9223372036854775809\","
#else
                // due to floating point (double) comparison precision on Linux,
                // use a number with a greater difference from the min
                L"\"Int64\": \"-9223372036854785809\","
#endif
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // UInt64 out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"-1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }

        {
            // Int64 lower bound test.
            ObjectWithNums object(0, 0, 0, 0, 0, 0x8000000000000000, 0);
            std::wstring data;
            auto error = opensf::serialize_json(object, data);
            expect(error.IsSuccess()) << fatal;

            ObjectWithNums object1;
            error = opensf::deserialize_json(object1, data);
            expect(error.IsSuccess()) << fatal;
            expect(object == object1) << fatal;
        }
    }
    
    void Cases::NumValuesUpperBoundsTest()
    {
        {
            // All valid values
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            ObjectWithNums expected(1, 1, 1, 1, 1, 1, 1);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(error.IsSuccess()) << fatal;
            expect(object == expected) << fatal;
        }
        {
            // Byte out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 256,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // Int out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 2147483648,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // UInt out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 4294967296,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // LONG out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 2147483648,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // ULONG out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 4294967296,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }
        {
            // Int64 out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
#if !defined(PLATFORM_UNIX)
                L"\"Int64\": \"9223372036854775808\","
#else
                // due to floating point (double) comparison precision on Linux,
                // use a number with a greater difference from the max
                L"\"Int64\": \"9223372036854785808\","
#endif
                L"\"UInt64\": \"1\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }

        {
            // UInt64 out-of-bounds
            std::wstring jsonInput = L"{"
                L"\"Byte\": 1,"
                L"\"Int\": 1,"
                L"\"UInt\": 1,"
                L"\"LONG\": 1,"
                L"\"ULONG\": 1,"
                L"\"Int64\": \"1\","
                L"\"UInt64\": \"18446744073709551616\"}";

            ObjectWithNums object(0, 0, 0, 0, 0, 0, 0);
            auto error = opensf::deserialize_json(object, jsonInput);
            expect(!(error.IsSuccess())) << fatal;
        }

        {
            // Int64 upper bound test.
            ObjectWithNums object(0, 0, 0, 0, 0, 0x7FFFFFFFFFFFFFFF, 0);
            std::wstring data;
            auto error = opensf::serialize_json(object, data);
            expect(error.IsSuccess()) << fatal;

            ObjectWithNums object1;
            error = opensf::deserialize_json(object1, data);
            expect(error.IsSuccess()) << fatal;
            expect(object == object1) << fatal;
        }

        {
            // UInt64 upper bound test.
            ObjectWithNums object {0, 0, 0, 0, 0, 0, 0xFFFFFFFFFFFFFFFF};
            std::wstring data;
            auto error = opensf::serialize_json(object, data);
            expect(error.IsSuccess()) << fatal;
            
            ObjectWithNums object1;
            error = opensf::deserialize_json(object1, data);
            expect(error.IsSuccess()) << fatal;
            expect(object == object1) << fatal;
        }
    }

    void Cases::LoadInformationTest()
    {
        LoadMetricInformation loadMetricInformation;
        loadMetricInformation.Name = L"Metric1";
        loadMetricInformation.IsBalancedBefore = false;
        loadMetricInformation.IsBalancedAfter = true;
        loadMetricInformation.DeviationBefore = 0.62;
        loadMetricInformation.DeviationAfter = 0.5;
        loadMetricInformation.BalancingThreshold = 100;
        loadMetricInformation.Action = L"Balancing";
        loadMetricInformation.ActivityThreshold = 1;
        loadMetricInformation.ClusterCapacity = 100;
        loadMetricInformation.ClusterLoad = 50;
        loadMetricInformation.IsClusterCapacityViolation = false;
        loadMetricInformation.RemainingUnbufferedCapacity = 50;
        loadMetricInformation.NodeBufferPercentage = 0.0;
        loadMetricInformation.BufferedCapacity = 100;
        loadMetricInformation.RemainingBufferedCapacity = 0;
        loadMetricInformation.MinNodeLoadValue = 5;
        loadMetricInformation.MinNodeLoadNodeId = Federation::NodeId(Common::LargeInteger(0, 1));
        loadMetricInformation.MaxNodeLoadValue = 30;
        loadMetricInformation.MaxNodeLoadNodeId = Federation::NodeId(Common::LargeInteger(0, 5));
        loadMetricInformation.CurrentClusterLoad = 50.0;
        loadMetricInformation.BufferedClusterCapacityRemaining = 0.0;
        loadMetricInformation.ClusterCapacityRemaining = 50.0;
        loadMetricInformation.MaximumNodeLoad = 29.1;
        loadMetricInformation.MinimumNodeLoad = 4.5;

        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(loadMetricInformation, data);
        expect(error.IsSuccess()) << fatal;
        expect(data.contains(LR"("MinNodeLoadId":{"Id":")" + loadMetricInformation.MinNodeLoadNodeId.ToString() + L"\"}"));
        expect(data.contains(LR"("MaxNodeLoadId":{"Id":")" + loadMetricInformation.MaxNodeLoadNodeId.ToString() + L"\"}"));

        LoadMetricInformation loadMetricInformationDeserialized;
        error = opensf::deserialize_json(loadMetricInformationDeserialized, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(loadMetricInformation.ToString(), loadMetricInformationDeserialized.ToString())) << fatal;
        expect(!opensf::deserialize_json(loadMetricInformationDeserialized, LR"({"MinNodeLoadId":{"Id":"not-hex"}})").IsSuccess());
    }

    void Cases::NodeLoadInformationTest()
    {
        NodeLoadMetricInformation nodeLoadInformation;
        nodeLoadInformation.Name = L"Node1";
        nodeLoadInformation.NodeCapacity = 8;
        nodeLoadInformation.NodeLoad = 6;
        nodeLoadInformation.NodeRemainingCapacity = 2;
        nodeLoadInformation.IsCapacityViolation = false;
        nodeLoadInformation.NodeBufferedCapacity = 0;
        nodeLoadInformation.NodeRemainingBufferedCapacity = 0;
        nodeLoadInformation.CurrentNodeLoad = 6.0;
        nodeLoadInformation.NodeCapacityRemaining = 2.0;
        nodeLoadInformation.BufferedNodeCapacityRemaining = 0.0;

        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(nodeLoadInformation, data);
        expect(error.IsSuccess()) << fatal;

        NodeLoadMetricInformation nodeLoadInformationDeserialized;
        error = opensf::deserialize_json(nodeLoadInformationDeserialized, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(nodeLoadInformation.ToString(), nodeLoadInformationDeserialized.ToString())) << fatal;

    }

    void Cases::ControlCharactersEscapeTest()
    {
        std::wstring testData = L"\x1b""[40m""\x1b""[1m""\x1b""[33myellow""\x1b""[39m""\x1b""[22m""\x1b""[49m ""\x1b""[2J""\x1b""[H""\x1b""[37;40m ""\x01""\x02""\x03""\x04""\x05""\x06""\x07""\b\f\n\r\v\t""\x0e""\x0f""\x10""\x11""\x12""\x13""\x14""\x15""\x16""\x17""\x18""\x19""\x1a""\x1b""\x1c""\x1d""\x1e""\x1f"" abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890-=[]\\;',./`~!@#$%^&*()_+{}|:\"<>?""\x00";
        ContainerInfoData containerInfoData(std::move(testData));
        std::wstring data;

        //
        // Verify successful Serialization.
        //
        auto error = opensf::serialize_json(containerInfoData, data);
        expect(error.IsSuccess()) << fatal;

        ContainerInfoData containerInfoDataDeserialized;
        error = opensf::deserialize_json(containerInfoDataDeserialized, data);
        expect(error.IsSuccess()) << fatal;

        //
        // Validate the deserialized data.
        //
        expect(StringUtility::AreEqualCaseInsensitive(containerInfoData.Content, containerInfoDataDeserialized.Content)) << fatal;
    }

    void Cases::VectorOfObjects()
    {
        std::vector<TempObject> vectorObject;
        vectorObject.push_back(std::move(TempObject(L"TempObject", 10)));
        vectorObject.push_back(std::move(TempObject(L"TempObject\u4e2d\U0001f680", 11)));

        ByteBufferUPtr data;
        auto error = opensf::serialize_json(vectorObject, data);
        expect(error.IsSuccess()) << fatal;

        std::vector<TempObject> vectorObject1;
        error = opensf::deserialize_json(vectorObject1, data);
        expect(error.IsSuccess()) << fatal;

        std::wstring text;
        expect(opensf::serialize_json(vectorObject, text).IsSuccess()) << fatal;
        std::vector<TempObject> restored;
        expect(opensf::deserialize_json(restored, text).IsSuccess()) << fatal;
        expect(restored == vectorObject) << fatal;
        expect(opensf::deserialize_json(restored, L"[").IsError(ErrorCodeValue::SerializationError));
    }

    static const boost::ut::suite<"JSonSerializationTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "JSonSerializationTestSuite/IntegerLimitsUseJsonNumbers"_test = []
        {
            ObjectWithNums input(255, INT32_MIN, UINT32_MAX, INT32_MAX, UINT32_MAX, 0, 0);
            std::wstring json;
            expect(opensf::serialize_json(input, json).IsSuccess()) << fatal;
            expect(json == L"{\"Byte\":255,\"Int\":-2147483648,\"UInt\":4294967295,"
                L"\"LONG\":2147483647,\"ULONG\":4294967295,\"Int64\":\"0\",\"UInt64\":\"0\"}");
            ObjectWithNums output(0, 0, 0, 0, 0, 0, 0);
            expect(opensf::deserialize_json(output, json).IsSuccess()) << fatal;
            expect(output == input);
            expect(!opensf::deserialize_json(output, L"{\"ULONG\":4294967296}").IsSuccess());
            expect(output.ulong_ == UINT32_MAX);
        };
        "JSonSerializationTestSuite/NullableScalarProperties"_test = []
        {
            struct Properties : IFabricJsonSerializable
            {
                std::shared_ptr<std::uint32_t> count;
                std::unique_ptr<bool> enabled;
                void JsonProperties(Common::JsonFields & fields) override
                {
                    fields.Field(L"Count", count);
                    fields.Field(L"Enabled", enabled);
                }
            } value;
            std::wstring json;
            expect(opensf::serialize_json(value, json).IsSuccess()) << fatal;
            expect(json == L"{}");
            expect(opensf::deserialize_json(value, L"{\"Count\":4294967295,\"Enabled\":false}").IsSuccess()) << fatal;
            expect(value.count && *value.count == UINT32_MAX);
            expect(value.enabled && !*value.enabled);
            expect(opensf::serialize_json(value, json).IsSuccess()) << fatal;
            expect(json == L"{\"Count\":4294967295,\"Enabled\":false}");
        };
        "JSonSerializationTestSuite/QuotedIntegersPreservePrecisionAndEmptyDefaults"_test = []
        {
            ObjectWithNums value(0, 0, 0, 0, 0, 0, 0);
            expect(opensf::deserialize_json(value,
                L"{\"Int64\":\"-9007199254740993\",\"UInt64\":\"9007199254740993\"}").IsSuccess()) << fatal;
            expect(value.int64_ == -9007199254740993LL);
            expect(value.uint64_ == 9007199254740993ULL);

            std::wstring json;
            expect(opensf::serialize_json(value, json).IsSuccess()) << fatal;
            expect(json.find(L"\"Int64\":\"-9007199254740993\"") != std::wstring::npos);
            expect(json.find(L"\"UInt64\":\"9007199254740993\"") != std::wstring::npos);
            expect(opensf::deserialize_json(value, L"{\"Int64\":\"\",\"UInt64\":\"\"}").IsSuccess()) << fatal;
            expect(value.int64_ == 0 && value.uint64_ == 0);
        };
        "JSonSerializationTestSuite/InvalidUtf16PreservesOutput"_test = []
        {
            TempObject object(L"\xd800", 42);
            auto bytes = std::make_unique<ByteBuffer>(1, std::byte{0x42});
            expect(opensf::serialize_json(object, bytes).IsError(ErrorCodeValue::SerializationError));
            expect(bytes && bytes->size() == 1 && bytes->front() == std::byte{0x42});
        };
        "JSonSerializationTestSuite/BoundedInputRejectsTrailingBytes"_test = []
        {
            TempObject object(L"unchanged", 42);
            expect(opensf::deserialize_json(object, L"{\"ObjectName\":\"bad\"}{}").IsError(ErrorCodeValue::SerializationError));
            expect(object.name_ == L"unchanged");
        };
        "JSonSerializationTestSuite/MapKeysKeepFirstValueInBothFormats"_test = []
        {
            for (auto input : {LR"({"WStringMap":{"a":"first","a":"second"}})",
                               LR"({"WStringMap":[{"Key":"a","Value":"first"},{"Key":"a","Value":"second"}]})"})
            {
                WStringMapTestObject object;
                expect(opensf::deserialize_json(object, input).IsSuccess()) << fatal;
                expect(object.map1_.size() == 1u && object.map1_.at(L"a") == L"first");
            }
        };
        "JSonSerializationTestSuite/StreamRespectsBracesInStrings"_test = []
        {
            std::vector<ObjectWithoutSPtr> events;
            expect(opensf::deserialize_json_stream(events, R"({"ObjectName":"}{"}{"ObjectName":"two"})").IsSuccess()) << fatal;
            expect(events.size() == 2u) << fatal;
            expect(events[0].name_ == L"}{" && events[1].name_ == L"two");
            expect(!opensf::deserialize_json_stream(events, R"({"ObjectName":)").IsSuccess());
        };
        "JSonSerializationTestSuite/SimpleMapWithVectorTest"_test = [] { Cases().SimpleMapWithVectorTest(); };
        "JSonSerializationTestSuite/JsonTestNull"_test = [] { Cases().JsonTestNull(); };
        "JSonSerializationTestSuite/PSDTest"_test = [] { Cases().PSDTest(); };
        "JSonSerializationTestSuite/OutofOrderFieldsTest"_test = [] { Cases().OutofOrderFieldsTest(); };
        "JSonSerializationTestSuite/NestedObjectTest"_test = [] { Cases().NestedObjectTest(); };
        "JSonSerializationTestSuite/MapTest"_test = [] { Cases().MapTest(); };
        "JSonSerializationTestSuite/NestedObjectArraySerializationTest"_test = [] { Cases().NestedObjectArraySerializationTest(); };
        "JSonSerializationTestSuite/NestedObjectArraySerializationFailureTest"_test = [] { Cases().NestedObjectArraySerializationFailureTest(); };
        "JSonSerializationTestSuite/SimpleArrayTest"_test = [] { Cases().SimpleArrayTest(); };
        "JSonSerializationTestSuite/EmptyVector"_test = [] { Cases().EmptyVector(); };
        "JSonSerializationTestSuite/WrongDataTest"_test = [] { Cases().WrongDataTest(); };
        "JSonSerializationTestSuite/NodesTest"_test = [] { Cases().NodesTest(); };
        "JSonSerializationTestSuite/ApplicationsTest"_test = [] { Cases().ApplicationsTest(); };
        "JSonSerializationTestSuite/StatefulServicesTest"_test = [] { Cases().StatefulServicesTest(); };
        "JSonSerializationTestSuite/StatelessServicesTest"_test = [] { Cases().StatelessServicesTest(); };
        "JSonSerializationTestSuite/StatelessServicePartitionTest"_test = [] { Cases().StatelessServicePartitionTest(); };
        "JSonSerializationTestSuite/StatefulServicePartitionTest"_test = [] { Cases().StatefulServicePartitionTest(); };
        "JSonSerializationTestSuite/StatefulReplicaTest"_test = [] { Cases().StatefulReplicaTest(); };
        "JSonSerializationTestSuite/StatelessInstanceTest"_test = [] { Cases().StatelessInstanceTest(); };
        "JSonSerializationTestSuite/SerializationToWideCharTest"_test = [] { Cases().SerializationToWideCharTest(); };
        "JSonSerializationTestSuite/HealthEventsTest"_test = [] { Cases().HealthEventsTest(); };
        "JSonSerializationTestSuite/SerializationOfObjectWithSPtr"_test = [] { Cases().SerializationOfObjectWithSPtr(); };
        "JSonSerializationTestSuite/DynamicActivationWithSPtr"_test = [] { Cases().DynamicActivationWithSPtr(); };
        "JSonSerializationTestSuite/DynamicActivationOfSPtr"_test = [] { Cases().DynamicActivationOfSPtr(); };
        "JSonSerializationTestSuite/DynamicActivationWithSPtrRoot"_test = [] { Cases().DynamicActivationWithSPtrRoot(); };
        "JSonSerializationTestSuite/TestSerializeIntFromQuotedString"_test = [] { Cases().TestSerializeIntFromQuotedString(); };
        "JSonSerializationTestSuite/CompatibilityTest"_test = [] { Cases().CompatibilityTest(); };
        "JSonSerializationTestSuite/SimpleMapTest"_test = [] { Cases().SimpleMapTest(); };
        "JSonSerializationTestSuite/WStringMapTest"_test = [] { Cases().WStringMapTest(); };
        "JSonSerializationTestSuite/EnumToStringTest"_test = [] { Cases().EnumToStringTest(); };
        "JSonSerializationTestSuite/ConditionalConstantStringTest"_test = [] { Cases().ConditionalConstantStringTest(); };
        "JSonSerializationTestSuite/Int64AsNumTest"_test = [] { Cases().Int64AsNumTest(); };
        "JSonSerializationTestSuite/NumValuesLowerBoundsTest"_test = [] { Cases().NumValuesLowerBoundsTest(); };
        "JSonSerializationTestSuite/NumValuesUpperBoundsTest"_test = [] { Cases().NumValuesUpperBoundsTest(); };
        "JSonSerializationTestSuite/LoadInformationTest"_test = [] { Cases().LoadInformationTest(); };
        "JSonSerializationTestSuite/NodeLoadInformationTest"_test = [] { Cases().NodeLoadInformationTest(); };
        "JSonSerializationTestSuite/ControlCharactersEscapeTest"_test = [] { Cases().ControlCharactersEscapeTest(); };
        "JSonSerializationTestSuite/VectorOfObjects"_test = [] { Cases().VectorOfObjects(); };
    };
    }
}
