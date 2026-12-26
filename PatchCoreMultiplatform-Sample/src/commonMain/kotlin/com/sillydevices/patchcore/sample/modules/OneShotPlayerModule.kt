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

package com.sillydevices.patchcore.sample.modules

import com.sillydevices.patchcore.context.PatchModuleContext
import com.sillydevices.patchcore.module.FactoryModule
import com.sillydevices.patchcore.module.factory.ModuleParameter
import com.sillydevices.patchcore.sample.SlotId
import com.sillydevices.patchcore.sample.context.modules.OneShotPlayerModuleContext
import com.sillydevices.patchcore.sample.context.modules.OneShotPlayerModuleContextImpl
import com.sillydevices.patchcore.sample.factory.SampleModuleType

enum class RetriggerMode { OVERLAP, RESTART }

/**
 * Mono one-shot player. [voices] is the size of the local overlap pool, not synth polyphony.
 * A new slot stops all previous voices at the block boundary; only a rising edge starts audio.
 */
class OneShotPlayerModule(
    name: String = "oneShotPlayer",
    voices: Int = 8,
    retriggerMode: RetriggerMode = RetriggerMode.OVERLAP
) : FactoryModule(name, SampleModuleType.ONE_SHOT_PLAYER) {
    init { require(voices in 1..128) { "voices must be in 1..128" } }

    override val parameters = listOf(
        ModuleParameter("voices", voices),
        ModuleParameter("retriggerMode", retriggerMode.ordinal)
    )

    val trigger = registerInput("trigger")
    /** Sampled at the trigger. The unpatched input is 1, connected zero is silent. */
    val velocity = registerInput("velocity")
    val stop = registerInput("stop")
    val output = registerOutput("output")
    val userSlot = registerDiscreteUserInput<SlotId>("slot") { it.index }
    val userGain = registerFloatUserInput("gain", 0f..1f)
    /** Seconds, default 0.005. Zero stops immediately. */
    val userFadeOut = registerFloatUserInput("fadeOut", 0f..1f)

    /**
     * Actual selection, not the last request. Null before selection or while polyphonic
     * voices disagree. Confirm equality with the target before reusing the old slot.
     */
    val activeSlot: SlotId?
        get() = (moduleContext as? OneShotPlayerModuleContext)?.activeSlot

    override fun createFrom(parentContext: PatchModuleContext) {
        val pointer = parentContext.createModule(this)
        applyContext(OneShotPlayerModuleContextImpl(pointer, parentContext.getContextFactory()))
    }
}
