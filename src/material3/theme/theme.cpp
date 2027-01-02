// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see theme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "theme.h"

#include "typography/typography.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlEngine>
#include <QtQml/qqml.h>
#include <QtQml/qqmlinfo.h>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtCore/QList>
#include <QtCore/QMetaProperty>
#include <QtCore/QMutex>
#include <QtCore/QtNumeric>

#include <optional>
#include <utility>

namespace Material3 {

// What the source's defaultTargetPlatform answers (theme_data.dart:480), decided when the
// library is compiled. A system the source does not know counts as Linux.
static Theme::Platform hostPlatform()
{
#if defined(Q_OS_ANDROID)
    return Theme::Android;
#elif defined(Q_OS_MACOS)
    return Theme::MacOS;
#elif defined(Q_OS_DARWIN)
    return Theme::IOS;
#elif defined(Q_OS_WIN)
    return Theme::Windows;
#else
    return Theme::Linux;
#endif
}

static bool systemIsDark()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

// ColorScheme has the two brightnesses a scheme can have, with the values of Theme's, so
// that Theme.colorScheme.brightness compares with Theme.Light and Theme.Dark.
static_assert(int(ColorScheme::Light) == int(Theme::Light));
static_assert(int(ColorScheme::Dark) == int(Theme::Dark));

// ColorScheme::Variant has the values of Theme's enumeration of the same thing
static_assert(int(ColorScheme::Variant::TonalSpot) == int(Theme::TonalSpot));
static_assert(int(ColorScheme::Variant::Fidelity) == int(Theme::Fidelity));
static_assert(int(ColorScheme::Variant::Monochrome) == int(Theme::Monochrome));
static_assert(int(ColorScheme::Variant::Neutral) == int(Theme::Neutral));
static_assert(int(ColorScheme::Variant::Vibrant) == int(Theme::Vibrant));
static_assert(int(ColorScheme::Variant::Expressive) == int(Theme::Expressive));
static_assert(int(ColorScheme::Variant::Content) == int(Theme::Content));
static_assert(int(ColorScheme::Variant::Rainbow) == int(Theme::Rainbow));
static_assert(int(ColorScheme::Variant::FruitSalad) == int(Theme::FruitSalad));

// The scheme for a seed color, or the baseline scheme without one (theme_data.dart:532-540),
// with the overridden roles in it. The seed's is the one of ThemeData(colorSchemeSeed:)
// (theme_data.dart:534-538) where the variant is the default, tonal spot: ColorScheme.fromSeed
// with ThemeData's default contrast level, 0 (theme_data.dart:502).
//
// Every item with a Theme object resolves its own scheme, and all items below the one that
// sets the seed, its variant or the overrides ask for the same: the last few results are kept,
// so that a change of the theme computes a scheme once and not once per item. The seed's own
// scheme is one of them, so that overrides that change often, as an animated color, do not
// compute it each time.
static ColorScheme colorSchemeFor(const QColor &seed, ColorScheme::Variant variant,
                                  const QVariantMap &overrides, bool dark)
{
    if (!seed.isValid() && overrides.isEmpty())
        return dark ? ColorScheme::dark() : ColorScheme::light();

    struct Entry
    {
        std::optional<QRgb> seed;
        ColorScheme::Variant variant;
        QVariantMap overrides;
        bool dark;
        ColorScheme scheme;
    };
    static QBasicMutex mutex;
    static QList<Entry> entries; // the most recently used first
    const int maxEntries = 8;

    // what goes into the computation: 8 bits per channel, no alpha
    const std::optional<QRgb> rgb = seed.isValid() ? std::optional(seed.rgb()) : std::nullopt;
    QMutexLocker locker(&mutex);
    for (int i = 0; i < entries.size(); ++i) {
        if (entries.at(i).seed == rgb && entries.at(i).variant == variant
            && entries.at(i).dark == dark
            && entries.at(i).overrides == overrides) {
            if (i > 0)
                entries.move(i, 0);
            return entries.first().scheme;
        }
    }
    locker.unlock();
    const ColorScheme scheme = !overrides.isEmpty()
            ? colorSchemeFor(seed, variant, {}, dark).copyWith(overrides)
            : ColorScheme::fromSeed(QColor::fromRgb(*rgb),
                                    dark ? ColorScheme::Dark : ColorScheme::Light, variant);
    locker.relock();
    if (entries.size() == maxEntries)
        entries.removeLast();
    entries.prepend({ rgb, variant, overrides, dark, scheme });
    return scheme;
}

// The classes of Qt Quick Controls a popup and the window's overlay are, by name: their
// headers are private. Were they renamed, popups would follow their window again
// (decision 0017); tst_popuptheme.qml fails then.
static constexpr char popupClassName[] = "QQuickPopup";
static constexpr char overlayClassName[] = "QQuickOverlay";

// The Theme attached to an object, made if it has none
static Theme *themeOf(const QObject *object)
{
    return object ? qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(object, true))
                  : nullptr;
}

