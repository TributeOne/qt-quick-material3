// SPDX-License-Identifier: BSD-3-Clause
// Writes what the original gives for a list of springs at a list of times: the framework's
// SpringSimulation (flutter: physics/spring_simulation.dart) with the springs of the Material
// library's class Springs (generated/motion_defaults_m3e.g.dart) and some others. Nothing of
// the original is repeated here: the program only calls it. The output,
// build/spring_reference.txt, is the reference the C++ port is tested against
// (tests/auto/spring/tst_springsimulation.cpp); see README.md.
//
// A test file because the framework's library physics needs the engine's dart:ui, which
// plain Dart does not have: it is run by `flutter test`.

import 'dart:io';

import 'package:flutter/physics.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

class Case {
  const Case(
    this.name,
    this.spring, {
    this.start = 0.0,
    this.end = 1.0,
    this.velocity = 0.0,
    this.snapToEnd = false,
  });

  final String name;
  final SpringDescription spring;
  final double start;
  final double end;
  final double velocity;
  final bool snapToEnd;

  SpringSimulation simulation() =>
      SpringSimulation(spring, start, end, velocity, snapToEnd: snapToEnd);
}

const Map<String, SpringDescription> tokens = <String, SpringDescription>{
  'standardDefaultSpatial': Springs.standardDefaultSpatial,
  'standardFastSpatial': Springs.standardFastSpatial,
  'standardSlowSpatial': Springs.standardSlowSpatial,
  'standardDefaultEffects': Springs.standardDefaultEffects,
  'standardFastEffects': Springs.standardFastEffects,
  'standardSlowEffects': Springs.standardSlowEffects,
  'expressiveDefaultSpatial': Springs.expressiveDefaultSpatial,
  'expressiveFastSpatial': Springs.expressiveFastSpatial,
  'expressiveSlowSpatial': Springs.expressiveSlowSpatial,
  'expressiveDefaultEffects': Springs.expressiveDefaultEffects,
  'expressiveFastEffects': Springs.expressiveFastEffects,
  'expressiveSlowEffects': Springs.expressiveSlowEffects,
};

// Seconds. The first steps of a frame at 120 and at 60 frames a second, then the way and the
// rest.
const List<double> times = <double>[
  0.0,
  0.001,
  0.008,
  0.016,
  0.05,
  0.1,
  0.15,
  0.2,
  0.3,
  0.4,
  0.5,
  0.75,
  1.0,
  1.5,
  2.0, //
];

// Where a simulation that is on its way is given another end
const double retargetTime = 0.1;

String typeName(SpringType type) => switch (type) {
  SpringType.criticallyDamped => 'CriticallyDamped',
  SpringType.underDamped => 'UnderDamped',
  SpringType.overDamped => 'OverDamped',
};

// A row of a table in C++, broken where a line of the test would pass 100 columns
String row(List<Object> fields) {
  const indent = '        ';
  final lines = <String>[];
  var line = '$indent{';
  for (var i = 0; i < fields.length; ++i) {
    final String field = '${fields[i]}${i + 1 < fields.length ? ',' : ' },'}';
    if (line.length + 1 + field.length > 100) {
      lines.add(line);
      line = '$indent ';
    }
    line = '$line $field';
  }
  lines.add(line);
  return lines.join('\n');
}

// The first whole millisecond at which the simulation is done, -1: none in ten seconds
int firstDone(SpringSimulation simulation) {
  for (var ms = 0; ms <= 10000; ++ms) {
    if (simulation.isDone(ms / 1000)) {
      return ms;
    }
  }
  return -1;
}

