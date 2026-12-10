/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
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

#pragma once

#include <QMetaObject>
#include <QSizeF>
#include <QObject>
#include <QPointer>
#include <qqmlintegration.h>

#include "internal/dockbase.h"

#include "uicomponents/qml/Muse/UiComponents/abstractmenumodel.h"

class QQuickItem;
class QQmlComponent;

namespace muse::uicomponents {
class AbstractMenuModel;
}

namespace muse::dock {
class DockPanelView : public DockBase
{
    Q_OBJECT

    Q_PROPERTY(QString groupName READ groupName WRITE setGroupName NOTIFY groupNameChanged)
    Q_PROPERTY(
        muse::uicomponents::AbstractMenuModel
        * contextMenuModel READ contextMenuModel WRITE setContextMenuModel NOTIFY contextMenuModelChanged)
    Q_PROPERTY(QQmlComponent * titleBar READ titleBar WRITE setTitleBar NOTIFY titleBarChanged)
    Q_PROPERTY(QQmlComponent * toolbarComponent READ toolbarComponent WRITE setToolbarComponent NOTIFY toolbarComponentChanged)
    Q_PROPERTY(QQuickItem * sizingContent READ sizingContent WRITE setSizingContent NOTIFY sizingContentChanged FINAL)
    Q_PROPERTY(QSizeF naturalContentSize READ naturalContentSize NOTIFY naturalContentSizeChanged FINAL)

    QML_ELEMENT

public:
    explicit DockPanelView(QQuickItem* parent = nullptr);
    ~DockPanelView() override;

    QString groupName() const;
    uicomponents::AbstractMenuModel* contextMenuModel() const;
    QQmlComponent* titleBar() const;
    QQmlComponent* toolbarComponent() const;
    auto sizingContent() const -> QQuickItem*;
    auto naturalContentSize() const -> QSizeF;

    bool isTabAllowed(const DockPanelView* tab) const;
    void addPanelAsTab(DockPanelView* tab);
    void setCurrentTabIndex(int index);

public slots:
    void setGroupName(const QString& name);
    void setContextMenuModel(uicomponents::AbstractMenuModel* model);
    void setTitleBar(QQmlComponent* titleBar);
    void setToolbarComponent(QQmlComponent* component);
    void setSizingContent(QQuickItem* content);

signals:
    void groupNameChanged();
    void contextMenuModelChanged();
    void titleBarChanged();
    void toolbarComponentChanged();
    void sizingContentChanged();
    void naturalContentSizeChanged();

    void panelShown();

private:
    void notifySizingContentChanged();
    void componentComplete() override;

    QString m_groupName;

    class DockPanelMenuModel;
    DockPanelMenuModel* m_menuModel = nullptr;
    QQmlComponent* m_titleBar = nullptr;
    QQmlComponent* m_toolbarComponent = nullptr;
    QPointer<QQuickItem> m_sizingContent;
    QMetaObject::Connection m_widthConnection;
    QMetaObject::Connection m_heightConnection;
    QMetaObject::Connection m_destroyConnection;
};
}
