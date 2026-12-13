// SPDX-License-Identifier: BSD-3-Clause
#include "motionclock.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QCoreApplication>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

// It belongs to the application, whose animations are over before it goes.
class MotionClock::Animation : public QAbstractAnimation
{
public:
    using QAbstractAnimation::QAbstractAnimation;

    static QPointer<Animation> &instance()
    {
        static QPointer<Animation> animation;
        return animation;
    }

    // until it is stopped
    int duration() const override { return -1; }

    void run(Client *client)
    {
        if (m_clients.contains(client))
            return;
        client->m_time = state() == Running ? currentTime() : 0;
        m_clients.append(client);
        if (state() != Running)
            start();
    }

    // Its place stays until the next tick, which may be going through the list now
    void forget(Client *client)
    {
        const qsizetype index = m_clients.indexOf(client);
        if (index >= 0)
            m_clients[index] = nullptr;
    }

protected:
    void updateCurrentTime(int time) override
    {
        // what a client tells can end another one, or begin its way
        for (qsizetype i = 0, count = m_clients.size(); i < count; ++i) {
            Client *client = m_clients.at(i);
            if (!client || client->m_time == time)
                continue;
            const int elapsed = time - client->m_time;
            client->m_time = time;
            client->advance(elapsed);
        }
        m_clients.removeIf([](const Client *client) { return !client || !client->isRunning(); });
        if (m_clients.isEmpty())
            stop();
    }

private:
    QList<Client *> m_clients;
};

MotionClock::Client::~Client()
{
    if (Animation *animation = Animation::instance())
        animation->forget(this);
}

void MotionClock::run(Client *client)
{
    QPointer<Animation> &animation = Animation::instance();
    if (!animation)
        animation = new Animation(QCoreApplication::instance());
    animation->run(client);
}

} // namespace Material3