void main() {
  test('writes the reference of the spring simulation', () {
    final cases = <Case>[
      // every token from 0 to 1 at rest
      for (final MapEntry<String, SpringDescription> token in tokens.entries)
        Case(token.key, token.value),
      // with a velocity at the start, towards the end and away from it
      const Case(
        'fast spatial pushed',
        Springs.expressiveFastSpatial,
        velocity: 5.0,
      ),
      const Case(
        'default effects pulled back',
        Springs.standardDefaultEffects,
        velocity: -3.0,
      ),
      const Case(
        'slow effects pushed',
        Springs.standardSlowEffects,
        velocity: 2.0,
      ),
      // the other direction, and other ends than 0 and 1
      const Case(
        'default spatial back',
        Springs.expressiveDefaultSpatial,
        start: 1.0,
        end: 0.0,
      ),
      const Case(
        'slow spatial far',
        Springs.standardSlowSpatial,
        start: 100.0,
        end: -50.0,
        velocity: 40.0,
      ),
      const Case(
        'fast effects back',
        Springs.expressiveFastEffects,
        start: 1.0,
        end: 0.0,
      ),
      // snapToEnd: the end itself and no velocity once it is done
      const Case(
        'fast spatial snapping',
        Springs.expressiveFastSpatial,
        snapToEnd: true,
      ),
      const Case(
        'default effects snapping',
        Springs.standardDefaultEffects,
        snapToEnd: true,
      ),
      // another mass than 1, one of each kind (the second: 40 * 40 - 4 * 4 * 100 = 0)
      const Case(
        'heavy under',
        SpringDescription(mass: 2.0, stiffness: 300.0, damping: 10.0),
      ),
      const Case(
        'heavy critical',
        SpringDescription(mass: 4.0, stiffness: 100.0, damping: 40.0),
      ),
      const Case(
        'heavy over',
        SpringDescription(mass: 3.0, stiffness: 100.0, damping: 80.0),
        velocity: -1.5,
      ),
      // SpringDescription.withDampingRatio
      Case(
        'ratio 0.9',
        SpringDescription.withDampingRatio(
          mass: 1.0,
          stiffness: 700.0,
          ratio: 0.9,
        ),
      ),
      Case(
        'ratio default',
        SpringDescription.withDampingRatio(mass: 2.5, stiffness: 180.0),
      ),
      Case(
        'ratio 1.4',
        SpringDescription.withDampingRatio(
          mass: 0.5,
          stiffness: 420.0,
          ratio: 1.4,
        ),
      ),
    ];
    // on its way from 0 to 1, each token is given the end 0 (back) and the end 2 (further),
    // from where it is and with the velocity it has
    for (final MapEntry<String, SpringDescription> token in tokens.entries) {
      final first = SpringSimulation(token.value, 0.0, 1.0, 0.0);
      for (final (String word, double end) in <(String, double)>[
        ('back', 0.0),
        ('further', 2.0),
      ]) {
        cases.add(
          Case(
            '${token.key} retargeted $word',
            token.value,
            start: first.x(retargetTime),
            end: end,
            velocity: first.dx(retargetTime),
          ),
        );
      }
    }

    final out = StringBuffer();
    out.writeln('        // spring_reference: cases begin');
    for (final c in cases) {
      final SpringSimulation simulation = c.simulation();
      out.writeln(
        row(<Object>[
          '"${c.name}"',
          c.spring.mass,
          c.spring.stiffness,
          c.spring.damping,
          c.start,
          c.end,
          c.velocity,
          c.snapToEnd,
          'SpringSimulation::${typeName(simulation.type)}',
          firstDone(simulation),
        ]),
      );
    }
    out.writeln('        // spring_reference: cases end');
    out.writeln('        // spring_reference: samples begin');
    for (final c in cases) {
      final SpringSimulation simulation = c.simulation();
      for (final double time in times) {
        out.writeln(
          row(<Object>[
            '"${c.name}"',
            time,
            simulation.x(time),
            simulation.dx(time),
            simulation.isDone(time),
          ]),
        );
      }
    }
    out.writeln('        // spring_reference: samples end');
    // The number the kind of a spring is chosen by, as the source computes it
    // (flutter: physics/spring_simulation.dart:291)
    out.writeln('        // spring_reference: discriminants begin');
    for (final MapEntry<String, SpringDescription> token in tokens.entries) {
      final SpringDescription s = token.value;
      out.writeln(
        row(<Object>[
          '"${token.key}"',
          s.damping * s.damping - 4 * s.mass * s.stiffness,
        ]),
      );
    }
    out.writeln('        // spring_reference: discriminants end');

    final file = File('build/spring_reference.txt');
    file.parent.createSync(recursive: true);
    file.writeAsStringSync(out.toString());
  });
}
