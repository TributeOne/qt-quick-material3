// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the properties below are the arguments of the same
// names of its ThemeData (theme_data.dart), colorScheme, textTheme, visualDensity and
// tapTargetSize are what its ThemeData makes of them, TapTargetSize is its
// MaterialTapTargetSize, StyleVariant its enumeration of that name, Platform is the
// framework's TargetPlatform, and textScale is the factor of a linear TextScaler
// (flutter 3.47.9: painting/text_scaler.dart).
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

#include <optional>

namespace Material3 {

// The attached type Theme: what an app sets to choose how the controls look, and what the
// controls read. A value set on an item or a window holds for it and everything below it
// until an item below sets its own; resetting a property (assigning undefined in QML) makes
// it follow the parent again. An item that leaves its window keeps its values, without a
// change signal, until it is placed again (a view's row before it is deleted).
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
    Q_PROPERTY(DynamicSchemeVariant colorSchemeVariant READ colorSchemeVariant
               WRITE setColorSchemeVariant RESET resetColorSchemeVariant
               NOTIFY colorSchemeVariantChanged FINAL)
    Q_PROPERTY(QVariantMap colorSchemeOverrides READ colorSchemeOverrides
               WRITE setColorSchemeOverrides RESET resetColorSchemeOverrides
               NOTIFY colorSchemeOverridesChanged FINAL)
    Q_PROPERTY(qreal textScale READ textScale WRITE setTextScale RESET resetTextScale
               NOTIFY textScaleChanged FINAL)
    Q_PROPERTY(bool nativeTracking READ nativeTracking WRITE setNativeTracking
               RESET resetNativeTracking NOTIFY nativeTrackingChanged FINAL)
    Q_PROPERTY(bool nativeLineHeight READ nativeLineHeight WRITE setNativeLineHeight
               RESET resetNativeLineHeight NOTIFY nativeLineHeightChanged FINAL)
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
    Q_PROPERTY(StyleVariant styleVariant READ styleVariant WRITE setStyleVariant
               RESET resetStyleVariant NOTIFY styleVariantChanged FINAL)
    Q_PROPERTY(MotionScheme motionScheme READ motionScheme WRITE setMotionScheme
               RESET resetMotionScheme NOTIFY motionSchemeChanged FINAL)
    Q_PROPERTY(IconSet iconSet READ iconSet WRITE setIconSet RESET resetIconSet
               NOTIFY iconSetChanged FINAL)
    Q_PROPERTY(bool tooltips READ tooltips WRITE setTooltips RESET resetTooltips
               NOTIFY tooltipsChanged FINAL)
    Q_PROPERTY(bool dark READ isDark NOTIFY darkChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme NOTIFY colorSchemeChanged
               FINAL)
    Q_PROPERTY(QColor disabledColor READ disabledColor NOTIFY darkChanged FINAL)
    Q_PROPERTY(Material3::TextTheme textTheme READ textTheme NOTIFY textThemeChanged FINAL)
    Q_PROPERTY(Material3::VisualDensity visualDensity READ visualDensity
               WRITE setVisualDensity RESET resetVisualDensity NOTIFY visualDensityChanged
               FINAL)
    Q_PROPERTY(TapTargetSize tapTargetSize READ tapTargetSize WRITE setTapTargetSize
               RESET resetTapTargetSize NOTIFY tapTargetSizeChanged FINAL)
    Q_PROPERTY(qreal minInteractiveDimension READ minimumInteractiveDimension CONSTANT FINAL)
    QML_ELEMENT
    QML_ATTACHED(Material3::Theme)
    QML_UNCREATABLE("Theme is an attached type: write Theme.brightness on an item.")

public:
    // ThemeData's brightness (theme_data.dart:367) and the system setting of ThemeMode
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

    // The enumerators of DynamicSchemeVariant, in its order (color_scheme.dart:30-63): how a
    // color scheme is computed from a seed color. ColorScheme::Variant has the same, which is no
    // enumeration of QML's; theme.cpp holds the two together. Expressive is a palette and has
    // nothing to do with Material3Expressive below.
    enum DynamicSchemeVariant {
        TonalSpot, // the default: calm, the seed's hue at a low chroma
        Fidelity, // the containers match the seed, also when it is very bright or dark
        Monochrome, // black, white and greys
        Neutral, // next to grey
        Vibrant, // the hue at the highest chroma
        Expressive, // other hues than the seed's
        Content, // next to Fidelity, with a tertiary color beside the seed's
        Rainbow, // colorful accents on grey surfaces
        FruitSalad, // accents of another hue, the seed's for the tertiary color
    };
    Q_ENUM(DynamicSchemeVariant)

    // The enumerators of MaterialTapTargetSize, in its order (theme_data.dart:187-198)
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

