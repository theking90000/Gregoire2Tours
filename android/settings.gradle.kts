// The Android app (C35): a NativeActivity around libg2t.so, the game built by
// CMake (preset android-arm64). Built only by GitHub Actions
// (.github/workflows/android.yml): never on the user's computer.
pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}

dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
    }
}

rootProject.name = "Gregoire2Tours"
include(":app")
