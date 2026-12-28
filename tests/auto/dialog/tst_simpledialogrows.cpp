// SPDX-License-Identifier: BSD-3-Clause
#include "dialog/simpledialogrows.h"
#include "gesture/nopointer.h"

#include <QtQuick/QQuickItem>
#include <QtTest/QTest>

#include <memory>

using Material3::NoPointer;
using Material3::SimpleDialogRows;

// The mask that keeps the pointer from the rows of a SimpleDialog that closes, and what is left of
// it on items that are the app's.
class tst_SimpleDialogRows : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void everyItemIsMasked();
    void ownMaskComesBack();
    void maskSetMeanwhileStays();
    void rowsThatGoLeaveNoMask();

private:
    // A row, what is in it, and one with a mask of the app's; none of them belongs to the rows
    std::unique_ptr<SimpleDialogRows> m_rows;
    std::unique_ptr<QQuickItem> m_row;
    std::unique_ptr<QQuickItem> m_inner;
    std::unique_ptr<QQuickItem> m_masked;
    std::unique_ptr<QObject> m_own;
};

// Whether Qt would find the item at a point in it
static bool isFound(const QQuickItem *item)
{
    bool found = false;
    QObject *mask = item->containmentMask();
    if (!mask)
        return item->contains({ 1, 1 });
    QMetaObject::invokeMethod(mask, "contains", Q_RETURN_ARG(bool, found),
                              Q_ARG(QPointF, QPointF(1, 1)));
    return found;
}

void tst_SimpleDialogRows::init()
{
    m_rows = std::make_unique<SimpleDialogRows>();
    // its rows get its width
    m_rows->setWidth(10);
    m_row = std::make_unique<QQuickItem>();
    m_inner = std::make_unique<QQuickItem>();
    m_masked = std::make_unique<QQuickItem>();
    // an item is a mask too: it has contains()
    m_own = std::make_unique<QQuickItem>();
    for (QQuickItem *item : { m_row.get(), m_inner.get(), m_masked.get() })
        item->setSize({ 10, 10 });
    m_row->setParentItem(m_rows.get());
    m_inner->setParentItem(m_row.get());
    m_masked->setParentItem(m_rows.get());
    m_masked->setContainmentMask(m_own.get());
}

void tst_SimpleDialogRows::cleanup()
{
    m_rows.reset();
    m_inner.reset();
    m_row.reset();
    m_masked.reset();
    m_own.reset();
}

void tst_SimpleDialogRows::everyItemIsMasked()
{
    NoPointer mask;
    QVERIFY(isFound(m_row.get()));
    QVERIFY(isFound(m_inner.get()));
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(&mask));
    QVERIFY(!isFound(m_row.get()));
    QVERIFY(!isFound(m_inner.get()));
    QVERIFY(!isFound(m_masked.get()));
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(nullptr));
}

void tst_SimpleDialogRows::ownMaskComesBack()
{
    NoPointer mask;
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(&mask));
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(nullptr));
    QVERIFY(!m_row->containmentMask());
    QVERIFY(!m_inner->containmentMask());
    QCOMPARE(m_masked->containmentMask(), m_own.get());
}

// An app that sets a mask while the dialog closes keeps it
void tst_SimpleDialogRows::maskSetMeanwhileStays()
{
    NoPointer mask;
    QQuickItem meanwhile;
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(&mask));
    m_row->setContainmentMask(&meanwhile);
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(nullptr));
    QCOMPARE(m_row->containmentMask(), &meanwhile);
    QVERIFY(!m_inner->containmentMask());
    m_row->setContainmentMask(nullptr);
}

// A dialog that is destroyed while it closes: items of the app that live on can be pressed again
void tst_SimpleDialogRows::rowsThatGoLeaveNoMask()
{
    NoPointer mask;
    m_rows->setProperty("mask", QVariant::fromValue<QObject *>(&mask));
    m_rows.reset();
    QVERIFY(!m_row->containmentMask());
    QVERIFY(!m_inner->containmentMask());
    QCOMPARE(m_masked->containmentMask(), m_own.get());
}

QTEST_MAIN(tst_SimpleDialogRows)
#include "tst_simpledialogrows.moc"
