/*++

Copyright (c) Microsoft Corporation

Module Name:

    KNodeTableTests.cpp

Abstract:

    This file contains test case implementations.

--*/
import std;
import boost.ut;
import opensf.ktl.collections;

using boost::ut::expect;
using boost::ut::fatal;

struct Node {
    std::uint32_t Number;
    KTableEntry TableEntry;
};

std::int32_t
Compare(
    /* [in] */ Node& First,
    /* [in] */ Node& Second
    )
{
    if (First.Number < Second.Number) {
        return -1;
    }
    if (First.Number > Second.Number) {
        return 1;
    }
    return 0;
}

typedef KNodeTable<Node> NumberTable;

namespace
{
    struct Fixture
    {
        Node nodes[50];
        NumberTable table{ktl::LinkOffset(nodes, &Node::TableEntry), &Compare};

        ~Fixture()
        {
            while (auto* node = table.First())
            {
                table.Remove(*node);
                expect(table.VerifyTable());
            }
        }
    };

    void WithEvenNumbers(auto check)
    {
        Fixture fixture;
        auto& [nodes, table] = fixture;
        for (unsigned i = 0; i < std::size(nodes); ++i)
        {
            nodes[i].Number = 2 * (i + 1);
            expect(table.Insert(nodes[i])) << fatal;
            expect(table.VerifyTable()) << fatal;
        }
        expect(table.Count() == 50) << fatal;
        check(table);
    }

    const boost::ut::suite<"KNodeTable"> tests = []
    {
        using boost::ut::operator""_test;
        "KNodeTable/ExactLookup"_test = []
        {
            WithEvenNumbers([](NumberTable& table) {
                Node key;
                key.Number = 5;
                expect(table.Lookup(key) == nullptr);
                key.Number = 10;
                auto node = table.Lookup(key);
                expect(node && node->Number == 10);
            });
        };

        "KNodeTable/LookupBounds"_test = []
        {
            WithEvenNumbers([](NumberTable& table) {
                Node key;
                key.Number = 49;
                auto node = table.LookupEqualOrNext(key);
                expect(node && node->Number == 50);
                key.Number = 76;
                node = table.LookupEqualOrNext(key);
                expect(node && node->Number == 76);
                key.Number = 99;
                node = table.LookupEqualOrPrevious(key);
                expect(node && node->Number == 98);
                key.Number = 100;
                node = table.LookupEqualOrPrevious(key);
                expect(node && node->Number == 100);
            });
        };

        "KNodeTable/BidirectionalTraversal"_test = []
        {
            WithEvenNumbers([](NumberTable& table) {
                unsigned number = 0;
                for (auto node = table.First(); node; node = table.Next(*node))
                {
                    number += 2;
                    expect(node->Number == number);
                }
                expect(number == 100);
                for (auto node = table.Last(); node; node = table.Previous(*node))
                {
                    expect(node->Number == number);
                    number -= 2;
                }
                expect(number == 0);
            });
        };

        "KNodeTable/RemoveAlternatingNodes"_test = []
        {
            WithEvenNumbers([](NumberTable& table) {
                unsigned i = 0;
                for (auto node = table.First(); node; node = node ? table.Next(*node) : table.First())
                {
                    if (i++ % 2 == 0)
                    {
                        auto previous = table.Previous(*node);
                        table.Remove(*node);
                        expect(table.VerifyTable()) << fatal;
                        node = previous;
                    }
                }
                expect(table.Count() == 25);
            });
        };
    };
}
