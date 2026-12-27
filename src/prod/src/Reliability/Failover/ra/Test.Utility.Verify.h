// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace ReliabilityUnitTest
        {
            namespace StateManagement { class ReadContext; }

            class Verify
            {
            public:

                template<typename T>
                static void Asserts(T functor, std::wstring const & msg)
                {
                    Asserts(functor, msg, "");
                }

                template<typename T>
                static void Asserts(T functor, std::wstring const & msg, std::string const & expectedAssertContents)
                {
                    try
                    {
                        functor();
                        Verify::Fail(msg);
                    }
                    catch (std::system_error const & e)
                    {
                        if (expectedAssertContents.empty())
                        {
                            return;
                        }

                        auto actualAssertContents = std::string(e.what());
                        Verify::IsTrue(Common::StringUtility::ContainsCaseInsensitive(actualAssertContents, expectedAssertContents), Common::wformatString("Assert text '{0}' does not contain '{1}'", actualAssertContents, expectedAssertContents));
                    }
                }


                static void Fail(std::wstring const & msg)
                {
                    std::wstring text = Common::wformatString("Verify: Failfast. {0}", msg);
                    TestLog::WriteError(text.c_str());
                }

# pragma region boolean

                static void IsTrue(bool expr)
                {
                    IsTrue(expr, L"");
                }

                static void IsTrue(bool expr, std::wstring const & msg)
                {
                    if (expr)
                    {
                        std::wstring text = Common::wformatString("Verify: IsTrue. {0}", msg);
                        TestLog::WriteInfo(text.c_str());
                    }
                    else
                    {
                        std::wstring text = Common::wformatString("Verify: IsTrue. {0}", msg);
                        TestLog::WriteError(text.c_str());
                    }
                }

                static void IsTrueLogOnError(bool expr)
                {
                    IsTrueLogOnError(expr, L"");
                }

                static void IsTrueLogOnError(bool expr, std::wstring const & msg)
                {
                    if (!expr)
                    {
                        std::wstring text = Common::wformatString("Verify: IsTrue. {0}", msg);
                        TestLog::WriteError(text.c_str());
                    }
                }

# pragma endregion

# pragma region Equality

                template<typename T, typename U>
                static void AreEqual(T const & expected, U const & actual)
                {
                    AreEqual<T, U>(expected, actual, false, L"");
                }

                template<typename T, typename U>
                static void AreEqualLogOnError(T const & expected, U const & actual)
                {
                    AreEqual<T, U>(expected, actual, true, L"");
                }

                template<typename T, typename U>
                static void AreEqual(T const & expected, U const & actual, std::wstring const & message)
                {
                    AreEqual(expected, actual, false, message);
                }

                template<typename T, typename U>
                static void AreEqualLogOnError(T const & expected, U const & actual, std::wstring const & message)
                {
                    AreEqual(expected, actual, true, message);
                }

                template<>
                static void AreEqual(std::wstring const & expected, std::wstring const & actual, std::wstring const & message)
                {
                    AreEqual(expected, actual, false, message);
                }

                template<>
                static void AreEqualLogOnError(std::wstring const & expected, std::wstring const & actual, std::wstring const & message)
                {
                    AreEqual(expected, actual, true, message);
                }

# pragma endregion

# pragma region Contains

                static std::wstring GetMessageForStringContains(std::wstring const & bigStr, std::wstring const & smallStr, std::wstring const & message)
                {
                    return Common::wformatString("{0}\r\nDid not find\r\n{1}\r\nin\r\n{2}", message, smallStr, bigStr);
                }

                static void StringContainsCaseInsensitive(std::wstring const & bigStr, std::wstring const & smallStr, std::wstring const & message)
                {
                    Verify::IsTrue(Common::StringUtility::ContainsCaseInsensitive(bigStr, smallStr), GetMessageForStringContains(bigStr, smallStr, message));
                }

                static void StringContains(std::wstring const & bigStr, std::wstring const & smallStr, std::wstring const & message)
                {
                    Verify::IsTrue(Common::StringUtility::Contains(bigStr, smallStr), GetMessageForStringContains(bigStr, smallStr, message));
                }
#pragma endregion

# pragma region Vector

                template<typename T>
                static void VectorStrict(std::vector<T> const & v)
                {
                    Verify::IsTrueLogOnError(v.empty(), L"v.empty()");
                }

                template<typename T>
                static void VectorStrictAsString(std::vector<T> const & expected, std::vector<T> const & actual)
                {
                    Verify::AreEqualLogOnError(expected.size(), actual.size(), L"Size");
                    if (expected.size() != actual.size())
                    {
                        return;
                    }

                    for (size_t i = 0; i < expected.size(); ++i)
                    {
                        Verify::AreEqualLogOnError(expected[i], actual[i], Common::wformatString("Element at index {0}", i));
                    }
                }

                template<typename T>
                static void VectorStrict(std::vector<T> const & expected, std::vector<T> const & actual)
                {
                    Verify::IsTrueLogOnError(expected.size() == actual.size(), L"Size");

                    for (size_t i = 0; i < expected.size(); ++i)
                    {
                        Verify::IsTrueLogOnError(expected[i] == actual[i], Common::wformatString("Element at index {0}", i).c_str());
                    }
                }

                template<typename T>
                static void VectorStrict(std::vector<T> const & v, T const & el1)
                {
                    Verify::IsTrueLogOnError(1u == v.size(), L"1u == v.size()");
                    Verify::IsTrueLogOnError(el1 == v[0], L"el1 == v[0]");
                }

                template<typename T>
                static void VectorStrict(std::vector<T> const & v, T const & el1, T const & el2)
                {
                    Verify::IsTrueLogOnError(2u == v.size(), L"2u == v.size()");
                    Verify::IsTrueLogOnError(el1 == v[0], L"el1 == v[0]");
                    Verify::IsTrueLogOnError(el2 == v[1], L"el2 == v[1]");
                }

                template<typename T>
                static void VectorStrict(std::vector<T> const & v, T const & el1, T const & el2, T const & el3)
                {
                    Verify::IsTrueLogOnError(3u == v.size(), L"3u == v.size()");
                    Verify::IsTrueLogOnError(el1 == v[0], L"el1 == v[0]");
                    Verify::IsTrueLogOnError(el2 == v[1], L"el2 == v[1]");
                    Verify::IsTrueLogOnError(el3 == v[2], L"el3 == v[2]");
                }

                template<typename T>
                static void VectorStrict(std::vector<T> const & v, T const & el1, T const & el2, T const & el3, T const & el4)
                {
                    Verify::IsTrueLogOnError(4u == v.size(), L"4u == v.size()");
                    Verify::IsTrueLogOnError(el1 == v[0], L"el1 == v[0]");
                    Verify::IsTrueLogOnError(el2 == v[1], L"el2 == v[1]");
                    Verify::IsTrueLogOnError(el3 == v[2], L"el3 == v[2]");
                    Verify::IsTrueLogOnError(el4 == v[3], L"el4 == v[3]");
                }

                template<typename T, typename F, typename E>
                static void VectorStrict(std::vector<T> const & v, F func, E const & el1)
                {
                    Verify::IsTrueLogOnError(1u == v.size(), L"1u == v.size()");
                    Verify::IsTrueLogOnError(el1 == func(v[0]), L"el1 == func(v[0])");
                }

                template<typename T, typename F, typename E>
                static void VectorStrict(std::vector<T> const & v, F func, E const & el1, E const & el2)
                {
                    Verify::IsTrueLogOnError(2u == v.size(), L"2u == v.size()");
                    Verify::IsTrueLogOnError(el1 == func(v[0]), L"el1 == func(v[0])");
                    Verify::IsTrueLogOnError(el2 == func(v[1]), L"el2 == func(v[1])");
                }

                template<typename T, typename F, typename E>
                static void VectorStrict(std::vector<T> const & v, F func, E const & el1, E const & el2, E const & el3)
                {
                    Verify::IsTrueLogOnError(3u == v.size(), L"3u == v.size()");
                    Verify::IsTrueLogOnError(el1 == func(v[0]), L"el1 == func(v[0])");
                    Verify::IsTrueLogOnError(el2 == func(v[1]), L"el2 == func(v[1])");
                    Verify::IsTrueLogOnError(el3 == func(v[2]), L"el3 == func(v[2])");
                }

                template<typename T, typename F, typename E>
                static void VectorStrict(std::vector<T> const & v, F func, E const & el1, E const & el2, E const & el3, E const & el4)
                {
                    Verify::IsTrueLogOnError(4u == v.size(), L"4u == v.size()");
                    Verify::IsTrueLogOnError(el1 == func(v[0]), L"el1 == func(v[0])");
                    Verify::IsTrueLogOnError(el2 == func(v[1]), L"el2 == func(v[1])");
                    Verify::IsTrueLogOnError(el3 == func(v[2]), L"el3 == func(v[2])");
                    Verify::IsTrueLogOnError(el4 == func(v[3]), L"el4 == func(v[3])");
                }


                template<typename T>
                static void Vector(std::vector<T> const & v)
                {
                    Verify::IsTrueLogOnError(v.empty(), L"v.empty()");
                }

                template<typename T>
                static void Vector(std::vector<T> const & v, T const & el1)
                {
                    Verify::IsTrueLogOnError(1u == v.size(), L"1u == v.size()");
                    Verify::IsTrueLogOnError(el1 == v[0], L"el1 == v[0]");
                }

                template<typename T>
                static void Vector(std::vector<T> const & v, T const & el1, T const & el2)
                {
                    Verify::IsTrueLogOnError(2u == v.size(), L"2u == v.size()");

                    std::vector<T const *> expected;
                    expected.push_back(&el1);
                    expected.push_back(&el2);

                    Vector(v, expected);
                }

                template<typename T>
                static void Vector(std::vector<T> const & v, T const & el1, T const & el2, T const & el3)
                {
                    Verify::IsTrueLogOnError(3u == v.size(), L"3u == v.size()");

                    std::vector<T const *> expected;
                    expected.push_back(&el1);
                    expected.push_back(&el2);
                    expected.push_back(&el3);

                    Vector(v, expected);
                }

                template<typename T>
                static void Vector(std::vector<T> const & v, T const & el1, T const & el2, T const & el3, T const & el4)
                {
                    Verify::IsTrueLogOnError(4u == v.size(), L"4u == v.size()");

                    std::vector<T const *> expected;
                    expected.push_back(&el1);
                    expected.push_back(&el2);
                    expected.push_back(&el3);
                    expected.push_back(&el4);

                    Vector(v, expected);

                }

                template<typename T>
                static void Vector(std::vector<T> const & v, std::vector<T> const & expected)
                {
                    Verify::AreEqual(expected.size(), v.size(), L"Verify::Vector size");
                    Verify::IsTrueLogOnError(expected.size() == v.size(), L"expected.size() == v.size()");

                    for (auto it = v.cbegin(); it != v.cend(); ++it)
                    {
                        auto j = find_if(expected.cbegin(), expected.cend(), [it](T const & jt)
                        {
                            return *it == jt;
                        });


                        if (j == expected.cend())
                        {
                            std::wstring error = Common::wformatString("Failed to find {0}", *it);
                            TestLog::WriteError(error.c_str());
                        }

                        Verify::IsTrueLogOnError(j != expected.cend(), L"j != expected.cend()");
                    }
                }

# pragma endregion

# pragma region Map
                template<typename K, typename T>
                static void Map(std::map<K, std::vector<T>> const & actual, std::map<K, std::vector<T>> const & expected)
                {
                    Verify::IsTrueLogOnError(expected.size() == actual.size(), L"expected.size() == actual.size()");

                    auto itActual = actual.begin();
                    auto itExpected = expected.begin();

                    while (itActual != actual.end())
                    {
                        Verify::IsTrueLogOnError(itActual->first == itExpected->first, L"itActual->first == itExpected->first");
                        Vector<T>(itActual->second, itExpected->second);
                        ++itActual;
                        ++itExpected;
                    }
                }
# pragma endregion

# pragma region Compare

                template<typename T>
                static void Compare(T const & expected, T const & actual)
                {
                    Compare(expected, actual, L"");
                }

                template<typename T>
                static void Compare(T const & expected, T const & actual, std::wstring const & msg)
                {
                    comparer_traits<T>::Compare(expected, actual, msg);
                }

                template<typename T, typename U>
                static void Compare(T const & expected, U const & actual, std::wstring const & msg)
                {
                    comparer_traits2<T, U>::Compare(expected, actual, msg);
                }

                template<typename T>
                static void Compare(std::wstring const & expected, T const & actual)
                {
                    Compare(expected, actual, L"");
                }

                template<typename T>
                static void Compare(std::wstring const & expected, T const & actual, std::wstring const & msg);

                template<typename T>
                static void Compare(std::wstring const & expected, T const & actual, StateManagement::ReadContext const & context)
                {
                    Compare(expected, actual, context, L"");
                }

                template<typename T>
                static void Compare(std::wstring const & expected, T const & actual, StateManagement::ReadContext const & context, std::wstring const & msg);

# pragma endregion

            private:

# pragma region Equality

                template<typename T, typename U>
                static void AreEqual(T const & expected, U const & actual, bool logOnError, std::wstring const & message)
                {
                    if (expected == actual)
                    {
                        if (!logOnError)
                        {
                            std::wstring text = Common::wformatString("Verify: AreEqual({0}, {1}). {2}", expected, actual, message);
                            TestLog::WriteInfo(text.c_str());
                        }
                    }
                    else
                    {
                        std::wstring text = Common::wformatString("Verify: AreEqual({0}, {1}). {2}", expected, actual, message);
                        TestLog::WriteError(text.c_str());
                    }
                }

                template<>
                static void AreEqual(std::wstring const & expected, std::wstring const & actual, bool logOnError, std::wstring const & message)
                {
                    if (expected.size() != actual.size())
                    {
                        std::wstring text = Common::wformatString("Verify: AreEqual [size mismatch] ({0}, {1}). {2}", expected, actual, message);
                        TestLog::WriteError(text.c_str());
                    }
                    else
                    {
                        bool equal = true;
                        size_t unequalIndex = 0;
                        for (size_t i = 0; i < expected.size(); i++)
                        {
                            if (expected[i] != actual[i])
                            {
                                unequalIndex = i;
                                equal = false;
                                break;
                            }
                        }

                        if (equal)
                        {
                            if (!logOnError)
                            {
                                std::wstring text = Common::wformatString("Verify: AreEqual({0}, {1}). {2}", expected, actual, message);
                                TestLog::WriteInfo(text.c_str());
                            }
                        }
                        else
                        {
                            std::wstring text = Common::wformatString("Verify: AreEqual ({0}, {1}). {2}\r\nMatch failed at pos: {3}. {4} {5}", expected, actual, message, unequalIndex, expected[unequalIndex], actual[unequalIndex]);
                            TestLog::WriteError(text.c_str());
                        }
                    }
                }

# pragma endregion

                template<typename T>
                static void Vector(std::vector<T> const & v, std::vector<T const *> const & expected)
                {
                    Verify::IsTrueLogOnError(expected.size() == v.size(), L"expected.size() == v.size()");

                    for (auto it = v.cbegin(); it != v.cend(); ++it)
                    {
                        auto j = find_if(expected.cbegin(), expected.cend(), [it](T const * jt)
                        {
                            return *it == *jt;
                        });


                        if (j == expected.cend())
                        {
                            std::wstring error = Common::wformatString("Failed to find {0}", *it);
                            TestLog::WriteError(error.c_str());
                        }

                        Verify::IsTrueLogOnError(j != expected.cend(), L"j != expected.cend()");
                    }
                }

# pragma region comparer_traits

                template<typename T>
                struct comparer_traits
                {
                    static void Compare(T const & expected, T const & actual, std::wstring const & msg)
                    {
                        std::wstring expectedBodyStr = Common::wformatString(expected);
                        std::wstring actualBodyStr = Common::wformatString(actual);

                        Verify::AreEqualLogOnError(expectedBodyStr, actualBodyStr, msg);
                    }
                };

                template<typename T, typename U>
                struct comparer_traits2
                {
                    static void Compare(T const & expected, U const & actual, std::wstring const & msg)
                    {
                        std::wstring expectedBodyStr = Common::wformatString(expected);
                        std::wstring actualBodyStr = Common::wformatString(actual);

                        Verify::AreEqualLogOnError(expectedBodyStr, actualBodyStr, msg);
                    }
                };

# pragma endregion
            };
        }
    }
}
