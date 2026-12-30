// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its AnimatedIcons
// (animated_icons/animated_icons_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The icons that an AnimatedIcon draws, the source's AnimatedIcons
// (animated_icons/animated_icons_data.dart:33-103):
//
//     AnimatedIcon { icon: AnimatedIcons.PlayPause; progress: player.playing ? 1 : 0 }
//
// The source has fourteen; here are the ones an app has needed. Another one is a name here
// and in tools/animated_icons/gen_animated_icons.py, which writes its data.
class AnimatedIcons : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("AnimatedIcons has the names of the animated icons.")

public:
    // First those of the source, in the order of ICONS in the generator
    enum Icon {
        PlayPause, // play_pause, :92: play at the progress 0, pause at 1
        // After those of the generator, what the source does not have (playpause.h)
        PlayPauseMorph, // the same ends; the triangle parts into the two bars without a turn
    };
    Q_ENUM(Icon)
};

} // namespace Material3
