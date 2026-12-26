plugins {
    alias(libs.plugins.android.library)
}

val patchCoreGtestDir = listOf(
    rootProject.file("PatchCore/PatchCoreTest/src/main/cpp/gtest"),
    rootProject.file("../PatchCore/PatchCoreTest/src/main/cpp/gtest")
).firstOrNull { it.resolve("CMakeLists.txt").isFile }

android {
    namespace = "com.sillydevices.patchcore.sample.test"
    compileSdk = 35
    enableKotlin = false
    ndkVersion = libs.versions.ndk.get()

    defaultConfig {
        minSdk = 24
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DANDROID_STL=c++_shared",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"
                )
                patchCoreGtestDir?.let {
                    arguments("-DPATCHCORE_GTEST_DIR=${it.absolutePath}")
                }
                targets("sampleNativeTests")
            }
        }
    }

    buildFeatures {
        prefab = true
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = libs.versions.cmake.get()
        }
    }
}

dependencies {
    implementation(project(":PatchCore-Sample"))
    implementation(libs.patchcore.native)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.espresso.core)
}