    // The enumerators of StyleVariant, in its order (theme_data.dart:201-215): which level of
    // Material 3 the components have (decision 0032). The source has the variant per kind of
    // component: a property of each component theme (icon_button_theme.dart:77,
    // elevated_button_theme.dart:78, filled_button_theme.dart:78, outlined_button_theme.dart:78,
    // text_button_theme.dart:78, floating_action_button_theme.dart:180), found from a
    // component upwards through the themes of its kind (style_variant_lookup.dart:27-49). Here
    // it is one input of Theme for every kind: Theme is inherited through the item tree and
    // can be set on any item, so a variant set on an item holds for what lies below it, as a
    // component theme around a part of the source's tree does for its kind.
    enum StyleVariant {
        Material3, // what the components were before the level existed
        Material3Expressive, // Material 3 Expressive, which the source marks as under
                             // development: a component may change as the source adds to it
                             // (theme_data.dart:205-209)
    };
    Q_ENUM(StyleVariant)

    // Which of the two sets of springs moves the components of Material3Expressive: the
    // schemes of the singleton Springs (spring/springs.h). Not from the source, which has
    // both sets (motion_defaults_m3e.g.dart:12-15) and nothing that chooses between
    // them; the choice as a property of the theme is that of Material's library for Jetpack
    // Compose (decision 0032).
    enum MotionScheme {
        StandardMotion, // eases into place with little bounce
        ExpressiveMotion, // overshoots and bounces into place
    };
    Q_ENUM(MotionScheme)

    // Which icons an Icon draws, those the style's own parts set included. Not from the
    // source, which has Material Icons alone (decision 0038).
    enum IconSet {
        MaterialIcons, // the source's: a name decides on its style too, filled without a suffix
        MaterialSymbolsRounded, // round ones, outlined, and filled with the suffix _filled
    };
    Q_ENUM(IconSet)

    // The smallest width and height of what takes taps when tapTargetSize is Padded:
    // kMinInteractiveDimension (constants.dart:27)
    static constexpr qreal minInteractiveDimension = 48.0;

    explicit Theme(QObject *parent = nullptr);

    static Theme *qmlAttachedProperties(QObject *object);

    Brightness brightness() const { return m_inputs.brightness; }
    void setBrightness(Brightness brightness);
    void resetBrightness();

    // Which platform's conventions the controls follow. Default: the platform the program
    // runs on (theme_data.dart:480).
    Platform platform() const { return m_inputs.platform; }
    void setPlatform(Platform platform);
    void resetPlatform();

    // Empty: the platform's own family (theme_data.dart:391)
    QString fontFamily() const { return m_inputs.fontFamily; }
    void setFontFamily(const QString &fontFamily);
    void resetFontFamily();

    // Not valid: the fixed baseline color schemes (theme_data.dart:368)
    QColor colorSchemeSeed() const { return m_inputs.colorSchemeSeed; }
    void setColorSchemeSeed(const QColor &colorSchemeSeed);
    void resetColorSchemeSeed();

    // How colorScheme is computed from colorSchemeSeed: the argument dynamicSchemeVariant of
    // ColorScheme.fromSeed (color_scheme.dart:283), named after colorSchemeSeed, which it goes
    // with. Default: TonalSpot, the source's. The source's ThemeData(colorSchemeSeed:) has no
    // such argument and always takes the default (theme_data.dart:534-538); an app there hands
    // it a scheme of its own instead. No effect without a seed.
    DynamicSchemeVariant colorSchemeVariant() const { return m_inputs.colorSchemeVariant; }
    void setColorSchemeVariant(DynamicSchemeVariant colorSchemeVariant);
    void resetColorSchemeVariant();

    // Colors by the name of their role that stand in colorScheme in the place of the ones of
    // the baseline scheme or of the seed, as ColorScheme.fromSeed takes them for single roles
    // (color_scheme.dart:353-427) and ColorScheme.copyWith for any scheme (:1191). Inherited
    // as a whole: a map set further down takes the place of this one. Holds what was
    // understood; an entry that names no role or no color is left out with a warning.
    QVariantMap colorSchemeOverrides() const { return m_inputs.colorSchemeOverrides; }
    void setColorSchemeOverrides(const QVariantMap &colorSchemeOverrides);
    void resetColorSchemeOverrides();

