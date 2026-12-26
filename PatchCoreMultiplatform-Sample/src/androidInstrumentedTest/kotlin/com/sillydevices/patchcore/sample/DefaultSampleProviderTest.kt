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

import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class DefaultSampleProviderTest {
    private val a = SlotId(0)
    private val b = SlotId(1)

    private fun withProvider(test: DefaultSampleProvider.() -> Unit) {
        val provider = DefaultSampleProvider(slotCount = 2)
        try {
            provider.test()
        } finally {
            provider.release()
        }
    }

    @Test
    fun slotDescriptionsAreSnapshotsWithIndependentAbsoluteBounds() = withProvider {
        assertNull(getSlot(a))
        assertNull(getSlot(b))
        val pcm = addSample(FloatArray(12), 48_000)
        setSlot(a, pcm)
        assertEquals(SampleSlot(pcm, 0, 12, 0), getSlot(a))
        setSlot(a, pcm, start = 2)
        val snapshot = checkNotNull(getSlot(a))
        assertEquals(SampleSlot(pcm, 2, 12, 2), snapshot)

        setSlot(b, snapshot.copy(end = 10, anchor = 5))
        setSlotStart(b, 3)
        setSlotEnd(b, 8)
        assertEquals(snapshot, getSlot(a))
        setSlotAnchor(b, 7)
        assertEquals(SampleSlot(pcm, 3, 8, 7), getSlot(b))
        setSlotEnd(b, 6)
        assertEquals(SampleSlot(pcm, 3, 6, 5), getSlot(b))
        setSlotStart(a, 4)
        assertEquals(SampleSlot(pcm, 4, 12, 4), getSlot(a))
        clearSlot(a)
        assertNull(getSlot(a))
        assertEquals(SampleSlot(pcm, 2, 12, 2), snapshot)
    }

    @Test
    fun removalNeedsTheLastAssignmentGoneButNotTheKotlinSnapshot() = withProvider {
        val first = addSample(floatArrayOf(0.25f, 0.5f), 44_100)
        val second = addSample(floatArrayOf(-0.5f), 44_100)
        setSlot(a, first)
        val snapshot = checkNotNull(getSlot(a))
        setSlot(b, snapshot)
        assertFalse(removeSample(first))
        clearSlot(a)
        assertFalse(removeSample(first))
        setSlot(b, second)
        assertTrue(removeSample(first))
        assertFalse(removeSample(first))
        assertNotEquals(first, addSample(floatArrayOf(0.75f), 44_100))
        assertThrows(IllegalArgumentException::class.java) { setSlot(b, snapshot) }
        assertEquals(SampleSlot(second, 0, 1, 0), getSlot(b))
        assertFalse(removeSample(second))
        clearSlot(b)
        assertTrue(removeSample(second))
    }

    @Test
    fun invalidArgumentsDoNotPublishPartialChanges() = withProvider {
        assertThrows(IllegalArgumentException::class.java) { DefaultSampleProvider(slotCount = 0) }
        assertThrows(IllegalArgumentException::class.java) { addSample(floatArrayOf(), 44_100) }
        assertThrows(IllegalArgumentException::class.java) { addSample(floatArrayOf(1f), 0) }
        assertThrows(IllegalArgumentException::class.java) { addSample(floatArrayOf(Float.NaN), 44_100) }
        assertThrows(IllegalArgumentException::class.java) { getSlot(SlotId(-1)) }
        assertThrows(IllegalArgumentException::class.java) { getSlot(SlotId(2)) }
        assertThrows(IllegalArgumentException::class.java) { clearSlot(SlotId(2)) }
        assertThrows(IllegalArgumentException::class.java) { setSlotAnchor(b, 0) }
        assertNull(getSlot(b))

        val pcm = addSample(FloatArray(8), 44_100)
        val original = SampleSlot(pcm, 2, 7, 4)
        setSlot(a, original)
        fun reject(change: () -> Unit) {
            assertThrows(IllegalArgumentException::class.java) { change() }
            assertEquals(original, getSlot(a))
        }
        reject { setSlot(SlotId(2), original) }
        reject { setSlot(a, pcm, start = -1, end = 3) }
        reject { setSlot(a, pcm, start = 3, end = 3) }
        reject { setSlot(a, pcm, start = 4, end = 3) }
        reject { setSlot(a, original.copy(end = 9)) }
        reject { setSlot(a, original.copy(anchor = 1)) }
        reject { setSlot(a, original.copy(anchor = 7)) }
        reject { setSlotStart(a, 7) }
        reject { setSlotEnd(a, 2) }
        reject { setSlotAnchor(a, 7) }
    }

    @Test
    fun releasedProviderRejectsReadsAndWrites() {
        val provider = DefaultSampleProvider(slotCount = 1)
        val slot = try {
            val id = provider.addSample(floatArrayOf(1f), 44_100)
            provider.setSlot(a, id)
            checkNotNull(provider.getSlot(a))
        } finally {
            provider.release()
        }
        assertThrows(IllegalStateException::class.java) { provider.getSlot(a) }
        assertThrows(IllegalStateException::class.java) { provider.setSlot(a, slot) }
        assertThrows(IllegalStateException::class.java) { provider.clearSlot(a) }
        assertThrows(IllegalStateException::class.java) { provider.removeSample(slot.sampleId) }
        assertThrows(IllegalStateException::class.java) { provider.addSample(floatArrayOf(1f), 44_100) }
    }
}
