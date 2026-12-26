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

#include <gtest/gtest.h>
#include <patchcore/module/PolyModule.hpp>
#include <patchcore/module/factory/DefaultModuleFactory.hpp>
#include <patchcore/module/factory/SampleModuleFactory.hpp>
#include <patchcore/modules/OneShotPlayerModule.hpp>
#include <patchcore/modules/input/ScheduledTriggerModule.hpp>
#include <patchcore/sample/DefaultSampleProvider.hpp>
#include <patchcore/synth/ModularSynth.hpp>
#include <array>
#include <chrono>
#include <cstdint>
#include <future>
#include <initializer_list>
#include <limits>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
constexpr int rate = 48000;
constexpr int block = PATCHCORE_BLOCK_SIZE;

void expectSlot(const DefaultSampleProvider& provider, int index, SampleSlot expected) {
    const auto slot = provider.getSlot(index);
    ASSERT_TRUE(slot);
    EXPECT_EQ(slot->sampleId, expected.sampleId);
    EXPECT_EQ(slot->start, expected.start);
    EXPECT_EQ(slot->end, expected.end);
    EXPECT_EQ(slot->anchor, expected.anchor);
}

TEST(DefaultSampleProviderTest, ValidatesBeforeReplacingAndKeepsAnchorInsideSlice) {
    EXPECT_THROW(DefaultSampleProvider{0}, std::invalid_argument);
    DefaultSampleProvider provider(2);
    EXPECT_FALSE(provider.getSlot(0));
    EXPECT_THROW(provider.getSlot(-1), std::out_of_range);
    EXPECT_THROW(provider.clearSlot(2), std::out_of_range);
    EXPECT_THROW(provider.setSlotEnd(0, 1), std::invalid_argument);
    EXPECT_THROW(provider.addSample({}, rate), std::invalid_argument);
    EXPECT_THROW(provider.addSample({1}, 0), std::invalid_argument);
    EXPECT_THROW(provider.addSample({std::numeric_limits<float>::quiet_NaN()}, rate), std::invalid_argument);

    const int id = provider.addSample({0, 1, 0, -1, 0}, rate);
    provider.setSlot(0, id);
    expectSlot(provider, 0, {id, 0, 5, 0});
    const SampleSlot valid{id, 1, 4, 2};
    provider.setSlot(0, valid);
    const SampleSlot invalid[] = {{-1, 0, 1, 0}, {id, -1, 4, 0}, {id, 0, 6, 0},
                                  {id, 2, 2, 2}, {id, 1, 4, 0}, {id, 1, 4, 4}};
    for (auto slot : invalid) {
        EXPECT_THROW(provider.setSlot(0, slot), std::invalid_argument);
        expectSlot(provider, 0, valid);
    }
    EXPECT_THROW(provider.setSlotStart(0, 4), std::invalid_argument);
    EXPECT_THROW(provider.setSlotEnd(0, 1), std::invalid_argument);
    EXPECT_THROW(provider.setSlotAnchor(0, 4), std::invalid_argument);
    expectSlot(provider, 0, valid);
    provider.setSlotStart(0, 3);
    expectSlot(provider, 0, {id, 3, 4, 3});
    provider.setSlotStart(0, 0);
    provider.setSlotEnd(0, 3);
    expectSlot(provider, 0, {id, 0, 3, 2});
    provider.setSlotAnchor(0, 1);
    expectSlot(provider, 0, {id, 0, 3, 1});
}

TEST(DefaultSampleProviderTest, OnlyLastUnassignmentAllowsRemovalAndIdsAreNotReused) {
    DefaultSampleProvider provider(2);
    const int id = provider.addSample({1}, rate);
    provider.setSlot(0, id);
    const auto copy = provider.getSlot(0).value();
    provider.setSlot(1, copy);
    EXPECT_FALSE(provider.removeSample(id));
    provider.clearSlot(0);
    EXPECT_FALSE(provider.getSlot(0));
    EXPECT_FALSE(provider.removeSample(id));
    provider.clearSlot(1);
    EXPECT_TRUE(provider.removeSample(id));
    EXPECT_FALSE(provider.removeSample(id));
    EXPECT_NE(provider.addSample({1}, rate), id);
    EXPECT_THROW(provider.setSlot(0, copy), std::invalid_argument);
}

