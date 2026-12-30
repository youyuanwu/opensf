#pragma once

#include <chrono>
#include <span>
#include <opensf/async_com.h>
#ifdef OPENSF_IMPORT_FABRIC_TYPES
import opensf.fabricclient;
#else
#include <FabricClient.h>
#endif

namespace opensf
{
    class node_list
    {
    public:
        node_list() = default;

        explicit node_list(com_ptr<IFabricGetNodeListResult> result) : result_(std::move(result))
        {
            auto list = result_ ? result_->get_NodeList() : nullptr;
            if (!list || (list->Count && !list->Items)) { throw hresult_error(E_UNEXPECTED); }
        }

        auto begin() const noexcept { return items().begin(); }
        auto end() const noexcept { return items().end(); }
        std::size_t size() const noexcept { return items().size(); }
        bool empty() const noexcept { return items().empty(); }
        auto const & operator[](std::size_t index) const noexcept { return items()[index]; }

    private:
        std::span<FABRIC_NODE_QUERY_RESULT_ITEM const> items() const noexcept
        {
            if (!result_) { return {}; }
            auto list = result_->get_NodeList();
            return {list->Items, list->Count};
        }

        // SF owns the item array and the strings referenced by each item.
        com_ptr<IFabricGetNodeListResult> result_;
    };

    class fabric_client
    {
    public:
        explicit fabric_client(LPCWSTR gateway)
        {
            check_hresult(FabricCreateClient(1, &gateway, __uuidof(IFabricQueryClient), query_.put_void()));
        }

        [[nodiscard]] auto get_nodes(std::chrono::milliseconds timeout = std::chrono::seconds(15)) const
        {
            return detail::timed_async_com<node_list>(timeout,
                [client = query_](DWORD milliseconds, auto callback, auto context) -> HRESULT
                {
                    if (!client) { return E_POINTER; }
                    FABRIC_NODE_QUERY_DESCRIPTION query{};
                    return client->BeginGetNodeList(&query, milliseconds, callback, context);
                },
                [client = query_](auto context, node_list & nodes)
                {
                    com_ptr<IFabricGetNodeListResult> result;
                    auto hr = client->EndGetNodeList(context, result.put());
                    if (SUCCEEDED(hr)) { nodes = node_list(std::move(result)); }
                    return hr;
                });
        }

    private:
        com_ptr<IFabricQueryClient> query_;
    };
}
