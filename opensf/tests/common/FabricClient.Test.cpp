#include <CLI/CLI.hpp>

import std;
import boost.ut;
import opensf.win32.errors;
import opensf.win32.scalars;
import opensf.fabricclient;
import opensf.client;

namespace
{
    using namespace opensf;
    constexpr auto gateway = L"127.0.0.1:19000";

    struct Result final : implements<IFabricGetNodeListResult>
    {
        explicit Result(int & destroyed) : destroyed_(destroyed) { item.NodeName = L"Node0"; }
        ~Result() override { ++destroyed_; }
        FABRIC_NODE_QUERY_RESULT_LIST const * __cdecl get_NodeList() override { return &list; }

        int & destroyed_;
        FABRIC_NODE_QUERY_RESULT_ITEM item{};
        FABRIC_NODE_QUERY_RESULT_LIST list{1, &item};
    };

    exec::task<node_list> query_nodes(fabric_client client)
    {
        co_return co_await client.get_nodes();
    }
}

int main(int argc, char ** argv)
{
    CLI::App app{"OpenSF FabricClient tests"};
    bool onebox = false;
    app.add_flag("--onebox", onebox, "Also run queries against a local onebox")
        ->disable_flag_override()->multi_option_policy(CLI::MultiOptionPolicy::Throw);
    try
    {
        app.parse(argc, argv);
    }
    catch (CLI::ParseError const & error)
    {
        return app.exit(error) == 0 ? 0 : 2;
    }

    using namespace boost::ut;
    using namespace opensf;
    using namespace std::chrono_literals;

    "NodeListRetainsItemsAcrossCopiesAndMoves"_test = []
    {
        int destroyed = 0;
        node_list nodes(make<Result>(destroyed));
        auto copy = nodes;
        nodes = {};
        auto moved = std::move(copy);
        expect(copy.empty());
        expect(eq(destroyed, 0));
        expect(fatal(eq(moved.size(), 1u)));
        expect(moved[0].NodeName[4] == L'0');
        moved = {};
        expect(eq(destroyed, 1));
    };

    "EmptyAndMalformedListsAreDistinct"_test = []
    {
        int destroyed = 0;
        auto result = make_self<Result>(destroyed);
        result->list = {};
        expect(node_list(result).empty());
        result->list.Count = 1;
        expect(throws<hresult_error>([&] { (void)node_list(result); }));
    };

    "InvalidDurationsFailAtStartWithoutWrapping"_test = []
    {
        fabric_client client(gateway);
        for (auto timeout : {-1ms, std::chrono::milliseconds(opensf::win32::Infinite), std::chrono::milliseconds::max()})
        {
            auto sender = client.get_nodes(timeout);
            try
            {
                (void)stdexec::sync_wait(std::move(sender));
                expect(false) << "Expected an invalid timeout";
            }
            catch (hresult_error const & error)
            {
                expect(eq(error.code(), Common::HResultValues::InvalidArgument));
            }
        }
    };

    if (onebox)
    {
        "QueryOneboxAfterClientDestruction"_test = []
        {
            auto sender = fabric_client(gateway).get_nodes();
            auto [nodes, awaited] = stdexec::sync_wait(stdexec::when_all(
                std::move(sender), query_nodes(fabric_client(gateway)))).value();
            expect(!nodes.empty());
            expect(eq(nodes.size(), awaited.size()));
            for (auto const & node : awaited)
            {
                expect(node.NodeName && *node.NodeName);
                expect(node.IpAddressOrFQDN && *node.IpAddressOrFQDN);
            }
        };
    }
}