FixedBuffer render(OneShotPlayerModule& player, std::int64_t blockIndex,
                   std::initializer_list<int> hits = {}, int stop = -1) {
    player.onStartBlock({block, rate, blockIndex * block});
    player.trigger.value.fill(0);
    player.stop.value.fill(0);
    for (int hit : hits) player.trigger.value[hit] = 1;
    if (stop >= 0) player.stop.value[stop] = 1;
    player.processBlock();
    return player.output.value;
}

// An omitted suffix in an expected block means silence, not unchecked samples.
void expectAudio(const FixedBuffer& actual, const FixedBuffer& expected) {
    for (int i = 0; i < block; ++i) {
        ASSERT_FLOAT_EQ(actual[i], expected[i]) << "frame " << i;
    }
}

class SampleTest : public testing::Test {
protected:
    std::shared_ptr<DefaultSampleProvider> samples = std::make_shared<DefaultSampleProvider>(3);
    SampleModuleFactory sampleFactory{samples};
    DefaultModuleFactory factory{nullptr, &sampleFactory};
};

TEST_F(SampleTest, SilentUntilSelectedThenPlaysFromStartNotAnchorAtUnityWithoutVelocity) {
    const int id = samples->addSample({-1, .25f, .5f, -.75f, 1}, rate);
    samples->setSlot(0, SampleSlot{id, 1, 3, 2});
    samples->setSlot(1, SampleSlot{id, 3, 4, 3});
    OneShotPlayerModule player("player", rate, samples);
    EXPECT_EQ(player.getActiveSlot(), -1);
    expectAudio(render(player, 0, {0}), {});
    player.userSlot.setValue(2); // Empty is still a valid selection.
    expectAudio(render(player, 1, {0}), {});
    EXPECT_EQ(player.getActiveSlot(), 2);
    player.userSlot.setValue(0);
    player.onStartBlock({block, rate, 2 * block});
    player.userSlot.setValue(1); // Too late for this block.
    player.trigger.value = {0, 0, 1};
    player.processBlock();
    expectAudio(player.output.value, {0, 0, .25f, .5f});
    EXPECT_EQ(player.getActiveSlot(), 0);
    expectAudio(render(player, 3, {0}), {-.75f});
    EXPECT_EQ(player.getActiveSlot(), 1);
}

TEST_F(SampleTest, ConnectedVelocityIncludingZeroIsLatchedPerHitBeforeGain) {
    samples->setSlot(0, samples->addSample(std::vector<float>(6, 1), rate));
    ModuleOutput source("velocity");
    OneShotPlayerModule player("player", rate, samples);
    player.velocity.connect(&source);
    player.userSlot.setValue(0);
    player.userGain.setValue(.5f);
    player.onStartBlock({block, rate, 0});
    player.trigger.value = {1, 0, 1, 0, 1};
    player.velocity.value = {.25f, 1, 0, 1, .5f, 1};
    player.processBlock();
    expectAudio(player.output.value, {.125f, .125f, .125f, .125f, .375f, .375f, .25f, .25f, .25f, .25f});
}

TEST_F(SampleTest, TwoLanesStealOldestInOverlapButRestartReplacesEveryHit) {
    samples->setSlot(0, samples->addSample({.125f, .125f, .25f, .25f, .5f, .5f}, rate));
    auto check = [&](int mode, const FixedBuffer& expected) {
        SCOPED_TRACE(mode);
        auto module = factory.createModule("ONE_SHOT_PLAYER", "player", rate,
                {{"voices", ModuleParameter(2)}, {"retriggerMode", ModuleParameter(mode)}});
        ASSERT_NE(module, nullptr);
        auto& player = dynamic_cast<OneShotPlayerModule&>(*module);
        player.userSlot.setValue(0);
        player.userFadeOut.setValue(0);
        expectAudio(render(player, 0, {0, 2, 4, 6}), expected);
    };
    check(0, {.125f, .125f, .375f, .375f, .375f, .375f, .375f, .375f, .75f, .75f, .5f, .5f});
    check(1, {.125f, .125f, .125f, .125f, .125f, .125f, .125f, .125f, .25f, .25f, .5f, .5f});
}

