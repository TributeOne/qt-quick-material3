// SPDX-License-Identifier: BSD-3-Clause
// The QML engine collects its garbage in one go, in every program that links
// material3_wholecollection (wholecollection.cmake).
//
// Since Qt 6.8 the collector marks what is in use in steps, between events, and an object that
// gets another parent meanwhile can be missed: its QML functions and properties are gone
// ("Cannot find member data", "... is not a function"). QTBUG-152364, fixed in Qt 6.12.2.
// The variable is Qt's switch for it (Qt QML, "Memory Management in the JavaScript Engine").
// An engine reads it as it is made, so it is set before main(): then a program that is started
// by hand has it too. A value set from outside stays, for looking at the fault itself
// (docs/using.md).
#include <QtCore/QByteArrayView>
#include <QtCore/QtEnvironmentVariables>

#if QT_VERSION < QT_VERSION_CHECK(6, 12, 2)
[[maybe_unused]] static const bool wholeCollection =
    qEnvironmentVariableIsSet("QV4_GC_TIMELIMIT") || qputenv("QV4_GC_TIMELIMIT", "0");
#endif
