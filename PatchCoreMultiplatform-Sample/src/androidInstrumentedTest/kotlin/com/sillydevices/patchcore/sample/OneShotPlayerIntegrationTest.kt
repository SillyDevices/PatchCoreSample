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

package com.sillydevices.patchcore.sample

import androidx.test.ext.junit.runners.AndroidJUnit4
import com.sillydevices.patchcore.PatchCore
import com.sillydevices.patchcore.android.jni.ModularSynthTesterJni
import com.sillydevices.patchcore.module.PolyModule
import com.sillydevices.patchcore.module.factory.ModuleFactory
import com.sillydevices.patchcore.module.factory.builder.createDefaultModuleFactory
import com.sillydevices.patchcore.module.factory.builder.createDefaultWaveTableProvider
import com.sillydevices.patchcore.modules.IndicatorModule
import com.sillydevices.patchcore.modules.input.ScheduledTriggerModule
import com.sillydevices.patchcore.sample.factory.builder.createSampleModuleFactory
import com.sillydevices.patchcore.sample.modules.OneShotPlayerModule
import com.sillydevices.patchcore.sample.modules.RetriggerMode
import com.sillydevices.patchcore.synth.ModularSynth
import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class OneShotPlayerIntegrationTest {
    private val a = SlotId(0)
    private val b = SlotId(7)
    private lateinit var provider: DefaultSampleProvider
    private lateinit var sampleFactory: ModuleFactory
    private lateinit var patchCore: PatchCore

    @Before
    fun setUp() {
        provider = DefaultSampleProvider(slotCount = 8)
        patchCore = PatchCore(moduleFactory = {
            sampleFactory = createSampleModuleFactory(provider)
            createDefaultModuleFactory(createDefaultWaveTableProvider(44_100), sampleFactory)
        })
    }

    @After
    fun tearDown() {
        if (::patchCore.isInitialized) patchCore.release()
        if (::sampleFactory.isInitialized) sampleFactory.release()
        if (::provider.isInitialized) provider.release()
    }

    private fun <T : ModularSynth> withSynth(graph: T, test: T.() -> Unit) {
        val synth = patchCore.createSynth(graph)
        try {
            synth.test()
        } finally {
            synth.release()
        }
    }

    private abstract class CapturingSynth : ModularSynth() {
        val hits by module { ScheduledTriggerModule(auto) }
        val probe by module { IndicatorModule(auto) }
        private val buffer by lazy { probe.getBuffer(timeScale = 0.1f) }

        fun hit(offset: Int = 0, velocity: Float = 1f) {
            assertTrue(hits.scheduleTrigger(renderFrame + offset, velocity))
        }

        fun render(): FloatArray {
            // Request the buffer before the first block. Each test fits without ring wrap.
            val samples = buffer.getList()
            val start = renderFrame
            check(start + frameSize <= samples.size)
            ModularSynthTesterJni.renderBlock(this)
            assertEquals(start + frameSize, renderFrame)
            return FloatArray(frameSize) { samples[start.toInt() + it] }
        }

        // Unspecified frames must be silent, including the frame at the exclusive end.
        fun expectBlock(vararg expected: Float) {
            require(expected.size <= frameSize)
            assertArrayEquals("Block at $renderFrame", expected.copyOf(frameSize), render(), 0.00001f)
        }
    }

    private class PlayerSynth(
        initialSlot: SlotId? = null,
        voices: Int = 2,
        mode: RetriggerMode = RetriggerMode.OVERLAP
    ) : CapturingSynth() {
        val stops by module { ScheduledTriggerModule(auto) }
        val player by module {
            OneShotPlayerModule(auto, voices = voices, retriggerMode = mode) config {
                if (initialSlot != null) userSlot.setValue(initialSlot)
            }
        }
        val slot by expose(player.userSlot)

        override val patch = createPatch {
            hits.output connect player.trigger
            hits.velocity connect player.velocity
            stops.output connect player.stop
            player.output connect probe.input
        }
    }

    @Test
    fun selectionIsAcknowledgedOnlyByRenderingAndNeverTriggersAudio() {
        provider.setSlot(a, provider.addSample(floatArrayOf(0.5f), 44_100))
        withSynth(PlayerSynth()) {
            assertNull(player.activeSlot)
            hit()
            expectBlock()
            assertNull(player.activeSlot) // Slot zero is populated, not implicitly selected.

            slot.setValue(b)
            assertNull(player.activeSlot)
            hit()
            expectBlock()
            assertEquals(b, player.activeSlot) // Empty is still a selection.

            player.userSlot.setValue(a)
            assertEquals(b, player.activeSlot)
            expectBlock()
            assertEquals(a, player.activeSlot)
            hit(velocity = 0f)
            expectBlock()
            player.userGain.setValue(0.5f)
            hit()
            expectBlock(0.25f)
            assertEquals(a, player.activeSlot)
        }
    }

    @Test
    fun copiedPcmPlaysFromStartNotAnchorAndLatchesVelocityAtEachRisingEdge() {
        val pcm = floatArrayOf(1f, 0.5f, 0.25f, -0.5f, -1f)
        val id = provider.addSample(pcm, 44_100)
        pcm.fill(0f)
        provider.setSlot(a, id, start = 1, end = 4, anchor = 2)
        withSynth(PlayerSynth(a)) {
            assertNull(player.activeSlot)
            hit()
            hit(9, 0.5f)
            hit(frameSize - 1, 0.5f)
            hit(frameSize, 0.25f) // Still high; neither a new attack nor a velocity change.
            hit(frameSize + 2)
            val expected = FloatArray(frameSize)
            floatArrayOf(0.5f, 0.25f, -0.5f).copyInto(expected)
            floatArrayOf(0.25f, 0.125f, -0.25f).copyInto(expected, destinationOffset = 9)
            expected[frameSize - 1] = 0.25f
            expectBlock(*expected)
            assertEquals(a, player.activeSlot)
            expectBlock(0.125f, -0.25f, 0.5f, 0.25f, -0.5f)
        }
    }

    @Test
    fun halfRateSliceInterpolatesWithoutReadingPastItsEnd() {
        val pcm = provider.addSample(floatArrayOf(1f, 0.25f, 0.75f, -1f), 22_050)
        provider.setSlot(a, pcm, start = 1, end = 3)
        withSynth(PlayerSynth(a)) {
            hit()
            expectBlock(0.25f, 0.5f, 0.75f, 0.75f)
        }
    }

    @Test
    fun onlyTheLastRequestCountsAndChangingSlotsCutsBothLiveAndFadingVoices() {
        provider.setSlot(a, provider.addSample(FloatArray(512) { 0.25f }, 44_100))
        provider.setSlot(b, provider.addSample(floatArrayOf(-0.5f), 44_100))
        withSynth(PlayerSynth(a, voices = 1)) {
            hit()
            expectBlock(*FloatArray(frameSize) { 0.25f })
            slot.setValue(b)
            player.userSlot.setValue(a)
            assertTrue(stops.scheduleTrigger(renderFrame + frameSize - 4))
            hit(frameSize - 2)
            val audio = render()
            assertEquals(0.25f, audio.first(), 0f)
            assertTrue(audio.last() > 0.25f && audio.last() < 0.5f)
            assertEquals(a, player.activeSlot)

            slot.setValue(b)
            assertEquals(a, player.activeSlot)
            expectBlock()
            assertEquals(b, player.activeSlot)
            hit()
            expectBlock(-0.5f)
        }
    }

    @Test
    fun restartAndOldestVoiceStealingDoNotDelayTheNextAttack() {
        provider.setSlot(a, provider.addSample(FloatArray(128) { 0.5f }, 44_100))
        fun checkMode(voices: Int, mode: RetriggerMode, second: Float, third: Float) {
            withSynth(PlayerSynth(a, voices, mode)) {
                player.userFadeOut.setValue(0f)
                hit(0, 0.25f)
                hit(2, 0.5f)
                hit(4, 1f)
                val expected = FloatArray(frameSize) { third }
                expected.fill(0.125f, 0, 2)
                expected.fill(second, 2, 4)
                expectBlock(*expected)
            }
        }
        checkMode(2, RetriggerMode.OVERLAP, 0.375f, 0.75f)
        checkMode(2, RetriggerMode.RESTART, 0.25f, 0.5f)
        checkMode(1, RetriggerMode.OVERLAP, 0.25f, 0.5f)
    }

    @Test
    fun stopUsesSecondsForDefaultAndCustomFadeAndKeepsTheSlotSelected() {
        provider.setSlot(a, provider.addSample(FloatArray(1024) { 0.5f }, 44_100))
        withSynth(PlayerSynth(a)) {
            hit()
            assertTrue(stops.scheduleTrigger(1))
            val fadeFrames = sampleRate * 5 / 1000
            val blocks = (fadeFrames + 2) / frameSize + 1
            val audio = FloatArray(blocks * frameSize)
            repeat(blocks) { render().copyInto(audio, destinationOffset = it * frameSize) }
            assertEquals(0.5f, audio.first(), 0f)
            assertTrue(audio[fadeFrames / 2] > 0f && audio[fadeFrames / 2] < 0.5f)
            // Stop starts at frame 1. Allow either rounding of the half-frame at 44.1 kHz.
            assertTrue(audio.indexOfLast { it > 0f } in fadeFrames..fadeFrames + 1)
            assertEquals(a, player.activeSlot)

            player.userFadeOut.setValue(4f / sampleRate)
            hit()
            assertTrue(stops.scheduleTrigger(renderFrame + 2))
            val shortFade = render()
            assertTrue(shortFade[5] > 0f && shortFade[5] < 0.5f)
            assertEquals(0f, shortFade[6], 0f)
            assertEquals(a, player.activeSlot)
        }
    }

    @Test
    fun twoPlayersCanSwitchToAShortenedCopyIndependentlyBeforeReplacement() {
        class PairSynth : CapturingSynth() {
            val first by module { OneShotPlayerModule(auto, voices = 1) }
            val second by module { OneShotPlayerModule(auto, voices = 1) }
            override val patch = createPatch {
                hits.output connect first.trigger
                hits.output connect second.trigger
                first.output connect probe.input
                second.output connect probe.input
            }
        }
        val replacement = provider.addSample(floatArrayOf(-0.75f), 44_100)
        val original = provider.addSample(floatArrayOf(0.25f, 0.5f), 44_100)
        provider.setSlot(a, original)
        withSynth(PairSynth()) {
            first.userSlot.setValue(a)
            second.userSlot.setValue(a)
            hit(velocity = 0f) // No velocity inputs connected: both default to unity.
            expectBlock(0.5f, 1f)
            provider.setSlot(b, checkNotNull(provider.getSlot(a)).copy(end = 1))
            first.userSlot.setValue(b)
            hit()
            expectBlock(0.5f, 0.5f)
            assertEquals(b, first.activeSlot)
            assertEquals(a, second.activeSlot)
            second.userSlot.setValue(b)
            assertEquals(a, second.activeSlot)
            hit()
            expectBlock(0.5f)
            assertEquals(b, first.activeSlot)
            assertEquals(b, second.activeSlot)

            provider.setSlot(a, replacement)
            assertFalse(provider.removeSample(original))
            first.userSlot.setValue(a)
            hit()
            expectBlock(-0.5f) // The replacement and the clipped original both sound.
            assertEquals(a, first.activeSlot)
            assertEquals(b, second.activeSlot)
        }
    }

    @Test
    fun alternatingSlotsCanBeRecycledAfterAcknowledgementEvenForPrescheduledHits() {
        withSynth(PlayerSynth()) {
            var active: SlotId? = null
            repeat(16) { index ->
                hit()
                val next = if (index % 2 == 0) a else b
                val old = provider.getSlot(next)
                val start = index % 3
                val level = (index + 1) / 32f
                val pcm = FloatArray(5) { -1f }
                pcm[start] = level
                pcm[start + 1] = -level
                val id = provider.addSample(pcm, sampleRate)
                provider.setSlot(next, id, start = start, end = start + 2, anchor = start + 1)
                if (old != null) assertTrue(provider.removeSample(old.sampleId))
                if (index % 2 == 0) player.userSlot.setValue(next) else slot.setValue(next)
                assertEquals(active, player.activeSlot)
                expectBlock(level, -level)
                assertEquals(next, player.activeSlot)
                active = next
            }
        }
    }

    @Test
    fun polyProxyReportsBlockConsensusAndReleasesWithItsParent() {
        class Voices(name: String) : PolyModule(name, 3) {
            val player by module { OneShotPlayerModule(auto, voices = 1) }
            val slot by expose(player.userSlot)
            val trigger by expose(player.trigger)
            val velocity by expose(player.velocity) // No patch, must retain unity.
            val output by expose(player.output)
        }
        class PolySynth : CapturingSynth() {
            val voices by module { Voices(auto) }
            override val patch = createPatch {
                hits.output connect voices.trigger
                voices.output connect probe.input
            }
        }
        provider.setSlot(a, provider.addSample(floatArrayOf(0.25f), 44_100))
        provider.setSlot(b, provider.addSample(floatArrayOf(-0.125f), 44_100))
        val graph = PolySynth()
        withSynth(graph) {
            voices.slot.setValue(a)
            assertNull(voices.player.activeSlot)
            hit()
            expectBlock(0.75f)
            assertEquals(a, voices.player.activeSlot)
            // Change count while the last block is nonzero: no inactive voice may replay it.
            voices.setActiveVoicesCount(1)
            voices.player.userSlot.setValue(b)
            assertEquals(a, voices.player.activeSlot)
            // PolyModule calls onStartBlock for every voice, even the two not processing audio.
            expectBlock()
            assertEquals(b, voices.player.activeSlot)
            voices.setActiveVoicesCount(3)
            hit()
            expectBlock(-0.375f)
        }
        assertThrows(IllegalStateException::class.java) { graph.voices.player.activeSlot }
        assertThrows(IllegalStateException::class.java) { graph.voices.slot.setValue(a) }
    }

    @Test
    fun releasingWithAPendingSwitchAllowsAFreshGraphToReuseTheProviderAtFrameZero() {
        val old = provider.addSample(FloatArray(512) { 0.25f }, 44_100)
        val replacement = provider.addSample(floatArrayOf(-0.75f, 0.5f), 44_100)
        provider.setSlot(a, old)
        val first = PlayerSynth(a)
        withSynth(first) {
            hit()
            expectBlock(*FloatArray(frameSize) { 0.25f })
            player.userSlot.setValue(b)
            assertEquals(a, player.activeSlot)
        }
        assertThrows(IllegalStateException::class.java) { first.player.activeSlot }
        assertThrows(IllegalStateException::class.java) { first.player.userSlot.setValue(a) }
        provider.setSlot(a, replacement)
        assertTrue(provider.removeSample(old))
        withSynth(PlayerSynth(a, voices = 128)) {
            assertEquals(0L, renderFrame)
            assertNull(player.activeSlot)
            hit()
            expectBlock(-0.75f, 0.5f)
            assertEquals(a, player.activeSlot)
        }
    }

    @Test
    fun invalidVoiceCountsFailBeforeNativeCreation() {
        assertThrows(IllegalArgumentException::class.java) { OneShotPlayerModule("low", voices = 0) }
        assertThrows(IllegalArgumentException::class.java) { OneShotPlayerModule("high", voices = 129) }
    }
}