TEST_F(SampleTest, StopCutsOrFadesAllVoicesWithoutDeselecting) {
    samples->setSlot(0, samples->addSample(std::vector<float>(block, .25f), rate));
    OneShotPlayerModule player("player", rate, samples);
    player.userSlot.setValue(0);
    player.userFadeOut.setValue(0);
    expectAudio(render(player, 0, {0, 2}, 3), {.25f, .25f, .5f});
    EXPECT_EQ(player.getActiveSlot(), 0);
    player.userFadeOut.setValue(8.f / rate);
    const auto out = render(player, 1, {0, 2}, 4);
    EXPECT_FLOAT_EQ(out[3], .5f);
    EXPECT_LT(out[6], .5f);
    EXPECT_GT(out[10], 0);
    for (int i = 5; i <= 12; ++i) EXPECT_LE(out[i], out[i - 1]);
    EXPECT_FLOAT_EQ(out[12], 0);
    EXPECT_EQ(player.getActiveSlot(), 0);
}

TEST_F(SampleTest, ImmediateStopAlsoCutsAnAlreadyFadingTail) {
    samples->setSlot(0, samples->addSample(std::vector<float>(4 * block, .25f), rate));
    OneShotPlayerModule player("player", rate, samples, 1);
    player.userSlot.setValue(0);
    EXPECT_GT(render(player, 0, {0}, block - 3).back(), 0);
    player.userFadeOut.setValue(0);
    expectAudio(render(player, 1, {}, 0), {});
    EXPECT_EQ(player.getActiveSlot(), 0);
}

TEST_F(SampleTest, SingleLaneAttacksDuringFadeAndSwitchDropsBothMainAndTail) {
    std::vector<float> pcm(block, .125f);
    pcm.front() = .75f;
    const int old = samples->addSample(pcm, rate);
    samples->setSlot(0, old);
    samples->setSlot(1, samples->addSample({-.5f}, rate));
    OneShotPlayerModule player("player", rate, samples, 1, RetriggerMode::RESTART);
    player.userSlot.setValue(0);
    const auto out = render(player, 0, {0, 3, block - 5, block - 2}, 3);
    EXPECT_GE(out[3], .75f); // A simultaneous stop must not delay the new attack.
    EXPECT_GE(out[block - 2], .75f);
    EXPECT_GT(out.back(), .125f); // Both the new voice and an old tail are still audible.
    player.userSlot.setValue(1);
    EXPECT_EQ(player.getActiveSlot(), 0);
    expectAudio(render(player, 1), {}); // Switching is not a trigger.
    ASSERT_EQ(player.getActiveSlot(), 1);
    samples->clearSlot(0);
    EXPECT_TRUE(samples->removeSample(old));
    expectAudio(render(player, 2, {0}), {-.5f});
}

TEST_F(SampleTest, ResamplingClampsInterpolationAtExclusiveEndAndPreservesDuration) {
    const int slow = samples->addSample({-1, .25f, .75f, -1}, rate / 2);
    samples->setSlot(0, SampleSlot{slow, 1, 3, 2});
    samples->setSlot(1, SampleSlot{slow, 2, 3, 2});
    samples->setSlot(2, samples->addSample({1, -1, .5f, -1, .25f}, 2 * rate));
    OneShotPlayerModule player("player", rate, samples);
    player.userSlot.setValue(0);
    expectAudio(render(player, 0, {0}), {.25f, .5f, .75f, .75f});
    player.userSlot.setValue(1);
    expectAudio(render(player, 1, {0}), {.75f, .75f});
    player.userSlot.setValue(2);
    expectAudio(render(player, 2, {0}), {1, .5f, .25f});
}

TEST_F(SampleTest, CloneSharesProviderAndSettingsNotVoicesOrSelectionChanges) {
    const int id = samples->addSample({1, .5f, .25f, -.5f}, rate);
    samples->setSlot(0, id);
    OneShotPlayerModule player("player", rate, samples);
    player.userSlot.setValue(0);
    player.userGain.setValue(.5f);
    EXPECT_FLOAT_EQ(render(player, 0, {block - 2}).back(), .25f);
    auto module = player.clone();
    ASSERT_NE(module, nullptr);
    auto& copy = dynamic_cast<OneShotPlayerModule&>(*module);
    EXPECT_EQ(copy.getActiveSlot(), -1);
    expectAudio(render(copy, 0, {2}), {0, 0, .5f, .25f, .125f, -.25f});
    samples->setSlot(1, SampleSlot{id, 0, 1, 0});
    copy.userSlot.setValue(1);
    expectAudio(render(copy, 1, {0}), {.5f});
    player.userSlot.setValue(1);
    player.userSlot.setValue(0); // Same effective slot: keep the original voice running.
    expectAudio(render(player, 1), {.125f, -.25f});
    EXPECT_EQ(player.getActiveSlot(), 0);
    EXPECT_EQ(copy.getActiveSlot(), 1);
}

