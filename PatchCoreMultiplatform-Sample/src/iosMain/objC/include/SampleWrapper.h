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

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uintptr_t sampleProviderCreate(int32_t slotCount);
void sampleProviderDestroy(uintptr_t provider);
uintptr_t sampleModuleFactoryCreate(uintptr_t provider, uintptr_t custom);
int32_t samplePlayerActiveSlot(uintptr_t module);
int32_t sampleProviderAdd(uintptr_t provider, const float* pcm, int32_t count, int32_t rate);
bool sampleProviderRemove(uintptr_t provider, int32_t id);
// result must hold four integers: sampleId, start, end, anchor.
bool sampleProviderGetSlot(uintptr_t provider, int32_t index, int32_t* result);
bool sampleProviderSetSlot(uintptr_t provider, int32_t index, int32_t id,
                           int32_t start, int32_t end, int32_t anchor);
bool sampleProviderClearSlot(uintptr_t provider, int32_t index);
bool sampleProviderSetStart(uintptr_t provider, int32_t index, int32_t start);
bool sampleProviderSetEnd(uintptr_t provider, int32_t index, int32_t end);
bool sampleProviderSetAnchor(uintptr_t provider, int32_t index, int32_t anchor);

#ifdef __cplusplus
}
#endif
