# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the measure files and their comparison."""

import copy
import json
import os
import tempfile
import unittest

from m3compare.measures import (
    MeasureTolerances, Rect, compare_measures, load_measures, parse_measures)


def sample():
    return {
        "schema": 1,
        "scene": "filled_button/label",
        "state": "enabled",
        "platform": "macos",
        "theme": "light",
        "size": [240, 120],
        "dpr": 2,
        "parts": {
            "container": {"kind": "surface", "rect": [72.0, 40.0, 96.0, 40.0]},
            "label": {"kind": "text", "rect": [96.0, 50.0, 48.0, 20.0], "baseline": 65.0},
            "icon": {"kind": "icon", "rect": [80.0, 51.0, 18.0, 18.0]},
        },
    }


def changed(part, field, delta):
    """The sample with one field of one part moved by delta."""
    data = sample()
    if field == "baseline":
        data["parts"][part]["baseline"] += delta
    else:
        data["parts"][part]["rect"]["xywh".index(field)] += delta
    return parse_measures(data)


def by_name(results):
    return {result.name: result for result in results}


class LoadTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)

    def write(self, data):
        path = os.path.join(self.dir.name, "scene.json")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(data if isinstance(data, str) else json.dumps(data))
        return path

    def test_loads_a_file(self):
        measures = load_measures(self.write(sample()))
        self.assertEqual(measures.scene, "filled_button/label")
        self.assertEqual(measures.state, "enabled")
        self.assertEqual(measures.platform, "macos")
        self.assertEqual(measures.theme, "light")
        self.assertEqual(measures.size, (240, 120))
        self.assertEqual(measures.dpr, 2)
        self.assertEqual(measures.font, "roboto")
        self.assertEqual(list(measures.parts), ["container", "label", "icon"])
        label = measures.parts["label"]
        self.assertEqual((label.name, label.kind), ("label", "text"))
        self.assertEqual(label.rect, Rect(96.0, 50.0, 48.0, 20.0))
        self.assertEqual(label.baseline, 65.0)
        self.assertIsNone(measures.parts["container"].baseline)

    def test_baseline_is_optional_and_unknown_keys_are_ignored(self):
        data = sample()
        del data["parts"]["label"]["baseline"]
        data["source"] = {"toolkit": "reference", "version": "3.41"}
        data["parts"]["label"]["font"] = "Roboto"
        measures = load_measures(self.write(data))
        self.assertIsNone(measures.parts["label"].baseline)

    def test_font_defaults_to_roboto_and_can_be_system(self):
        data = sample()
        self.assertEqual(load_measures(self.write(data)).font, "roboto")
        data["font"] = "roboto"
        self.assertEqual(load_measures(self.write(data)).font, "roboto")
        data["font"] = "system"
        self.assertEqual(load_measures(self.write(data)).font, "system")

    def test_rejects_an_invalid_font(self):
        for value in ("arial", "", 3, None):
            with self.subTest(value=value):
                data = sample()
                data["font"] = value
                self.assert_invalid(data, "font")

    def assert_invalid(self, data, field):
        path = self.write(data)
        with self.assertRaises(ValueError) as caught:
            load_measures(path)
        message = str(caught.exception)
        self.assertIn(path, message)
        self.assertIn(field, message)

    def test_names_the_file_for_broken_json(self):
        self.assert_invalid("{not json", "JSON")

    def test_rejects_a_top_level_that_is_no_object(self):
        self.assert_invalid([1], "object")

    def test_rejects_another_schema(self):
        data = sample()
        data["schema"] = 2
        self.assert_invalid(data, "schema")

    def test_rejects_missing_and_mistyped_identity_fields(self):
        for field in ("schema", "scene", "state", "platform", "theme", "size", "dpr", "parts"):
            with self.subTest(missing=field):
                data = sample()
                del data[field]
                self.assert_invalid(data, field)
        for field, value in (("scene", 3), ("scene", ""), ("state", None), ("platform", []),
                             ("theme", 1.5), ("size", [240]), ("size", [240, "120"]),
                             ("size", [0, 120]), ("size", "240x120"), ("dpr", 0), ("dpr", "2"),
                             ("dpr", True), ("parts", [])):
            with self.subTest(field=field, value=value):
                data = sample()
                data[field] = value
                self.assert_invalid(data, field)

    def test_rejects_invalid_parts(self):
        cases = (
            ("parts.label", "text"),
            ("parts.label.kind", {"rect": [0, 0, 1, 1]}),
            ("parts.label.kind", {"kind": "image", "rect": [0, 0, 1, 1]}),
            ("parts.label.rect", {"kind": "text"}),
            ("parts.label.rect", {"kind": "text", "rect": [0, 0, 1]}),
            ("parts.label.rect", {"kind": "text", "rect": [0, 0, 1, "1"]}),
            ("parts.label.rect", {"kind": "text", "rect": [0, 0, 1, True]}),
            ("parts.label.rect", {"kind": "text", "rect": [0, 0, -1, 1]}),
            ("parts.label.rect", {"kind": "text", "rect": [0, 0, float("nan"), 1]}),
            ("parts.label.baseline", {"kind": "text", "rect": [0, 0, 1, 1], "baseline": "9"}),
            ("parts.label.baseline", {"kind": "surface", "rect": [0, 0, 1, 1], "baseline": 9}),
        )
        for field, part in cases:
            with self.subTest(field=field, part=part):
                data = sample()
                data["parts"]["label"] = part
                self.assert_invalid(data, field)

    def test_parse_names_its_source(self):
        with self.assertRaises(ValueError) as caught:
            parse_measures({}, source="reference of scene 7")
        self.assertIn("reference of scene 7", str(caught.exception))


