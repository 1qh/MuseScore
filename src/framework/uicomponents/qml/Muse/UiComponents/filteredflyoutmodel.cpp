/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <QMetaMethod>
#include <QPersistentModelIndex>
#include <QMetaType>
#include <QMessageLogContext>
#include <QModelIndex>
#include <QByteArray>
#include <QtCore>
#include <QMap>
#include "filteredflyoutmodel.h"
#include <QSignalBlocker>
#include <cstdlib>

#include <QAbstractItemModel>
#include <QDebug>
#include <QList>
#include <QMetaProperty>
#include <set>
#include <utility>

#include "menuitem.h"

#include "global/translation.h"

using namespace muse::uicomponents;

// Recursively traverse a flyout tree, collect all "leaves" (items without a sub item)...
static void flattenTreeModel(const QVariant& treeModel, const QString& categoryTitle, QVariantList& result, QVariant& alwaysAppend)
{
    // A section header groups the leaves that follow it: they keep their bare titles and are listed under the header
    QString sectionTitle;

    for (const QVariant& item : treeModel.toList()) {
        QVariantMap menuItem = item.toMap();
        const QString title = menuItem.value("title").toString();
        if (title.isEmpty()) {
            sectionTitle.clear(); // A separator ends the section
            continue;
        }

        if (menuItem.value("isSectionHeader").toBool()) {
            sectionTitle = title;
            continue;
        }

        QVariantList subItems = menuItem.value("subitems").toList();
        if (!subItems.empty()) {
            // Found parent - if it's a "filter category" all child leaves under this item
            // will prepend the title of this item to their titles...
            const bool isFilterCategory = menuItem.value("isFilterCategory").toBool();
            const QString& newCategoryTitle = isFilterCategory ? title : categoryTitle;
            flattenTreeModel(subItems, newCategoryTitle, result, alwaysAppend); // Recursive call...
            continue;
        }

        if (menuItem.value("alwaysAppend").toBool()) {
            // Always append this item to the end of our models...
            alwaysAppend = menuItem;
        }

        // Found leaf...
        if (!menuItem.value("includeInFilteredLists").toBool()) {
            continue;
        }

        if (!sectionTitle.isEmpty()) {
            menuItem.insert("section", sectionTitle);
            result << menuItem;
            continue;
        }

        const QString prefix = categoryTitle.isEmpty() ? muse::qtrc("global", "Unknown") : categoryTitle;
        menuItem.insert("title", prefix + " - " + title);

        result << menuItem;
    }
}

FilteredFlyoutModel::FilteredFlyoutModel(QObject* parent)
    : QObject(parent)
{
}

QVariant FilteredFlyoutModel::rawModel() const
{
    return m_rawModel;
}

QVariant FilteredFlyoutModel::filteredModel() const
{
    return m_filterText.isEmpty() ? m_rawModel : m_filteredModel;
}

auto FilteredFlyoutModel::entries() const -> QVariantList
{
    const QVariant source = filteredModel();
    const auto* model = qobject_cast<QAbstractItemModel*>(source.value<QObject*>());
    if (model == nullptr) {
        return source.toList();
    }
    QVariantList rows;
    const auto roles = model->roleNames();
    const int itemRole = roles.key("item", -1);
    for (int index = 0; index < model->rowCount(); ++index) {
        const QModelIndex row = model->index(index, 0);
        if (itemRole >= 0) {
            rows.append(model->data(row, itemRole));
            continue;
        }
        QVariantMap rowValues;
        for (auto role = roles.cbegin(); role != roles.cend(); ++role) {
            rowValues.insert(QString::fromUtf8(role.value()), model->data(row, role.key()));
        }
        rows.append(rowValues);
    }
    return rows;
}

auto FilteredFlyoutModel::entryMaps() const -> QList<QVariantMap>
{
    const QVariantList rows = entries();
    QList<QVariantMap> maps;
    maps.reserve(rows.size());
    for (int index = 0; index < rows.size(); ++index) {
        maps.append(entry(rows, index));
    }
    return maps;
}

auto FilteredFlyoutModel::rowAt(const QVariantList& rows, int index) -> QVariant
{
    if (index < 0 || index >= rows.size()) {
        qFatal() << "Flyout row index outside model:" << index << "of" << rows.size();
        std::abort();
    }
    return rows.at(index);
}

auto FilteredFlyoutModel::menuItem(const QVariantList& rows, int index) const -> MenuItem*
{
    return qobject_cast<MenuItem*>(rowAt(rows, index).value<QObject*>());
}

auto FilteredFlyoutModel::entry(const QVariantList& rows, int index) const -> QVariantMap
{
    const QVariant row = rowAt(rows, index);
    QVariantMap fieldValues;
    if (row.canConvert<QVariantMap>()) {
        fieldValues = row.toMap();
    } else {
        const auto* object = row.value<QObject*>();
        if (object == nullptr) {
            qFatal() << "Flyout row requires a map or QObject:" << row.metaType().name();
            std::abort();
        }
        const auto* metadata = object->metaObject();
        for (int property = 0; property < metadata->propertyCount(); ++property) {
            const QMetaProperty field = metadata->property(property);
            fieldValues.insert(QString::fromLatin1(field.name()), field.read(object));
        }
    }
    fieldValues.insert("subitemCount", QVariant::fromValue(fieldValues.value("subitems").toList().size()));
    return fieldValues;
}

