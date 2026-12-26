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

package com.sillydevices.patchcore.sample.platform

import com.sillydevices.patchcore.internal.pointers.ModuleFactoryPointer
import com.sillydevices.patchcore.internal.pointers.ModulePointer
import com.sillydevices.patchcore.sample.SampleProviderPointer
import com.sillydevices.patchcore.sample.android.jni.SampleJni

internal actual object PlatformSample {
    actual fun create(count: Int): SampleProviderPointer =
        SampleProviderPointer(SampleJni.create(count))

    actual fun destroy(provider: SampleProviderPointer) =
        SampleJni.destroy(provider.nativePointer)

    actual fun factory(provider: SampleProviderPointer, custom: ModuleFactoryPointer?): ModuleFactoryPointer =
        ModuleFactoryPointer(SampleJni.factory(provider.nativePointer, custom?.nativePointer ?: ModuleFactoryPointer.NULL_VALUE))

    actual fun activeSlot(module: ModulePointer): Int =
        SampleJni.activeSlot(module.nativePointer)

    actual fun add(provider: SampleProviderPointer, pcm: FloatArray, rate: Int): Int =
        SampleJni.add(provider.nativePointer, pcm, rate)

    actual fun remove(provider: SampleProviderPointer, id: Int): Boolean =
        SampleJni.remove(provider.nativePointer, id)

    actual fun getSlot(provider: SampleProviderPointer, index: Int, result: IntArray): Boolean =
        SampleJni.getSlot(provider.nativePointer, index, result)

    actual fun setSlot(provider: SampleProviderPointer, index: Int, id: Int, start: Int, end: Int, anchor: Int): Boolean =
        SampleJni.setSlot(provider.nativePointer, index, id, start, end, anchor)

    actual fun clearSlot(provider: SampleProviderPointer, index: Int): Boolean =
        SampleJni.clearSlot(provider.nativePointer, index)

    actual fun setStart(provider: SampleProviderPointer, index: Int, start: Int): Boolean =
        SampleJni.setStart(provider.nativePointer, index, start)

    actual fun setEnd(provider: SampleProviderPointer, index: Int, end: Int): Boolean =
        SampleJni.setEnd(provider.nativePointer, index, end)

    actual fun setAnchor(provider: SampleProviderPointer, index: Int, anchor: Int): Boolean =
        SampleJni.setAnchor(provider.nativePointer, index, anchor)
}
