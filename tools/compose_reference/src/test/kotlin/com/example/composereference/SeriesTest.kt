// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference

import androidx.compose.ui.graphics.Color
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test

// What a series says about itself (Series.kt): the header with a gesture and with the mark
// of a scene that stands still, and which series fail for showing no motion.
class SeriesTest {
    private val bar = Part("bar", Color(0xFFFF00FF))
    private val versions = mapOf("composeMaterial3" to "1", "composeFoundation" to "2")

    private fun scene(gesture: Gesture? = null, still: Boolean = false, endsChanged: Boolean = true) =
        Scene(
            id = "test/scene",
            widthDp = 240,
            heightDp = 400,
            durationMs = 80,
            parts = listOf(bar),
            endsChanged = endsChanged,
            gesture = gesture,
            still = still,
        ) {}

    @Test
    fun aGestureIsInTheHeaderAsDeclared() {
        val dragged = gesture(Triple(0, 120, 200), Triple(16, 120, 190), Triple(64, 121, 190))
        val header = seriesJson(scene(gesture = dragged), Scheme.Standard, 3, versions)
        assertTrue(
            header,
            header.contains(
                """
                |  "size": [240, 400],
                |  "gesture": { "points": [[0, 120, 200], [16, 120, 190], [64, 121, 190]] },
                |  "parts": {
                """
                    .trimMargin()
            ),
        )
        assertFalse(header, header.contains("still"))
        // A scene with a gesture is played at full speed: 80 ms are 5 pictures 16 ms apart.
        assertTrue(header, header.contains("  \"stepMs\": 16,\n  \"frames\": 14,\n"))
    }

    @Test
    fun aSceneThatStandsStillSaysSoInTheHeader() {
        val header = seriesJson(scene(still = true), Scheme.Expressive, 3, versions)
        assertTrue(header, header.contains("  \"size\": [240, 400],\n  \"still\": true,\n  \"parts\": {"))
    }

    @Test
    fun aHeaderWithoutEitherIsAsBefore() {
        assertEquals(
            """
            |{
            |  "scene": "test/scene",
            |  "motionScheme": "expressive",
            |  "source": "compose",
            |  "stepMs": 8,
            |  "frames": 19,
            |  "dpr": 3,
            |  "size": [240, 400],
            |  "parts": {
            |    "bar": { "color": "#FF00FF" }
            |  },
            |  "versions": {
            |    "composeMaterial3": "1",
            |    "composeFoundation": "2"
            |  }
            |}
            |"""
                .trimMargin(),
            seriesJson(scene(), Scheme.Expressive, 3, versions),
        )
    }

    @Test
    fun aSceneThatStandsStillPassesWithoutMotion() {
        assertNull(motionProblem(scene(still = true), moved = false, endsAsItBegan = true))
        // What moves all the same is for the comparison to show.
        assertNull(motionProblem(scene(still = true), moved = true, endsAsItBegan = false))
    }

    @Test
    fun everyOtherSceneHasToShowItsMotion() {
        assertEquals(
            "test/scene: all 19 pictures are the same",
            motionProblem(scene(), moved = false, endsAsItBegan = true),
        )
        assertEquals(
            "test/scene: the last picture is the same as the first",
            motionProblem(scene(), moved = true, endsAsItBegan = true),
        )
        assertNull(motionProblem(scene(), moved = true, endsAsItBegan = false))
        assertNull(motionProblem(scene(endsChanged = false), moved = true, endsAsItBegan = true))
    }

    @Test
    fun aGestureIsCheckedWhenItIsMade() {
        // no touch-down at 0, times that do not go on, a time between two frames
        assertThrows(IllegalArgumentException::class.java) {
            gesture(Triple(16, 1, 1), Triple(32, 1, 2))
        }
        assertThrows(IllegalArgumentException::class.java) {
            gesture(Triple(0, 1, 1), Triple(16, 1, 2), Triple(16, 1, 3))
        }
        assertThrows(IllegalArgumentException::class.java) {
            gesture(Triple(0, 1, 1), Triple(10, 1, 2))
        }
        // a point outside the scene, and a trigger beside a gesture
        assertThrows(IllegalArgumentException::class.java) {
            scene(gesture = gesture(Triple(0, 1, 1), Triple(16, 1, 400)))
        }
        assertThrows(IllegalArgumentException::class.java) {
            Scene(
                id = "test/scene",
                widthDp = 240,
                heightDp = 400,
                durationMs = 80,
                parts = listOf(bar),
                trigger = { state -> state.triggered = true },
                gesture = gesture(Triple(0, 1, 1), Triple(16, 1, 2)),
            ) {}
        }
    }
}