// The window of the place a popup is declared: the window of the first item among its
// object ancestors, or the first window among them when no item comes before. A popup
// without a parent item, or with one inside itself, follows it (decision 0017). The first
// item ends the search also when it is in no window: an item leaves its window before it
// is deleted, and a popup that goes with it takes nothing from a window then.
static const QQuickWindow *declaringWindow(const QObject *popup)
{
    for (const QObject *object = popup ? popup->parent() : nullptr; object;
         object = object->parent()) {
        if (const auto *window = qobject_cast<const QQuickWindow *>(object))
            return window;
        if (const auto *item = qobject_cast<const QQuickItem *>(object))
            return item->window();
    }
    return nullptr;
}

// The popup an item lies in: the first popup that owns the item or one of its parent items
// (the popup's own item, its content item), or null
static const QObject *popupContaining(const QObject *object)
{
    for (const QQuickItem *item = qobject_cast<const QQuickItem *>(object); item;
         item = item->parentItem()) {
        if (const QObject *owner = item->parent(); owner && owner->inherits(popupClassName))
            return owner;
    }
    return nullptr;
}

Theme::Inputs::Inputs()
    : platform(hostPlatform())
{
}

bool Theme::Inputs::operator==(const Inputs &other) const
{
    return resolvesAs(other) && selectionControls == other.selectionControls
            && selectionLook == other.selectionLook
            && selectionShare == other.selectionShare && selectionMenu == other.selectionMenu
            && selectionLoupe == other.selectionLoupe && styleVariant == other.styleVariant
            && motionScheme == other.motionScheme && motionSchemeSet == other.motionSchemeSet
            && iconSet == other.iconSet && tooltips == other.tooltips;
}

bool Theme::Inputs::resolvesAs(const Inputs &other) const
{
    return brightness == other.brightness && platform == other.platform
            && fontFamily == other.fontFamily && colorSchemeSeed == other.colorSchemeSeed
            && colorSchemeVariant == other.colorSchemeVariant
            && colorSchemeOverrides == other.colorSchemeOverrides
            && textScale == other.textScale && nativeTracking == other.nativeTracking
            && nativeLineHeight == other.nativeLineHeight
            && visualDensity == other.visualDensity
            && tapTargetSize == other.tapTargetSize;
}

Theme::Theme(QObject *parent)
    : QQuickAttachedPropertyPropagator(parent)
{
    // Each control has a Theme, and in an app with a brightness of its own none of them changes
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_inputs.brightness == System)
            resolve();
    });
    resolve();
    ensurePopupTheme(parent);
    if (parent && parent->inherits(popupClassName)) {
        // follows the popup's parent item, through the property's change signal
        m_popup = parent;
        const QMetaObject *popupMeta = parent->metaObject();
        const QMetaProperty parentProperty =
                popupMeta->property(popupMeta->indexOfProperty("parent"));
        if (parentProperty.hasNotifySignal()) {
            connect(parent, parentProperty.notifySignal(), this,
                    metaObject()->method(metaObject()->indexOfSlot("popupParentChange()")));
        }
        popupParentChange();
    }
    // finds the attached parent, which calls attachedParentChange()
    initialize();
}

// Qt's propagator looks for the attached parent of an item in a popup only among the
// attached objects that exist: up to the popup, whose own it takes, or none
// (qquickattachedpropertypropagator.cpp:131-163 in qtdeclarative 6.11.3). Nor does a
// popup's object, made later, find the objects of the items in it. The popup's Theme is
// made first, so that what is in a popup follows the popup from the start and not, from
// its opening on, the window.
void Theme::ensurePopupTheme(QObject *object)
{
    const QQuickItem *item = qobject_cast<QQuickItem *>(object);
    if (!item)
        return;
    // the popup's own item, or its content item
    if (const QObject *owner = item->parent(); owner && owner->inherits(popupClassName)) {
        themeOf(owner);
        return;
    }
    // the way Qt's propagator goes up: the first parent item with a Theme, or the popup
    for (const QQuickItem *parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (qmlAttachedPropertiesObject<Theme>(parent, false))
            return;
        if (const QObject *owner = parent->parent(); owner && owner->inherits(popupClassName)) {
            themeOf(owner);
            return;
        }
    }
}

