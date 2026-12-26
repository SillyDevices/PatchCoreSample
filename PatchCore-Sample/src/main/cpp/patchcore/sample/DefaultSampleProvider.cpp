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

#include "patchcore/sample/DefaultSampleProvider.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

DefaultSampleProvider::DefaultSampleProvider(int slotCount) {
    if (slotCount <= 0) throw std::invalid_argument("slotCount must be positive");
    slots.resize(slotCount);
}

int DefaultSampleProvider::addSample(std::vector<float> pcm, int sampleRate) {
    if (sampleRate <= 0 || pcm.empty() || pcm.size() > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Invalid PCM length or sample rate");
    }
    for (float value : pcm) {
        if (!std::isfinite(value)) throw std::invalid_argument("Non-finite PCM");
    }
    if (nextId > std::numeric_limits<int>::max()) throw std::overflow_error("Sample IDs exhausted");
    const int id = static_cast<int>(nextId);
    samples.emplace(id, Sample{std::move(pcm), sampleRate});
    ++nextId;
    return id;
}

bool DefaultSampleProvider::removeSample(int sampleId) {
    for (const auto& entry : slots) {
        if (entry.slot.sampleId == sampleId) return false;
    }
    return samples.erase(sampleId) != 0;
}

std::optional<SampleSlot> DefaultSampleProvider::getSlot(int index) const {
    const auto& entry = slots.at(index);
    if (!entry.samples) return std::nullopt;
    return entry.slot;
}

SampleSlot DefaultSampleProvider::assignedSlot(int index) const {
    auto slot = getSlot(index);
    if (!slot) throw std::invalid_argument("Empty sample slot");
    return *slot;
}

void DefaultSampleProvider::setSlot(int index, SampleSlot slot) {
    setSlot(index, slot.sampleId, slot.start, slot.end, slot.anchor);
}

void DefaultSampleProvider::setSlot(int index, int sampleId, int start,
                                    std::optional<int> end, std::optional<int> anchor) {
    const auto found = samples.find(sampleId);
    if (found == samples.end()) throw std::invalid_argument("Unknown sample ID");
    const Sample& sample = found->second;
    const int length = static_cast<int>(sample.pcm.size());
    const int limit = end.value_or(length);
    const int hit = anchor.value_or(start);
    if (start < 0 || start > hit || hit >= limit || limit > length) {
        throw std::invalid_argument("Expected 0 <= start <= anchor < end <= frame count");
    }
    publish(index, {sample.pcm.data(), sample.sampleRate, {sampleId, start, limit, hit}});
}

void DefaultSampleProvider::setSlotStart(int index, int start) {
    auto slot = assignedSlot(index);
    slot.start = start;
    slot.anchor = std::max(slot.anchor, start);
    setSlot(index, slot);
}

void DefaultSampleProvider::setSlotEnd(int index, int end) {
    auto slot = assignedSlot(index);
    if (end <= slot.start) throw std::invalid_argument("End must be after start");
    slot.end = end;
    slot.anchor = std::min(slot.anchor, end - 1);
    setSlot(index, slot);
}

void DefaultSampleProvider::setSlotAnchor(int index, int anchor) {
    auto slot = assignedSlot(index);
    slot.anchor = anchor;
    setSlot(index, slot);
}

void DefaultSampleProvider::clearSlot(int index) {
    publish(index, {});
}

void DefaultSampleProvider::publish(int index, SampleView value) {
    slots.at(index) = value;
    // Must precede the subsequent relaxed userSlot.setValue on this thread.
    // The player's acquire fence follows the corresponding relaxed load.
    std::atomic_thread_fence(std::memory_order_release);
}

const SampleView* DefaultSampleProvider::view(int index) const noexcept {
    if (index < 0 || index >= getSlotCount()) return nullptr;
    const auto& entry = slots[index];
    return entry.samples ? &entry : nullptr;
}
