// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the properties below are the arguments of the same
// names of its ThemeData (theme_data.dart), colorScheme, textTheme, visualDensity and
// tapTargetSize are what its ThemeData makes of them, TapTargetSize is its
// MaterialTapTargetSize, and Platform is the framework's TargetPlatform.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "color/colorscheme.h"
#include "density/visualdensity.h"
#include "typography/texttheme.h"

#include <QtQuickControls2/QQuickAttachedPropertyPropagator>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QList>
#include <QtCore/QPointer>
#include <QtCore/QString>

namespace Material3 {

// The attached type Theme: what an app sets to choose how the controls look, and what the
// controls read. A value set on an item or a window holds for it and everything below it
// until an item below sets its own; resetting a property (assigning undefined in QML) makes
// it follow the parent again.
//
// A popup follows its parent item (Popup.parent), before and after it opens, and not the
// window Qt Quick Controls hangs it into once it is open: what it shows has the theme of
// the place it was declared from the first frame on, as in the source (decision 0017).
// With the parent the window's overlay (parent: Overlay.overlay) it follows the window;
// with the parent null, or one that lies inside the popup itself (or inside another popup
// whose parent leads back), the window of the place it is declared. A popup in a window
// of its own (Popup.Window, Popup.Native) follows its parent too. Popups and the overlay are recognized by the class names of Qt Quick Controls,
// without its private API; a test guards against a rename.
//
// To add a resolved value (the color scheme, the text theme, ...): a read-only property
// with its own change signal, computed in resolve() from m_inputs. resolve() runs whenever
// an input of this object that it reads changed (Inputs::resolvesAs()), by a setter, a reset
// or inheritance, and when the system's color scheme changed; nothing else has to be
// connected.
class Theme : public QQuickAttachedPropertyPropagator
{
    Q_OBJECT
    Q_PROPERTY(Brightness brightness READ brightness WRITE setBrightness RESET resetBrightness
               NOTIFY brightnessChanged FINAL)
    Q_PROPERTY(Platform platform READ platform WRITE setPlatform RESET resetPlatform
               NOTIFY platformChanged FINAL)
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily RESET resetFontFamily
               NOTIFY fontFamilyChanged FINAL)
    Q_PROPERTY(QColor colorSchemeSeed READ colorSchemeSeed WRITE setColorSchemeSeed
               RESET resetColorSchemeSeed NOTIFY colorSchemeSeedChanged FINAL)
    Q_PROPERTY(SelectionControls selectionControls READ selectionControls
               WRITE setSelectionControls RESET resetSelectionControls
               NOTIFY selectionControlsChanged FINAL)
    Q_PROPERTY(SelectionLook selectionLook READ selectionLook WRITE setSelectionLook
               RESET resetSelectionLook NOTIFY selectionLookChanged FINAL)
    Q_PROPERTY(bool selectionShare READ selectionShare WRITE setSelectionShare
               RESET resetSelectionShare NOTIFY selectionShareChanged FINAL)
    Q_PROPERTY(QObject *selectionMenu READ selectionMenu WRITE setSelectionMenu
               RESET resetSelectionMenu NOTIFY selectionMenuChanged FINAL)
    Q_PROPERTY(QObject *selectionLoupe READ selectionLoupe WRITE setSelectionLoupe
               RESET resetSelectionLoupe NOTIFY selectionLoupeChanged FINAL)
    Q_PROPERTY(bool dark READ isDark NOTIFY darkChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme NOTIFY colorSchemeChanged
               FINAL)
    Q_PROPERTY(QColor disabledColor READ disabledColor NOTIFY darkChanged FINAL)
    Q_PROPERTY(Material3::TextTheme textTheme READ textTheme NOTIFY textThemeChanged FINAL)
    Q_PROPERTY(Material3::VisualDensity visualDensity READ visualDensity
               NOTIFY visualDensityChanged FINAL)
    Q_PROPERTY(TapTargetSize tapTargetSize READ tapTargetSize NOTIFY tapTargetSizeChanged FINAL)
    Q_PROPERTY(qreal minInteractiveDimension READ minimumInteractiveDimension CONSTANT FINAL)
    QML_ELEMENT
    QML_ATTACHED(Material3::Theme)
    QML_UNCREATABLE("Theme is an attached type: write Theme.brightness on an item.")

public:
    // ThemeData's brightness (theme_data.dart:366) and the system setting of ThemeMode
    // (app.dart:57-67) in one property
    enum Brightness {
        System, // the system's color scheme, followed while the program runs
        Light,
        Dark,
    };
    Q_ENUM(Brightness)

    // The enumerators of TargetPlatform, in its order
    // (flutter: foundation/platform.dart)
    enum Platform {
        Android,
        Fuchsia,
        IOS,
        Linux,
        MacOS,
        Windows,
    };
    Q_ENUM(Platform)

    // The enumerators of MaterialTapTargetSize, in its order (theme_data.dart:186-197)
    enum TapTargetSize {
        Padded, // a control that is smaller takes taps in at least 48 by 48 logical pixels
        ShrinkWrap, // a control takes taps where it is drawn
    };
    Q_ENUM(TapTargetSize)

