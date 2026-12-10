/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited and others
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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <QMessageLogContext>
#include <QObject>
#include <QDebug>
#include <QQmlEngine>
#include "foreign.h"
#include <cstdlib>

#include "internal/uiengine.h"

namespace muse::ui {
auto UiEngineForeign::create(QQmlEngine* engine, [[maybe_unused]] QJSEngine* scriptEngine) -> UiEngine*
{
    auto* const instance = qobject_cast<UiEngine*>(engine->parent());
    if (instance == nullptr) {
        qFatal() << "Muse.Ui requires an application UI engine";
        std::abort();
    }
    QQmlEngine::setObjectOwnership(instance, QQmlEngine::CppOwnership);
    return instance;
}
}
