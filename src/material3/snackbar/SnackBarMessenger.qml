// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the snack bars of its ScaffoldMessenger
// (scaffold.dart:357-533, 675-690) and its SnackBarClosedReason (snack_bar.dart:53-72).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// Shows the messages of a page one after the other in one SnackBar: what the source's
// ScaffoldMessenger does with snack bars, an extra type of this style (docs/decisions/0015). It is
// an object without a place of its own, declared at the root of a page or a window:
//
//     Page {
//         SnackBarMessenger {
//             id: messenger
//
//             onActionPressed: handle => page.undo(handle)
//         }
//
//         TextButton {
//             text: qsTr("Remove")
//             onClicked: messenger.showSnackBar({ content: qsTr("Removed"), actionLabel: qsTr("Undo") })
//         }
//     }
//
// showSnackBar() takes the properties of a SnackBar by name, a grouped one as "margin.bottom", and
// returns a handle, a number from 1 on that no other message of this messenger has (the source
// returns a controller, scaffold.dart:357). A message that comes while another one is shown waits
// until that one has left. Every message begins with the defaults of SnackBar: what one sets is put
// back before the next. What an app sets or binds on snackBar itself stays for every message that
// does not name the property. A name that SnackBar does not have warns.
//
// The one that is shown leaves by itself after its duration, as a SnackBar does, or by one of:
// - hideCurrentSnackBar(): it leaves with its motion (scaffold.dart:493). Called before
//   showSnackBar() the old message makes room for the new one, which enters when it has gone. A
//   second call while it leaves does nothing, so the next one is not cut short.
// - removeCurrentSnackBar(): it is gone at once and the next one enters (scaffold.dart:474).
// - clearSnackBars(): those that wait are dropped and the current one is hidden (scaffold.dart:521).
// - closeSnackBar(handle): this one only, hidden if it is shown and dropped if it waits; nothing
//   for one that is gone. The source's controller has it as close() for the one that is shown.
//
// closed(handle, reason) comes once for each message: when the bar is gone after its motion, at
// once for one that is removed or dropped. The first reason there was is the one told
// (the source's completer). When the signal comes, the next message has begun to enter already.
//
// actionPressed(handle) is the source's SnackBarAction.onPressed. A function onActionPressed among
// the properties of a message is called after it, with the handle.
//
// snackBar is the one bar, null before the first message: an app reads its parts, or binds its
// paused to the hover over it. A close icon is named by the app (SnackBar says how).
//
// parent is the item the bar lies in, at whose lower edge it shows: by default the one the
// messenger is declared in.
//
// Assistive technology hears every message when it begins to show, also when it is the same as the
// one before.
//
// Known deviations from the source: the messages that clearSnackBars() drops are told with the
// reason Remove, where the source never completes them, so that an app can let go of what it keeps
// for a handle. One messenger has one bar in one item; the source's shows its bar in every Scaffold
// below it that is the outermost one. Not ported: the reasons dismiss and swipe, which SnackBar has
// not, snackBarAnimationStyle, the bar that skips its motion under accessibleNavigation, the clock
// that waits while another route lies above the page (scaffold.dart:672-674), and the material
// banners.
ItemParent {
    id: root

    // SnackBarClosedReason (snack_bar.dart:53-72)
    enum ClosedReason {
        // The action was pressed
        Action,
        // The close icon was pressed
        Close,
        // hideCurrentSnackBar(), closeSnackBar() or SnackBar.close()
        Hide,
        // removeCurrentSnackBar(), or the message never showed
        Remove,
        // The time was up
        Timeout
    }

    readonly property SnackBar snackBar: inner.bar

    signal actionPressed(handle: int)
    signal closed(handle: int, reason: int)

    function showSnackBar(properties: var): int {
        const handle = ++inner.lastHandle;
        inner.waiting.push({
            "handle": handle,
            "properties": Object.assign({}, properties)
        });
        if (inner.current === 0)
            inner.next();
        return handle;
    }

    function hideCurrentSnackBar(): void {
        inner.leave(SnackBarMessenger.Hide);
    }

    function removeCurrentSnackBar(): void {
        inner.remove();
    }

    function clearSnackBars(): void {
        const dropped = inner.waiting;
        inner.waiting = [];
        inner.leave(SnackBarMessenger.Hide);
        for (const message of dropped)
            root.closed(message.handle, SnackBarMessenger.Remove);
    }

    function closeSnackBar(handle: int): void {
        if (handle === inner.current) {
            inner.leave(SnackBarMessenger.Hide);
            return;
        }
        const at = inner.waiting.findIndex(message => message.handle === handle);
        if (at < 0)
            return;
        inner.waiting.splice(at, 1);
        root.closed(handle, SnackBarMessenger.Remove);
    }

    QtObject {
        id: inner

        property SnackBar bar: null
        property int lastHandle: 0
        // The handle of the message in the bar, 0 without one
        property int current: 0
        // Why the current one leaves, the first reason; -1 while it stays
        property int reason: -1
        property var waiting: []
        // The Bindings that hold the properties of the current message, and its function
        property var held: []
        property var action: null

        // The next message enters (scaffold.dart:453-461)
        function next(): void {
            const message = inner.waiting.shift();
            if (!message)
                return;
            if (!inner.bar)
                inner.bar = barComponent.createObject(root) as SnackBar;
            inner.current = message.handle;
            inner.reason = -1;
            inner.fill(message.properties);
            inner.bar.open();
        }

        function fill(properties: var): void {
            for (const name in properties) {
                if (name === "onActionPressed") {
                    inner.action = properties[name];
                    continue;
                }
                if (!(name.split(".")[0] in inner.bar)) {
                    console.warn("SnackBarMessenger: SnackBar has no property \"" + name + "\"");
                    continue;
                }
                inner.held.push(holderComponent.createObject(inner.bar, {
                    "property": name,
                    "value": properties[name]
                }));
            }
        }

        // The defaults again: a Binding that goes puts back what was there, also a binding
        function empty(): void {
            const held = inner.held;
            inner.held = [];
            inner.action = null;
            for (const holder of held) {
                holder.when = false;
                holder.destroy();
            }
        }

        function leave(why: int): void {
            if (inner.current === 0 || inner.reason >= 0)
                return;
            inner.reason = why;
            const handle = inner.current;
            inner.bar.close();
            // without a window there is nothing to see and Qt tells nothing
            if (inner.current === handle && !inner.bar.visible)
                inner.gone();
        }

        // Without its motion: Qt closes a popup at once that has no exit. One that leaves already
        // is opened for that moment, since a popup on its way out does not listen to close(); it is
        // empty then, so nothing is announced.
        function remove(): void {
            if (inner.current === 0)
                return;
            const bar = inner.bar;
            if (inner.reason >= 0) {
                inner.empty();
                bar.open();
            } else {
                inner.reason = SnackBarMessenger.Remove;
            }
            const handle = inner.current;
            const exit = bar.exit;
            bar.exit = null;
            bar.close();
            bar.exit = exit;
            if (inner.current === handle && !bar.visible)
                inner.gone();
        }

        // The bar has gone
        function gone(): void {
            const handle = inner.current;
            const reason = inner.reason;
            if (handle === 0)
                return;
            inner.current = 0;
            inner.reason = -1;
            inner.empty();
            inner.next();
            root.closed(handle, reason);
        }
    }

    Component {
        id: barComponent

        SnackBar {
            id: bar

            parent: root.parent
            onActionPressed: {
                const handle = inner.current;
                const action = inner.action;
                if (inner.reason < 0)
                    inner.reason = SnackBarMessenger.Action;
                root.actionPressed(handle);
                if (action)
                    action(handle);
            }
            onAboutToHide: {
                if (inner.current === 0 || inner.reason >= 0)
                    return;
                inner.reason = bar.hiddenBy === SnackBar.CloseIcon ? SnackBarMessenger.Close : bar.hiddenBy === SnackBar.Time ? SnackBarMessenger.Timeout : SnackBarMessenger.Hide;
            }
            onClosed: inner.gone()
        }
    }

    Component {
        id: holderComponent

        Binding {
            target: inner.bar
        }
    }
}
