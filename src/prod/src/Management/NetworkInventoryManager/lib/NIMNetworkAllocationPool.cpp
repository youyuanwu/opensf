#include "Common/DateTime.h"
#include "Common/StringCollection.h"
#include "Common/RwLock.h"
#include "Transport/MessageTypes.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Reliability/Failover/fm/NetworkStoreTypes.h"

import std;
import opensf.asio;
import opensf.common.components;
import opensf.common.tracing;
import opensf.win32.errors;

using namespace std;
using namespace Common;
using namespace Management::NetworkInventoryManager;

StringLiteral const NIMNetworkAllocationPoolProvider("NIMNetworkAllocationPool");

template <class T>
NIMNetworkAllocationPool<T>::NIMNetworkAllocationPool()
{}

template <class T>
NIMNetworkAllocationPool<T>::NIMNetworkAllocationPool(T low, T high) :
    poolBottom_(low),
    poolTop_(high),
    currentBottom_(low)
{
    this->UpdateFreeCount();
}

template <class T>
ErrorCode NIMNetworkAllocationPool<T>::InitializeScalar(T low, T high)
{
    this->poolBottom_ = low;
    this->poolTop_ = high;
    this->currentBottom_ = low;

    this->UpdateFreeCount();

    return ErrorCode(ErrorCodeValue::Success);
}

template <class T>
void NIMNetworkAllocationPool<T>::UpdateFreeCount()
{
    freeCount_ = static_cast<unsigned int>(this->poolTop_ - this->poolBottom_ + this->freeElements_.size());
}

template <class T>
T NIMNetworkAllocationPool<T>::TakeNextElement()
{
    T element = 0;

    // DARIO BUGBUG: for now ignore the forbidden blocks.
    element = this->currentBottom_;
    this->currentBottom_++;
    this->freeCount_--;

    return element;
}

template <class T>
ErrorCode NIMNetworkAllocationPool<T>::ReserveElements(unsigned int count, std::vector<T>& elements)
{
    ErrorCode error(ErrorCodeValue::Success);

    //--------
    // Make sure I have enough and won't run of elements inside.
    if (freeCount_ > count)
    {
        AcquireExclusiveLock lock(this->lock_);

        while (count-- > 0)
        {
            if (this->freeElements_.size())
            {
                elements.push_back(this->freeElements_.back());
                this->freeElements_.pop_back();
                this->freeCount_--;
            }
            else
            {
                //--------
                // No elements in the free list, grab new ones.
                elements.push_back(this->TakeNextElement());
            }
        }
    }
    else
    {
        WriteError(NIMNetworkAllocationPoolProvider, "ReserveElements: no more free elements in the pool: [{0}]",
            error.ErrorCodeValueToString());

        error = ErrorCodeValue::OutOfMemory;
    }

    return error;
}

template <class T>
ErrorCode NIMNetworkAllocationPool<T>::ReturnElements(std::vector<T>& elements)
{
    ErrorCode error(ErrorCodeValue::Success);

    {
        AcquireExclusiveLock lock(this->lock_);
        for (auto i : elements)
        {
            this->freeElements_.push_front(i);
        }

        this->freeCount_ += static_cast<unsigned int>(elements.size());
    }

    return error;
}

//--------
// Explicit template instantiation for the sizes we support.
template class Management::NetworkInventoryManager::NIMNetworkAllocationPool<unsigned int>;         // ipv4 address pools.
template class Management::NetworkInventoryManager::NIMNetworkAllocationPool<std::uint64_t>;       // MAC address pools.


ErrorCode NIMIPv4AllocationPool::Initialize(const std::wstring ipAddressBottom,
    const std::wstring ipAddressTop)
{
    ErrorCode error(ErrorCodeValue::Success);

    unsigned int bottom = 0;
    unsigned int top = 0;

    error = this->GetScalarFromIpAddress(ipAddressBottom, bottom);
    if (!error.IsSuccess())
    {
        return error;
    }

    error = this->GetScalarFromIpAddress(ipAddressTop, top);
    if (!error.IsSuccess())
    {
        return error;
    }

    error = this->InitializeScalar(bottom, top);

    return error;
}