Theme *Theme::qmlAttachedProperties(QObject *object)
{
    return new Theme(object);
}

void Theme::setBrightness(Brightness brightness)
{
    Inputs inputs = m_inputs;
    inputs.brightness = brightness;
    setExplicit(BrightnessInput, inputs);
}

void Theme::resetBrightness()
{
    resetInput(BrightnessInput);
}

void Theme::setPlatform(Platform platform)
{
    Inputs inputs = m_inputs;
    inputs.platform = platform;
    setExplicit(PlatformInput, inputs);
}

void Theme::resetPlatform()
{
    resetInput(PlatformInput);
}

void Theme::setFontFamily(const QString &fontFamily)
{
    Inputs inputs = m_inputs;
    inputs.fontFamily = fontFamily;
    setExplicit(FontFamilyInput, inputs);
}

void Theme::resetFontFamily()
{
    resetInput(FontFamilyInput);
}

void Theme::setColorSchemeSeed(const QColor &colorSchemeSeed)
{
    Inputs inputs = m_inputs;
    inputs.colorSchemeSeed = colorSchemeSeed;
    setExplicit(ColorSchemeSeedInput, inputs);
}

void Theme::resetColorSchemeSeed()
{
    resetInput(ColorSchemeSeedInput);
}

void Theme::setColorSchemeVariant(DynamicSchemeVariant colorSchemeVariant)
{
    Inputs inputs = m_inputs;
    inputs.colorSchemeVariant = colorSchemeVariant;
    setExplicit(ColorSchemeVariantInput, inputs);
}

void Theme::resetColorSchemeVariant()
{
    resetInput(ColorSchemeVariantInput);
}

void Theme::setColorSchemeOverrides(const QVariantMap &colorSchemeOverrides)
{
    QVariantMap overrides;
    for (auto it = colorSchemeOverrides.cbegin(), end = colorSchemeOverrides.cend(); it != end;
         ++it) {
        // undefined and null: not overridden, like the source's null
        if (it.value().isNull())
            continue;
        const QColor color = it.value().value<QColor>();
        if (!ColorScheme::hasRole(it.key()))
            qmlWarning(parent()) << "colorSchemeOverrides: no role of a color scheme is named \""
                                 << it.key() << '"';
        else if (!color.isValid())
            qmlWarning(parent()) << "colorSchemeOverrides: not a color for " << it.key();
        else
            overrides.insert(it.key(), color);
    }
    Inputs inputs = m_inputs;
    inputs.colorSchemeOverrides = overrides;
    setExplicit(ColorSchemeOverridesInput, inputs);
}

void Theme::resetColorSchemeOverrides()
{
    resetInput(ColorSchemeOverridesInput);
}

void Theme::setTextScale(qreal textScale)
{
    // TextScaler.linear asserts textScaleFactor >= 0 (flutter 3.47.9:
    // painting/text_scaler.dart:79), and its scale() a finite font size (:87): a factor that
    // is not finite would give none. Refused here, as a warning in place of the assert.
    // Above maximumTextScale it is refused too (theme.h): the source has no maximum.
    if (!qIsFinite(textScale) || textScale < 0 || textScale > maximumTextScale) {
        qmlWarning(parent() ? parent() : this)
                << "Theme.textScale " << textScale << " is refused: a number from 0 to "
                << maximumTextScale << " is needed; it stays " << m_inputs.textScale;
        return;
    }
    Inputs inputs = m_inputs;
    inputs.textScale = textScale;
    setExplicit(TextScaleInput, inputs);
}

void Theme::resetTextScale()
{
    resetInput(TextScaleInput);
}

void Theme::setStyleVariant(StyleVariant styleVariant)
{
    Inputs inputs = m_inputs;
    inputs.styleVariant = styleVariant;
    setExplicit(StyleVariantInput, inputs);
}

void Theme::resetStyleVariant()
{
    resetInput(StyleVariantInput);
}