    // Whose handles, menu and magnifier a selection in the style's text controls has. Not from
    // the source's ThemeData: the source chooses them per text field (selectionControls of
    // TextField and SelectableText).
    enum SelectionControls {
        PlatformControls, // the platform's own, where it has them (Qt's plugin for iOS)
        StyleControls, // the style's: the handles, the toolbar, the pointer's menu and the
                       // magnifier, the source's family of the platform (decisions 0023, 0024)
    };
    Q_ENUM(SelectionControls)

    // Which family the style's parts of a selection (StyleControls) are drawn in. Not from the
    // source's ThemeData: the source chooses them by the platform, as PlatformLook does.
    enum SelectionLook {
        PlatformLook, // the source's family of the platform: cupertino_ui's on iOS and macOS
                      // (decision 0024), the Material ones elsewhere (decision 0023)
        MaterialLook, // the Material ones on every platform: the drop handles, the toolbar, the
                      // magnifier and the desktop menu; what a touch or a mouse does on the text
                      // still follows the platform
    };
    Q_ENUM(SelectionLook)

    // The smallest width and height of what takes taps when tapTargetSize is Padded:
    // kMinInteractiveDimension (constants.dart:27)
    static constexpr qreal minInteractiveDimension = 48.0;

    explicit Theme(QObject *parent = nullptr);

    static Theme *qmlAttachedProperties(QObject *object);

    Brightness brightness() const { return m_inputs.brightness; }
    void setBrightness(Brightness brightness);
    void resetBrightness();

    // Which platform's conventions the controls follow. Default: the platform the program
    // runs on (theme_data.dart:478).
    Platform platform() const { return m_inputs.platform; }
    void setPlatform(Platform platform);
    void resetPlatform();

    // Empty: the platform's own family (theme_data.dart:390)
    QString fontFamily() const { return m_inputs.fontFamily; }
    void setFontFamily(const QString &fontFamily);
    void resetFontFamily();

    // Not valid: the fixed baseline color schemes (theme_data.dart:367)
    QColor colorSchemeSeed() const { return m_inputs.colorSchemeSeed; }
    void setColorSchemeSeed(const QColor &colorSchemeSeed);
    void resetColorSchemeSeed();

    // Default: PlatformControls. The text controls tell the platform when they get the focus
    // (EditorHints).
    SelectionControls selectionControls() const { return m_inputs.selectionControls; }
    void setSelectionControls(SelectionControls selectionControls);
    void resetSelectionControls();

    // Default: PlatformLook. Only with StyleControls; a tool's menu and loupe
    // (selectionMenu, selectionLoupe) are not asked with MaterialLook.
    SelectionLook selectionLook() const { return m_inputs.selectionLook; }
    void setSelectionLook(SelectionLook selectionLook);
    void resetSelectionLook();

    // Whether the toolbar of a selection with StyleControls offers Share where the source does
    // (Android and iOS). Default: false. Qt has no way to share a text: the text controls ask
    // the app with their signal shareRequested(text). Not from the source's ThemeData, whose
    // toolbar always offers it there.
    bool selectionShare() const { return m_inputs.selectionShare; }
    void setSelectionShare(bool selectionShare);
    void resetSelectionShare();

    // A tool from outside that shows the menu of a selection with StyleControls on iOS
    // instead of the style's toolbar, as the source shows the system's edit menu there
    // (decision 0024). Default: null, the style's toolbar. The text controls call it, by name:
    //   bool supported                       read before every opening; false: the toolbar
    //   bool show(item, rect, actions, text) the selection's rectangle in item's coordinates,
    //                                        the actions ("cut", "copy", "paste",
    //                                        "selectAll", "lookUp", "share") in their order
    //                                        and the selected text, which Look Up looks up;
    //                                        false: nothing shown, the toolbar
    //   void hide()                          takes it away; it says closed() then, or not
    //   signal triggered(action, text)       the choice; for "paste" a text, if not empty,
    //                                        is pasted instead of the clipboard's
    //   signal closed()                      gone, with a choice or without
    // A menu that is shown again while it is open is replaced. Not for a text that cannot be
    // edited: the toolbar is shown there, as in the source.
    QObject *selectionMenu() const { return m_inputs.selectionMenu; }
    void setSelectionMenu(QObject *selectionMenu);
    void resetSelectionMenu();

    // A tool from outside that shows a loupe of its own for a selection with StyleControls
    // on iOS instead of the style's magnifier (decision 0024). Default: null, the style's
    // magnifier. The text controls call it, by name, as the toolkit's TextLoupe takes it, with
    // places in the editor's own coordinates:
    //   bool supported                     read when a magnifier would show; false: the
    //                                      style's
    //   bool begin(item, point, caretRect, tracksCaret)
    //                                      it shows for the editor, the finger at point and
    //                                      the snapped caret, never empty; false: declined,
    //                                      the style's
    //   void move(point, caretRect, tracksCaret)
    //                                      every move of the finger after begin(); tracksCaret
    //                                      always: it stays on the caret's line
    //   void end()                         it goes
    QObject *selectionLoupe() const { return m_inputs.selectionLoupe; }
    void setSelectionLoupe(QObject *selectionLoupe);
    void resetSelectionLoupe();

