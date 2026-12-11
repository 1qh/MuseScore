#include <QByteArray>
#include <cstdlib>
#include "testing/testregistry.h"
#include "testing/processcheck.h"

#include <gtest/gtest.h>

#include "importexport/videoexport/internal/videowriter.h"
#include "modularity/ioc.h"

namespace {
class IdleAbortReturns final : public ::testing::Test
{
    void TestBody() override
    {
        EXPECT_TRUE(muse::testregistry::processCheck(__LINE__, muse::testregistry::ExpectedProcessExit::Success, {}, []() -> void {
            mu::iex::videoexport::VideoWriter writer(muse::modularity::globalCtx());
            writer.abort();
            writer.abort();
            std::_Exit(EXIT_SUCCESS);
        }));
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("VideoWriterTests", "IdleAbortReturns", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<IdleAbortReturns, ::testing::Test>);
}
