#ifndef MUSE_TESTING_METHODMOCK_H
#define MUSE_TESTING_METHODMOCK_H

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace muse::testregistry {
template<typename Signature>
class MethodMock;

template<typename Return, typename ... Arguments>
class MethodMock<Return(Arguments...)>
{
public:
    using Signature = Return(Arguments...);
    using Result = Return;
    template<std::size_t Index>
    using Argument = std::tuple_element_t<Index, std::tuple<Arguments...> >;

    auto invoke(const void* owner, const char* name, Arguments... arguments) -> Return
    {
        m_mock.SetOwnerAndName(owner, name);
        if constexpr (std::is_void_v<Return>) {
            m_mock.Invoke(std::forward<Arguments>(arguments)...);
        } else {
            return m_mock.Invoke(std::forward<Arguments>(arguments)...);
        }
    }

    auto expect(const void* owner, ::testing::Matcher<Arguments>... matchers) -> ::testing::MockSpec<Signature>
    {
        m_mock.RegisterOwner(owner);
        return m_mock.With(std::move(matchers)...);
    }

    auto any(const void* owner) -> ::testing::MockSpec<Signature>
    {
        return expect(owner, ::testing::A<Arguments>()...);
    }

private:
    ::testing::FunctionMocker<Signature> m_mock;
};
}

#endif
