// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the constants below are those of its class
// Durations (generated/motion_defaults_m3.g.dart), with the same names.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton Durations: the durations of Material 3, in milliseconds, as the duration
// of a QML animation takes them:
//
//     NumberAnimation { duration: Durations.medium2 }
//
// C++ code reads the same constants: Material3::Durations::medium2.
class Durations : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int short1 MEMBER short1 CONSTANT FINAL)
    Q_PROPERTY(int short2 MEMBER short2 CONSTANT FINAL)
    Q_PROPERTY(int short3 MEMBER short3 CONSTANT FINAL)
    Q_PROPERTY(int short4 MEMBER short4 CONSTANT FINAL)
    Q_PROPERTY(int medium1 MEMBER medium1 CONSTANT FINAL)
    Q_PROPERTY(int medium2 MEMBER medium2 CONSTANT FINAL)
    Q_PROPERTY(int medium3 MEMBER medium3 CONSTANT FINAL)
    Q_PROPERTY(int medium4 MEMBER medium4 CONSTANT FINAL)
    Q_PROPERTY(int long1 MEMBER long1 CONSTANT FINAL)
    Q_PROPERTY(int long2 MEMBER long2 CONSTANT FINAL)
    Q_PROPERTY(int long3 MEMBER long3 CONSTANT FINAL)
    Q_PROPERTY(int long4 MEMBER long4 CONSTANT FINAL)
    Q_PROPERTY(int extralong1 MEMBER extralong1 CONSTANT FINAL)
    Q_PROPERTY(int extralong2 MEMBER extralong2 CONSTANT FINAL)
    Q_PROPERTY(int extralong3 MEMBER extralong3 CONSTANT FINAL)
    Q_PROPERTY(int extralong4 MEMBER extralong4 CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    static constexpr int short1 = 50; // motion_defaults_m3.g.dart:23
    static constexpr int short2 = 100; // motion_defaults_m3.g.dart:31
    static constexpr int short3 = 150; // motion_defaults_m3.g.dart:39
    static constexpr int short4 = 200; // motion_defaults_m3.g.dart:47
    static constexpr int medium1 = 250; // motion_defaults_m3.g.dart:55
    static constexpr int medium2 = 300; // motion_defaults_m3.g.dart:63
    static constexpr int medium3 = 350; // motion_defaults_m3.g.dart:71
    static constexpr int medium4 = 400; // motion_defaults_m3.g.dart:79
    static constexpr int long1 = 450; // motion_defaults_m3.g.dart:87
    static constexpr int long2 = 500; // motion_defaults_m3.g.dart:95
    static constexpr int long3 = 550; // motion_defaults_m3.g.dart:103
    static constexpr int long4 = 600; // motion_defaults_m3.g.dart:111
    static constexpr int extralong1 = 700; // motion_defaults_m3.g.dart:119
    static constexpr int extralong2 = 800; // motion_defaults_m3.g.dart:127
    static constexpr int extralong3 = 900; // motion_defaults_m3.g.dart:135
    static constexpr int extralong4 = 1000; // motion_defaults_m3.g.dart:143
};

} // namespace Material3
