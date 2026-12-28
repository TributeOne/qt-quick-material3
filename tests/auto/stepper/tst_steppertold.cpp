// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>

#include <memory>

// What a Stepper tells assistive technology: every header is a button named by what it shows
// (stepper.dart:501-517, 754-777), a disabled one is told as disabled, and the content and the
// controls are elements of their own.
class tst_StepperTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void told_data();
    void told();
    void disabled();
    void press();
    void ownDescription();
    void controls();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &more);

    QQuickView m_view;
};

static QObject *headerOf(QQuickItem *stepper, int index)
{
    QQuickItem *header = nullptr;
    QMetaObject::invokeMethod(stepper, "headerAt", Q_RETURN_ARG(QQuickItem *, header),
                              Q_ARG(int, index));
    return header;
}

static QAccessibleInterface *told(QObject *item)
{
    return QAccessible::queryAccessibleInterface(item);
}

void tst_StepperTold::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(600, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_StepperTold::create(const QByteArray &more)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Stepper { id: stepper; width: 600; property int tapped: -1\n"
                      "onStepTapped: step => stepper.tapped = step\n"
                      "Step { title: \"Title\"; subtitle: \"More\"; label: \"Label\" }\n"
                      "Step { title: \"Error\"; state: Step.Error }\n"
                      "Step { title: \"Done\"; state: Step.Complete }\n"
                      "Step { title: \"Off\"; state: Step.Disabled }\n"
                              + more + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_StepperTold::told_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("asOnIos");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("description");
    // a vertical one shows no label
    QTest::newRow("vertical") << QByteArray("Vertical") << false << "1\nTitle" << "More";
    QTest::newRow("vertical, iOS") << QByteArray("Vertical") << true << "1\nTitle\nMore" << "";
    QTest::newRow("horizontal") << QByteArray("Horizontal") << false << "1\nLabel\nTitle"
                                << "More";
    QTest::newRow("horizontal, iOS")
            << QByteArray("Horizontal") << true << "1\nLabel\nTitle\nMore" << "";
}

void tst_StepperTold::told()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, asOnIos);
    const auto stepper = create("type: Stepper." + type);
    QVERIFY(stepper);
    for (int i = 0; i < 4; ++i)
        headerOf(stepper.get(), i)->setProperty("toldAsOnIos", asOnIos);
    const auto *first = ::told(headerOf(stepper.get(), 0));
    QVERIFY(first);
    QCOMPARE(first->role(), QAccessible::Button);
    QTEST(first->text(QAccessible::Name), "name");
    QTEST(first->text(QAccessible::Description), "description");
    QCOMPARE(::told(headerOf(stepper.get(), 1))->text(QAccessible::Name), QString("!\nError"));
    QCOMPARE(::told(headerOf(stepper.get(), 2))->text(QAccessible::Name), QString("Done"));
}

void tst_StepperTold::disabled()
{
    const auto stepper = create("");
    QVERIFY(::told(headerOf(stepper.get(), 3))->state().disabled);
    QVERIFY(!::told(headerOf(stepper.get(), 0))->state().disabled);
}

void tst_StepperTold::press()
{
    const auto stepper = create("");
    ::told(headerOf(stepper.get(), 2))
            ->actionInterface()
            ->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(stepper->property("tapped").toInt(), 2);
}

void tst_StepperTold::ownDescription()
{
    const auto stepper = create("readonly property Item head: stepper.headerAt(0)\n"
                                "data: Binding { target: stepper.head.Accessible\n"
                                "property: \"description\"; value: \"current\" }");
    QVERIFY(stepper);
    QCOMPARE(::told(headerOf(stepper.get(), 0))->text(QAccessible::Description),
             QString("current"));
}

// material_localizations.dart:1194, 1188
void tst_StepperTold::controls()
{
    const auto stepper = create("");
    const auto *controls = stepper->property("controlsItem").value<QQuickItem *>();
    const auto name = [controls](const char *part) {
        return ::told(controls->property(part).value<QObject *>())->text(QAccessible::Name);
    };
    QCOMPARE(name("continueItem"), QString("Continue"));
    QCOMPARE(name("cancelItem"), QString("Cancel"));
}

QTEST_MAIN(tst_StepperTold)

#include "tst_steppertold.moc"
