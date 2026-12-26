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

#include "patchcore/modules/OneShotPlayerModule.hpp"
#include "patchcore/module/PolyProxyModule.hpp"
#include "patchcore/sample/SampleReader.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
static_assert(std::atomic<float>::is_always_lock_free);
static_assert(std::atomic<int>::is_always_lock_free);

class PolyProxyOneShotPlayerModule final : public PolyProxyModule, public ActiveSlotSource {
public:
    PolyProxyOneShotPlayerModule(const Module* player, PolyModule* poly)
        : PolyProxyModule(player, poly) {
        players.reserve(modulesToProxy.size());
        for (auto* module : modulesToProxy) {
            auto* instance = dynamic_cast<OneShotPlayerModule*>(module);
            if (!instance) throw std::invalid_argument("Expected a OneShotPlayerModule in every voice");
            players.push_back(instance);
        }
    }

    int getActiveSlot() const noexcept override {
        // Only on a control-side query. Include temporarily inactive voices as well.
        if (players.empty()) return -1;
        const int slot = players.front()->getActiveSlot();
        for (size_t i = 1; i < players.size(); ++i) {
            if (players[i]->getActiveSlot() != slot) return -1;
        }
        return slot;
    }
private:
    std::vector<const OneShotPlayerModule*> players;
};

float unit(float value) noexcept {
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}
}

OneShotPlayerModule::Control::Control(const char* name, float initial)
    : FloatUserInput(name), requested(initial), unlocked(initial) {
    value.fill(initial);
}

void OneShotPlayerModule::Control::setValue(float v) {
    unlocked = unit(v);
    clearParameterLock();
}

void OneShotPlayerModule::Control::setParameterLockValue(float v) {
    requested.store(unit(v), std::memory_order_relaxed);
}

void OneShotPlayerModule::Control::clearParameterLock() {
    requested.store(unlocked, std::memory_order_relaxed);
}

void OneShotPlayerModule::Control::prepareBlock(const BlockContext&) {
    const float v = target();
    if (v != value[0]) value.fill(v);
}

OneShotPlayerModule::OneShotPlayerModule(std::string name, int sampleRate,
        std::shared_ptr<SampleProvider> provider, const std::map<std::string, ModuleParameter>& parameters)
    : OneShotPlayerModule(std::move(name), sampleRate, std::move(provider),
          ModuleParameter::getIntOrDefault(parameters, ONE_SHOT_PLAYER_PARAMETER_VOICES, DEFAULT_VOICES),
          static_cast<RetriggerMode>(ModuleParameter::getIntOrDefault(
              parameters, ONE_SHOT_PLAYER_PARAMETER_RETRIGGER_MODE, 0))) {}

OneShotPlayerModule::OneShotPlayerModule(std::string name, int sampleRate,
        std::shared_ptr<SampleProvider> provider, int voices, RetriggerMode mode)
    : Module(std::move(name), sampleRate), provider(std::move(provider)), mode(mode) {
    if (!this->provider || sampleRate <= 0 || voices < 1 || voices > MAX_VOICES ||
        (mode != RetriggerMode::OVERLAP && mode != RetriggerMode::RESTART)) {
        throw std::invalid_argument("Invalid one-shot player configuration");
    }
    // RESTART only ever plays one attack and its displaced tail.
    lanes.resize(mode == RetriggerMode::RESTART ? 1 : voices);
    // The router overwrites connected buffers (including real zeros) and restores
    // the disconnected value on unpatch. Set the same initial value before patching.
    velocity.value.fill(velocity.getDisconnectedValue());
    registerInput(trigger);
    registerInput(velocity);
    registerInput(stop);
    registerUserInput(userSlot);
    registerUserInput(userGain);
    registerUserInput(userFadeOut);
    registerOutput(output);
}