void Theme::setMotionScheme(MotionScheme motionScheme)
{
    Inputs inputs = m_inputs;
    inputs.motionScheme = motionScheme;
    inputs.motionSchemeSet = true;
    setExplicit(MotionSchemeInput, inputs);
}

void Theme::resetMotionScheme()
{
    resetInput(MotionSchemeInput);
}

void Theme::setIconSet(IconSet iconSet)
{
    Inputs inputs = m_inputs;
    inputs.iconSet = iconSet;
    setExplicit(IconSetInput, inputs);
}

void Theme::resetIconSet()
{
    resetInput(IconSetInput);
}

void Theme::setTooltips(bool tooltips)
{
    Inputs inputs = m_inputs;
    inputs.tooltips = tooltips;
    setExplicit(TooltipsInput, inputs);
}

void Theme::resetTooltips()
{
    resetInput(TooltipsInput);
}

void Theme::setNativeTracking(bool nativeTracking)
{
    Inputs inputs = m_inputs;
    inputs.nativeTracking = nativeTracking;
    setExplicit(NativeTrackingInput, inputs);
}

void Theme::resetNativeTracking()
{
    resetInput(NativeTrackingInput);
}

void Theme::setNativeLineHeight(bool nativeLineHeight)
{
    Inputs inputs = m_inputs;
    inputs.nativeLineHeight = nativeLineHeight;
    setExplicit(NativeLineHeightInput, inputs);
}

void Theme::resetNativeLineHeight()
{
    resetInput(NativeLineHeightInput);
}

void Theme::setVisualDensity(const VisualDensity &visualDensity)
{
    // made from a name the source does not have (visualdensity.h): refused as a text scale
    // out of range is
    if (!visualDensity.isValid()) {
        qmlWarning(parent() ? parent() : this)
                << "Theme.visualDensity: a density of an unknown name is refused; it stays "
                << (m_explicit & VisualDensityInput ? "the one set" : "the platform's");
        return;
    }
    Inputs inputs = m_inputs;
    inputs.visualDensity = visualDensity;
    setExplicit(VisualDensityInput, inputs);
}

void Theme::resetVisualDensity()
{
    resetInput(VisualDensityInput);
}

void Theme::setTapTargetSize(TapTargetSize tapTargetSize)
{
    Inputs inputs = m_inputs;
    inputs.tapTargetSize = tapTargetSize;
    setExplicit(TapTargetSizeInput, inputs);
}

void Theme::resetTapTargetSize()
{
    resetInput(TapTargetSizeInput);
}

void Theme::setSelectionControls(SelectionControls selectionControls)
{
    Inputs inputs = m_inputs;
    inputs.selectionControls = selectionControls;
    setExplicit(SelectionControlsInput, inputs);
}

void Theme::resetSelectionControls()
{
    resetInput(SelectionControlsInput);
}

void Theme::setSelectionLook(SelectionLook selectionLook)
{
    Inputs inputs = m_inputs;
    inputs.selectionLook = selectionLook;
    setExplicit(SelectionLookInput, inputs);
}

void Theme::resetSelectionLook()
{
    resetInput(SelectionLookInput);
}

void Theme::setSelectionShare(bool selectionShare)
{
    Inputs inputs = m_inputs;
    inputs.selectionShare = selectionShare;
    setExplicit(SelectionShareInput, inputs);
}

void Theme::resetSelectionShare()
{
    resetInput(SelectionShareInput);
}

void Theme::setSelectionMenu(QObject *selectionMenu)
{
    Inputs inputs = m_inputs;
    inputs.selectionMenu = selectionMenu;
    setExplicit(SelectionMenuInput, inputs);
}

void Theme::resetSelectionMenu()
{
    resetInput(SelectionMenuInput);
}

void Theme::setSelectionLoupe(QObject *selectionLoupe)
{
    Inputs inputs = m_inputs;
    inputs.selectionLoupe = selectionLoupe;
    setExplicit(SelectionLoupeInput, inputs);
}

void Theme::resetSelectionLoupe()
{
    resetInput(SelectionLoupeInput);
}

VisualDensity Theme::defaultDensityForPlatform(Platform platform)
{
    // theme_data.dart:3410-3413
    switch (platform) {
    case Android:
    case IOS:
    case Fuchsia:
        return VisualDensity::standard();
    case Linux:
    case MacOS:
    case Windows:
        return VisualDensity::compact();
    }
    return VisualDensity::standard();
}