void FilteredFlyoutModel::sourceModelChanged()
{
    observeModel();
    modelChanged();
}

void FilteredFlyoutModel::observeModel()
{
    for (const auto& connection : m_modelConnections) {
        QObject::disconnect(connection);
    }
    m_modelConnections.clear();
    const auto* model = qobject_cast<QAbstractItemModel*>(m_rawModel.value<QObject*>());
    if (model != nullptr) {
        m_modelConnections.push_back(connect(model, &QAbstractItemModel::dataChanged, this, &FilteredFlyoutModel::sourceModelChanged));
        m_modelConnections.push_back(connect(model, &QAbstractItemModel::modelReset, this, &FilteredFlyoutModel::sourceModelChanged));
        m_modelConnections.push_back(connect(model, &QAbstractItemModel::rowsInserted, this, &FilteredFlyoutModel::sourceModelChanged));
        m_modelConnections.push_back(connect(model, &QAbstractItemModel::rowsRemoved, this, &FilteredFlyoutModel::sourceModelChanged));
        m_modelConnections.push_back(connect(model, &QAbstractItemModel::layoutChanged, this, &FilteredFlyoutModel::sourceModelChanged));
    }
    std::set<const QObject*> observed;
    for (const QVariant& row : entries()) {
        const auto* object = row.value<QObject*>();
        if (object == nullptr || !observed.insert(object).second) {
            continue;
        }
        const auto* metadata = object->metaObject();
        std::set<int> observedSignals;
        for (int property = 0; property < metadata->propertyCount(); ++property) {
            const QMetaProperty field = metadata->property(property);
            if (!field.hasNotifySignal() || !observedSignals.insert(field.notifySignalIndex()).second) {
                continue;
            }
            const auto connection = QObject::connect(object, field.notifySignal(), this,
                                                     QMetaMethod::fromSignal(&FilteredFlyoutModel::modelChanged));
            if (!static_cast<bool>(connection)) {
                qFatal() << "Cannot observe flyout field:" << field.name();
                std::abort();
            }
            m_modelConnections.push_back(connection);
        }
    }
}

void FilteredFlyoutModel::setRawModel(const QVariant& model)
{
    if (m_rawModel == model) {
        return;
    }
    m_rawModel = model;

    QVariantList result;
    QVariant alwaysAppend;
    flattenTreeModel(m_rawModel, QString(), result, alwaysAppend);
    m_alwaysAppend = alwaysAppend;
    m_flattenedModel = result;
    if (!m_filterText.isEmpty()) {
        const QSignalBlocker quiet(this);
        updateFilteredModel();
    }
    observeModel();

    emit modelChanged();
}

void FilteredFlyoutModel::setFilterText(const QString& filterText)
{
    if (m_filterText == filterText) {
        return;
    }
    m_filterText = filterText;
    updateFilteredModel();
}

void FilteredFlyoutModel::updateFilteredModel()
{
    QVariantList newModel;
    newModel.reserve(m_flattenedModel.toList().size());

    QString currentPrefix;

    for (const QVariant& item : m_flattenedModel.toList()) {
        QVariantMap itemMap = item.toMap();
        const QString title = itemMap.value("title").toString();
        const QString section = itemMap.value("section").toString();

        if (!section.isEmpty()) {
            if (!title.contains(m_filterText, m_sectionFilterCaseSensitivity)
                && !section.contains(m_filterText, m_sectionFilterCaseSensitivity)) {
                continue;
            }

            if (section != currentPrefix) {
                QVariantMap header;
                header.insert("id", QString(section + "\\section"));
                header.insert("title", section);
                header.insert("enabled", false);
                header.insert("checkable", false);
                header.insert("isSectionHeader", true);
                newModel << header;
            }

            newModel << itemMap;
            currentPrefix = section;
            continue;
        }

        if (!title.contains(m_filterText, Qt::CaseInsensitive)) {
            continue;
        }
        const QString prefix = title.section("-", 0, 0);
        if (prefix != currentPrefix && !newModel.empty()) {
            newModel << QVariantMap(); // Separate by prefix...
        }
        newModel << itemMap;
        currentPrefix = prefix;
    }

    if (newModel.isEmpty()) {
        QVariantMap item;
        item.insert("checkable", true);
        item.insert("title", muse::qtrc("global", "No results found"));
        newModel << item;
    }

    if (!m_alwaysAppend.isNull()) {
        newModel << QVariantMap(); // Separator...
        newModel << m_alwaysAppend;
    }

    m_filteredModel = newModel;

    emit modelChanged();
}