class CompareTest(unittest.TestCase):
    def setUp(self):
        self.reference = parse_measures(sample())

    def test_equal_files_pass(self):
        results = compare_measures(self.reference, parse_measures(sample()))
        self.assertEqual([result.name for result in results], ["container", "label", "icon"])
        for result in results:
            self.assertTrue(result.passed, result)
            self.assertEqual(result.status, "ok")
            self.assertEqual(result.deviation, 0.0)

    def test_each_field_just_inside_and_just_outside(self):
        fields = {"container": "xywh", "icon": "xywh", "label": ("x", "y", "h", "baseline")}
        for part, names in fields.items():
            for field in names:
                for delta, passed in ((0.49, True), (-0.49, True), (0.5, True),
                                      (0.51, False), (-0.51, False)):
                    with self.subTest(part=part, field=field, delta=delta):
                        result = by_name(compare_measures(
                            self.reference, changed(part, field, delta)))[part]
                        self.assertEqual(result.passed, passed)
                        self.assertEqual(result.status, "ok" if passed else "deviation")
                        self.assertEqual(result.field, field)
                        self.assertAlmostEqual(result.deviation, abs(delta))
                        self.assertEqual(result.limit, 0.5)

    def test_only_the_changed_part_fails(self):
        results = by_name(compare_measures(self.reference, changed("icon", "x", 3.0)))
        self.assertFalse(results["icon"].passed)
        self.assertTrue(results["container"].passed)
        self.assertTrue(results["label"].passed)

    def test_text_width_uses_the_absolute_floor_for_narrow_text(self):
        # 48 wide: 2 percent is 0.96, so the limit is 1.0
        for delta, passed in ((0.99, True), (-0.99, True), (1.01, False), (-1.01, False)):
            with self.subTest(delta=delta):
                result = by_name(compare_measures(
                    self.reference, changed("label", "w", delta)))["label"]
                self.assertEqual(result.passed, passed)
                self.assertEqual(result.field, "w")
                self.assertAlmostEqual(result.deviation, abs(delta))
                self.assertEqual(result.limit, 1.0)

    def test_text_width_uses_two_percent_for_wide_text(self):
        data = sample()
        data["parts"]["label"]["rect"] = [20.0, 50.0, 200.0, 20.0]
        reference = parse_measures(data)
        for delta, passed in ((3.9, True), (-3.9, True), (4.1, False), (-4.1, False)):
            with self.subTest(delta=delta):
                data["parts"]["label"]["rect"] = [20.0, 50.0, 200.0 + delta, 20.0]
                result = by_name(compare_measures(reference, parse_measures(data)))["label"]
                self.assertEqual(result.passed, passed)
                self.assertEqual(result.field, "w")
                self.assertAlmostEqual(result.limit, 4.0)

    def test_reports_the_field_that_is_worst_against_its_limit(self):
        data = sample()
        # width off by 0.9 of a limit of 1.0, x off by 0.48 of 0.5: x is the worse one
        data["parts"]["label"]["rect"] = [96.48, 50.0, 48.9, 20.0]
        result = by_name(compare_measures(self.reference, parse_measures(data)))["label"]
        self.assertTrue(result.passed)
        self.assertEqual(result.field, "x")
        self.assertAlmostEqual(result.deviation, 0.48)

    def test_custom_tolerances(self):
        tolerances = MeasureTolerances(rect=2.0, baseline=0.1, text_width_min=0.2,
                                       text_width_ratio=0.0)
        self.assertTrue(by_name(compare_measures(
            self.reference, changed("icon", "x", 1.9), tolerances))["icon"].passed)
        self.assertFalse(by_name(compare_measures(
            self.reference, changed("label", "baseline", 0.2), tolerances))["label"].passed)
        self.assertFalse(by_name(compare_measures(
            self.reference, changed("label", "w", 0.3), tolerances))["label"].passed)

    def test_default_tolerances(self):
        tolerances = MeasureTolerances()
        self.assertEqual((tolerances.rect, tolerances.baseline, tolerances.text_width_min,
                          tolerances.text_width_ratio), (0.5, 0.5, 1.0, 0.02))

    def test_baseline_on_one_side_only_is_not_compared(self):
        data = sample()
        del data["parts"]["label"]["baseline"]
        result = by_name(compare_measures(self.reference, parse_measures(data)))["label"]
        self.assertTrue(result.passed)
        self.assertIn("baseline", result.message)

    def test_missing_part_fails(self):
        data = sample()
        del data["parts"]["icon"]
        result = by_name(compare_measures(self.reference, parse_measures(data)))["icon"]
        self.assertFalse(result.passed)
        self.assertEqual(result.status, "missing")
        self.assertIsNone(result.deviation)

    def test_extra_candidate_part_is_reported_and_passes(self):
        data = sample()
        data["parts"]["ripple"] = {"kind": "surface", "rect": [0, 0, 1, 1]}
        results = compare_measures(self.reference, parse_measures(data))
        self.assertEqual(results[-1].name, "ripple")
        self.assertEqual(results[-1].status, "extra")
        self.assertTrue(results[-1].passed)

    def test_kind_mismatch_fails(self):
        data = sample()
        data["parts"]["icon"]["kind"] = "surface"
        result = by_name(compare_measures(self.reference, parse_measures(data)))["icon"]
        self.assertFalse(result.passed)
        self.assertEqual(result.status, "kind")
        self.assertEqual(result.field, "kind")
        self.assertIn("icon", result.message)
        self.assertIn("surface", result.message)

    def test_identity_mismatch_fails(self):
        for field, value in (("scene", "filled_button/icon"), ("state", "hovered"),
                             ("platform", "android"), ("theme", "dark"), ("size", [240, 121]),
                             ("dpr", 3), ("font", "system")):
            with self.subTest(field=field):
                data = sample()
                data[field] = value
                results = compare_measures(self.reference, parse_measures(data))
                failed = [result for result in results if not result.passed]
                self.assertEqual(len(failed), 1)
                self.assertEqual(failed[0].status, "identity")
                self.assertEqual(failed[0].field, field)
                self.assertEqual(failed[0].name, "")
                # the parts are still compared
                self.assertEqual(len(results), 4)

    def test_absent_font_equals_roboto(self):
        data = sample()
        data["font"] = "roboto"
        results = compare_measures(self.reference, parse_measures(data))
        self.assertTrue(all(result.passed for result in results))

    def test_does_not_change_its_inputs(self):
        candidate = parse_measures(sample())
        before = copy.deepcopy(candidate)
        compare_measures(self.reference, candidate)
        self.assertEqual(candidate, before)


if __name__ == "__main__":
    unittest.main()
