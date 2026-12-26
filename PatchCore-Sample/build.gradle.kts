import com.vanniktech.maven.publish.AndroidSingleVariantLibrary

plugins {
    alias(libs.plugins.vanniktech.maven.publish)
    alias(libs.plugins.android.library)
}

android {
    namespace = "com.sillydevices.patchcore.sample.android"
    compileSdk = 35
    enableKotlin = false
    ndkVersion = libs.versions.ndk.get()

    defaultConfig {
        minSdk = 24
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DANDROID_STL=c++_shared",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"
                )
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = libs.versions.cmake.get()
        }
    }
    buildFeatures {
        prefab = true
        prefabPublishing = true
    }
    prefab {
        create("PatchCoreSampleLib") {
            headers = "src/main/cpp/sample_include"
        }
    }

    // This AAR exposes Prefab only. The two JNI AARs package the runtime binaries.
    packaging {
        jniLibs.excludes += listOf("**/libPatchCoreSampleLib.so", "**/libPatchCore.so", "**/libc++_shared.so")
    }
}

dependencies {
    implementation(libs.patchcore.native)
}

mavenPublishing {
    coordinates(artifactId = "patchcore-sample-android-cpp")
    pom {
        name.set("PatchCore-Sample")
        description.set("C++ sample provider and one-shot player for PatchCore (Prefab)")
    }
    configure(AndroidSingleVariantLibrary())
}
