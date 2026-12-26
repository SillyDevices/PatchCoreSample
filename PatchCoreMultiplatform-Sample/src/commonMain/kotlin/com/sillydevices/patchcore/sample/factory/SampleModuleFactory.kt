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

package com.sillydevices.patchcore.sample.factory

import com.sillydevices.patchcore.internal.pointers.ModuleFactoryPointer
import com.sillydevices.patchcore.module.factory.ModuleFactory
import com.sillydevices.patchcore.module.factory.ModuleType
import com.sillydevices.patchcore.module.factory.WaveTableProvider
import com.sillydevices.patchcore.sample.SampleProvider
import com.sillydevices.patchcore.sample.platform.PlatformSample

class SampleModuleType(value: String) : ModuleType(value) {
    companion object {
        val ONE_SHOT_PLAYER = SampleModuleType("ONE_SHOT_PLAYER")
    }
}

/** The provider owns this link in the chain, not [customModuleFactory]. */
class SampleModuleFactory internal constructor(
    private val provider: SampleProvider,
    val customModuleFactory: ModuleFactory?
) : ModuleFactory() {
    override var waveTableProvider: WaveTableProvider? = null
    private var handle: ModuleFactoryPointer? =
        PlatformSample.factory(provider.pointer, customModuleFactory?.pointer).also {
            check(it.nativePointer != ModuleFactoryPointer.NULL_VALUE) { "Could not create sample factory" }
        }

    init { provider.factories.add(this) }

    override val pointer: ModuleFactoryPointer
        get() = checkNotNull(handle) { "Sample module factory has been released" }

    override fun release() {
        if (handle == null) return
        super.release()
        handle = null
        provider.factories.remove(this)
    }
}
