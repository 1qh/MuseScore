// SPDX-License-Identifier: GPL-3.0-only
#include "gmock/gmock.h"
#include "testing/testregistry.h"
#include <stdexcept>
#include <variant>

#include <gtest/gtest.h>

#include "io/path.h"
#include "project/types/projecttypes.h"

using namespace mu::project;

namespace {
class RetainsLocalPath final : public ::testing::Test
{
    void TestBody() override
    {
        const muse::io::path_t path("score.mscz");
        const SaveLocation location(path);
        EXPECT_TRUE(location.isLocal());
        EXPECT_TRUE(location.isValid());
        EXPECT_EQ(location.type, SaveLocationType::Local);
        EXPECT_EQ(location.localPath(), path);
    }
};
}

namespace {
class AllowsPendingLocalPath final : public ::testing::Test
{
    void TestBody() override
    {
        const SaveLocation location(SaveLocationType::Local);
        EXPECT_TRUE(location.isValid());
        EXPECT_TRUE(location.localPath().empty());
    }
};
}

namespace {
class RefusesUndefinedPathAccess final : public ::testing::Test
{
    void TestBody() override
    {
        const SaveLocation location;
        EXPECT_FALSE(location.isValid());
        EXPECT_EQ(location.type, SaveLocationType::Undefined);
        EXPECT_THAT([&location](auto&&...) -> void {
            static_cast<void>(location.localPath());
        }, ::testing::Throws<std::bad_variant_access>());
    }
};
}

namespace {
class RefusesUndefinedPayload final : public ::testing::Test
{
    void TestBody() override
    {
        const muse::io::path_t path("score.mscz");
        EXPECT_THAT([&path](auto&&...) -> void {
            static_cast<void>(SaveLocation(SaveLocationType::Undefined, path));
        }, ::testing::Throws<std::invalid_argument>());
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("Project_SaveLocation", "RetainsLocalPath", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RetainsLocalPath, ::testing::Test>);
    ::testing::RegisterTest("Project_SaveLocation", "AllowsPendingLocalPath", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<AllowsPendingLocalPath, ::testing::Test>);
    ::testing::RegisterTest("Project_SaveLocation", "RefusesUndefinedPathAccess", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RefusesUndefinedPathAccess, ::testing::Test>);
    ::testing::RegisterTest("Project_SaveLocation", "RefusesUndefinedPayload", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RefusesUndefinedPayload, ::testing::Test>);
}