struct DrumSynth : ModularSynth {
    ScheduledTriggerModule& hits = dynamic_cast<ScheduledTriggerModule&>(
            *createModule(SCHEDULED_TRIGGER_MODULE_TYPE_NAME, "hits", {}));
    OneShotPlayerModule& player = dynamic_cast<OneShotPlayerModule&>(
            *createModule("ONE_SHOT_PLAYER", "player", {}));

    explicit DrumSynth(ModuleFactory* factory) : ModularSynth(factory, rate) {
        addPatch(&hits.output, &player.trigger);
        addPatch(&hits.velocity, &player.velocity);
        addPatch(&player.output, getMonoOutput());
    }
};

TEST_F(SampleTest, ScheduledEdgesRenderExactPcmAcrossBlockBoundaries) {
    const std::vector<float> pcm{1, -.5f, .25f};
    samples->setSlot(0, samples->addSample(pcm, rate));
    DrumSynth synth(&factory);
    auto& player = synth.player;
    EXPECT_EQ(player.getModuleInput("trigger"), &player.trigger);
    EXPECT_EQ(player.getModuleInput("velocity"), &player.velocity);
    EXPECT_EQ(player.getModuleInput("stop"), &player.stop);
    EXPECT_EQ(player.getModuleOutput("output"), &player.output);
    EXPECT_EQ(player.getUserInput("slot"), &player.userSlot);
    EXPECT_EQ(player.getUserInput("gain"), &player.userGain);
    EXPECT_EQ(player.getUserInput("fadeOut"), &player.userFadeOut);
    player.userSlot.setValue(0);

    std::array<float, 3 * block> expected{};
    auto hit = [&](int frame, float velocity) {
        ASSERT_TRUE(synth.hits.scheduleTrigger(frame, velocity));
        for (size_t i = 0; i < pcm.size(); ++i) expected[frame + i] += pcm[i] * velocity;
    };
    hit(0, 1);
    hit(block / 2, .5f);
    hit(block - 1, .75f);
    ASSERT_TRUE(synth.hits.scheduleTrigger(block, .25f)); // Still high: no second attack.
    hit(2 * block - 1, .25f);
    hit(2 * block + 1, .5f); // One low frame separates the edges.
    ASSERT_TRUE(synth.hits.scheduleTrigger(3 * block));
    StereoBlock out;
    for (int start = 0; start < 3 * block; start += block) {
        synth.computeBlock(out);
        for (int i = 0; i < block; ++i) {
            ASSERT_FLOAT_EQ(out.left[i], expected[start + i]) << "frame " << start + i;
            ASSERT_FLOAT_EQ(out.right[i], expected[start + i]) << "frame " << start + i;
        }
    }
    // The scheduled event uses the slot selected at render time, not enqueue time.
    samples->setSlot(1, samples->addSample({-.5f}, rate));
    player.userSlot.setValue(1);
    synth.computeBlock(out);
    expectAudio(out.left, {-.5f});
}

TEST_F(SampleTest, NonIntegralRateAlignsSourceAnchorAndEndsWithoutAnExtraFrame) {
    // 147 source frames equal 160 engine frames at 44100 -> 48000 Hz.
    std::vector<float> pcm(296, .125f);
    pcm[148] = .75f;
    samples->setSlot(0, {samples->addSample(pcm, 44100), 1, 295, 148});
    DrumSynth synth(&factory);
    synth.player.userSlot.setValue(0);
    const auto slot = samples->getSlot(0).value();
    const int targetFrame = 200;
    const int trigger = targetFrame - (slot.anchor - slot.start) * rate / 44100;
    ASSERT_TRUE(synth.hits.scheduleTrigger(trigger));
    StereoBlock out;
    for (int start = 0; start < trigger + 320 + 1; start += block) {
        synth.computeBlock(out);
        for (int i = 0; i < block; ++i) {
            const int frame = start + i;
            if (frame < trigger || frame >= trigger + 320) {
                EXPECT_FLOAT_EQ(out.left[i], 0.f);
            } else if (frame == targetFrame) {
                EXPECT_FLOAT_EQ(out.left[i], .75f);
            } else {
                EXPECT_GE(out.left[i], .125f);
                EXPECT_LT(out.left[i], .75f);
            }
        }
    }
}

