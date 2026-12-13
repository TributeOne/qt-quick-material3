// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/qglobal.h>

namespace Material3 {

// The one clock of small motions, and nothing an app uses. It is one animation of the program
// for all of them, made with the first movement, and it runs only while something moves: what
// is at rest has no clock, and choosing another radio button moves two of them with one.
class MotionClock
{
public:
    // What moves by the clock. It may go at any time, also while it is moved.
    class Client
    {
    public:
        Client() = default;
        virtual ~Client();

    private:
        Q_DISABLE_COPY_MOVE(Client)
        friend class MotionClock;

        // The time since the last call, or since run()
        virtual void advance(double milliseconds) = 0;
        virtual bool isRunning() const = 0;

        // The time of the clock this has been moved to, while it moves
        int m_time = 0;
    };

    // Moves the client until it is no longer running; without effect while it is moved already
    static void run(Client *client);

private:
    class Animation;
};

} // namespace Material3