//--------
// Initialize the IP pool based on subnet, prefix and addresses to skip.
ErrorCode NIMIPv4AllocationPool::Initialize(const std::wstring ipSubnet,
    int prefix,
    int addressesToSkip)
{
    ErrorCode error(ErrorCodeValue::Success);
    unsigned int bottom = 0;

    if (prefix > 30)
    {
        WriteError(NIMNetworkAllocationPoolProvider, "Initialize: invalid subnet prefix: [{0}]",
            prefix);

        error = ErrorCode(ErrorCodeValue::InvalidArgument);
        return error;
    }

    if (!(error = this->GetScalarFromIpAddress(ipSubnet, bottom)).IsSuccess())
    {
        return error;
    }

    unsigned int top = bottom + (1 << (32 - prefix)) - 1;

    //--------
    // Include network and gw address at least.
    if (addressesToSkip == 0)
    {
        addressesToSkip = 2;
    }
    bottom += addressesToSkip;

    error = this->InitializeScalar(bottom, top);

    return error;
}


ErrorCode NIMIPv4AllocationPool::GetScalarFromIpAddress(const std::wstring ipStr, unsigned int & value)
{
    if (ipStr.size() <= 15 && ipStr.find_first_not_of(L"0123456789.") == wstring::npos)
    {
        std::error_code ec;
        auto address = asio::ip::make_address_v4(std::string(ipStr.begin(), ipStr.end()), ec);
        if (!ec)
        {
            value = address.to_uint();
            return ErrorCodeValue::Success;
        }
    }

    auto error = ErrorCode::FromWin32Error(opensf::win32::SocketInvalidArgument);
    WriteError(NIMNetworkAllocationPoolProvider, "GetScalarFromIpAddress: could not convert IP string: [{0}], error: {1}",
        ipStr, error);
    return error;
}

std::wstring NIMIPv4AllocationPool::GetIpString(unsigned int scalar)
{
    auto text = asio::ip::address_v4(scalar).to_string();
    return std::wstring(text.begin(), text.end());
}


ErrorCode NIMMACAllocationPool::Initialize(const std::wstring macAddressBottom, const std::wstring macAddressTop)
{
    ErrorCode error(ErrorCodeValue::Success);

    std::uint64_t bottom = 0;
    std::uint64_t top = 0;

    error = this->GetScalarFromMacAddress(macAddressBottom, bottom);
    if (error.IsSuccess())
    {
        error = this->GetScalarFromMacAddress(macAddressTop, top);

        if (error.IsSuccess())
        {
            error = this->InitializeScalar(bottom, top);
        }
    }

    return error;
}

std::wstring NIMMACAllocationPool::GetBottomMAC() const
{
    return GetMacString(this->poolBottom_);
}

std::wstring NIMMACAllocationPool::GetTopMAC() const
{
    return GetMacString(this->poolTop_);
}

ErrorCode NIMMACAllocationPool::GetScalarFromMacAddress(const std::wstring macStr, std::uint64_t & value)
{
    ErrorCode error(ErrorCodeValue::Success);

    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(macStr, tokens, L"-");

    if (tokens.size() == 6)
    {
        auto i = std::vector<std::wstring>::const_iterator();
        for (i = tokens.begin(); i < tokens.end(); i++)
        {
            std::uint64_t part = 0;
            if (!StringUtility::ParseIntegralString<std::uint64_t, false>::Try(*i, part, 16U))
            {
                WriteError(NIMNetworkAllocationPoolProvider, "GetScalarFromMacAddress: could not convert string to integer: [{0}]",
                    *i);

                error = ErrorCode(ErrorCodeValue::InvalidAddress);
                break;
            }

            value = (value << 8) + part;
        }
    }
    else
    {
        WriteError(NIMNetworkAllocationPoolProvider, "GetScalarFromMacAddress: string is not a MAC address: [{0}]",
            macStr);

        error = ErrorCode(ErrorCodeValue::InvalidAddress);
    }

    return error;
}

static const FormatOptions hexByteFormat(2, true, "x");

std::wstring NIMMACAllocationPool::GetMacString(std::uint64_t scalar) const
{
    wstring macStr;
    StringWriter writer(macStr);

    for (int i = 40; i >= 0; i -= 8)
    {
        std::uint64_t byteToWrite = (scalar >> i) & 0xff;
        writer.WriteNumber(byteToWrite, hexByteFormat, false);
        if (i > 0) writer.WriteChar(L'-');
    }

    return macStr;
}