Theme::TapTargetSize Theme::defaultTapTargetSize(Platform platform)
{
    // theme_data.dart:481-490
    switch (platform) {
    case Android:
    case Fuchsia:
    case IOS:
        return Padded;
    case Linux:
    case MacOS:
    case Windows:
        return ShrinkWrap;
    }
    return Padded;
}

void Theme::attachedParentChange(QQuickAttachedPropertyPropagator *newParent,
                                 QQuickAttachedPropertyPropagator *oldParent)
{
    // A popup that follows its parent item ignores the window Qt finds for it.
    if (m_source)
        return;
    const Theme *parent = qobject_cast<Theme *>(newParent);
    // Without a new parent the values stay as they are.
    if (!parent)
        return;
    // An item that leaves its parent or its window keeps them too. Qt finds the object
    // attached to the engine for it then, as the last resort of its search
    // (findAttachedParent() in qquickattachedpropertypropagator.cpp, qtdeclarative 6.11.3),
    // and its defaults would run every binding on the values in it again: a view's row
    // that goes is taken out of the window before it is deleted. Placed again, it takes
    // the values of its new place, also where that is the engine's object again, which Qt
    // does not report as a change.
    if (oldParent && isEngines(parent)) {
        if (auto *item = qobject_cast<QQuickItem *>(this->parent()); item && !item->window()) {
            connect(item, &QQuickItem::windowChanged, this, &Theme::placedAgain,
                    Qt::ConnectionType(Qt::UniqueConnection | Qt::SingleShotConnection));
            return;
        }
    }
    setInputs(inheritedInputs(parent));
}

// Whether the given Theme is the one attached to the engine
bool Theme::isEngines(const Theme *theme)
{
    return theme && qobject_cast<const QQmlEngine *>(theme->parent());
}

// The item kept its values out of its window (attachedParentChange()) and is in a window
// again. A new attached parent has given it its values already.
void Theme::placedAgain()
{
    if (const Theme *parent = qobject_cast<Theme *>(attachedParent()); isEngines(parent))
        setInputs(inheritedInputs(parent));
}

Theme *Theme::inheritanceSource() const
{
    return m_source ? m_source.data() : qobject_cast<Theme *>(attachedParent());
}

// Takes over the values of the source, those not set on this object. Without a source
// the values stay as they are.
void Theme::inheritFromSource()
{
    if (const Theme *source = inheritanceSource())
        setInputs(inheritedInputs(source));
}

// Whether the given parent item of this object's popup leads back to the popup: it lies
// inside the popup, or inside another popup whose parent item leads back, and so on. The
// popup would follow itself, and making the parent's Theme would make the popup's again
// while it is being made, without end.
bool Theme::leadsBackToPopup(const QObject *item) const
{
    QList<const QObject *> passed;
    while (const QObject *popup = popupContaining(item)) {
        if (popup == m_popup)
            return true;
        // a cycle of other popups, which each of them breaks for itself
        if (passed.contains(popup))
            return false;
        passed.append(popup);
        item = popup->property("parent").value<QObject *>();
    }
    return false;
}

// What a popup follows (theme.h): the Theme of its parent item, of the window when the
// parent is the window's overlay; without a parent, or with one that leads back to the
// popup, the window of the place it is declared
Theme *Theme::popupSource() const
{
    if (!m_popup)
        return nullptr;
    const QObject *item = m_popup->property("parent").value<QObject *>();
    if (item && item->inherits(overlayClassName)) {
        const QQuickItem *overlay = qobject_cast<const QQuickItem *>(item);
        return overlay ? themeOf(overlay->window()) : nullptr;
    }
    if (item && !leadsBackToPopup(item)) {
        if (Theme *theme = themeOf(item); theme != this)
            return theme;
    }
    return themeOf(declaringWindow(m_popup));
}

void Theme::popupParentChange()
{
    setSource(popupSource());
    inheritFromSource();
}

// A popup's source is not its attached parent and does not push its changes to it: the
// popup listens to the source's inputs instead. A change the attached parent pushes too
// (the window, when the parent is the overlay) finds the values already taken and ends
// in setInputs().
void Theme::setSource(Theme *source)
{
    if (source == m_source)
        return;
    for (const QMetaObject::Connection &connection : std::as_const(m_sourceConnections))
        disconnect(connection);
    m_sourceConnections.clear();
    if (m_source)
        m_source->m_followers.removeAll(this);
    m_source = source;
    if (!source)
        return;
    // The source tells this object of every change of an input, also one whose resolved
    // value stays the same (a density set equal to the platform's): a signal per resolved
    // value would miss it. A follower that is gone leaves a null behind, taken away here.
    source->m_followers.removeIf([](const QPointer<Theme> &follower) { return !follower; });
    source->m_followers.append(this);
    // The item or window the source is attached to goes before the source; the popup's
    // parent property is not read again while it goes.
    if (source->parent()) {
        m_sourceConnections.append(connect(source->parent(), &QObject::destroyed, this,
                                           &Theme::sourceItemDestroyed));
    }
}

