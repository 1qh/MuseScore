/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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

#include <QRectF>
#include <QMetaObject>
#include "async/asyncable.h"
#include "notation/inotation.h"
#include <QList>
#include <QObject>
#include <QMouseEvent>
#include <QPainter>
#include <QQuickPaintedItem>
#include <qqmlintegration.h>
#include <optional>

#include "draw/types/geometry.h"
#include "modularity/ioc.h"
#include "notation/inotationconfiguration.h"
#include "context/iglobalcontext.h"
#include "ui/iuiconfiguration.h"
#include "engraving/iengravingconfiguration.h"
#include "abstractnotationpaintview.h"

class QScreen;

class QQuickWindow;

class QPainter;
namespace mu::engraving {
class IEngravingConfiguration;
}
namespace mu::notation {
class INotationConfiguration;
}
namespace muse::ui {
class IUiConfiguration;
}

namespace mu::notation {
class NotationNavigatorCursorView : public QQuickPaintedItem, public muse::Contextable
{
    Q_OBJECT

    muse::GlobalInject<INotationConfiguration> configuration;

public:
    NotationNavigatorCursorView(QQuickItem* parent = nullptr);

    void setRect(const muse::RectF& cursorRect);

private:
    virtual void paint(QPainter* painter) override;

    muse::RectF m_cursorRect;
};

class NotationNavigator : public AbstractNotationPaintView
{
    Q_OBJECT

    Q_PROPERTY(int orientation READ orientation NOTIFY orientationChanged)
    Q_PROPERTY(bool fitFullContent READ fitFullContent WRITE setFitFullContent FINAL)

    QML_ELEMENT;

    muse::GlobalInject<INotationConfiguration> configuration;
    muse::GlobalInject<muse::ui::IUiConfiguration> uiConfiguration;
    muse::GlobalInject<engraving::IEngravingConfiguration> engravingConfiguration;
    muse::ContextInject<context::IGlobalContext> globalContext = { this };

public:
    NotationNavigator(QQuickItem* parent = nullptr);

    Q_INVOKABLE void load();
    Q_INVOKABLE void setCursorRect(const QRectF& rect);

    auto fitFullContent() const -> bool;
    void setFitFullContent(bool enabled);

    int orientation() const;

signals:
    void moveNotationRequested(qreal dx, qreal dy);
    void orientationChanged();

protected:
    void onUnloadNotation(INotationPtr notation) override;
    void updatePolish() override;

private:
    void onLoadNotation(INotationPtr notation) override;

    void initOrientation();
    void initVisible();
    void observeWindow(QQuickWindow* viewWindow);
    void observeScreen(QScreen* screen);

    ViewMode notationViewMode() const;

    void rescaleIfVisible();

    void paint(QPainter* painter) override;
    void onViewSizeChanged() override;

    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

    void paintPageNumbers(QPainter* painter);

    bool moveCanvasToRect(const muse::RectF& viewRect);

    bool isVerticalOrientation() const;

    const PageList& pages() const;

    std::optional<muse::async::Asyncable> m_contentReceiver;
    void observeNotationContent(const INotationPtr& notation);
    QList<QMetaObject::Connection> m_windowConnections;
    QMetaObject::Connection m_screenConnection;
    muse::RectF m_cursorRect;
    QRectF m_viewportRect;
    NotationNavigatorCursorView* m_cursorRectView = nullptr;
    muse::PointF m_startMove;
};
}
