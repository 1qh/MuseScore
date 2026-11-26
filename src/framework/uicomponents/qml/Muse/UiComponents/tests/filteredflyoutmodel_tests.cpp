#include <utility>
#include <QVariantList>
#include <QString>
#include <QModelIndex>
#include <QMap>
#include "testing/testregistry.h"
#include "testing/processcheck.h"

#include <gtest/gtest.h>
#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QKeyCombination>
#include <QChar>
#include <QObject>
#include <QSet>
#include <QVariant>

#include "uicomponents/qml/Muse/UiComponents/filteredflyoutmodel.h"
#include "uicomponents/qml/Muse/UiComponents/abstractmenumodel.h"
#include "uicomponents/qml/Muse/UiComponents/menuitem.h"
#include "types/translatablestring.h"

namespace {
using muse::uicomponents::FilteredFlyoutModel;
using muse::uicomponents::MenuItem;

class MnemonicMenuModel final : public muse::uicomponents::AbstractMenuModel
{
public:
    using AbstractMenuModel::menuItemId;
};

class SingleItemModel final : public QAbstractListModel
{
public:
    explicit SingleItemModel(MenuItem& item [[clang::lifetimebound]])
        : m_item(&item) {}

    [[nodiscard]] auto rowCount(const QModelIndex& parent) const -> int override
    {
        return parent.isValid() ? 0 : 1;
    }

    [[nodiscard]] auto data(const QModelIndex& index, int role) const -> QVariant override
    {
        if (index.isValid() && index.row() == 0 && role == Qt::UserRole) {
            return QVariant::fromValue(m_item);
        }
        return {};
    }

    [[nodiscard]] auto roleNames() const -> QHash<int, QByteArray> override
    {
        return { std::pair<int, QByteArray> { Qt::UserRole, "item" } };
    }

    void replace(MenuItem& item)
    {
        m_item = &item;
        dataChanged(index(0), index(0), { Qt::UserRole });
    }

private:
    MenuItem* m_item;
};

class PreservesMapRowsAndSubmenuCount final : public ::testing::Test
{
    void TestBody() override
    {
        const QMap<QString, QVariant> child { { "id", "child" }, { "title", "Child" } };
        const QMap<QString, QVariant> row { { "id", "one" }, { "title", "First" }, { "enabled", false },
            { "subitems", QVariantList { child } }, };
        FilteredFlyoutModel model;
        model.setRawModel(QVariantList { row });
        const QVariantList rows = model.entries();
        ASSERT_EQ(rows.size(), 1);
        const QMap<QString, QVariant> entry = model.entry(rows, 0);
        EXPECT_EQ(entry.value("id").toString(), "one");
        EXPECT_EQ(entry.value("title").toString(), "First");
        EXPECT_FALSE(entry.value("enabled").toBool());
        EXPECT_EQ(entry.value("subitemCount").toInt(), 1);
        EXPECT_EQ(entry.value("subitems").toList(), QVariantList { child });
    }
};

class ReadsAbstractModelObjects final : public ::testing::Test
{
    static void expectObjectRow(const FilteredFlyoutModel& model, const MenuItem& item)
    {
        const QVariantList rows = model.entries();
        ASSERT_EQ(rows.size(), 1);
        EXPECT_EQ(rows.front().value<QObject*>(), &item);
        EXPECT_EQ(model.menuItem(rows, 0), &item);
        EXPECT_EQ(model.entry(rows, 0).value("id").toString(), "object-row");
        EXPECT_EQ(model.entry(rows, 0).value("subitemCount").toInt(), 0);
    }

