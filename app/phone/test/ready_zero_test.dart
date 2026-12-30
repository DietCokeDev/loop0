import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:loop0/loop0.dart';
import 'package:loop0_app/model/app_model.dart';
import 'package:loop0_app/model/demo_radio.dart';
import 'package:loop0_app/model/history.dart';
import 'package:loop0_app/model/store.dart';
import 'package:loop0_app/screens/ready.dart';
import 'package:material_ui/material_ui.dart';

import 'walk.dart';

/// A Ready score of 0 is a score: its day has a bar in the week, like every other day (#22).
int time(double hour) => unixOf(DateTime(2026, 12, 23, 0, (hour * 60).round()));

/// nine usual nights, then a short one with a fast heart and hardly any variability
List<LogRecord> log() {
  final start = time(-240), n = (time(18.5) - start) ~/ 60;
  return [
    for (var i = 0; i < n; i++)
      () {
        final t = start + 60 * i, last = t > time(-12);
        final asleep = last ? t >= time(2) && t < time(5) : [for (var d = -9; d < 0; d++) d * 24.0].any((h) => t >= time(h - 1) && t < time(h + 6));
        return LogRecord(
          index: i,
          time: t,
          hrX10: (asleep ? (last ? 800 : 520) : 850) + 6 * (i ~/ 12 % 9) + i % 7,
          rmssdMs: last ? 8 : 45,
          tempC100: 3340,
          steps: 0,
          confidence: 90,
          flags: Flag.worn | (asleep ? Flag.asleep : Flag.moving),
        );
      }(),
  ];
}

void main() {
  testWidgets('a Ready score of 0 has a bar', (t) async {
    final s = Store(Directory.systemTemp.createTempSync('loop0_zero'));
    late AppModel m;
    await t.runAsync(() async {
      await s.load();
      await s.add(log(), now: time(19));
      m = AppModel(radio: DemoRadio(), store: s, clock: () => DateTime(2026, 12, 23, 18, 30), awake: (_) {});
    });
    addTearDown(m.dispose);
    expect(m.today.readyScore?.score, 0);
    await showScreen(t, m, const ReadyScreen(), 'ready-zero');
    final column = find.ancestor(of: find.text('0'), matching: find.byWidgetPredicate((w) => w is Column && w.children.length == 4));
    expect(column, findsOneWidget);
    final bar = find.descendant(of: column, matching: find.byType(Container));
    expect(t.getSize(bar).height, greaterThanOrEqualTo(3));
  });
}