void Theme::sourceItemDestroyed()
{
    setSource(nullptr);
    inheritFromSource();
}

// The values of this object when it follows parent in everything not set on it. Without a
// parent the rest are the defaults.
Theme::Inputs Theme::inheritedInputs(const Theme *parent) const
{
    Inputs inputs = parent ? parent->m_inputs : Inputs();
    if (m_explicit & BrightnessInput)
        inputs.brightness = m_inputs.brightness;
    if (m_explicit & PlatformInput)
        inputs.platform = m_inputs.platform;
    if (m_explicit & FontFamilyInput)
        inputs.fontFamily = m_inputs.fontFamily;
    if (m_explicit & ColorSchemeSeedInput)
        inputs.colorSchemeSeed = m_inputs.colorSchemeSeed;
    if (m_explicit & ColorSchemeVariantInput)
        inputs.colorSchemeVariant = m_inputs.colorSchemeVariant;
    if (m_explicit & ColorSchemeOverridesInput)
        inputs.colorSchemeOverrides = m_inputs.colorSchemeOverrides;
    if (m_explicit & TextScaleInput)
        inputs.textScale = m_inputs.textScale;
    if (m_explicit & NativeTrackingInput)
        inputs.nativeTracking = m_inputs.nativeTracking;
    if (m_explicit & NativeLineHeightInput)
        inputs.nativeLineHeight = m_inputs.nativeLineHeight;
    if (m_explicit & VisualDensityInput)
        inputs.visualDensity = m_inputs.visualDensity;
    if (m_explicit & TapTargetSizeInput)
        inputs.tapTargetSize = m_inputs.tapTargetSize;
    if (m_explicit & SelectionControlsInput)
        inputs.selectionControls = m_inputs.selectionControls;
    if (m_explicit & SelectionLookInput)
        inputs.selectionLook = m_inputs.selectionLook;
    if (m_explicit & SelectionShareInput)
        inputs.selectionShare = m_inputs.selectionShare;
    if (m_explicit & SelectionMenuInput)
        inputs.selectionMenu = m_inputs.selectionMenu;
    if (m_explicit & SelectionLoupeInput)
        inputs.selectionLoupe = m_inputs.selectionLoupe;
    if (m_explicit & StyleVariantInput)
        inputs.styleVariant = m_inputs.styleVariant;
    if (m_explicit & MotionSchemeInput) {
        inputs.motionScheme = m_inputs.motionScheme;
        inputs.motionSchemeSet = true;
    }
    if (m_explicit & IconSetInput)
        inputs.iconSet = m_inputs.iconSet;
    if (m_explicit & TooltipsInput)
        inputs.tooltips = m_inputs.tooltips;
    return inputs;
}

void Theme::setExplicit(Input input, const Inputs &inputs)
{
    // Also when the value is the one already inherited: from now on it is this object's
    // own and no longer follows the parent.
    m_explicit |= input;
    setInputs(inputs);
}

void Theme::resetInput(Input input)
{
    if (!(m_explicit & input))
        return;
    m_explicit &= ~input;
    setInputs(inheritedInputs(inheritanceSource()));
}