    void TestBody() override
    {
        MenuItem item;
        item.setId("object-row");
        SingleItemModel source(item);
        FilteredFlyoutModel model;
        model.setRawModel(QVariant::fromValue(&source));
        expectObjectRow(model, item);
        if (HasFatalFailure()) {
            return;
        }
        MenuItem replacement;
        replacement.setId("replacement");
        source.replace(replacement);
        EXPECT_EQ(model.menuItem(model.entries(), 0), &replacement);
        int changes = 0;
        QObject::connect(&model, &FilteredFlyoutModel::modelChanged, &model, [&changes](auto&&...) -> void {
            ++changes;
        });
        item.setId("detached");
        EXPECT_EQ(changes, 0);
        replacement.setId("observed");
        EXPECT_EQ(changes, 1);
        EXPECT_EQ(model.entry(model.entries(), 0).value("id").toString(), "observed");
    }
};

class ForwardsChangesAndDisconnectsReplacedRows final : public ::testing::Test
{
    void TestBody() override
    {
        MenuItem first;
        MenuItem second;
        FilteredFlyoutModel model;
        model.setRawModel(QVariantList { QVariant::fromValue(&first) });
        int changes = 0;
        QObject::connect(&model, &FilteredFlyoutModel::modelChanged, &model, [&changes](auto&&...) -> void {
            ++changes;
        });
        first.setId("changed");
        EXPECT_EQ(changes, 1);
        EXPECT_EQ(model.entry(model.entries(), 0).value("id").toString(), "changed");
        model.setRawModel(QVariantList { QVariant::fromValue(&second) });
        changes = 0;
        first.setId("detached");
        EXPECT_EQ(changes, 0);
        second.setId("replacement");
        EXPECT_EQ(changes, 1);
        EXPECT_EQ(model.entry(model.entries(), 0).value("id").toString(), "replacement");
    }
};

class ReplacesFilteredRowsWithNewModel final : public ::testing::Test
{
    void TestBody() override
    {
        FilteredFlyoutModel model;
        const QMap<QString, QVariant> first { { "id", "old" }, { "title", "Alpha" },
            { "includeInFilteredLists", true }, };
        const QMap<QString, QVariant> second { { "id", "new" }, { "title", "Alpha revised" },
            { "includeInFilteredLists", true }, };
        model.setRawModel(QVariantList { first });
        model.setFilterText("Alpha");
        ASSERT_EQ(model.entries().size(), 1);
        EXPECT_EQ(model.entry(model.entries(), 0).value("id").toString(), "old");
        model.setRawModel(QVariantList { second });
        ASSERT_EQ(model.entries().size(), 1);
        EXPECT_EQ(model.entry(model.entries(), 0).value("id").toString(), "new");
        EXPECT_EQ(model.entry(model.entries(), 0).value("title").toString(), "Unknown - Alpha revised");
    }
};

class RefusesInvalidIndex final : public ::testing::Test
{
    void TestBody() override
    {
        FilteredFlyoutModel model;
        EXPECT_TRUE(muse::testregistry::processCheck(__LINE__, muse::testregistry::ExpectedProcessExit::Failure,
                                                     QByteArray("Flyout row index outside model"), [&model](auto&&...) -> void {
            static_cast<void>(model.entry({}, 0));
        }));
        EXPECT_TRUE(muse::testregistry::processCheck(__LINE__, muse::testregistry::ExpectedProcessExit::Failure,
                                                     QByteArray("Flyout row index outside model"), [&model](auto&&...) -> void {
            static_cast<void>(model.menuItem({}, -1));
        }));
    }
};

class MatchesMnemonicAndRejectsTrailingMarker final : public ::testing::Test
{
    static void expectMatchingMnemonic(MnemonicMenuModel& model, MenuItem& item, const QSet<int>& matching)
    {
        item.setTitle(muse::TranslatableString("test", "&File"));
        EXPECT_TRUE(model.menuItemMatchesSymbol(&item, QChar('f')));
        EXPECT_FALSE(model.menuItemMatchesSymbol(&item, QChar('x')));
        const QSet<int> other { QKeyCombination(Qt::AltModifier, Qt::Key_X).toCombined() };
        EXPECT_EQ(MnemonicMenuModel::menuItemId({ &item }, matching), "file");
        EXPECT_TRUE(MnemonicMenuModel::menuItemId({ &item }, other).isEmpty());
    }

    static void expectMissingMnemonic(MnemonicMenuModel& model, MenuItem& item, const QSet<int>& matching)
    {
        item.setTitle(muse::TranslatableString("test", "File"));
        EXPECT_FALSE(model.menuItemMatchesSymbol(&item, QChar('f')));
        EXPECT_TRUE(MnemonicMenuModel::menuItemId({ &item }, matching).isEmpty());
        item.setTitle(muse::TranslatableString("test", "File&"));
        EXPECT_FALSE(model.menuItemMatchesSymbol(&item, QChar('f')));
        EXPECT_TRUE(MnemonicMenuModel::menuItemId({ &item }, matching).isEmpty());
    }

    void TestBody() override
    {
        MnemonicMenuModel model;
        MenuItem item;
        item.setId("file");
        const QSet<int> matching { QKeyCombination(Qt::AltModifier, Qt::Key_F).toCombined() };
        expectMatchingMnemonic(model, item, matching);
        expectMissingMnemonic(model, item, matching);
        EXPECT_TRUE(muse::testregistry::processCheck(__LINE__, muse::testregistry::ExpectedProcessExit::Failure,
                                                     QByteArray("requires a menu item"), [&model](auto&&...) -> void {
            static_cast<void>(model.menuItemMatchesSymbol(nullptr, QChar('f')));
        }));
        EXPECT_TRUE(muse::testregistry::processCheck(__LINE__, muse::testregistry::ExpectedProcessExit::Failure,
                                                     QByteArray("requires a menu item"), [&matching](auto&&...) -> void {
            static_cast<void>(MnemonicMenuModel::menuItemId({ nullptr }, matching));
        }));
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("UiComponents_FlyoutModel", "MatchesMnemonicAndRejectsTrailingMarker", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<MatchesMnemonicAndRejectsTrailingMarker, ::testing::Test>);
    ::testing::RegisterTest("UiComponents_FlyoutModel", "PreservesMapRowsAndSubmenuCount", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<PreservesMapRowsAndSubmenuCount, ::testing::Test>);
    ::testing::RegisterTest("UiComponents_FlyoutModel", "ReadsAbstractModelObjects", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ReadsAbstractModelObjects, ::testing::Test>);
    ::testing::RegisterTest("UiComponents_FlyoutModel", "ForwardsChangesAndDisconnectsReplacedRows", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ForwardsChangesAndDisconnectsReplacedRows, ::testing::Test>);
    ::testing::RegisterTest("UiComponents_FlyoutModel", "ReplacesFilteredRowsWithNewModel", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<ReplacesFilteredRowsWithNewModel, ::testing::Test>);
    ::testing::RegisterTest("UiComponents_FlyoutModel", "RefusesInvalidIndex", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RefusesInvalidIndex, ::testing::Test>);
}
