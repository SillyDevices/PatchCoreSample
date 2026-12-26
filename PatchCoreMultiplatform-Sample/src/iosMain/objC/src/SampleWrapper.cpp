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

#include "SampleWrapper.h"
#include "patchcore/sample/detail/SampleBridge.hpp"

namespace bridge = patchcore::sample::bridge;

uintptr_t sampleProviderCreate(int32_t slotCount) {
    return bridge::create(slotCount);
}

void sampleProviderDestroy(uintptr_t provider) {
    bridge::destroy(provider);
}

uintptr_t sampleModuleFactoryCreate(uintptr_t provider, uintptr_t custom) {
    return bridge::factory(provider, custom);
}

int32_t samplePlayerActiveSlot(uintptr_t module) {
    return bridge::activeSlot(module);
}

int32_t sampleProviderAdd(uintptr_t provider, const float* pcm, int32_t count, int32_t rate) {
    return bridge::add(provider, pcm, count, rate);
}

bool sampleProviderRemove(uintptr_t provider, int32_t id) {
    return bridge::remove(provider, id);
}

bool sampleProviderGetSlot(uintptr_t provider, int32_t index, int32_t* result) {
    return bridge::get(provider, index, result);
}

bool sampleProviderSetSlot(uintptr_t provider, int32_t index, int32_t id,
                           int32_t start, int32_t end, int32_t anchor) {
    return bridge::set(provider, index, id, start, end, anchor);
}

bool sampleProviderClearSlot(uintptr_t provider, int32_t index) {
    return bridge::clear(provider, index);
}

bool sampleProviderSetStart(uintptr_t provider, int32_t index, int32_t start) {
    return bridge::setStart(provider, index, start);
}

bool sampleProviderSetEnd(uintptr_t provider, int32_t index, int32_t end) {
    return bridge::setEnd(provider, index, end);
}

bool sampleProviderSetAnchor(uintptr_t provider, int32_t index, int32_t anchor) {
    return bridge::setAnchor(provider, index, anchor);
}
