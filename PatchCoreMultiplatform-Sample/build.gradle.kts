import com.vanniktech.maven.publish.KotlinMultiplatform
import org.jetbrains.kotlin.gradle.dsl.JvmTarget

plugins {
    alias(libs.plugins.vanniktech.maven.publish)
    alias(libs.plugins.kotlin.multiplatform)
    alias(libs.plugins.android.kotlin.multiplatform.library)
}

kotlin {
    applyDefaultHierarchyTemplate()
    android {
        namespace = "com.sillydevices.patchcore.sample"
        compileSdk = 35
        minSdk = 24

        compilerOptions {
            jvmTarget.set(JvmTarget.JVM_17)
        }
        localDependencySelection {
            selectBuildTypeFrom.set(listOf("release"))
        }
        optimization {
            consumerKeepRules.apply {
                publish = true
                file("consumer-rules.pro")
            }
        }
        withHostTestBuilder {}.configure {}
        withDeviceTestBuilder {
            sourceSetTreeName = "test"
        }.configure {
            instrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        }
    }

    listOf(iosX64(), iosArm64(), iosSimulatorArm64()).forEach { target ->
        target.compilations.getByName("main") {
            cinterops {
                val libPatchCoreSampleWrapper by creating {
                    includeDirs("${layout.projectDirectory.asFile.absolutePath}/src/iosMain/objC/include")
                }
            }
        }
    }

    sourceSets {
        commonMain.dependencies {
            api(libs.patchcore.multiplatform)
        }
        commonTest.dependencies {
            implementation(libs.kotlin.test)
        }
        androidMain.dependencies {
            api(libs.patchcore.native)
            implementation(project(":PatchCoreSampleAndroidNative"))
        }
        getByName("androidHostTest") {
            kotlin.srcDir("src/androidUnitTest/kotlin")
            dependencies {
                implementation(libs.junit)
            }
        }
        getByName("androidDeviceTest") {
            kotlin.srcDir("src/androidInstrumentedTest/kotlin")
            dependencies {
                implementation(libs.androidx.junit)
                implementation(libs.androidx.espresso.core)
            }
        }
    }
}

mavenPublishing {
    coordinates(artifactId = "patchcore-multiplatform-sample")
    pom {
        name.set("PatchCoreMultiplatform-Sample")
        description.set("Kotlin Multiplatform sample playback for PatchCore")
    }
    configure(KotlinMultiplatform())
}
