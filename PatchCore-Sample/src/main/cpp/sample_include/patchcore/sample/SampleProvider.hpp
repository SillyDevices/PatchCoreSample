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

#pragma once

// Frame coordinates are in the original, mono PCM. The upper bound is exclusive.
struct SampleSlot {
    int sampleId;
    int start;
    int end;
    int anchor;
};

// Non-owning. The provider must keep the data and mapping stable until deselection.
struct SampleView {
    const float* samples;
    int sampleRate;
    SampleSlot slot;
};

class SampleProvider {
public:
    virtual ~SampleProvider() = default;

    // Audio thread: no allocation, locking or ownership transfer. Return nullptr
    // for an unavailable slot. Otherwise supply a valid [start,end) in non-null
    // PCM at a positive rate. Keep the mapping stable until deselection.
    virtual const SampleView* view(int slot) const noexcept = 0;
};
