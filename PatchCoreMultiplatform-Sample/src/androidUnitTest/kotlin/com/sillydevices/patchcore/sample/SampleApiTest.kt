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

import com.sillydevices.patchcore.sample.modules.OneShotPlayerModule
import com.sillydevices.patchcore.sample.modules.RetriggerMode
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertThrows
import org.junit.Test

class SampleApiTest {
    @Test
    fun slotCopyKeepsTheSourceAndAbsoluteAnchor() {
        val id = SampleId(17)
        val selection = SampleSlot(id, start = 10, end = 20)
        assertEquals(10, selection.anchor)
        val edited = selection.copy(start = 9, end = 11)
        assertEquals(SampleSlot(id, 9, 11, 10), edited)
        assertEquals(SampleSlot(id, 10, 20, 10), selection)
    }

    @Test
    fun invalidDescriptionsFailBeforeCallingNativeCode() {
        val selection = SampleSlot(SampleId(1), 0, 1)
        assertEquals(0, SlotId(0).index)
        assertThrows(IllegalArgumentException::class.java) { SlotId(-1) }
        assertThrows(IllegalArgumentException::class.java) { selection.copy(start = -1) }
        assertThrows(IllegalArgumentException::class.java) { selection.copy(end = 0) }
        assertThrows(IllegalArgumentException::class.java) { selection.copy(anchor = 1) }
        assertThrows(IllegalArgumentException::class.java) { selection.copy(start = 1, end = 2) }
    }

    @Test
    fun playerDeclaresTheNativeFactoryParametersBeforeBinding() {
        val player = OneShotPlayerModule()
        assertNull(player.activeSlot)
        assertEquals("ONE_SHOT_PLAYER", player.moduleType.value)
        assertEquals(mapOf("voices" to 8, "retriggerMode" to 0),
            player.parameters.associate { it.getName() to it.getEnum() })
        val restart = OneShotPlayerModule(voices = 1, retriggerMode = RetriggerMode.RESTART)
        assertEquals(mapOf("voices" to 1, "retriggerMode" to 1),
            restart.parameters.associate { it.getName() to it.getEnum() })
    }
}
