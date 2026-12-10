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

#include <QObject>
#include <qqmlintegration.h>
#include <QPointF>

#include "abstractnotationpaintview.h"

namespace mu::notation {
class NotationPaintView : public AbstractNotationPaintView
{
    Q_OBJECT
    Q_PROPERTY(QPointF canvasMoveRequest READ canvasMoveRequest WRITE setCanvasMoveRequest FINAL)
    Q_PROPERTY(QRectF liteViewport READ viewport_property NOTIFY viewportChanged FINAL)
    QML_ELEMENT

public:
    [[nodiscard]] auto canvasMoveRequest() const -> QPointF
    {
        return m_canvasMoveRequest;
    }

    void setCanvasMoveRequest(const QPointF& movement)
    {
        m_canvasMoveRequest = movement;
        moveCanvas(movement.x(), movement.y());
    }

    explicit NotationPaintView(QQuickItem* parent = nullptr);

private:
    void onLoadNotation(INotationPtr notation) override;
    void onUnloadNotation(INotationPtr notation) override;

    void initZoomAndPosition() override;

    void onMatrixChanged(const muse::draw::Transform& oldMatrix, const muse::draw::Transform& newMatrix,
                         bool overrideZoomType = true) override;

    QPointF m_canvasMoveRequest;
    bool m_isLocalMatrixUpdate = false;
};
}
