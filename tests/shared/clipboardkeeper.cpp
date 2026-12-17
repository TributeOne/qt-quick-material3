// SPDX-License-Identifier: BSD-3-Clause

#include "clipboardkeeper.h"

#include <QtCore/QMimeData>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

using namespace Qt::StringLiterals;

ClipboardKeeper::ClipboardKeeper()
{
    const QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        m_reason = u"the platform has no clipboard"_s;
        return;
    }
    // An empty clipboard has no data at all; it is cleared again at the end.
    if (const QMimeData *data = clipboard->mimeData()) {
        const QStringList formats = data->formats();
        for (const QString &format : formats) {
            const QByteArray bytes = data->data(format);
            if (bytes.isEmpty()) {
                m_reason = u"the clipboard holds data of the format %1 that cannot be read, "
                            "so it could not be put back"_s.arg(format);
                m_saved.clear();
                return;
            }
            m_saved.append({ format, bytes });
        }
    }
    m_usable = true;
}

ClipboardKeeper::~ClipboardKeeper()
{
    restoreIfChanged();
}

bool ClipboardKeeper::apply(const QString &text)
{
    if (!m_usable)
        return false;
    QClipboard *clipboard = QGuiApplication::clipboard();
    m_changed = true;
    if (text.isEmpty())
        clipboard->clear();
    else
        clipboard->setText(text);
    const QMimeData *data = clipboard->mimeData();
    const bool taken = text.isEmpty() ? !data || data->formats().isEmpty()
                                      : clipboard->text() == text;
    if (!taken)
        restore();
    return taken;
}

void ClipboardKeeper::restoreIfChanged()
{
    if (!m_usable || !qGuiApp)
        return;
    if (!m_changed) {
        QList<QPair<QString, QByteArray>> now;
        if (const QMimeData *data = QGuiApplication::clipboard()->mimeData()) {
            const QStringList formats = data->formats();
            for (const QString &format : formats)
                now.append({ format, data->data(format) });
        }
        if (now == m_saved)
            return;
        m_changed = true;
    }
    restore();
}

void ClipboardKeeper::restore()
{
    if (!m_changed)
        return;
    m_changed = false;
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard)
        return;
    if (m_saved.isEmpty()) {
        clipboard->clear();
        return;
    }
    auto *data = new QMimeData;
    for (const auto &[format, bytes] : std::as_const(m_saved))
        data->setData(format, bytes);
    clipboard->setMimeData(data); // the clipboard owns it
}
