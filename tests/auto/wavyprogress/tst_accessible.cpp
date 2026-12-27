// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The wavy progress indicators as assistive technology sees them: a progress bar with its
// value and its range (compose material3: WavyProgressIndicator.kt:115-120, 308-317), and,
// indeterminate, an indicator without a value (WavyProgressIndicator.kt:215, 368); one
// element, without children and without a stop of the keyboard. Qt Quick Controls gives a
// control its role only while accessibility is in use, so this is a program of its own that
// switches it on before anything is loaded.
class tst_WavyProgressAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void progressBarWithItsValue_data();
    void progressBarWithItsValue();
    void indeterminateIsAnIndicator_data();
    void indeterminateIsAnIndicator();
    void namedByTheApp();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_WavyProgressAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_WavyProgressAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_WavyProgressAccessible::progressBarWithItsValue_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QByteArray>("more");

    for (const char *type : { "LinearWavyProgressIndicator", "CircularWavyProgressIndicator" }) {
        QTest::addRow("%s", type) << QByteArray(type) << QByteArray();
        QTest::addRow("%s, expressive", type)
                << QByteArray(type)
                << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ");
    }
}

void tst_WavyProgressAccessible::progressBarWithItsValue()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, more);

    const std::unique_ptr<QQuickItem> indicator =
            create(type + " { " + more + "from: 0; to: 200; value: 50 }");
    QVERIFY(indicator);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(indicator.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ProgressBar);
    QVERIFY(!interface->state().focusable);
    QVERIFY(!interface->state().disabled);
    // neither the track nor the wave nor the stop indicator is an element beside it
    QCOMPARE(interface->childCount(), 0);
    QAccessibleValueInterface *value = interface->valueInterface();
    QVERIFY(value);
    QCOMPARE(value->currentValue().toDouble(), 50.0);
    QCOMPARE(value->minimumValue().toDouble(), 0.0);
    QCOMPARE(value->maximumValue().toDouble(), 200.0);

    QVERIFY(QQmlProperty::write(indicator.get(), QStringLiteral("value"), 180.0));
    QCOMPARE(value->currentValue().toDouble(), 180.0);
    // beyond its range it is the end of it, as the origin tells a progress within 0..1
    QVERIFY(QQmlProperty::write(indicator.get(), QStringLiteral("value"), 500.0));
    QCOMPARE(value->currentValue().toDouble(), 200.0);

    // no stop of the keyboard focus
    QVERIFY(!indicator->activeFocusOnTab());
}

void tst_WavyProgressAccessible::indeterminateIsAnIndicator_data()
{
    progressBarWithItsValue_data();
}

void tst_WavyProgressAccessible::indeterminateIsAnIndicator()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, more);

    const std::unique_ptr<QQuickItem> indicator =
            create(type + " { " + more + "indeterminate: true }");
    QVERIFY(indicator);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(indicator.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Indicator);
    QVERIFY(!interface->state().focusable);
    QVERIFY(!interface->valueInterface());
    QCOMPARE(interface->childCount(), 0);

    // with a value again it is a progress bar
    QVERIFY(QQmlProperty::write(indicator.get(), QStringLiteral("indeterminate"), false));
    interface = QAccessible::queryAccessibleInterface(indicator.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ProgressBar);
    QVERIFY(interface->valueInterface());
}

// The origin gives its indicators no name; an app does
void tst_WavyProgressAccessible::namedByTheApp()
{
    const std::unique_ptr<QQuickItem> indicator =
            create("LinearWavyProgressIndicator { value: 0.3; Accessible.name: \"Upload\" }");
    QVERIFY(indicator);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(indicator.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Upload"));
    const std::unique_ptr<QQuickItem> unnamed = create("CircularWavyProgressIndicator { }");
    QVERIFY(unnamed);
    QCOMPARE(QAccessible::queryAccessibleInterface(unnamed.get())->text(QAccessible::Name),
             QString());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_WavyProgressAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
