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

#include "macosappmenumodelhook.h"

#include <Cocoa/Cocoa.h>
#include <objc/runtime.h>

#include <QTimer>
#include <QObject>
#include <functional>
#include <utility>
#include <vector>

static NSNotificationName const MuseMainMenuDidChangeNotification = @"MuseMainMenuDidChangeNotification";

using namespace mu::appshell;

struct MacOSAppMenuModelHook::NativeMenuObserver {
    NativeMenuObserver() = default;
    NativeMenuObserver(const NativeMenuObserver&) = delete;
    NativeMenuObserver(NativeMenuObserver&&) = delete;
    auto operator=(const NativeMenuObserver&) -> NativeMenuObserver& = delete;
    auto operator=(NativeMenuObserver&&) -> NativeMenuObserver& = delete;
    ~NativeMenuObserver()
    {
        for (const id observer : registration.second) {
            [[NSNotificationCenter defaultCenter] removeObserver:observer];
        }
    }

private:
    friend class MacOSAppMenuModelHook;
    std::pair<bool, std::vector<id>> registration;
    QTimer timer;
};

MacOSAppMenuModelHook::MacOSAppMenuModelHook(const muse::modularity::ContextPtr& iocCtx)
    : m_context(iocCtx), m_nativeMenuObserver(std::make_unique<NativeMenuObserver>())
{
    m_nativeMenuObserver->timer.setSingleShot(true);
    QObject::connect(&m_nativeMenuObserver->timer, &QTimer::timeout, &m_nativeMenuObserver->timer,
                     std::function<void()>([this](auto && ...)->void { updateNativeMenu();
                                           }));
}

MacOSAppMenuModelHook::~MacOSAppMenuModelHook() = default;

void MacOSAppMenuModelHook::updateApplicationMenuTitle()
{
    NSMenu* const mainMenu = [NSApp mainMenu];
    if (mainMenu == nil || [mainMenu numberOfItems] == 0) {
        return;
    }

    NSString* title = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleDisplayName"];
    if ([title length] == 0) {
        title = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleName"];
    }
    if ([title length] == 0) {
        title = [[NSProcessInfo processInfo] processName];
    }
    if (const auto project = globalContext()->currentProject()) {
        const QString name = project->isNewlyCreated() || project->path().empty()
                             ? project->displayName() : muse::io::filename(project->path(), false).toQString();
        title = name.toNSString();
    }

    NSMenuItem* const appItem = [mainMenu itemAtIndex:0];
    //! NOTE A new main menu or a replaced application item is drawn by AppKit with the app's own name even where the
    //! item's title already equals the target, so a title is set again through an empty one whenever either changes
    static const NSMenu* titledMenu = nil; // compared by identity only, never dereferenced
    static const NSMenuItem* titledItem = nil;
    if (titledMenu != mainMenu || titledItem != appItem) {
        [appItem setTitle:@""];
        titledMenu = mainMenu;
        titledItem = appItem;
    }
    if (![[appItem title] isEqualToString:title]) {
        [appItem setTitle:title];
    }
    NSMenu* const appMenu = [appItem submenu];
    if (appMenu != nil && ![[appMenu title] isEqualToString:title]) {
        [appMenu setTitle:title];
    }
}

void MacOSAppMenuModelHook::onCurrentProjectChanged()
{
    m_projectSubscriptions.async_disconnectAll();
    if (const auto project = globalContext()->currentProject()) {
        project->pathChanged().onNotify(&m_projectSubscriptions, [this](auto && ...)->void {
            updateNativeMenu();
        });
        project->displayNameChanged().onNotify(&m_projectSubscriptions, [this](auto && ...)->void {
            updateNativeMenu();
        });
    }
    updateNativeMenu();
}

