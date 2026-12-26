import com.vanniktech.maven.publish.AndroidSingleVariantLibrary

plugins {
    alias(libs.plugins.vanniktech.maven.publish)
    alias(libs.plugins.android.library)
}

android {
    namespace = "com.sillydevices.patchcore.sample.android.nativeinterface"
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
    }
    buildTypes {
        release {
            packaging {
                jniLibs.keepDebugSymbols += "**/*.so"
            }
        }
    }
    packaging {
        // PatchCore's JNI AAR already provides the core and shared C++ runtime.
        jniLibs.excludes += listOf("**/libPatchCore.so", "**/libc++_shared.so")
    }
}

dependencies {
    implementation(project(":PatchCore-Sample"))
    implementation(libs.patchcore.native)
    runtimeOnly(libs.patchcore.android.jni)
}

mavenPublishing {
    coordinates(artifactId = "patchcore-sample-android-jni")
    pom {
        name.set("PatchCoreSampleAndroidNative")
        description.set("Android JNI bindings for PatchCoreSample")
    }
    configure(AndroidSingleVariantLibrary())
}
