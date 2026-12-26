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

#include <jni.h>
#include "patchcore/sample/detail/SampleBridge.hpp"

namespace bridge = patchcore::sample::bridge;
#define SAMPLE_JNI(method) Java_com_sillydevices_patchcore_sample_android_jni_SampleJni_##method

extern "C" {
JNIEXPORT jlong JNICALL SAMPLE_JNI(create)(JNIEnv*, jobject, jint count) {
    return bridge::create(count);
}

JNIEXPORT void JNICALL SAMPLE_JNI(destroy)(JNIEnv*, jobject, jlong provider) {
    bridge::destroy(provider);
}

JNIEXPORT jlong JNICALL SAMPLE_JNI(factory)(JNIEnv*, jobject, jlong provider, jlong custom) {
    return bridge::factory(provider, custom);
}

JNIEXPORT jint JNICALL SAMPLE_JNI(activeSlot)(JNIEnv*, jobject, jlong module) {
    return bridge::activeSlot(module);
}

JNIEXPORT jint JNICALL SAMPLE_JNI(add)(JNIEnv* env, jobject, jlong provider,
                                      jfloatArray data, jint rate) {
    const auto count = env->GetArrayLength(data);
    jfloat* pcm = env->GetFloatArrayElements(data, nullptr);
    if (!pcm) return 0;
    const int id = bridge::add(provider, pcm, count, rate);
    env->ReleaseFloatArrayElements(data, pcm, JNI_ABORT);
    return id;
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(remove)(JNIEnv*, jobject, jlong provider, jint id) {
    return bridge::remove(provider, id);
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(getSlot)(JNIEnv* env, jobject, jlong provider,
                                              jint index, jintArray result) {
    jint fields[4];
    if (env->GetArrayLength(result) < 4 || !bridge::get(provider, index, fields)) return JNI_FALSE;
    env->SetIntArrayRegion(result, 0, 4, fields);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(setSlot)(JNIEnv*, jobject, jlong provider, jint index,
                                              jint id, jint start, jint end, jint anchor) {
    return bridge::set(provider, index, id, start, end, anchor);
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(clearSlot)(JNIEnv*, jobject, jlong provider, jint index) {
    return bridge::clear(provider, index);
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(setStart)(JNIEnv*, jobject, jlong provider, jint index, jint start) {
    return bridge::setStart(provider, index, start);
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(setEnd)(JNIEnv*, jobject, jlong provider, jint index, jint end) {
    return bridge::setEnd(provider, index, end);
}

JNIEXPORT jboolean JNICALL SAMPLE_JNI(setAnchor)(JNIEnv*, jobject, jlong provider, jint index, jint anchor) {
    return bridge::setAnchor(provider, index, anchor);
}
}