    // The brightness in effect: System resolved against the system's color scheme
    bool isDark() const { return m_dark; }

    // The colors in effect. Without a seed color the baseline scheme of the brightness in
    // effect (theme_data.dart:538), with one the scheme computed from it
    // (theme_data.dart:531-537).
    ColorScheme colorScheme() const { return m_colorScheme; }

    // Texts and icons of what cannot be used: Colors.white38 and Colors.black38
    // (theme_data.dart:594, colors.dart:359, 465). Not a role of the color scheme.
    QColor disabledColor() const
    {
        return m_dark ? QColor(255, 255, 255, 0x62) : QColor(0, 0, 0, 0x61);
    }

    // The text styles in effect: those of the platform, in the font family if one is set,
    // with the color scheme's color for text (theme_data.dart:599-606, typography.h)
    TextTheme textTheme() const { return m_textTheme; }

    // How compact the controls are: what the platform gets (theme_data.dart:491)
    VisualDensity visualDensity() const { return m_visualDensity; }

    // Whether a small control takes taps beyond what it draws: what the platform gets
    // (theme_data.dart:479-488)
    TapTargetSize tapTargetSize() const { return m_tapTargetSize; }

    // VisualDensity.defaultDensityForPlatform (theme_data.dart:3374-3379): standard on the
    // platforms used by touch, compact on those used with a pointer
    static VisualDensity defaultDensityForPlatform(Platform platform);
    // The default of ThemeData.materialTapTargetSize (theme_data.dart:479-488): Padded on
    // the platforms used by touch, ShrinkWrap on those used with a pointer
    static TapTargetSize defaultTapTargetSize(Platform platform);

signals:
    void brightnessChanged();
    void platformChanged();
    void fontFamilyChanged();
    void colorSchemeSeedChanged();
    void selectionControlsChanged();
    void selectionLookChanged();
    void selectionShareChanged();
    void selectionMenuChanged();
    void selectionLoupeChanged();
    void darkChanged();
    void colorSchemeChanged();
    void textThemeChanged();
    void visualDensityChanged();
    void tapTargetSizeChanged();

protected:
    void attachedParentChange(QQuickAttachedPropertyPropagator *newParent,
                              QQuickAttachedPropertyPropagator *oldParent) override;

private slots:
    // The popup this object is attached to has another parent item
    void popupParentChange();

private:
    // What can be set, and is inherited
    struct Inputs
    {
        Brightness brightness = System;
        Platform platform;
        QString fontFamily;
        QColor colorSchemeSeed;
        // no input of resolve()
        SelectionControls selectionControls = PlatformControls;
        SelectionLook selectionLook = PlatformLook;
        bool selectionShare = false;
        // null again when the tool is destroyed, without a signal
        QPointer<QObject> selectionMenu;
        QPointer<QObject> selectionLoupe;

        Inputs();
        bool operator==(const Inputs &other) const;
        // whether resolve() computes the same from both
        bool resolvesAs(const Inputs &other) const;
    };
    enum Input {
        BrightnessInput = 0x1,
        PlatformInput = 0x2,
        FontFamilyInput = 0x4,
        ColorSchemeSeedInput = 0x8,
        SelectionControlsInput = 0x10,
        SelectionShareInput = 0x20,
        SelectionMenuInput = 0x40,
        SelectionLoupeInput = 0x80,
        SelectionLookInput = 0x100,
    };

    // the property is named like the constant, which a member function cannot be
    qreal minimumInteractiveDimension() const { return minInteractiveDimension; }
    Inputs inheritedInputs(const Theme *parent) const;
    // Where this object takes the values not set on it from: the Theme of the parent item
    // of the popup it is attached to, otherwise the attached parent Qt found
    Theme *inheritanceSource() const;
    void inheritFromSource();
    bool leadsBackToPopup(const QObject *item) const;
    Theme *popupSource() const;
    void setSource(Theme *source);
    void sourceItemDestroyed();
    static void ensurePopupTheme(QObject *object);
    void setExplicit(Input input, const Inputs &inputs);
    void resetInput(Input input);
    void setInputs(const Inputs &inputs);
    void resolve();

    Inputs m_inputs;
    int m_explicit = 0; // the Input flags of the values set on this object
    // Set when this object is attached to a popup (QQuickPopup)
    QPointer<QObject> m_popup;
    // The Theme of the popup's parent item, or of the window of the overlay, which this
    // object follows instead of its attached parent; null: the attached parent
    QPointer<Theme> m_source;
    QList<QMetaObject::Connection> m_sourceConnections;
    bool m_dark = false;
    ColorScheme m_colorScheme;
    TextTheme m_textTheme;
    VisualDensity m_visualDensity;
    TapTargetSize m_tapTargetSize = Padded;
};

} // namespace Material3