std::unique_ptr<Module> OneShotPlayerModule::clone() const {
    auto copy = std::make_unique<OneShotPlayerModule>(name, sampleRate, provider,
                                                     static_cast<int>(lanes.size()), mode);
    copy->userSlot.copyFrom(*getUserInputs().at(ONE_SHOT_PLAYER_USER_SLOT));
    copy->userGain.setValue(userGain.target());
    copy->userFadeOut.setValue(userFadeOut.target());
    return copy;
}

std::unique_ptr<PolyProxyModule> OneShotPlayerModule::createPolyModuleProxy(PolyModule* poly) const {
    return std::make_unique<PolyProxyOneShotPlayerModule>(this, poly);
}

int OneShotPlayerModule::getActiveSlot() const noexcept {
    return activeSlot.load(std::memory_order_acquire);
}

void OneShotPlayerModule::onStartBlock(const BlockContext& context) {
    Module::onStartBlock(context);
    const int requested = userSlot.getValue();
    if (requested == currentSlot) return;

    // Paired with DefaultSampleProvider::publish via the relaxed userSlot index.
    std::atomic_thread_fence(std::memory_order_acquire);
    for (auto& lane : lanes) lane = {};
    currentSlot = requested;
    // No tail or pending attack may reference the old PCM after this point.
    activeSlot.store(currentSlot, std::memory_order_release);
}

float OneShotPlayerModule::Voice::read(uint32_t rate) noexcept {
    if (!playing()) return 0.f;
    float sample;
    if (static_cast<uint32_t>(view.sampleRate) == rate) {
        sample = view.samples[frame++];
    } else {
        // Exact rational progression avoids a one-frame drift at slice boundaries.
        sample = SampleReader::read(view, frame, static_cast<float>(fraction) / rate);
        fraction += static_cast<uint32_t>(view.sampleRate);
        frame += fraction / rate;
        fraction %= rate;
    }
    if (frame >= view.slot.end) view.samples = nullptr;
    return sample * level;
}

void OneShotPlayerModule::Lane::fade(int frames) noexcept {
    if (frames == 0) {
        // An immediate stop must also cut any previously started fade.
        *this = {};
        return;
    }
    if (!main.playing()) return;
    // A lane reserves one tail. If stolen again during the fade, the newest tail wins.
    tail = main;
    remaining = frames;
    fadeStep = 1.f / frames;
    main = {};
}

float OneShotPlayerModule::Lane::read(uint32_t rate) noexcept {
    float sample = main.read(rate);
    if (tail.playing()) {
        sample += tail.read(rate) * (remaining * fadeStep);
        if (--remaining == 0) tail = {};
    }
    return sample;
}

void OneShotPlayerModule::startVoice(float level, int fadeFrames) noexcept {
    if (currentSlot < 0) return;
    const SampleView* view = provider->view(currentSlot);
    if (!view) return;
    Lane* selected = &lanes.front();
    if (mode == RetriggerMode::OVERLAP) {
        for (auto& lane : lanes) {
            if (!lane.main.playing()) {
                selected = &lane;
                break;
            }
            if (lane.main.order < selected->main.order) selected = &lane;
        }
    }
    selected->fade(fadeFrames);
    selected->main = {*view, view->slot.start, 0, unit(level), ++order};
}

void OneShotPlayerModule::processSample(int sampleIndex) {
    const bool stopping = stopEdge.poll(stop, sampleIndex);
    const bool starting = startEdge.poll(trigger, sampleIndex);
    if (stopping || starting) {
        const int frames = static_cast<int>(userFadeOut.value[sampleIndex] * double(sampleRate) + 0.5);
        if (stopping) {
            for (auto& lane : lanes) lane.fade(frames);
        }
        // A simultaneous stop affects only the old sound, never the new attack.
        if (starting) startVoice(velocity.value[sampleIndex], frames);
    }

    float sum = 0.f;
    for (auto& lane : lanes) sum += lane.read(sampleRate);
    output.value[sampleIndex] = sum * userGain.value[sampleIndex];
}
