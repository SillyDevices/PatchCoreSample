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

#include "patchcore/module/Module.hpp"
#include "patchcore/module/ModuleParameter.hpp"
#include "patchcore/module/input/module/TriggerModuleInput.hpp"
#include "patchcore/sample/SampleProvider.hpp"
#include <atomic>
#include <map>
#include <memory>
#include <vector>

#define ONE_SHOT_PLAYER_PARAMETER_VOICES "voices"
#define ONE_SHOT_PLAYER_PARAMETER_RETRIGGER_MODE "retriggerMode"
#define ONE_SHOT_PLAYER_INPUT_TRIGGER "trigger"
#define ONE_SHOT_PLAYER_INPUT_VELOCITY "velocity"
#define ONE_SHOT_PLAYER_INPUT_STOP "stop"
#define ONE_SHOT_PLAYER_USER_SLOT "slot"
#define ONE_SHOT_PLAYER_USER_GAIN "gain"
#define ONE_SHOT_PLAYER_USER_FADE_OUT "fadeOut"
#define ONE_SHOT_PLAYER_OUTPUT "output"

enum class RetriggerMode { OVERLAP = 0, RESTART = 1 };

// Both the player and its poly proxy expose the same scalar state.
class ActiveSlotSource {
public:
    virtual ~ActiveSlotSource() = default;
    virtual int getActiveSlot() const noexcept = 0; // -1: unset or no consensus
};

class OneShotPlayerModule final : public Module, public ActiveSlotSource {
    struct Edge : TriggerModuleInput::OnTriggerCallback {
        bool fired = false;
        void onTrigger() override { fired = true; }
        bool poll(TriggerModuleInput& input, int index) {
            fired = false;
            input.processSample(index);
            return fired;
        }
    };
    Edge startEdge, stopEdge;

    // Ordinary FloatUserInput ports (including expose/poly proxies), sampled once per
    // block. The control thread never writes the DSP buffer, even for parameter locks.
    class Control final : public FloatUserInput {
    public:
        Control(const char* name, float initial);
        void setValue(float v) override;
        void setParameterLockValue(float v) override;
        void clearParameterLock() override;
        void prepareBlock(const BlockContext&) override;
        float target() const noexcept { return requested.load(std::memory_order_relaxed); }
    private:
        std::atomic<float> requested;
        float unlocked;
    };

public:
    static constexpr int DEFAULT_VOICES = 8;
    static constexpr int MAX_VOICES = 128;
    OneShotPlayerModule(std::string name, int sampleRate, std::shared_ptr<SampleProvider> provider,
                        int voices = DEFAULT_VOICES, RetriggerMode mode = RetriggerMode::OVERLAP);
    OneShotPlayerModule(std::string name, int sampleRate, std::shared_ptr<SampleProvider> provider,
                        const std::map<std::string, ModuleParameter>& parameters);
    std::unique_ptr<Module> clone() const override;
    std::unique_ptr<PolyProxyModule> createPolyModuleProxy(PolyModule* poly) const override;
    void onStartBlock(const BlockContext& context) override;
    void processSample(int sampleIndex) override;
    int getActiveSlot() const noexcept override;

    TriggerModuleInput trigger{ONE_SHOT_PLAYER_INPUT_TRIGGER, &startEdge};
    ModuleInput velocity{ONE_SHOT_PLAYER_INPUT_VELOCITY, 1.f};
    TriggerModuleInput stop{ONE_SHOT_PLAYER_INPUT_STOP, &stopEdge};
    EnumUserInput userSlot{ONE_SHOT_PLAYER_USER_SLOT, -1};
    Control userGain{ONE_SHOT_PLAYER_USER_GAIN, 1.f};
    Control userFadeOut{ONE_SHOT_PLAYER_USER_FADE_OUT, 0.005f};
    ModuleOutput output{ONE_SHOT_PLAYER_OUTPUT};

private:
    struct Voice {
        SampleView view{};
        int64_t frame = 0;
        uint32_t fraction = 0; // numerator; denominator = engine sample rate
        float level = 0.f;
        uint64_t order = 0;
        bool playing() const noexcept { return view.samples != nullptr; }
        float read(uint32_t rate) noexcept;
    };
    struct Lane {
        Voice main;
        Voice tail;
        int remaining = 0;
        float fadeStep = 0.f;
        void fade(int frames) noexcept;
        float read(uint32_t rate) noexcept;
    };
    void startVoice(float level, int fadeFrames) noexcept;

    // Shared ownership changes only on construction, clone and destruction.
    std::shared_ptr<SampleProvider> provider;
    RetriggerMode mode;
    std::vector<Lane> lanes;
    uint64_t order = 0;
    int currentSlot = -1;
    std::atomic<int> activeSlot{-1};
};
