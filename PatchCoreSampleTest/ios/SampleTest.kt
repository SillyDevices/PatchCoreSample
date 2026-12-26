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

@file:OptIn(kotlinx.cinterop.ExperimentalForeignApi::class)

import com.sillydevices.patchcore.PatchCore
import com.sillydevices.patchcore.module.PolyModule
import com.sillydevices.patchcore.module.factory.builder.createDefaultModuleFactory
import com.sillydevices.patchcore.module.factory.builder.createDefaultWaveTableProvider
import com.sillydevices.patchcore.modules.input.ScheduledTriggerModule
import com.sillydevices.patchcore.sample.DefaultSampleProvider
import com.sillydevices.patchcore.sample.SlotId
import com.sillydevices.patchcore.sample.factory.builder.createSampleModuleFactory
import com.sillydevices.patchcore.sample.modules.OneShotPlayerModule
import com.sillydevices.patchcore.synth.ModularSynth
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.usePinned
import sampletest.renderSampleBlock

private class Voices(name: String) : PolyModule(name, 2) {
    val player by module { OneShotPlayerModule(auto, voices = 1) }
    val slot by expose(player.userSlot)
    val trigger by expose(player.trigger)
    val velocity by expose(player.velocity) // Unpatched: unity in both voices.
    val output by expose(player.output)
}

private class Kit(initial: SlotId) : ModularSynth() {
    val hits by module { ScheduledTriggerModule(auto) }
    val player by module { OneShotPlayerModule(auto) config { userSlot.setValue(initial) } }
    val slot by expose(player.userSlot)
    val poly by module { Voices(auto) }

    override val patch = createPatch {
        hits.output connect player.trigger
        hits.velocity connect player.velocity
        hits.output connect poly.trigger
        player.output connect monoOutput
        poly.output connect monoOutput
    }

    fun checkBlock(offset: Int, vararg expected: Float) {
        val before = renderFrame
        check(hits.scheduleTrigger(before + offset, 0.5f))
        val audio = FloatArray(frameSize)
        audio.usePinned { check(renderSampleBlock(pointer.nativePointer, it.addressOf(0), audio.size)) }
        check(renderFrame == before + frameSize)
        val wanted = FloatArray(frameSize)
        expected.copyInto(wanted, offset)
        check(audio.contentEquals(wanted)) { "Unexpected block at $before: ${audio.contentToString()}" }
    }
}

fun main() {
    val a = SlotId(0)
    val b = SlotId(1)
    val provider = DefaultSampleProvider(2)
    val core = PatchCore(moduleFactory = {
        createDefaultModuleFactory(createDefaultWaveTableProvider(44_100), createSampleModuleFactory(provider))
    })
    try {
        val id = provider.addSample(floatArrayOf(-1f, 0.25f, -0.25f), 44_100)
        provider.setSlot(a, id, start = 1, anchor = 2)
        val kit = core.createSynth(Kit(a))
        try {
            check(kit.player.activeSlot == null)
            kit.checkBlock(0, 0.125f, -0.125f)
            check(kit.player.activeSlot == a)
            provider.setSlot(b, checkNotNull(provider.getSlot(a)).copy(start = 2))
            kit.slot.setValue(b)
            kit.poly.slot.setValue(a)
            kit.checkBlock(12, 0.375f, -0.5f)
            check(kit.player.activeSlot == b && kit.poly.player.activeSlot == a)
            kit.poly.setActiveVoicesCount(1)
            kit.poly.player.userSlot.setValue(b)
            kit.checkBlock(kit.frameSize - 1, -0.375f)
            check(kit.poly.player.activeSlot == b)
            provider.clearSlot(a)
            check(!provider.removeSample(id))
            kit.player.userSlot.setValue(a) // Release without another block.
        } finally {
            kit.release()
        }
        check(runCatching { kit.poly.player.activeSlot }.exceptionOrNull() is IllegalStateException)
        provider.clearSlot(b)
        check(provider.removeSample(id))
        provider.setSlot(a, provider.addSample(floatArrayOf(0.5f), 22_050))
        val next = core.createSynth(Kit(a))
        try {
            check(next.renderFrame == 0L)
            next.checkBlock(0, 0.25f, 0.25f)
        } finally {
            next.release()
        }
    } finally {
        core.release()
        provider.release()
    }
    println("PatchCoreSample iOS simulator: OK")
}