    // How large the text is drawn: the factor of the source's TextScaler.linear, which an app
    // has from MediaQuery (flutter 3.47.9: painting/text_scaler.dart:26, 85-89). Default: 1.
    // textTheme carries it: its styles keep the source's font sizes, their fonts and lines
    // are scaled (textstyle.h). A value that is not finite, below 0 or above maximumTextScale
    // is refused with a warning and the value stays (TextScaler.linear asserts a factor of at
    // least 0, text_scaler.dart:79; the maximum is this style's). Qt has no text scale of the system; an app that follows one sets
    // it here.
    // The largest textScale taken. The systems' largest settings lie far below it (iOS's
    // largest accessibility size is 53 pixels where the default is 17, about 3.1; Android
    // allows 2), so it leaves an app room for a zoom of its own, and at it the largest style,
    // displayLarge's 57, is a font of 5700 pixels, well inside what QFont takes (65535,
    // QFont::setPixelSize()) and an int. The source has no maximum (decision 0026).
    static constexpr qreal maximumTextScale = 100.0;
    qreal textScale() const { return m_inputs.textScale; }
    void setTextScale(qreal textScale);
    void resetTextScale();

    // Whether text in Apple's system font is drawn as the system draws it: the font's own
    // spacing for the size once (Core Text's), and none of the source's letterSpacing.
    // Default: false, the source's spacing. Only where the first family of the text theme is
    // the system font by Qt's name for it, .AppleSystemUIFont: the platform's own on iOS and
    // macOS, or that name as fontFamily (which, as every fontFamily, also drops the pinned
    // optical size). Other families keep the source's spacing, and so does a Qt whose spacings
    // could not be measured (systemtracking_p.h). textTheme carries it (textstyle.h).
    bool nativeTracking() const { return m_inputs.nativeTracking; }
    void setNativeTracking(bool nativeTracking);
    void resetNativeTracking();

    // Whether text in Apple's system font has the lines of the system's own text views: the
    // font's own line height (ascent, descent and leading) for the size it is drawn at, in
    // place of the source's multiple of the font size. Default: false, the source's lines.
    // Only where the first family of the text theme is the system font by Qt's name for it,
    // .AppleSystemUIFont, as with nativeTracking; other families keep the source's lines. The
    // two are independent. textTheme carries it (textstyle.h).
    bool nativeLineHeight() const { return m_inputs.nativeLineHeight; }
    void setNativeLineHeight(bool nativeLineHeight);
    void resetNativeLineHeight();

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

    // Default: Material3. A component reads it and has the defaults of that level; with
    // Material3 nothing is otherwise than without the property.
    StyleVariant styleVariant() const { return m_inputs.styleVariant; }
    void setStyleVariant(StyleVariant styleVariant);
    void resetStyleVariant();

    // Default: ExpressiveMotion. Only with Material3Expressive: the components of Material3
    // move by durations and curves, but for a component that has no form without springs
    // and is the same in both levels (a MaterialButtonGroup, a SplitButton), which asks
    // Springs::motionScheme(): the scheme that is set, and the standard one with Material3
    // where none is set. A component takes its springs with
    // Springs::spring(motionScheme(), role).
    MotionScheme motionScheme() const { return m_inputs.motionScheme; }
    // Whether an app has set the motion scheme, here or on an object this one inherits it
    // from: what Springs::motionScheme() asks. Not a property: nothing of QML reads it.
    bool isMotionSchemeSet() const { return m_inputs.motionSchemeSet; }
    void setMotionScheme(MotionScheme motionScheme);
    void resetMotionScheme();

    // Default: MaterialIcons. MaterialSymbolsRounded needs a library that is built with it
    // (the CMake option MATERIAL3_SYMBOLS_ROUNDED); without, the round font of Material Icons
    // draws the source's names, but for the few it lacks, and a warning says so once.
    IconSet iconSet() const { return m_inputs.iconSet; }
    void setIconSet(IconSet iconSet);
    void resetIconSet();

    // Whether the tooltips of the items below watch the mouse and the finger at all. Default:
    // true, the source's tooltips. Off, as for an app on a phone, no mouse over a target and
    // no finger on it shows one, the tooltip is never made, and a long press is left to the
    // target, which gets it as a press that is held (TooltipWatchers.qml). The message stays
    // the target's description for assistive technology, and a Tooltip's open() still shows
    // it. A tooltip that is shown when it goes off hides. Not from the source's ThemeData,
    // which has no such switch (its TooltipVisibility hides a subtree's tooltips and their
    // semantics with them).
    bool tooltips() const { return m_inputs.tooltips; }
    void setTooltips(bool tooltips);
    void resetTooltips();

    // The brightness in effect: System resolved against the system's color scheme
    bool isDark() const { return m_dark; }

    // The colors in effect. Without a seed color the baseline scheme of the brightness in
    // effect (theme_data.dart:540), with one the scheme computed from it by colorSchemeVariant
    // (theme_data.dart:533-539).
    ColorScheme colorScheme() const { return m_colorScheme; }

