# PatchCoreSample

Mono PCM playback for [PatchCore](https://github.com/SillyDevices/PatchCore) on Android and iOS. A `DefaultSampleProvider` owns immutable PCM in RAM. Players select slices by slot number and start on a rising edge, **on that audio frame**. A running graph can switch sounds without loading files, allocating voices or calling Kotlin from the audio thread.

The application decodes audio, chooses slot numbers, keeps persistent resource keys and translates a score or tempo map to absolute render frames. The library does not parse scores, stream files, loop, shift pitch or provide stereo playback.

## Dependencies

Use the following coordinates in the application's `commonMain` dependencies. For an unpublished version, [connect a local checkout](#connect-a-local-checkout) with the same coordinates.

```kotlin
implementation("com.sillydevices.patchcore:patchcore:0.6.0")
implementation("com.sillydevices.patchcore:patchcore-sample:0.1.1")
```

Gradle selects `patchcore-sample-android`, `patchcore-sample-iosarm64`, `patchcore-sample-iossimulatorarm64` or `patchcore-sample-iosx64` for the target. On Android, `patchcore-sample-android-jni` supplies the runtime libraries transitively. Only C++ consumers need to enable Prefab and depend directly on `patchcore-sample-android-cpp`.

On iOS, link the **PatchCoreWrapper** and **PatchCoreSampleWrapper** Swift package products in Xcode; the Kotlin cinterops supply declarations, not the C++ binaries.

## Connect a local checkout

Use matching source revisions of PatchCore and its native extensions. The build targets the PatchCore 0.6.0 API, including `DiscreteUserInput`, `ScheduledTriggerModule`, `SynthLifetime`, propagation of disconnected values through `expose` and mixing only active polyphonic voices. Do not mix old native binaries with newer headers. PatchCoreExperimental is **not** required.

When building this project directly, Gradle and SwiftPM look for `PatchCore/` and then `../PatchCore/`. Without a local checkout, the corresponding Maven artifacts and Swift package release must exist. The native test targets use GoogleTest from the local PatchCore checkout.

For development with sibling projects, put the following in the **application's** `settings.gradle.kts` (do not include PatchCore twice):

```kotlin
includeBuild("PatchCore") {
    dependencySubstitution {
        substitute(module("com.sillydevices.patchcore:patchcore-android-cpp")).using(project(":PatchCore"))
        substitute(module("com.sillydevices.patchcore:patchcore-android-jni")).using(project(":PatchCoreAndroidNative"))
        substitute(module("com.sillydevices.patchcore:patchcore"))
            .using(project(":PatchCoreMultiplatform"))
    }
}
includeBuild("PatchCoreSample") {
    dependencySubstitution {
        substitute(module("com.sillydevices.patchcore:patchcore-sample-android-cpp"))
            .using(project(":PatchCore-Sample"))
        substitute(module("com.sillydevices.patchcore:patchcore-sample-android-jni"))
            .using(project(":PatchCoreSampleAndroidNative"))
        substitute(module("com.sillydevices.patchcore:patchcore-sample"))
            .using(project(":PatchCoreMultiplatform-Sample"))
    }
}
```

## Play a hit

```kotlin
import com.sillydevices.patchcore.PatchCore
import com.sillydevices.patchcore.module.factory.builder.createDefaultModuleFactory
import com.sillydevices.patchcore.module.factory.builder.createDefaultWaveTableProvider
import com.sillydevices.patchcore.modules.input.ScheduledTriggerModule
import com.sillydevices.patchcore.sample.DefaultSampleProvider
import com.sillydevices.patchcore.sample.SlotId
import com.sillydevices.patchcore.sample.factory.builder.createSampleModuleFactory
import com.sillydevices.patchcore.sample.modules.OneShotPlayerModule
import com.sillydevices.patchcore.synth.ModularSynth

class DrumSynth(initial: SlotId) : ModularSynth() {
    val hits by module { ScheduledTriggerModule(auto) }
    val player by module {
        OneShotPlayerModule(auto, voices = 8) config { userSlot.setValue(initial) }
    }
    override val patch = createPatch {
        hits.output connect player.trigger
        hits.velocity connect player.velocity
        player.output connect monoOutput
    }
}
```

Given a decoded `FloatArray` called `pcm` and its `sourceRate` in Hz, run the following on the control thread:

```kotlin
val provider = DefaultSampleProvider(slotCount = 128)
val a = SlotId(0)
val original = provider.addSample(pcm, sourceRate)
provider.setSlot(a, original)

val core = PatchCore(moduleFactory = {
    val wt = createDefaultWaveTableProvider(44_100)
    createDefaultModuleFactory(wt, createSampleModuleFactory(provider))
})
val synth = core.createSynth(DrumSynth(a))
val audio = core.createAudioInterface()
audio.setSynth(synth)
check(synth.hits.scheduleTrigger(frame = 0L, velocity = 0.8f))
audio.start()
```

Schedule frame zero **before** starting the engine. During playback, schedule ahead of `synth.renderFrame`, the number of completed frames, not the hardware playback position. Submit strictly increasing frames and handle `false` from `scheduleTrigger`. Events at frames 63 and 64 produce a single rising edge, even across blocks; 63 and 65 produce two. Use separate trigger lanes for independent instruments. An optional `TriggerCallbackModule` observes the trigger, not the audio or the selected slot.

## Switch without stopping

**Write only free slots.** A slot is free if no player has selected it or has a pending request for it. Empty and free are not synonyms. The application tracks this; the provider does not check it. Serialize provider operations and slot requests on one control thread. If another thread decodes PCM, hand it off with synchronization first.

```kotlin
// Only this player uses A. B has no current or pending readers.
val b = SlotId(1)
val slice = requireNotNull(provider.getSlot(a))
provider.setSlot(b, slice.copy(end = minOf(slice.end, 24_000))) // same PCM, shorter slice
synth.player.userSlot.setValue(b)

// In a later control-thread update, with no further requests in between:
if (synth.player.activeSlot == b) {
    provider.clearSlot(a) // A can now be reused; B still owns an assignment.
}
```

For a different sound use `provider.setSlot(b, provider.addSample(otherPcm, otherRate))` instead of the copy. `getSlot` returns a snapshot or `null`. `setSlotStart`, `setSlotEnd` and `setSlotAnchor` edit a free assignment. Moving a boundary clamps the old anchor into the new slice. Invalid edits leave the previous assignment intact.

- The player reads the last requested number once per block. Changing it cuts **all** old voices and fading tails before publishing `activeSlot`. Selecting the same slot does not interrupt the sound. Selection does not trigger playback. A hit already scheduled for the first frame of the new block uses the new slot.
- Check `activeSlot == b`, not `!= a`, for **each** player leaving A. A polyphonic proxy returns a number only when all created voices agree, including inactive ones. `null` means unset or no consensus. Do not issue an A → B → A sequence before confirming B if you intend to recycle a slot. A paused or unreachable player might not process another block; do not busy-wait.
- Neither a `stop` pulse nor a completed sample releases a selection. `removeSample(id)` returns `false` for an unknown ID or while **any** slot still references it. A Kotlin snapshot does not retain PCM. IDs belong to one provider and are not reused after deletion.

## PCM, timing and voice controls

`addSample` copies nonempty, finite mono `Float` PCM with a positive sample rate. `SlotId` is a zero-based table index. `SampleSlot(sampleId, start, end, anchor = start)` uses absolute source frames: `0 <= start <= anchor < end <= pcm.size`. Playback starts at `start` and stops before `end`. Different sample rates use linear interpolation with a rational cursor; the last source frame never interpolates into the next slice.

To align a transient at `anchor` with a target render frame, schedule earlier by `round((anchor - start) * engineRate / sourceRate)` frames. Use floating-point or wide integer arithmetic, allow for initial pre-roll and reschedule pending hits if the timing changes. `anchor` is metadata, not a second trigger.

| Control | Behavior |
|---|---|
| `trigger`, `velocity` | Rising edge starts a voice and latches velocity in `0..1`. Unpatched velocity is 1; a connected zero is silent. |
| `stop` | Rising edge fades existing voices. A simultaneous trigger starts a new attack on that same frame. |
| `userSlot`, `activeSlot` | Typed `SlotId` request and nullable selection acknowledgement. An empty slot is silent. |
| `userGain` | Block-level gain `0..1`, default 1. The mono `output` sums voices without a limiter. |
| `userFadeOut` | Fade duration in seconds `0..1`, default 0.005. Zero cuts immediately. |
| `voices`, `retriggerMode` | Constructor parameters. `OVERLAP` uses 1–128 lanes (default 8), stealing the oldest if full. `RESTART` replaces the previous attack on every edge. Each lane reserves one fade tail; the latest displaced voice replaces an older tail. |

The overlap pool belongs to one player and is unrelated to PatchCore `PolyModule` voices.

## Lifetime

Only one running synth per provider. Stop rendering and all external access to the old graph before releasing it. To reuse the loaded samples, create a **new** `DrumSynth` with the same `core` and provider after `synth.release()`. Set the new synth on the audio interface before restarting it. Its render clock starts at zero.

```kotlin
audio.stop()
// Stop UI polling, scheduling and other external graph access as well.
synth.release()
core.release()
provider.release()
```

The provider releases its sample factories. Further custom factories passed to `createSampleModuleFactory(provider, customModuleFactory)` remain owned by their caller. Do not race `release()` with any call into the released object.

## Build and test

Use JDK 17+, Android SDK 35, NDK 27.2.12479018 and CMake 3.22.1. Set `ANDROID_HOME` or supply `local.properties`. Run from the project root:

```sh
./gradlew :PatchCore-Sample:assembleRelease :PatchCoreSampleAndroidNative:assembleRelease \
  :PatchCoreMultiplatform-Sample:assemble :PatchCoreMultiplatform-Sample:testAndroidHostTest
./gradlew :PatchCoreMultiplatform-Sample:connectedAndroidDeviceTest \
  :PatchCoreSampleTest:connectedDebugAndroidTest
```

The native instrumentation runner logs individual GoogleTest results under `SampleNativeTest`. The Kotlin device tests inspect the actual player buffer for every audio frame.

Host GoogleTest (C++17, local PatchCore checkout):

```sh
cmake -S PatchCoreSampleTest/host -B build/host
cmake --build build/host -j 6
ctest --test-dir build/host --output-on-failure
```

On Apple Silicon with Xcode, compile Kotlin for the device and run the Kotlin/Native DSL and SwiftPM binaries together on a **booted** ARM64 iOS simulator. Set `SIMULATOR_UDID` if several are booted. The test-only C++ entry point renders synchronously without opening a physical audio device.

```sh
./gradlew :PatchCoreMultiplatform-Sample:compileKotlinIosArm64
bash PatchCoreSampleTest/ios/run.sh
```

## Upload to Maven Central

The [release workflow](.github/workflows/publish.yml) runs on a pushed `vX.Y.Z` tag in **PatchCoreSample**, not on a push to `main`. Set `VERSION_NAME` in `gradle.properties` before tagging (e.g. `0.1.1` → `v0.1.1`). The tag and version must match. Restrict creation of release tags to trusted maintainers.

Configure these GitHub Actions secrets for this repository:

- `MAVEN_CENTRAL_USERNAME` and `MAVEN_CENTRAL_PASSWORD`: the two parts of a [Central Portal user token](https://central.sonatype.com/account) with access to `com.sillydevices.patchcore`.
- `SIGNING_IN_MEMORY_KEY_ID`, `SIGNING_IN_MEMORY_KEY` and `SIGNING_IN_MEMORY_KEY_PASSWORD`: the signing key ID, ASCII-armored private key and its passphrase. Publish the corresponding **public** key to a supported keyserver before uploading.

The workflow runs C++ and Kotlin host tests on macOS. It checks out the matching PatchCore tag for GoogleTest only; Gradle uses the published PatchCore artifacts. It signs and uploads the native, JNI and multiplatform publications in **one deployment**. A successful upload is not a release: check validation and click **Publish** in [Central Portal](https://central.sonatype.com/publishing/deployments).

To inspect the release tasks locally without signing or uploading, run `./gradlew publishToMavenCentral --dry-run` from this repository.
