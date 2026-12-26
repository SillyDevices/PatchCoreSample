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

#include <android/log.h>
#include <gtest/gtest.h>
#include <jni.h>
#include <mutex>

namespace {
constexpr char kLogTag[] = "SampleNativeTest";

class AndroidTestLogger final : public ::testing::EmptyTestEventListener {
public:
    void OnTestStart(const ::testing::TestInfo& test) override {
        __android_log_print(ANDROID_LOG_INFO, kLogTag, "Starting %s.%s",
                            test.test_suite_name(), test.name());
    }

    void OnTestPartResult(const ::testing::TestPartResult& result) override {
        if (result.failed()) {
            __android_log_print(ANDROID_LOG_ERROR, kLogTag, "%s:%d\n%s",
                                result.file_name() ? result.file_name() : "<unknown>",
                                result.line_number(), result.summary());
        }
    }

    void OnTestEnd(const ::testing::TestInfo& test) override {
        const bool passed = test.result()->Passed();
        __android_log_print(passed ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, kLogTag,
                            "%s %s.%s", passed ? "Passed" : "Failed",
                            test.test_suite_name(), test.name());
    }
};
} // namespace

extern "C" JNIEXPORT jint JNICALL
Java_com_sillydevices_patchcore_sample_test_NativeInstrumentedTest_runNativeTests(
        JNIEnv* env, jclass, jstring filter) {
    static std::once_flag initialized;
    std::call_once(initialized, [] {
        ::testing::InitGoogleTest();
        ::testing::UnitTest::GetInstance()->listeners().Append(new AndroidTestLogger());
    });

    const char* chars = env->GetStringUTFChars(filter, nullptr);
    if (!chars) return 1;
    GTEST_FLAG_SET(filter, chars);
    env->ReleaseStringUTFChars(filter, chars);
    return RUN_ALL_TESTS();
}
