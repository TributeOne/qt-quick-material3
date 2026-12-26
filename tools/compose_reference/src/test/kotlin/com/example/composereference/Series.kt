// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference

// What a series says about itself, apart from its pictures: its header, and whether its
// pictures show what the scene promises.

// series.json of a scene played with a motion scheme (README.md, "What is written").
// `versions` has the pinned versions by the names the file gives them. Scene ids, part
// names and versions need no escaping.
fun seriesJson(scene: Scene, scheme: Scheme, dpr: Int, versions: Map<String, String>): String {
    val parts =
        scene.parts.joinToString(",\n") { """    "${it.name}": { "color": "${it.hex}" }""" }
    val pinned = versions.entries.joinToString(",\n") { """    "${it.key}": "${it.value}"""" }
    // Only a scene that has them writes these two, so that every other header stays as it is.
    val gesture = scene.gesture?.let { "\n  \"gesture\": { \"points\": ${it.json} }," } ?: ""
    val still = if (scene.still) "\n  \"still\": true," else ""
    return """
        |{
        |  "scene": "${scene.id}",
        |  "motionScheme": "${scheme.id}",
        |  "source": "compose",
        |  "stepMs": ${scene.stepMs},
        |  "frames": ${scene.frames},
        |  "dpr": $dpr,
        |  "size": [${scene.widthDp}, ${scene.heightDp}],$gesture$still
        |  "parts": {
        |$parts
        |  },
        |  "versions": {
        |$pinned
        |  }
        |}
        |"""
        .trimMargin()
}

// Why the pictures of a series do not show the scene's motion, or null when they do.
// `moved`: a picture differs from the first one; `endsAsItBegan`: the last one does not.
// A capture that silently shows nothing of the motion must not pass; a scene that is
// expected to stand still has no motion to show.
fun motionProblem(scene: Scene, moved: Boolean, endsAsItBegan: Boolean): String? =
    when {
        scene.still -> null
        !moved -> "${scene.id}: all ${scene.frames} pictures are the same"
        scene.endsChanged && endsAsItBegan ->
            "${scene.id}: the last picture is the same as the first"
        else -> null
    }
