// SPDX-License-Identifier: BSD-3-Clause
// Plays scenes of Compose Material 3 at the pinned version with a stopped clock and writes a
// picture of every step. It runs on the JVM, under Robolectric: no device and no emulator.

// The versions of the build's own tools are written here and in the Gradle wrapper, and
// are no pins of the port: Compose at the pinned version needs the Android Gradle plugin
// 9.1 or newer and compileSdk 37 or newer, which need this Gradle, and the Compose compiler
// plugin is the one of the Kotlin version that the Android Gradle plugin brings.
plugins {
    id("com.android.library") version "9.5.3"
    id("org.jetbrains.kotlin.plugin.compose") version "2.2.20"
}

// What is played comes from cmake/SourcePin.cmake and is written nowhere else.
val sourcePin = layout.projectDirectory.file("../../cmake/SourcePin.cmake")
val sourcePinText = providers.fileContents(sourcePin).asText.get()

fun pinned(variable: String): String =
    Regex("""set\(\s*""" + variable + """\s+"([^"]+)"\s*\)""").find(sourcePinText)?.groupValues?.get(1)
        ?: throw GradleException("${sourcePin.asFile} does not set $variable to a version")

val composeMaterial3 = pinned("MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION")
val composeFoundation = pinned("MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION")
val composeAnimation = pinned("MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION")
val composeUi = pinned("MATERIAL3_PIN_COMPOSE_UI_VERSION")

android {
    namespace = "com.example.composereference"
    compileSdk = 37

    defaultConfig {
        minSdk = 24
    }

    buildFeatures {
        compose = true
    }

    testOptions {
        unitTests {
            isIncludeAndroidResources = true
            all {
                // Draws as a device draws, with its hardware renderer: shadows and
                // antialiased edges are in the pictures.
                it.systemProperty("robolectric.pixelCopyRenderMode", "hardware")
                it.systemProperty(
                    "composeReference.out",
                    layout.buildDirectory.dir("reference").get().asFile.path,
                )
                // -PcomposeReference.only=<glob over scene ids> plays only those scenes.
                providers.gradleProperty("composeReference.only").orNull?.let { only ->
                    it.systemProperty("composeReference.only", only)
                }
                // For the record in series.json.
                it.systemProperty("composeReference.version.material3", composeMaterial3)
                it.systemProperty("composeReference.version.foundation", composeFoundation)
                it.systemProperty("composeReference.version.animation", composeAnimation)
                it.systemProperty("composeReference.version.ui", composeUi)
                it.maxParallelForks = 1
                // Names every series as it is played, and says why one failed.
                it.testLogging {
                    events("passed", "failed")
                    exceptionFormat = org.gradle.api.tasks.testing.logging.TestExceptionFormat.FULL
                }
                // The task writes the series: it runs whenever it is asked for.
                it.outputs.upToDateWhen { false }
            }
        }
    }
}

kotlin {
    compilerOptions {
        // A scene's trigger is an action on the test, whose interface is experimental.
        optIn.add("androidx.compose.ui.test.ExperimentalTestApi")
    }
}

dependencies {
    testImplementation("androidx.compose.material3:material3") {
        version { strictly(composeMaterial3) }
    }
    testImplementation("androidx.compose.foundation:foundation") {
        version { strictly(composeFoundation) }
    }
    testImplementation("androidx.compose.animation:animation") {
        version { strictly(composeAnimation) }
    }
    testImplementation("androidx.compose.ui:ui") {
        version { strictly(composeUi) }
    }
    // The test library is a part of Compose UI and has its version.
    testImplementation("androidx.compose.ui:ui-test-junit4:$composeUi")
    debugImplementation("androidx.compose.ui:ui-test-manifest:$composeUi")
    testImplementation("org.robolectric:robolectric:4.18.1")
    testImplementation("junit:junit:4.13.2")
}
