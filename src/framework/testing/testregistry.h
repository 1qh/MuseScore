#ifndef MUSE_TESTING_TESTREGISTRY_H
#define MUSE_TESTING_TESTREGISTRY_H

#if !defined(MUSE_TEST_REGISTER) || MUSE_TEST_REGISTER != 1
#error "MUSE_TEST_REGISTER must enable this target's registry with 1"
#endif

#include <QtEnvironmentVariables>
#include <QMessageLogContext>
#include <memory>
#include <optional>
#include <type_traits>
#include <QDebug>
#include <cstdlib>

namespace muse::testregistry {
void registerTests();

inline constexpr const char* PROCESS_CHECK_ENV = "MSLITE_PROCESS_CHECK_LINE";

inline auto processCheckLine() -> std::optional<int>
{
    if (!qEnvironmentVariableIsSet(PROCESS_CHECK_ENV)) {
        return std::nullopt;
    }
    bool valid = false;
    const int line = qEnvironmentVariableIntValue(PROCESS_CHECK_ENV, &valid);
    if (!valid || line <= 0) {
        qFatal() << "Invalid process check selector";
        std::abort();
    }
    return line;
}

inline void requireProcessCheckConsumed()
{
    if (processCheckLine()) {
        qFatal() << "Process check selector did not execute";
        std::abort();
    }
}

template<typename Case, typename Fixture>
auto createCase() -> Fixture*
{
    static_assert(std::is_base_of_v<Fixture, Case>);
    return std::make_unique<Case>().release();
}
}

#endif
