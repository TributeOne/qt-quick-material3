// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/composedtext.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>
#include <QtCore/QPointer>

#include <algorithm>
#include <utility>

namespace Material3 {

void (*ComposedText::commitOnPlatform)() = [] { QGuiApplication::inputMethod()->commit(); };
bool (*ComposedText::tapDropsWord)() = [] {
#ifdef Q_OS_IOS
    return true;
#else
    return false;
#endif
};

static bool committingTapped = false;

// Whether the event sets the cursor and nothing else, as the loupe's does. The one that deletes the
// last letter of a word has a format instead (qiostextresponder.mm:778-792).
static bool setsCursorOnly(const QInputMethodEvent *event)
{
    const QList<QInputMethodEvent::Attribute> &attributes = event->attributes();
    return event->commitString().isEmpty() && event->preeditString().isEmpty()
            && event->replacementLength() == 0 && !attributes.isEmpty()
            && std::all_of(attributes.begin(), attributes.end(), [](const auto &attribute) {
                   return attribute.type == QInputMethodEvent::Selection;
               });
}

// Commits the word of its parent, a text input, before that has the release of a tap, or the place
// of the loupe, and gives it a word that arrives once
class ComposedWord : public QObject
{
public:
    explicit ComposedWord(QObject *input) : QObject(input) { input->installEventFilter(this); }

    // Has the platform commit the word, and the input take it when the platform is done with it.
    // False if the input is gone then.
    bool commit(bool tapped)
    {
        if (m_committing)
            return true;
        const QPointer<ComposedWord> self = this;
        m_word.clear();
        m_committing = true;
        ComposedText::commitOnPlatform();
        if (!self)
            return false;
        m_committing = false;
        if (m_word.isEmpty())
            return true;
        QInputMethodEvent arrives;
        arrives.setCommitString(m_word);
        const bool outer = std::exchange(committingTapped, tapped);
        QCoreApplication::sendEvent(parent(), &arrives);
        committingTapped = outer;
        // what the app does with the text may have deleted the field
        return self;
    }

protected:
    bool eventFilter(QObject *input, QEvent *event) override
    {
        // The word is held back until the platform is done with it: where it moves the focus on, Qt
        // has the platform commit once more, and iOS would still have it (6.11.3:
        // qquickdeliveryagent.cpp:458, qiostextresponder.mm:796-806) and give it to this field
        // again, and to the next one (measured in the simulator of iOS 17.5)
        if (m_committing && event->type() == QEvent::InputMethod) {
            // the first one: the field has not got it yet, for which iOS may send it again
            if (m_word.isEmpty())
                m_word = static_cast<QInputMethodEvent *>(event)->commitString();
            return true;
        }
        const QPointer<ComposedWord> self = this;
        if (event->type() == QEvent::InputMethod) {
            const QString word = static_cast<QInputMethodEvent *>(event)->commitString();
            if (!word.isEmpty()) {
                // the same word once more, while the field still takes it
                if (word == m_arriving)
                    return true;
                const QString outer = std::exchange(m_arriving, word);
                input->event(event);
                // what the app does with the text may have deleted the field
                if (self)
                    m_arriving = outer;
                return true;
            }
        }
        const bool ends = event->type() == QEvent::MouseButtonRelease
                || (event->type() == QEvent::InputMethod
                    && setsCursorOnly(static_cast<QInputMethodEvent *>(event)));
        if (!ends || QGuiApplication::focusObject() != input
            || input->property("preeditText").toString().isEmpty())
            return false;
        return !commit(true);
    }

private:
    bool m_committing = false;
    QString m_word;
    QString m_arriving;
};

ComposedText::ComposedText(QObject *parent) : QObject(parent) { }

void ComposedText::commit()
{
    QObject *input = QGuiApplication::focusObject();
    if (!input)
        return;
    QInputMethodQueryEvent query(Qt::ImEnabled);
    QCoreApplication::sendEvent(input, &query);
    if (!query.value(Qt::ImEnabled).toBool())
        return;
    // the field takes the word when the platform is done with it here too
    const QObjectList &children = input->children();
    for (QObject *child : children) {
        if (auto *word = dynamic_cast<ComposedWord *>(child)) {
            word->commit(false);
            return;
        }
    }
    commitOnPlatform();
}

void ComposedText::keepWord(QObject *input)
{
    if (input && tapDropsWord())
        new ComposedWord(input);
}

bool ComposedText::isTapped()
{
    return committingTapped;
}

} // namespace Material3