// The one path every change of an input takes: a setter, a reset, a new attached parent or
// source and a change inherited from either.
void Theme::setInputs(const Inputs &inputs)
{
    if (inputs == m_inputs)
        return;
    const Inputs old = std::exchange(m_inputs, inputs);

    // first everything derived, so that a binding that runs on any of the signals below
    // reads values that fit together; the ones of the selection, the style variant, the
    // motion scheme, the icon set and the tooltips derive nothing
    if (!old.resolvesAs(m_inputs))
        resolve();

    if (old.brightness != m_inputs.brightness)
        emit brightnessChanged();
    if (old.platform != m_inputs.platform)
        emit platformChanged();
    if (old.fontFamily != m_inputs.fontFamily)
        emit fontFamilyChanged();
    if (old.colorSchemeSeed != m_inputs.colorSchemeSeed)
        emit colorSchemeSeedChanged();
    if (old.colorSchemeVariant != m_inputs.colorSchemeVariant)
        emit colorSchemeVariantChanged();
    if (old.colorSchemeOverrides != m_inputs.colorSchemeOverrides)
        emit colorSchemeOverridesChanged();
    if (old.textScale != m_inputs.textScale)
        emit textScaleChanged();
    if (old.nativeTracking != m_inputs.nativeTracking)
        emit nativeTrackingChanged();
    if (old.nativeLineHeight != m_inputs.nativeLineHeight)
        emit nativeLineHeightChanged();
    if (old.selectionControls != m_inputs.selectionControls)
        emit selectionControlsChanged();
    if (old.selectionLook != m_inputs.selectionLook)
        emit selectionLookChanged();
    if (old.selectionShare != m_inputs.selectionShare)
        emit selectionShareChanged();
    if (old.selectionMenu != m_inputs.selectionMenu)
        emit selectionMenuChanged();
    if (old.selectionLoupe != m_inputs.selectionLoupe)
        emit selectionLoupeChanged();
    if (old.styleVariant != m_inputs.styleVariant)
        emit styleVariantChanged();
    if (old.motionScheme != m_inputs.motionScheme)
        emit motionSchemeChanged();
    if (old.iconSet != m_inputs.iconSet)
        emit iconSetChanged();
    if (old.tooltips != m_inputs.tooltips)
        emit tooltipsChanged();

    // the popups that follow this object (setSource()); a copy, as a follower can change its
    // source while it takes the change
    const QList<QPointer<Theme>> followers = m_followers;
    for (const QPointer<Theme> &follower : followers) {
        if (follower)
            follower->inheritFromSource();
    }

    const auto children = attachedChildren();
    for (QQuickAttachedPropertyPropagator *child : children) {
        // a popup child that follows another source takes nothing from here
        if (Theme *theme = qobject_cast<Theme *>(child))
            theme->inheritFromSource();
    }
}

// Computes what is derived from the inputs and reports what changed. Also runs when the
// system's color scheme changes, which every Theme object hears by itself, where the
// brightness follows the system.
void Theme::resolve()
{
    const bool dark = m_inputs.brightness == System ? systemIsDark()
                                                    : m_inputs.brightness == Dark;
    const ColorScheme colorScheme = colorSchemeFor(
            m_inputs.colorSchemeSeed, ColorScheme::Variant(int(m_inputs.colorSchemeVariant)),
            m_inputs.colorSchemeOverrides, dark);

    // theme_data.dart:601-608, scaled as the source's text is drawn with the TextScaler of
    // its MediaQuery (textstyle.h)
    const TextTheme textTheme = Typography::textTheme(m_inputs.platform, colorScheme,
                                                      m_inputs.fontFamily, m_inputs.textScale,
                                                      m_inputs.nativeTracking,
                                                      m_inputs.nativeLineHeight);
    // theme_data.dart:493: visualDensity ??= the platform's
    const VisualDensity visualDensity =
            m_inputs.visualDensity.value_or(defaultDensityForPlatform(m_inputs.platform));
    // theme_data.dart:481-490: materialTapTargetSize ??= the platform's
    const TapTargetSize tapTargetSize =
            m_inputs.tapTargetSize.value_or(defaultTapTargetSize(m_inputs.platform));

    // first all values, so that a binding that runs on one signal reads values that fit
    // together: a scheme of the brightness, text in the scheme's color
    const bool darkChanges = dark != m_dark;
    const bool colorSchemeChanges = colorScheme != m_colorScheme;
    const bool textThemeChanges = textTheme != m_textTheme;
    const bool visualDensityChanges = visualDensity != m_visualDensity;
    const bool tapTargetSizeChanges = tapTargetSize != m_tapTargetSize;
    m_dark = dark;
    m_colorScheme = colorScheme;
    m_textTheme = textTheme;
    m_visualDensity = visualDensity;
    m_tapTargetSize = tapTargetSize;
    if (darkChanges)
        emit darkChanged();
    if (colorSchemeChanges)
        emit colorSchemeChanged();
    if (textThemeChanges)
        emit textThemeChanged();
    if (visualDensityChanges)
        emit visualDensityChanged();
    if (tapTargetSizeChanges)
        emit tapTargetSizeChanged();
}

} // namespace Material3
