// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    template <class TServiceModelEntry, class TPublicApi, class TPublicApiList>
    class HealthStateFilterList
        : public Common::IFabricJsonSerializable
        , public Serialization::FabricSerializable
    {
        DENY_COPY(HealthStateFilterList)

    public:
        HealthStateFilterList() : items_() {}

        HealthStateFilterList(std::vector<TServiceModelEntry> && items) 
            : items_(std::move(items)) 
        {
        }

        HealthStateFilterList(HealthStateFilterList && other) 
            : items_(std::move(other.items_))
        {
        }

        HealthStateFilterList & operator = (HealthStateFilterList && other)
        {
            if (this != &other)
            {
                this->items_ = std::move(other.items_);
            }

            return *this;
        }

        ~HealthStateFilterList() {}

        __declspec(property(get = get_Items)) std::vector<TServiceModelEntry> const & Items;
        std::vector<TServiceModelEntry> const & get_Items() const { return items_; }

        void Add(TServiceModelEntry && item) { items_.push_back(std::move(item)); }

        std::wstring ToJsonString() const
        {
            std::wstring objectString;
            auto error = opensf::serialize_json(const_cast<HealthStateFilterList&>(*this), objectString);
            if (!error.IsSuccess())
            {
                return std::wstring();
            }

            return objectString;
        }

        static Common::ErrorCode FromJsonString(std::wstring const & str, /* [in][out] */ HealthStateFilterList<TServiceModelEntry, TPublicApi, TPublicApiList> & filter)
        {
            return opensf::deserialize_json(filter, str);
        }

        Common::ErrorCode FromPublicApi(/* [in] */ TPublicApiList const * publicList)
        {
            return PublicApiHelper::FromPublicApiList<TServiceModelEntry, TPublicApiList>(publicList, items_);
        }

        // Used by FabricTest
        Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [in][out] */ TPublicApiList & publicList) const
        {
            return PublicApiHelper::ToPublicApiList<TServiceModelEntry, TPublicApi, TPublicApiList>(heap, items_, publicList);
        }

        FABRIC_FIELDS_01(items_)

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::Items, items_);
        }

    private:
        std::vector<TServiceModelEntry> items_;
    };
}

