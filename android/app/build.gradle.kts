// The Android app (C35): the game's libg2t.so (CMake preset android-arm64)
// in a NativeActivity, with the game's data in the APK's assets.
//
// Built by .github/workflows/android.yml only. Gradle properties:
//   -Pg2tVersion=0.25.0   the version (from the git tag); 0.0.0 when absent
//   -Pg2tLibDir=<dir>     the folder holding libg2t.so (default: the preset's)
// Signing, from the environment (the repository's secrets):
//   G2T_KEYSTORE_FILE, G2T_KEYSTORE_PASSWORD, G2T_KEY_ALIAS, G2T_KEY_PASSWORD
// Without them the release APK is left unsigned.

import javax.inject.Inject

plugins {
    id("com.android.application")
}

// The repository, around android/.
val repository: File = rootDir.parentFile

// The version: versionName 0.N.P, versionCode MAJOR*10000 + N*100 + P
// (0.25.0 -> 2500, 1.0.0 -> 10000): each version replaces the previous one
// (C35, decision 8). N and P stay under 100.
val g2tVersion: String = (findProperty("g2tVersion") as String?)?.trim().orEmpty().ifEmpty { "0.0.0" }
val versionParts: List<Int> =
    Regex("""^(\d+)\.(\d+)\.(\d+)$""").matchEntire(g2tVersion)?.groupValues?.drop(1)?.map(String::toInt)
        ?: throw GradleException("g2tVersion '$g2tVersion' is not MAJOR.MINOR.PATCH")
if (versionParts[1] >= 100 || versionParts[2] >= 100) {
    throw GradleException("g2tVersion '$g2tVersion': minor and patch must stay under 100")
}
val g2tVersionCode: Int = maxOf(1, versionParts[0] * 10000 + versionParts[1] * 100 + versionParts[2])

val g2tLibDir: File =
    File((findProperty("g2tLibDir") as String?) ?: "${repository}/build/android-arm64/app")

android {
    namespace = "io.github.theking90000.gregoire2tours"
    compileSdk = 35

    defaultConfig {
        applicationId = "io.github.theking90000.gregoire2tours"
        minSdk = 26 // Android 8: AAudio and OpenGL ES 3 (C35, decision 4)
        targetSdk = 35
        versionCode = g2tVersionCode
        versionName = g2tVersion
        ndk {
            abiFilters += "arm64-v8a"
        }
    }

    val keystore = System.getenv("G2T_KEYSTORE_FILE")?.takeIf { it.isNotEmpty() }
    signingConfigs {
        if (keystore != null) {
            create("release") {
                storeFile = file(keystore)
                storeType = "pkcs12"
                storePassword = System.getenv("G2T_KEYSTORE_PASSWORD")
                keyAlias = System.getenv("G2T_KEY_ALIAS")
                keyPassword = System.getenv("G2T_KEY_PASSWORD")
                enableV1Signing = false // API 26+: APK Signature Scheme v2 and v3
                enableV2Signing = true
                enableV3Signing = true
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            if (keystore != null) {
                signingConfig = signingConfigs.getByName("release")
            }
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    // libg2t.so keeps its symbol table (its debug info is dropped at link,
    // app/CMakeLists.txt), so that a crash's backtrace in logcat names the
    // functions; Gradle would otherwise need the NDK to strip it.
    packaging {
        jniLibs {
            keepDebugSymbols += "**/libg2t.so"
        }
    }
}

// libg2t.so, built by CMake beforehand, in the APK's lib/arm64-v8a/.
abstract class StageNativeLibrary : DefaultTask() {
    @get:InputFile
    @get:PathSensitive(PathSensitivity.NONE)
    abstract val library: RegularFileProperty

    @get:OutputDirectory
    abstract val outputDir: DirectoryProperty

    @get:Inject
    abstract val files: FileSystemOperations

    @TaskAction
    fun stage() {
        files.sync {
            from(library)
            into(outputDir.dir("arm64-v8a"))
        }
    }
}

// The game's data, as the game reads it: assets/… and CHANGELOG.md (the news
// screen) at the root of the APK's assets (engine/platform/src/android/).
abstract class StageGameData : DefaultTask() {
    @get:InputDirectory
    @get:PathSensitive(PathSensitivity.RELATIVE)
    abstract val assets: DirectoryProperty

    @get:InputFile
    @get:PathSensitive(PathSensitivity.NONE)
    abstract val changelog: RegularFileProperty

    @get:OutputDirectory
    abstract val outputDir: DirectoryProperty

    @get:Inject
    abstract val files: FileSystemOperations

    @TaskAction
    fun stage() {
        files.sync {
            from(assets) {
                into("assets")
            }
            from(changelog)
            into(outputDir)
        }
    }
}

// Gradle stops with "<dir>/libg2t.so doesn't exist" when the CMake preset
// android-arm64 was not built first.
val stageNativeLibrary = tasks.register<StageNativeLibrary>("stageNativeLibrary") {
    library.set(File(g2tLibDir, "libg2t.so"))
}

val stageGameData = tasks.register<StageGameData>("stageGameData") {
    assets.set(File(repository, "assets"))
    changelog.set(File(repository, "CHANGELOG.md"))
}

androidComponents {
    onVariants { variant ->
        variant.sources.jniLibs?.addGeneratedSourceDirectory(stageNativeLibrary, StageNativeLibrary::outputDir)
        variant.sources.assets?.addGeneratedSourceDirectory(stageGameData, StageGameData::outputDir)
    }
}
