// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference

import android.graphics.Bitmap
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.MaterialExpressiveTheme
import androidx.compose.ui.Modifier
import androidx.compose.ui.MotionDurationScale
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.asAndroidBitmap
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.captureToImage
import androidx.compose.ui.test.isRoot
import androidx.compose.ui.test.onLast
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.test.runComposeUiTest
import androidx.compose.ui.unit.dp
import com.example.composereference.scenes.scenes
import java.io.File
import kotlin.math.roundToInt
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.ParameterizedRobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode

// The screen of the device that Robolectric stands for, at the device pixel ratio 3 of the
// image comparison (docs/decisions/0013).
private const val SCREEN = "w${SCREEN_WIDTH_DP}dp-h${SCREEN_HEIGHT_DP}dp-xxhdpi"

// Plays every scene once per motion scheme and writes its series (README.md). One test per
// scene and scheme, named like the series' directory: "switch/on.expressive".
@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [35], qualifiers = SCREEN)
class ScenesTest(private val sceneId: String, private val schemeId: String) {
    private val scene = scenes.single { it.id == sceneId }
    private val scheme = Scheme.entries.single { it.id == schemeId }

    @Test
    @OptIn(ExperimentalMaterial3ExpressiveApi::class)
    // The first runComposeUiTest: the series rely on how its clock steps (README.md, "The
    // clock"), which its successor in the package v2 is not measured for.
    @Suppress("DEPRECATION")
    fun play() {
        val configuration = RuntimeEnvironment.getApplication().resources.configuration
        check(
            scene.widthDp <= configuration.screenWidthDp &&
                scene.heightDp <= configuration.screenHeightDp
        ) {
            "${scene.id} is ${scene.widthDp}x${scene.heightDp} dp and does not fit the screen " +
                "of ${configuration.screenWidthDp}x${configuration.screenHeightDp} dp"
        }
        val state = SceneState()
        runComposeUiTest(effectContext = Speed(scene.durationScale)) {
            val dpr = density.density.toInt()
            check(dpr.toFloat() == density.density) {
                "the device pixel ratio ${density.density} is not a whole number"
            }
            setContent {
                MaterialExpressiveTheme(motionScheme = scheme.motionScheme()) {
                    Box(
                        Modifier.size(scene.widthDp.dp, scene.heightDp.dp)
                            .background(Color.White)
                            .testTag(STAGE),
                    ) {
                        scene.content(this, state)
                    }
                }
            }
            // With the clock running: what the scene shows at first comes to rest.
            waitForIdle()
            mainClock.autoAdvance = false

            val directory = File(outputRoot, "${scene.component}/${scene.name}.${scheme.id}")
            directory.deleteRecursively()
            check(directory.mkdirs()) { "cannot create $directory" }

            // The drag of a gesture is preparation: the first picture shows the finger
            // still down at the gesture's last point, and lifting it is the trigger.
            scene.gesture?.let { drag(it, dpr) }
            val first = capture(dpr)
            write(first, directory, 0)
            when {
                scene.gesture != null -> finger().performTouchInput { up() }
                scene.trigger != null -> scene.trigger.invoke(this, state)
                else -> state.triggered = true
            }
            var moved = false
            var last = first
            for (index in 1 until scene.frames) {
                mainClock.advanceTimeByFrame()
                last = capture(dpr)
                moved = moved || !last.sameAs(first)
                write(last, directory, index)
            }
            motionProblem(scene, moved, endsAsItBegan = last.sameAs(first))?.let { error(it) }
            File(directory, "series.json").writeText(seriesJson(scene, scheme, dpr, versions()))
        }
    }

    // Where the finger of a gesture touches: the window on top, which a dialog or a popup
    // is when one is open.
    private fun ComposeUiTest.finger() = onAllNodes(isRoot()).onLast()

