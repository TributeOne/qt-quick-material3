// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>
#include <qpa/qwindowsysteminterface.h>

#include <memory>

// A TextField with selectAllOnFocus does not select its text with a focus that comes with the
// window (flutter 3.47.9: widgets/editable_text.dart:4963-4970), whatever reason the platform
// gives for it: Qt 6.11.3 has Qt::OtherFocusReason on Wayland and Android
// (qwaylanddisplay.cpp:1041, qandroidplatformwindow.cpp:384), which is an app's own too, and
// Qt::ActiveWindowFocusReason on the others. The test stands in for the platform.
class tst_WindowFocus : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void focusWithTheWindow_data();
    void focusWithTheWindow();
    void focusInTheWindow_data();
    void focusInTheWindow();

private:
    static std::unique_ptr<QQuickView> makeWindow();
    static void activate(QWindow *window, Qt::FocusReason reason)
    {
        QWindowSystemInterface::handleFocusWindowChanged<QWindowSystemInterface::SynchronousDelivery>(
                window, reason);
    }
    void load(bool focused, bool scoped = false);
    QString selected() const { return m_field->property("selectedText").toString(); }

    std::unique_ptr<QQuickView> m_view;
    std::unique_ptr<QQuickView> m_second;
    QQuickItem *m_field = nullptr;
    QQuickItem *m_other = nullptr;
    QQuickItem *m_scope = nullptr;
};

void tst_WindowFocus::initTestCase()
{
    if (QGuiApplication::platformName() != QLatin1String("offscreen"))
        QSKIP("Says which window is active in place of the platform; runs only offscreen.");
}

std::unique_ptr<QQuickView> tst_WindowFocus::makeWindow()
{
    auto view = std::make_unique<QQuickView>();
    view->resize(360, 200);
    view->show();
    return view;
}

void tst_WindowFocus::init()
{
    m_view = makeWindow();
    m_second = makeWindow();
    QVERIFY(QTest::qWaitForWindowExposed(m_second.get()));
    // what the platform itself says at the opening
    QCoreApplication::processEvents();
    activate(nullptr, Qt::ActiveWindowFocusReason);
}

void tst_WindowFocus::cleanup()
{
    m_field = m_other = m_scope = nullptr;
    m_second.reset();
    m_view.reset();
}

// The field has the focus of the window, or of a scope that has not the window's, or none
void tst_WindowFocus::load(bool focused, bool scoped)
{
    auto *component = new QQmlComponent(m_view->engine(), m_view.get());
    component->setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                       "Item { width: 360; height: 200; Theme.platform: Theme.Android\n"
                       "Item { objectName: \"other\"; focus: "
                               + QByteArray(focused && !scoped ? "false" : "true")
                               + " }\n"
                               + QByteArray(scoped ? "FocusScope" : "Item")
                               + " { objectName: \"scope\"\n"
                                 "TextField { objectName: \"field\"; width: 280; text: \"Input text\"\n"
                                 "selectAllOnFocus: true; focus: "
                               + QByteArray(focused ? "true" : "false")
                               + " } }\n"
                                 "T.Popup { objectName: \"popup\"; focus: true\n"
                                 "contentItem: Item { focus: true } } }",
                       QUrl());
    auto *root = qobject_cast<QQuickItem *>(component->create());
    QVERIFY2(root, qPrintable(component->errorString()));
    m_view->setContent(QUrl(), component, root);
    m_field = root->findChild<QQuickItem *>(QStringLiteral("field"));
    m_other = root->findChild<QQuickItem *>(QStringLiteral("other"));
    m_scope = root->findChild<QQuickItem *>(QStringLiteral("scope"));
    QVERIFY(m_field && m_other && m_scope);
    QVERIFY(!m_field->hasActiveFocus());
}

void tst_WindowFocus::focusWithTheWindow_data()
{
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<Qt::FocusReason>("reason");
    const QByteArray ways[] = { "opens", "comes back", "comes back from its dialog", "moved into it",
                                "given while away", "its scope focused while away" };
    for (const QByteArray &way : ways) {
        QTest::newRow((way + ", other reason").constData()) << way << Qt::OtherFocusReason;
        QTest::newRow((way + ", window reason").constData()) << way << Qt::ActiveWindowFocusReason;
    }
    // Qt gives the item the active focus at once then (qquickdeliveryagent.cpp:379-385)
    QTest::newRow("given with no window active, other reason")
            << QByteArray("no window") << Qt::OtherFocusReason;
}

