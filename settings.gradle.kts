enableFeaturePreview("TYPESAFE_PROJECT_ACCESSORS")

pluginManagement {
    repositories {
        google()
        gradlePluginPortal()
        mavenCentral()
    }
}

dependencyResolutionManagement {
    repositories {
        google()
        mavenLocal()
        mavenCentral()
    }
}

rootProject.name = "PatchCoreSampleLib"

// In a composite build the parent already supplies PatchCore substitutions.
if (gradle.parent == null) {
    val patchCoreDirectory = listOf(file("PatchCore"), file("../PatchCore")).firstOrNull {
        it.resolve("settings.gradle.kts").isFile && it.resolve("PatchCore/build.gradle.kts").isFile
    }
    if (patchCoreDirectory != null) {
        includeBuild(patchCoreDirectory) {
            dependencySubstitution {
                substitute(module("com.sillydevices.patchcore:patchcore-android-cpp")).using(project(":PatchCore"))
                substitute(module("com.sillydevices.patchcore:patchcore-android-jni")).using(project(":PatchCoreAndroidNative"))
                listOf("", "-android", "-iosx64", "-iosarm64", "-iossimulatorarm64").forEach { suffix ->
                    substitute(module("com.sillydevices.patchcore:patchcore$suffix"))
                        .using(project(":PatchCoreMultiplatform"))
                }
            }
        }
    }
}

include(":PatchCore-Sample")
include(":PatchCoreSampleAndroidNative")
include(":PatchCoreMultiplatform-Sample")
include(":PatchCoreSampleTest")
