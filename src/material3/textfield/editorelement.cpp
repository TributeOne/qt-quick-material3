// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/editorelement.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QAccessible>
#include <QtGui/QAccessibleObject>

namespace Material3 {

namespace {

class EditorElementInterface : public QAccessibleObject
{
public:
    explicit EditorElementInterface(EditorElement *element) : QAccessibleObject(element) { }

    bool isValid() const override { return QAccessibleObject::isValid() && editor(); }

    QRect rect() const override
    {
        const auto *item = element();
        if (!item->window())
            return {};
        return QRectF(item->mapToGlobal(QPointF()), item->size()).toRect();
    }

    QAccessible::State state() const override
    {
        const auto *own = editor();
        if (!own)
            return {};
        QAccessible::State state = own->state();
        const QQuickWindow *window = element()->window();
        state.offscreen = !window
                || !QRect(window->mapToGlobal(QPoint()), window->size()).intersects(rect());
        return state;
    }

    QWindow *window() const override { return element()->window(); }
    // the editor lies in the same field
    QAccessibleInterface *parent() const override { return editor() ? editor()->parent() : nullptr; }
    QAccessibleInterface *child(int) const override { return nullptr; }
    int childCount() const override { return 0; }
    int indexOfChild(const QAccessibleInterface *) const override { return -1; }

    QString text(QAccessible::Text which) const override
    {
        return editor() ? editor()->text(which) : QString();
    }
    void setText(QAccessible::Text which, const QString &text) override
    {
        if (editor())
            editor()->setText(which, text);
    }
    QAccessible::Role role() const override
    {
        return editor() ? editor()->role() : QAccessible::NoRole;
    }
    void *interface_cast(QAccessible::InterfaceType type) override
    {
        return editor() ? editor()->interface_cast(type) : nullptr;
    }

private:
    EditorElement *element() const { return static_cast<EditorElement *>(object()); }
    // Qt has one for a TextEdit that is ignored too (qquickaccessiblefactory.cpp)
    QAccessibleInterface *editor() const
    {
        return QAccessible::queryAccessibleInterface(element()->editor());
    }
};

} // namespace

static QAccessibleInterface *makeInterface(const QString &className, QObject *object)
{
    if (className != QLatin1String(EditorElement::staticMetaObject.className()))
        return nullptr;
    return new EditorElementInterface(static_cast<EditorElement *>(object));
}

EditorElement::EditorElement(QQuickItem *parent) : QQuickItem(parent)
{
    // Qt leaves out one that it has already
    QAccessible::installFactory(makeInterface);
}

void EditorElement::setEditor(QQuickItem *editor)
{
    if (m_editor == editor)
        return;
    if (m_editor)
        disconnect(m_editor, nullptr, this, nullptr);
    m_editor = editor;
    if (editor)
        connect(editor, &QQuickItem::activeFocusChanged, this, &EditorElement::tellFocus);
    emit editorChanged();
}

void EditorElement::tellFocus(bool focused)
{
    if (!focused || !QAccessible::isActive())
        return;
    QAccessibleEvent event(this, QAccessible::Focus);
    QAccessible::updateAccessibility(&event);
}

} // namespace Material3