    // Puts the finger down at the gesture's first point and moves it through the others.
    // Every event has the time of its point: the test library moves the clock by the time
    // between two events before it sends the later one, in real milliseconds, which
    // MotionDurationScale does not stretch (README.md, "A gesture"). The finger stays down:
    // the gesture goes on in the next performTouchInput on the same window.
    private fun ComposeUiTest.drag(gesture: Gesture, dpr: Int) {
        val window = finger()
        // The gesture's points count from the stage's corner, the events from the window's.
        val corner =
            onNodeWithTag(STAGE).fetchSemanticsNode().positionOnScreen -
                window.fetchSemanticsNode().positionOnScreen
        fun at(point: Gesture.Point) =
            corner + Offset((point.x * dpr).toFloat(), (point.y * dpr).toFloat())
        window.performTouchInput {
            down(at(gesture.points.first()))
            gesture.points.zipWithNext { earlier, later ->
                moveTo(at(later), delayMillis = (later.timeMs - earlier.timeMs).toLong())
            }
        }
    }

    private fun ComposeUiTest.capture(dpr: Int): Bitmap {
        val stage = onNodeWithTag(STAGE)
        val bitmap =
            if (onAllNodes(isRoot()).fetchSemanticsNodes().size == 1) {
                stage.captureToImage().asAndroidBitmap()
            } else {
                // A dialog or a popup is a window of its own, which the picture of a node of
                // the activity does not show. The roots together are captured as the screen
                // shows them, the windows one over the other, and the stage is cut out of it.
                val screen = onNode(isRoot()).captureToImage().asAndroidBitmap()
                val metrics = RuntimeEnvironment.getApplication().resources.displayMetrics
                check(
                    screen.width == metrics.widthPixels && screen.height == metrics.heightPixels
                ) {
                    "${scene.id}: the picture of all windows is ${screen.width}x" +
                        "${screen.height} px, not the screen's ${metrics.widthPixels}x" +
                        "${metrics.heightPixels}"
                }
                val node = stage.fetchSemanticsNode()
                val at = node.positionOnScreen
                Bitmap.createBitmap(
                    screen,
                    at.x.roundToInt(),
                    at.y.roundToInt(),
                    node.size.width,
                    node.size.height,
                )
            }
        check(bitmap.width == scene.widthDp * dpr && bitmap.height == scene.heightDp * dpr) {
            "${scene.id}: a picture is ${bitmap.width}x${bitmap.height} px, not " +
                "${scene.widthDp * dpr}x${scene.heightDp * dpr}"
        }
        return bitmap
    }

    private fun write(bitmap: Bitmap, directory: File, index: Int) {
        File(directory, "frame_%04d.png".format(index)).outputStream().use {
            check(bitmap.compress(Bitmap.CompressFormat.PNG, 100, it)) {
                "cannot write picture $index of ${scene.id}"
            }
        }
    }

    companion object {
        private const val STAGE = "stage"

        private class Speed(scale: Int) : MotionDurationScale {
            override val scaleFactor = scale.toFloat()
        }

        private val outputRoot = File(System.getProperty("composeReference.out") ?: "build/reference")

        // The pinned versions as series.json names them.
        private fun versions() =
            mapOf(
                "composeMaterial3" to version("material3"),
                "composeFoundation" to version("foundation"),
                "composeAnimation" to version("animation"),
                "composeUi" to version("ui"),
            )

        // What build.gradle.kts read from cmake/SourcePin.cmake.
        private fun version(library: String): String =
            checkNotNull(System.getProperty("composeReference.version.$library")) {
                "the system property composeReference.version.$library is not set: run the " +
                    "tests through Gradle"
            }

        // "*" stands for any text, "?" for one character, as in the --only of tools/compare.
        private fun matches(glob: String, id: String): Boolean {
            val pattern =
                glob.map {
                    when (it) {
                        '*' -> ".*"
                        '?' -> "."
                        else -> Regex.escape(it.toString())
                    }
                }
            return Regex(pattern.joinToString("")).matches(id)
        }

        @JvmStatic
        @ParameterizedRobolectricTestRunner.Parameters(name = "{0}.{1}")
        fun parameters(): List<Array<String>> {
            val ids = scenes.map { it.id }
            check(ids.distinct().size == ids.size) { "two scenes have the same id" }
            val only = System.getProperty("composeReference.only") ?: "*"
            val chosen = ids.filter { matches(only, it) }
            check(chosen.isNotEmpty()) { "no scene matches composeReference.only=$only" }
            return chosen.flatMap { id -> Scheme.entries.map { arrayOf(id, it.id) } }
        }
    }
}