void tst_WindowFocus::focusWithTheWindow()
{
    QFETCH(QByteArray, way);
    QFETCH(Qt::FocusReason, reason);
    const bool scoped = way == "its scope focused while away";
    load(way == "opens" || scoped, scoped);
    if (QTest::currentTestFailed())
        return;
    if (way == "opens") {
        activate(m_view.get(), reason);
    } else if (way == "no window") {
        m_field->forceActiveFocus(reason);
        QVERIFY(m_field->hasActiveFocus());
        QCOMPARE(selected(), QString());
        activate(m_view.get(), reason);
    } else if (way == "given while away" || scoped) {
        activate(m_view.get(), reason);
        QVERIFY(m_other->hasActiveFocus());
        activate(m_second.get(), reason);
        (scoped ? m_scope : m_field)->forceActiveFocus();
        QVERIFY(!m_field->hasActiveFocus());
        activate(m_view.get(), reason);
    } else {
        if (way == "comes back from its dialog")
            m_second->setTransientParent(m_view.get());
        activate(m_view.get(), reason);
        // as a press gives it, which selects nothing
        m_field->forceActiveFocus(Qt::MouseFocusReason);
        QVERIFY(m_field->hasActiveFocus());
        if (way == "moved into it") {
            m_field->setParentItem(m_second->contentItem());
            QVERIFY(!m_field->hasActiveFocus());
            activate(m_second.get(), reason);
        } else {
            activate(m_second.get(), reason);
            QVERIFY(!m_field->hasActiveFocus());
            activate(m_view.get(), reason);
        }
    }
    QVERIFY(m_field->hasActiveFocus());
    QCOMPARE(selected(), QString());
}

void tst_WindowFocus::focusInTheWindow_data()
{
    QTest::addColumn<QByteArray>("way");
    const QByteArray ways[] = { "the app", "a closing popup", "elsewhere while away",
                                "moved into the active window", "again after the window's",
                                "in a scope without the focus", "in a scope, by the tab key",
                                "by the tab key with the window" };
    for (const QByteArray &way : ways)
        QTest::newRow(way.constData()) << way;
}

// Every other focus selects it, also after one that came with the window, and so does the tab
// key's that comes with it: QQuickWidget::focusInEvent gives the content item the focus last
// (qquickwidget.cpp:1766-1788)
void tst_WindowFocus::focusInTheWindow()
{
    QFETCH(QByteArray, way);
    const bool scoped = way.startsWith("in a scope");
    load(scoped, scoped);
    if (QTest::currentTestFailed())
        return;
    activate(m_view.get(), Qt::OtherFocusReason);
    QVERIFY(m_other->hasActiveFocus());
    if (way == "the app") {
        m_field->forceActiveFocus();
    } else if (way == "a closing popup") {
        m_field->forceActiveFocus(Qt::MouseFocusReason);
        QCOMPARE(selected(), QString());
        auto *popup = m_view->rootObject()->findChild<QObject *>(QStringLiteral("popup"));
        QVERIFY(popup);
        QMetaObject::invokeMethod(popup, "open");
        QTRY_VERIFY(!m_field->hasActiveFocus());
        QMetaObject::invokeMethod(popup, "close");
        QTRY_VERIFY(m_field->hasActiveFocus());
    } else if (way == "elsewhere while away") {
        m_field->forceActiveFocus(Qt::MouseFocusReason);
        activate(m_second.get(), Qt::OtherFocusReason);
        m_other->forceActiveFocus();
        activate(m_view.get(), Qt::OtherFocusReason);
        QVERIFY(m_other->hasActiveFocus());
        m_field->forceActiveFocus();
    } else if (way == "again after the window's") {
        m_field->forceActiveFocus(Qt::MouseFocusReason);
        activate(m_second.get(), Qt::OtherFocusReason);
        activate(m_view.get(), Qt::OtherFocusReason);
        QVERIFY(m_field->hasActiveFocus());
        QCOMPARE(selected(), QString());
        m_other->forceActiveFocus();
        QVERIFY(!m_field->hasActiveFocus());
        m_field->forceActiveFocus();
    } else if (scoped) {
        m_scope->forceActiveFocus(way.endsWith("tab key") ? Qt::TabFocusReason : Qt::OtherFocusReason);
    } else if (way == "by the tab key with the window") {
        activate(m_second.get(), Qt::OtherFocusReason);
        m_field->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(!m_field->hasActiveFocus());
        activate(m_view.get(), Qt::TabFocusReason);
    } else {
        m_field->setParentItem(m_second->contentItem());
        m_field->setFocus(true);
        QVERIFY(!m_field->hasActiveFocus());
        // the window's own focus is free for it
        m_other->setFocus(false);
        m_field->setParentItem(m_view->rootObject());
    }
    QVERIFY(m_field->hasActiveFocus());
    QCOMPARE(selected(), QStringLiteral("Input text"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_WindowFocus test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_windowfocus.moc"
