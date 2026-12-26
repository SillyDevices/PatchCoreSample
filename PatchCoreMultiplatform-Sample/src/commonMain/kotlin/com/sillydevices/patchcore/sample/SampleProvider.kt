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

package com.sillydevices.patchcore.sample

import com.sillydevices.patchcore.internal.ManagedObject
import com.sillydevices.patchcore.internal.pointers.NativePointer
import com.sillydevices.patchcore.sample.factory.SampleModuleFactory
import com.sillydevices.patchcore.sample.platform.PlatformSample

internal class SampleProviderPointer(override val nativePointer: ULong) : NativePointer

/**
 * One table shared by all players of one running synth. It can outlive the synth.
 * Control operations (including factory creation and release) must be serialized.
 */
sealed class SampleProvider : ManagedObject {
    abstract val slotCount: Int
    abstract fun getSlot(slot: SlotId): SampleSlot?
    internal abstract val pointer: SampleProviderPointer

    // PatchCore deletes the root factory, not the custom factories in its chain.
    internal val factories = mutableSetOf<SampleModuleFactory>()
}

/**
 * Owns a native copy of mono PCM. Only modify slots that are neither selected nor
 * pending in any player. Prepare a free slot and set userSlot on the same control
 * thread. Confirm the new activeSlot before recycling the previous slot.
 *
 * Release after the synth and PatchCore. No calls may race release().
 */
class DefaultSampleProvider(override val slotCount: Int) : SampleProvider() {
    init { require(slotCount > 0) { "slotCount must be positive" } }

    private var handle: SampleProviderPointer? = PlatformSample.create(slotCount).also {
        check(it.nativePointer != 0uL) { "Could not allocate sample provider" }
    }
    internal override val pointer: SampleProviderPointer
        get() = checkNotNull(handle) { "Sample provider has been released" }

    fun addSample(pcm: FloatArray, sampleRate: Int): SampleId {
        require(pcm.isNotEmpty() && sampleRate > 0) { "Expected nonempty PCM and a positive sample rate" }
        val id = PlatformSample.add(pointer, pcm, sampleRate)
        require(id > 0) { "Could not add sample; PCM must contain finite values" }
        return SampleId(id)
    }

    /** Returns false for an unknown ID or while any slot still references it. */
    fun removeSample(sampleId: SampleId): Boolean = PlatformSample.remove(pointer, sampleId.value)

    private fun index(slot: SlotId): Int {
        require(slot.index in 0 until slotCount) { "Slot ${slot.index} outside 0 until $slotCount" }
        return slot.index
    }

    override fun getSlot(slot: SlotId): SampleSlot? {
        val fields = IntArray(4)
        if (!PlatformSample.getSlot(pointer, index(slot), fields)) return null
        return SampleSlot(SampleId(fields[0]), fields[1], fields[2], fields[3])
    }

    fun setSlot(slot: SlotId, description: SampleSlot) = with(description) {
        setSlot(slot, sampleId, start, end, anchor)
    }

    /** A null [end] selects the end of the source PCM. A failed edit leaves the slot unchanged. */
    fun setSlot(slot: SlotId, sampleId: SampleId, start: Int = 0, end: Int? = null, anchor: Int = start) {
        require(start >= 0 && anchor >= start && (end == null || anchor < end)) {
            "Expected 0 <= start <= anchor < end"
        }
        require(PlatformSample.setSlot(pointer, index(slot), sampleId.value, start, end ?: -1, anchor)) {
            "Unknown sample or range outside PCM"
        }
    }

    /** Moving a boundary past the current anchor clamps it to the new interval. */
    fun setSlotStart(slot: SlotId, start: Int) {
        require(PlatformSample.setStart(pointer, index(slot), start)) { "Empty slot or invalid start" }
    }

    fun setSlotEnd(slot: SlotId, end: Int) {
        require(PlatformSample.setEnd(pointer, index(slot), end)) { "Empty slot or invalid end" }
    }

    fun setSlotAnchor(slot: SlotId, anchor: Int) {
        require(PlatformSample.setAnchor(pointer, index(slot), anchor)) { "Empty slot or invalid anchor" }
    }

    fun clearSlot(slot: SlotId) {
        check(PlatformSample.clearSlot(pointer, index(slot))) { "Could not clear slot" }
    }

    override fun release() {
        val current = handle ?: return
        factories.toList().forEach { it.release() }
        PlatformSample.destroy(current)
        handle = null
    }
}
