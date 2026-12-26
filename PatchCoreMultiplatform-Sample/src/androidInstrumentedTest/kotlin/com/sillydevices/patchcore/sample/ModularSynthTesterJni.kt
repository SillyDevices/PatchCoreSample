/*
 * PatchCore — Modular Synthesizer Engine
 * Copyright (c) 2025 Evgenii Petrov
 *
 * This file is part of PatchCore.
 *
 * PatchCore is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PatchCore is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU AGPL License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Commercial licensing available: contact sillydevices@gmail.com
 */

package com.sillydevices.patchcore.android.jni

import com.sillydevices.patchcore.synth.ModularSynth

// nativeinterface exports this JNI symbol, but its Kotlin declaration is in PatchCore's
// androidTest source set. The package and object name must match that symbol exactly.
internal object ModularSynthTesterJni {
    private external fun testModularSynth(
        pointer: Long, expectedLeft: Float, expectedRight: Float,
        bufferSize: Int, samples: Int, tolerance: Float
    )

    fun renderBlock(synth: ModularSynth) {
        // The native tester checks only the last requested frame. Leave stereo out silent
        // and use IndicatorModule to assert every frame of the player output in JUnit.
        testModularSynth(synth.pointer.nativePointer.toLong(), 0f, 0f, synth.frameSize, synth.frameSize, 0f)
    }
}
