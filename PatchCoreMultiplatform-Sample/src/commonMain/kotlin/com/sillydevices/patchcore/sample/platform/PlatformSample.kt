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

internal expect object PlatformSample {
    fun create(count: Int): SampleProviderPointer
    fun destroy(provider: SampleProviderPointer)
    fun factory(provider: SampleProviderPointer, custom: ModuleFactoryPointer?): ModuleFactoryPointer
    fun activeSlot(module: ModulePointer): Int
    fun add(provider: SampleProviderPointer, pcm: FloatArray, rate: Int): Int
    fun remove(provider: SampleProviderPointer, id: Int): Boolean
    fun getSlot(provider: SampleProviderPointer, index: Int, result: IntArray): Boolean
    fun setSlot(provider: SampleProviderPointer, index: Int, id: Int, start: Int, end: Int, anchor: Int): Boolean
    fun clearSlot(provider: SampleProviderPointer, index: Int): Boolean
    fun setStart(provider: SampleProviderPointer, index: Int, start: Int): Boolean
    fun setEnd(provider: SampleProviderPointer, index: Int, end: Int): Boolean
    fun setAnchor(provider: SampleProviderPointer, index: Int, anchor: Int): Boolean
}