namespace {
void ensureWindowsMenu()
{
    NSMenu* const mainMenu = [NSApp mainMenu];
    if (mainMenu == nil || [mainMenu numberOfItems] == 0
        || ([NSApp windowsMenu] != nil && [mainMenu indexOfItemWithSubmenu:[NSApp windowsMenu]] >= 0)) {
        return;
    }

    NSString* const title = NSLocalizedString(@"Window", nil);
    NSMenuItem* const windowItem = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    NSMenu* const windowMenu = [[NSMenu alloc] initWithTitle:title];
    [windowItem setSubmenu:windowMenu];

    NSInteger helpIndex = [NSApp helpMenu] != nil ? [mainMenu indexOfItemWithSubmenu:[NSApp helpMenu]] : -1;
    if (helpIndex < 0) {
        helpIndex = [mainMenu numberOfItems];
    }
    [mainMenu insertItem:windowItem atIndex:helpIndex];
    [NSApp setWindowsMenu:windowMenu];
    [windowMenu release];
    [windowItem release];
}
}

void MacOSAppMenuModelHook::scheduleNativeMenuUpdate()
{
    if (m_nativeMenuObserver->timer.isActive()) {
        return;
    }
    m_nativeMenuObserver->timer.start(0);
}

void MacOSAppMenuModelHook::updateNativeMenu()
{
    ensureWindowsMenu();
    updateApplicationMenuTitle();
}

void MacOSAppMenuModelHook::onAppMenuInited()
{
    if (m_nativeMenuObserver->registration.first) {
        return;
    }
    m_nativeMenuObserver->registration.first = true;

    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:@"NSDisabledDictationMenuItem"];
    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:@"NSDisabledCharacterPaletteMenuItem"];

    static dispatch_once_t once;
    dispatch_once(&once, ^{
        Method original = class_getInstanceMethod([NSApplication class], @selector(setMainMenu:));
        if (original != nullptr) {
            using SetMainMenu = void (*)(NSApplication*, SEL, NSMenu*);
            static const auto setter = __builtin_bit_cast(SetMainMenu, method_getImplementation(original));
            const IMP replacement = imp_implementationWithBlock(^(NSApplication* app, NSMenu* menu) {
                setter(app, @selector(setMainMenu:), menu);
                [[NSNotificationCenter defaultCenter] postNotificationName:MuseMainMenuDidChangeNotification object:app];
            });
            method_setImplementation(original, replacement);
        }
    });

    for (NSNotificationName const name : { NSMenuDidChangeItemNotification, NSMenuDidAddItemNotification,
                                           NSMenuDidRemoveItemNotification, MuseMainMenuDidChangeNotification, }) {
        const id observer = [[NSNotificationCenter defaultCenter] addObserverForName:name object:nil
                             queue:[NSOperationQueue mainQueue]
                             usingBlock:^(NSNotification*) {
                                 scheduleNativeMenuUpdate();
                             }];
        m_nativeMenuObserver->registration.second.push_back(observer);
    }

    //! NOTE AppKit redraws the application menu with the app's own name when the app becomes active, without changing
    //! the menu item's title, so a title that is already equal is set again through an empty one to make AppKit redraw it
    const id activeObserver = [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidBecomeActiveNotification
                               object:nil
                               queue:[NSOperationQueue mainQueue]
                               usingBlock:^(NSNotification*) {
                                   NSMenuItem* const appItem = [[NSApp mainMenu] numberOfItems]
                                                               > 0 ? [[NSApp mainMenu] itemAtIndex:0] : nil;
                                   if (appItem != nil) {
                                       NSString* const title = [[appItem title] copy];
                                       [appItem setTitle:@""];
                                       [appItem setTitle:title];
                                       [title release];
                                   }
                                   updateNativeMenu();
                               }];
    m_nativeMenuObserver->registration.second.push_back(activeObserver);

    globalContext()->currentProjectChanged().onNotify(&m_applicationSubscriptions, [this](auto && ...)->void {
        onCurrentProjectChanged();
    });
    onCurrentProjectChanged();

    scheduleNativeMenuUpdate();
}
