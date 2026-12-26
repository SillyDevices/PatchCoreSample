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

#include <patchcore/synth/ModularSynth.hpp>
#include <algorithm>
#include <cstdint>

// Test-only entry point, not part of the public wrapper. Render synchronously
// through the graph created by the Kotlin DSL, without starting an audio device.
extern "C" bool renderSampleBlock(uintptr_t pointer, float* result, int count) {
    auto* synth = dynamic_cast<ModularSynth*>(reinterpret_cast<Module*>(pointer));
    if (!synth || count != synth->getBlockSize()) return false;
    StereoBlock block;
    synth->computeBlock(block);
    std::copy_n(block.left.data(), count, result);
    return true;
}
