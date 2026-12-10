#include <QQmlTypeInfo>
#include <QMetaObject>
#include <QMetaClassInfo>
#include <gtest/gtest.h>
#include "testing/testregistry.h"
#include "testing/methodmock.h"
#include <gmock/gmock.h>
#include <gtest/gtest-spi.h>
#include <utility>

#include "ui/qml/Muse/Ui/foreign.h"

namespace {
constexpr int METHOD_ARGUMENT = 5;
constexpr int METHOD_RESULT = 7;

class MethodInterface
{
public:
    MethodInterface() = default;
    virtual ~MethodInterface() = default;
    MethodInterface(const MethodInterface&) = delete;
    MethodInterface(MethodInterface&&) = delete;
    auto operator=(const MethodInterface&) -> MethodInterface& = delete;
    auto operator=(MethodInterface&&) -> MethodInterface& = delete;
    [[nodiscard]] virtual auto value(int argument) const -> int = 0;
};

class MethodOwnerMock : public MethodInterface
{
private:
    using ValueSignature = int (int);
    mutable muse::testregistry::MethodMock<ValueSignature> m_value;

public:
    auto value(int argument) const -> int override
    {
        return m_value.invoke(this, "value", argument);
    }

    auto gmock_value(::testing::Matcher<int> matcher) const -> ::testing::MockSpec<ValueSignature>
    {
        return m_value.expect(this, std::move(matcher));
    }
};

class ClearsDefaultActionsForParent final : public ::testing::Test
{
    void TestBody() override
    {
        ::testing::NiceMock<MethodOwnerMock> mock;
        ON_CALL(mock, value(::testing::_)).WillByDefault(::testing::Return(METHOD_RESULT));
        EXPECT_EQ(mock.value(METHOD_ARGUMENT), METHOD_RESULT);
        EXPECT_TRUE(::testing::Mock::VerifyAndClear(&mock));
        EXPECT_EQ(mock.value(METHOD_ARGUMENT), 0);
    }
};

class ReportsUnsatisfiedParentExpectation final : public ::testing::Test
{
    void TestBody() override
    {
        ::testing::NiceMock<MethodOwnerMock> mock;
        ::testing::TestPartResultArray failures;
        bool verified = true;
        {
            const ::testing::ScopedFakeTestPartResultReporter reporter(
                ::testing::ScopedFakeTestPartResultReporter::INTERCEPT_ONLY_CURRENT_THREAD, &failures);
            EXPECT_CALL(mock, value(METHOD_ARGUMENT)).Times(1);
            verified = ::testing::Mock::VerifyAndClearExpectations(&mock);
        }
        EXPECT_FALSE(verified);
        ASSERT_EQ(failures.size(), 1);
        EXPECT_TRUE(failures.GetTestPartResult(0).nonfatally_failed());
    }
};

template<typename Foreign>
void checkAnonymous()
{
    EXPECT_TRUE(QQmlPrivate::QmlAnonymous<Foreign>::Value);
    const QMetaObject& metadata = Foreign::staticMetaObject;
    const int index = metadata.indexOfClassInfo("QML.Element");
    ASSERT_GE(index, 0);
    EXPECT_STREQ(metadata.classInfo(index).value(), "anonymous");
}
}

namespace {
class RetainsSingleton final : public ::testing::Test
{
    void TestBody() override
    {
        EXPECT_TRUE(QQmlPrivate::QmlSingleton<muse::ui::UiEngineForeign>::Value);
        const QMetaObject& metadata = muse::ui::UiEngineForeign::staticMetaObject;
        const int index = metadata.indexOfClassInfo("QML.Singleton");
        ASSERT_GE(index, 0);
        EXPECT_STREQ(metadata.classInfo(index).value(), "true");
    }
};
}

namespace {
class RetainsAnonymousServices final : public ::testing::Test
{
    void TestBody() override
    {
        checkAnonymous<muse::ui::QmlApiForeign>();
        checkAnonymous<muse::ui::QmlLauncherForeign>();
        checkAnonymous<muse::ui::QmlTranslationForeign>();
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("Testing_MethodMock", "ClearsDefaultActionsForParent", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ClearsDefaultActionsForParent, ::testing::Test>);
    ::testing::RegisterTest("Testing_MethodMock", "ReportsUnsatisfiedParentExpectation", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ReportsUnsatisfiedParentExpectation, ::testing::Test>);
    ::testing::RegisterTest("Ui_ForeignMetadata", "RetainsSingleton", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RetainsSingleton, ::testing::Test>);
    ::testing::RegisterTest("Ui_ForeignMetadata", "RetainsAnonymousServices", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RetainsAnonymousServices, ::testing::Test>);
}
