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

import kotlin.jvm.JvmInline

/** Identifies immutable PCM within the provider that issued it. */
@JvmInline
value class SampleId internal constructor(val value: Int)

/** Stable, application-assigned address in the provider's fixed slot table. */
@JvmInline
value class SlotId(val index: Int) {
    init { require(index >= 0) { "Slot index must be non-negative" } }
}

/** Copyable metadata only; [end] is exclusive. All positions are source PCM frames. */
data class SampleSlot(
    val sampleId: SampleId,
    val start: Int,
    val end: Int,
    val anchor: Int = start
) {
    init { require(start >= 0 && anchor in start until end) { "Expected 0 <= start <= anchor < end" } }
}