    // Texts and icons of what cannot be used: Colors.white38 and Colors.black38
    // (theme_data.dart:596, colors.dart:359, 465). Not a role of the color scheme.
    QColor disabledColor() const
    {
        return m_dark ? QColor(255, 255, 255, 0x62) : QColor(0, 0, 0, 0x61);
    }

    // The text styles in effect: those of the platform, in the font family if one is set,
    // with the color scheme's color for text (theme_data.dart:601-608, typography.h)
    TextTheme textTheme() const { return m_textTheme; }

    // How compact the controls are. Set, the value set (an inherited input like the ones
    // above); not set, what the platform gets: ThemeData's visualDensity ??=
    // (theme_data.dart:493). Reset, the platform's again. A density made from a name the
    // source does not have (VisualDensity::isValid()) is refused with a warning, and the
    // value stays, set or not (decision 0027).
    VisualDensity visualDensity() const { return m_visualDensity; }
    void setVisualDensity(const VisualDensity &visualDensity);
    void resetVisualDensity();

    // Whether a small control takes taps beyond what it draws. Set, the value set; not set,
    // what the platform gets: ThemeData's materialTapTargetSize ??= (theme_data.dart:481-490).
    TapTargetSize tapTargetSize() const { return m_tapTargetSize; }
    void setTapTargetSize(TapTargetSize tapTargetSize);
    void resetTapTargetSize();

    // VisualDensity.defaultDensityForPlatform (theme_data.dart:3409-3414): standard on the
    // platforms used by touch, compact on those used with a pointer
    static VisualDensity defaultDensityForPlatform(Platform platform);
    // The default of ThemeData.materialTapTargetSize (theme_data.dart:481-490): Padded on
    // the platforms used by touch, ShrinkWrap on those used with a pointer
    static TapTargetSize defaultTapTargetSize(Platform platform);

signals:
    void brightnessChanged();
    void platformChanged();
    void fontFamilyChanged();
    void colorSchemeSeedChanged();
    void colorSchemeVariantChanged();
    void colorSchemeOverridesChanged();
    void textScaleChanged();
    void nativeTrackingChanged();
    void nativeLineHeightChanged();
    void selectionControlsChanged();
    void selectionLookChanged();
    void selectionShareChanged();
    void selectionMenuChanged();
    void selectionLoupeChanged();
    void styleVariantChanged();
    void motionSchemeChanged();
    void iconSetChanged();
    void tooltipsChanged();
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
    // The item this object is attached to is in a window again
    void placedAgain();

private:
    // What can be set, and is inherited
    struct Inputs
    {
        Brightness brightness = System;
        Platform platform;
        QString fontFamily;
        QColor colorSchemeSeed;
        DynamicSchemeVariant colorSchemeVariant = TonalSpot;
        QVariantMap colorSchemeOverrides; // of roles that exist, each a valid QColor
        qreal textScale = 1.0;
        bool nativeTracking = false;
        bool nativeLineHeight = false;
        // no value: the platform's
        std::optional<VisualDensity> visualDensity;
        std::optional<TapTargetSize> tapTargetSize;
        // no input of resolve()
        SelectionControls selectionControls = PlatformControls;
        SelectionLook selectionLook = PlatformLook;
        bool selectionShare = false;
        StyleVariant styleVariant = Material3;
        MotionScheme motionScheme = ExpressiveMotion;
        // whether an app has set the scheme, on this object or on one it inherits from
        bool motionSchemeSet = false;
        IconSet iconSet = MaterialIcons;
        bool tooltips = true;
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
        TextScaleInput = 0x200,
        VisualDensityInput = 0x400,
        TapTargetSizeInput = 0x800,
        NativeTrackingInput = 0x1000,
        NativeLineHeightInput = 0x2000,
        StyleVariantInput = 0x4000,
        MotionSchemeInput = 0x8000,
        ColorSchemeOverridesInput = 0x10000,
        IconSetInput = 0x20000,
        ColorSchemeVariantInput = 0x40000,
        TooltipsInput = 0x80000,
    };

    // the property is named like the constant, which a member function cannot be
    qreal minimumInteractiveDimension() const { return minInteractiveDimension; }
    Inputs inheritedInputs(const Theme *parent) const;
    static bool isEngines(const Theme *theme);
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
    // The popups' Theme objects whose m_source this object is (setSource()): every change of
    // an input goes to them, also one whose resolved value stays the same (a density set
    // equal to the platform's), which no signal of a resolved value reports. A list and not
    // a signal, so that QML sees nothing of it.
    QList<QPointer<Theme>> m_followers;
    bool m_dark = false;
    ColorScheme m_colorScheme;
    TextTheme m_textTheme;
    VisualDensity m_visualDensity;
    TapTargetSize m_tapTargetSize = Padded;
};

} // namespace Material3
