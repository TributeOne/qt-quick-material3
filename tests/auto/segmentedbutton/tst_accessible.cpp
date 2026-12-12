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

// The segmented button as assistive technology sees it. Qt Quick Controls gives a control
// its role and its name only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
class tst_SegmentedButtonAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void segments();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QQuickItem *segmentAt(QQuickItem *button, int index);

    QQuickView m_view;
};

void tst_SegmentedButtonAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_SegmentedButtonAccessible::create(const QByteArray &qml)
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

QQuickItem *tst_SegmentedButtonAccessible::segmentAt(QQuickItem *button, int index)
{
    QQuickItem *segment = nullptr;
    QMetaObject::invokeMethod(button, "itemAt", Q_RETURN_ARG(QQuickItem *, segment),
                              Q_ARG(int, index));
    return segment;
}

// Each segment is a button with its label as name, selected while it is selected and
// never checkable: the source wraps each segment's TextButton in Semantics with selected
// (segmented_button.dart:651-657), as the toggle of buttons/IconButton.qml does
void tst_SegmentedButtonAccessible::segments()
{
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton {\n"
            "    selected: [1]\n"
            "    ButtonSegment { label: \"Day\" }\n"
            "    ButtonSegment { label: \"Week\" }\n"
            "    ButtonSegment { label: \"Month\"; enabled: false }\n"
            "}");
    QVERIFY(button);
    const QStringList names { QStringLiteral("Day"), QStringLiteral("Week"),
                              QStringLiteral("Month") };
    for (int i = 0; i < 3; ++i) {
        QQuickItem *segment = segmentAt(button.get(), i);
        QVERIFY2(segment, qPrintable(names.at(i)));
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(segment);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QVERIFY(!interface->state().checkable);
        QVERIFY(!interface->state().checked);
        QCOMPARE(bool(interface->state().selected), i == 1);
        QCOMPARE(bool(interface->state().disabled), i == 2);
        QCOMPARE(bool(interface->state().focusable), i != 2);
        // neither the line of the label nor the check is an element beside the segment
        QCOMPARE(interface->childCount(), 0);
    }

    // the selection the app sets
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("selected"),
                                QVariant::fromValue(QList<int> { 0 })));
    QVERIFY(QAccessible::queryAccessibleInterface(segmentAt(button.get(), 0))->state().selected);
    QVERIFY(!QAccessible::queryAccessibleInterface(segmentAt(button.get(), 1))->state().selected);

    // the whole button disabled
    button->setEnabled(false);
    for (int i = 0; i < 3; ++i) {
        QAccessibleInterface *interface =
                QAccessible::queryAccessibleInterface(segmentAt(button.get(), i));
        QVERIFY(interface->state().disabled);
        QCOMPARE(interface->role(), QAccessible::Button);
    }
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SegmentedButtonAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
