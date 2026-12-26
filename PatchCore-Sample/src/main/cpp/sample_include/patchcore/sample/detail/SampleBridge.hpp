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

#include "patchcore/module/factory/SampleModuleFactory.hpp"
#include "patchcore/modules/OneShotPlayerModule.hpp"
#include "patchcore/sample/DefaultSampleProvider.hpp"

// Shared JNI/C boundary. No sample or slot pointers cross it, and exceptions
// from validating or allocating control-side data never unwind into Kotlin.
namespace patchcore::sample::bridge {
using Handle = std::shared_ptr<DefaultSampleProvider>;

inline uintptr_t create(int count) noexcept {
    try {
        return reinterpret_cast<uintptr_t>(new Handle(std::make_shared<DefaultSampleProvider>(count)));
    } catch (...) { return 0; }
}

inline void destroy(uintptr_t handle) noexcept {
    delete reinterpret_cast<Handle*>(handle);
}

inline uintptr_t factory(uintptr_t handle, uintptr_t custom) noexcept {
    try {
        if (!handle) return 0;
        auto* next = reinterpret_cast<ModuleFactory*>(custom);
        ModuleFactory* result = new SampleModuleFactory(*reinterpret_cast<Handle*>(handle), next);
        return reinterpret_cast<uintptr_t>(result);
    } catch (...) { return 0; }
}

inline int activeSlot(uintptr_t module) noexcept {
    auto* source = dynamic_cast<ActiveSlotSource*>(reinterpret_cast<Module*>(module));
    return source ? source->getActiveSlot() : -2;
}

template<typename F>
bool withProvider(uintptr_t handle, F operation) noexcept {
    if (!handle) return false;
    try {
        return operation(**reinterpret_cast<Handle*>(handle));
    } catch (...) { return false; }
}

inline int add(uintptr_t handle, const float* pcm, int count, int rate) noexcept {
    if (!pcm || count <= 0) return 0;
    int id = 0;
    withProvider(handle, [&](auto& provider) {
        id = provider.addSample(std::vector<float>(pcm, pcm + count), rate);
        return true;
    });
    return id;
}

inline bool remove(uintptr_t handle, int id) noexcept {
    return withProvider(handle, [&](auto& p) { return p.removeSample(id); });
}

inline bool get(uintptr_t handle, int index, int32_t* out) noexcept {
    if (!out) return false;
    return withProvider(handle, [&](auto& p) {
        const auto slot = p.getSlot(index);
        if (!slot) return false;
        out[0] = slot->sampleId;
        out[1] = slot->start;
        out[2] = slot->end;
        out[3] = slot->anchor;
        return true;
    });
}

inline bool set(uintptr_t handle, int index, int id, int start, int end, int anchor) noexcept {
    return withProvider(handle, [&](auto& p) {
        p.setSlot(index, id, start, end == -1 ? std::nullopt : std::optional<int>(end), anchor);
        return true;
    });
}

inline bool clear(uintptr_t handle, int index) noexcept {
    return withProvider(handle, [&](auto& p) { p.clearSlot(index); return true; });
}

inline bool setStart(uintptr_t handle, int index, int start) noexcept {
    return withProvider(handle, [&](auto& p) { p.setSlotStart(index, start); return true; });
}

inline bool setEnd(uintptr_t handle, int index, int end) noexcept {
    return withProvider(handle, [&](auto& p) { p.setSlotEnd(index, end); return true; });
}

inline bool setAnchor(uintptr_t handle, int index, int anchor) noexcept {
    return withProvider(handle, [&](auto& p) { p.setSlotAnchor(index, anchor); return true; });
}
}
