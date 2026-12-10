#include <QMetaObject>
#include <QIntegerForSize>
#include "testing/testregistry.h"
#include <memory>

#include <gtest/gtest.h>
#include <QMetaProperty>
#include <QObject>
#include <QQuickItem>
#include <QSizeF>

#include "dockwindow/qml/Muse/Dock/dockpanelview.h"

namespace {
using muse::dock::DockPanelView;
constexpr qreal WIDTH = 321;
constexpr qreal HEIGHT = 123;

class TracksImplicitSizeChanges final : public ::testing::Test
{
    void TestBody() override
    {
        DockPanelView panel;
        QQuickItem content;
        panel.setSizingContent(&content);
        int changes = 0;
        QObject::connect(&panel, &DockPanelView::naturalContentSizeChanged, &panel, [&changes](auto&&...) -> void {
            ++changes;
        });
        content.setImplicitWidth(WIDTH);
        content.setImplicitHeight(HEIGHT);
        EXPECT_EQ(panel.naturalContentSize(), QSizeF(WIDTH, HEIGHT));
        EXPECT_EQ(changes, 2);
    }
};

class DetachesOldContent final : public ::testing::Test
{
    void TestBody() override
    {
        DockPanelView panel;
        QQuickItem first;
        QQuickItem second;
        panel.setSizingContent(&first);
        panel.setSizingContent(&second);
        int changes = 0;
        QObject::connect(&panel, &DockPanelView::naturalContentSizeChanged, &panel, [&changes](auto&&...) -> void {
            ++changes;
        });
        first.setImplicitWidth(WIDTH);
        EXPECT_EQ(changes, 0);
        second.setImplicitWidth(WIDTH);
        EXPECT_EQ(changes, 1);
        EXPECT_EQ(panel.sizingContent(), &second);
    }
};

class ClearsDestroyedContent final : public ::testing::Test
{
    void TestBody() override
    {
        DockPanelView panel;
        auto content = std::make_unique<QQuickItem>();
        content->setImplicitWidth(WIDTH);
        panel.setSizingContent(content.get());
        int changes = 0;
        QObject::connect(&panel, &DockPanelView::naturalContentSizeChanged, &panel, [&changes](auto&&...) -> void {
            ++changes;
        });
        content.reset();
        EXPECT_EQ(panel.sizingContent(), nullptr);
        EXPECT_EQ(panel.naturalContentSize(), QSizeF(0, 0));
        EXPECT_EQ(changes, 1);
    }
};

class DeclaresFinalSizeMetadata final : public ::testing::Test
{
    void TestBody() override
    {
        const auto& metadata = DockPanelView::staticMetaObject;
        const int index = metadata.indexOfProperty("naturalContentSize");
        ASSERT_GE(index, 0);
        EXPECT_TRUE(metadata.property(index).isFinal());
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("Dock_Size", "TracksImplicitSizeChanges", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<TracksImplicitSizeChanges, ::testing::Test>);
    ::testing::RegisterTest("Dock_Size", "DetachesOldContent", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<DetachesOldContent, ::testing::Test>);
    ::testing::RegisterTest("Dock_Size", "ClearsDestroyedContent", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ClearsDestroyedContent, ::testing::Test>);
    ::testing::RegisterTest("Dock_Size", "DeclaresFinalSizeMetadata", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<DeclaresFinalSizeMetadata, ::testing::Test>);
}
