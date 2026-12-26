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

#include "patchcore/sample/SampleProvider.hpp"
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

// One serialized control thread owns all operations except view(). Only edit slots
// which are neither selected nor pending in any player. See README for handoff.
class DefaultSampleProvider final : public SampleProvider {
public:
    explicit DefaultSampleProvider(int slotCount);
    DefaultSampleProvider(const DefaultSampleProvider&) = delete;
    DefaultSampleProvider& operator=(const DefaultSampleProvider&) = delete;

    int addSample(std::vector<float> pcm, int sampleRate);
    bool removeSample(int sampleId);
    int getSlotCount() const noexcept { return static_cast<int>(slots.size()); }

    std::optional<SampleSlot> getSlot(int index) const;
    void setSlot(int index, SampleSlot slot);
    void setSlot(int index, int sampleId, int start = 0,
                 std::optional<int> end = {}, std::optional<int> anchor = {});
    void setSlotStart(int index, int start);
    void setSlotEnd(int index, int end);
    void setSlotAnchor(int index, int anchor);
    void clearSlot(int index);

    const SampleView* view(int index) const noexcept override;

private:
    struct Sample {
        std::vector<float> pcm;
        int sampleRate;
    };
    SampleSlot assignedSlot(int index) const;
    void publish(int index, SampleView value);

    // Rehashing the control-side registry must not move the underlying PCM.
    std::unordered_map<int, Sample> samples;
    int64_t nextId = 1;
    std::vector<SampleView> slots;
};
