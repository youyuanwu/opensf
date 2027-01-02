// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TpccService
{
    class ServiceProgress : public Common::IFabricJsonSerializable
    {
    public:

        ServiceProgress()
            : countWarehouses_(0)
            , countDistricts_(0)
            , countNewOrders_(0)
            , countCustomers_(0)
            , countOrders_(0)
            , countHistory_(0)
            , countStock_(0)
            , countOrderLine_(0)
            , countItems_(0)
            , lastCommittedSequenceNumber_(0)
			, currentDataLossNumber_(0)
        {
        }

        PROPERTY(LONG64, countWarehouses_, Warehouses)
        PROPERTY(LONG64, countDistricts_, Districts)
        PROPERTY(LONG64, countNewOrders_, NewOrders)
        PROPERTY(LONG64, countCustomers_, Customers)
        PROPERTY(LONG64, countOrders_, Orders)
        PROPERTY(LONG64, countHistory_, History)
        PROPERTY(LONG64, countStock_, Stock)
        PROPERTY(LONG64, countOrderLine_, OrderLine)
        PROPERTY(LONG64, countItems_, Items)
        PROPERTY(LONG64, lastCommittedSequenceNumber_, LastCommittedSequenceNumber)
		PROPERTY(LONG64, currentDataLossNumber_, CurrentDataLossNumber)

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
        {
            w.Write(ToString());
        }

        std::wstring ToString() const
        {
            return Common::wformatString(
                "CountWarehouses = '{0}', "
                "CountDistricts = '{1}', "
                "CountCustomers = {2}, "
                "CountNewOrders = '{3}', "
                "CountOrders ='{4}', "
                "CountHistory = '{5}', "
                "CountStock = '{6}', "
                "CountOrderLine = '{7}', "
                "CountItems = '{8}'",
                countWarehouses_,
                countDistricts_,
                countCustomers_,
                countNewOrders_,
                countOrders_,
                countHistory_,
                countStock_,
                countOrderLine_,
                countItems_);
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"CountWarehouses", countWarehouses_);
            fields.Field(L"CountDistricts", countDistricts_);
            fields.Field(L"CountCustomers", countCustomers_);
            fields.Field(L"CountNewOrders", countNewOrders_);
            fields.Field(L"CountOrders", countOrders_);
            fields.Field(L"CountHistory", countHistory_);
            fields.Field(L"CountStock", countStock_);
            fields.Field(L"CountOrderLine", countOrderLine_);
            fields.Field(L"CountItems", countItems_);
            fields.Field(L"LastCommittedSequenceNumber", lastCommittedSequenceNumber_);
            fields.Field(L"CurrentDataLossNumber", currentDataLossNumber_);
        }

    private:
        LONG64 countWarehouses_;
        LONG64 countDistricts_;
        LONG64 countNewOrders_;
        LONG64 countCustomers_;
        LONG64 countOrders_;
        LONG64 countHistory_;
        LONG64 countStock_;
        LONG64 countOrderLine_;
        LONG64 countItems_;
        LONG64 lastCommittedSequenceNumber_;
		LONG64 currentDataLossNumber_;
    };
}