TEST_F(SampleTest, RecreateGraphWithSameProviderAndReassignedSlotStartsFreshAtFrameZero) {
    const int second = samples->addSample({-.75f}, rate);
    const int first = samples->addSample(std::vector<float>(2 * block, .5f), rate);
    for (int id : {first, second}) {
        samples->setSlot(1, id);
        DrumSynth synth(&factory);
        synth.player.userSlot.setValue(1);
        ASSERT_TRUE(synth.hits.scheduleTrigger(0));
        StereoBlock out;
        synth.computeBlock(out);
        FixedBuffer expected{-.75f};
        if (id == first) expected.fill(.5f);
        expectAudio(out.left, expected);
        synth.player.userSlot.setValue(2); // Destruction must not need another block.
    }
    expectSlot(*samples, 1, {second, 0, 1, 0});
}

TEST_F(SampleTest, PolyProxyRequiresAgreementEvenOutsideActiveVoiceCount) {
    PolyModule poly(&factory, "poly", rate, 2);
    Module* proxy = poly.createModule("ONE_SHOT_PLAYER", "player", {});
    auto* state = dynamic_cast<ActiveSlotSource*>(proxy);
    ASSERT_NE(state, nullptr);
    auto* slot = dynamic_cast<EnumUserInput*>(poly.exposeUserInput(proxy->getUserInput("slot"), "kit"));
    ASSERT_NE(slot, nullptr);
    auto* first = poly.getVoice(0)->getModule("player");
    auto* second = poly.getVoice(1)->getModule("player");
    ASSERT_NE(dynamic_cast<ActiveSlotSource*>(first), nullptr);
    ASSERT_NE(dynamic_cast<ActiveSlotSource*>(second), nullptr);
    EXPECT_EQ(state->getActiveSlot(), -1);
    slot->setValue(0);
    first->onStartBlock({block, rate, 0});
    EXPECT_EQ(state->getActiveSlot(), -1);
    second->onStartBlock({block, rate, 0});
    EXPECT_EQ(state->getActiveSlot(), 0);
    poly.setActiveVoiceCount(1);
    slot->setValue(1);
    EXPECT_EQ(state->getActiveSlot(), 0);
    first->onStartBlock({block, rate, block});
    EXPECT_EQ(state->getActiveSlot(), -1);
    second->onStartBlock({block, rate, block});
    EXPECT_EQ(state->getActiveSlot(), 1);
}

TEST_F(SampleTest, AlternatingSlotsCanBeRewrittenOnlyAfterAudioAcknowledgesTheSwitch) {
    PatchModule patch(&factory, "patch", rate);
    auto& player = dynamic_cast<OneShotPlayerModule&>(*patch.createModule("ONE_SHOT_PLAYER", "player", {}));
    auto& exposed = dynamic_cast<EnumUserInput&>(*patch.exposeUserInput(&player.userSlot, "kit"));
    constexpr int rounds = 64;
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::seconds(5);
    auto audio = std::async(std::launch::async, [&] {
        std::vector<FixedBuffer> attacks;
        int previous = -1;
        for (int b = 0; attacks.size() < rounds && Clock::now() < deadline; ++b) {
            auto out = render(player, b, {0});
            const int active = player.getActiveSlot();
            if (active != previous) attacks.push_back(out);
            previous = active;
        }
        return attacks;
    });
    for (int i = 0; i < rounds; ++i) {
        const int slot = i % 2;
        const auto old = samples->getSlot(slot);
        const int start = (i / 2) % 2;
        std::vector<float> pcm(4, -1);
        pcm[start] = (i + 1) / 128.f;
        pcm[start + 1] = .25f;
        const int id = samples->addSample(pcm, rate);
        samples->setSlot(slot, SampleSlot{id, start, start + 2, start + 1});
        if (old) EXPECT_TRUE(samples->removeSample(old->sampleId));
        (slot ? exposed : player.userSlot).setValue(slot);
        while (player.getActiveSlot() != slot && Clock::now() < deadline) std::this_thread::yield();
        ASSERT_EQ(player.getActiveSlot(), slot) << "switch " << i;
    }
    const auto attacks = audio.get();
    ASSERT_EQ(attacks.size(), rounds);
    for (int i = 0; i < rounds; ++i) {
        SCOPED_TRACE(i);
        expectAudio(attacks[i], {(i + 1) / 128.f, .25f});
    }
}
} // namespace
