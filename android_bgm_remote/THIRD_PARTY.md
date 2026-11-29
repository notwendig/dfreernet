# Licensing and build provenance

The independently authored Android application, build configuration and tests are GPL-3.0-only; see `LICENSE` and the repository `SCOPE.md`. No controller configuration, capture, proprietary programmer resource or Qt library is bundled in this app.

The generated `gradlew`, `gradlew.bat` and `gradle/wrapper/gradle-wrapper.jar` are from the official Gradle 8.13 wrapper task and retain Apache-2.0 terms. See `gradle/wrapper/LICENSE`, `gradle/wrapper/NOTICE` and the scripts' upstream headers. The Gradle distribution is downloaded on demand, not committed.

The APK bundles the Kotlin standard library (JetBrains, Apache-2.0); license and attribution files are bundled under `assets/licenses/`, alongside the application GPL text. JetBrains Java annotations also use Apache-2.0. Android framework APIs come from the operating system. JUnit 4.13.2 (EPL-1.0) is a unit-test dependency only and is not bundled in the APK. Gradle/AGP/Kotlin compiler, SDK and IDE are build dependencies, not checked-in SDK distributions. Dependencies are resolved from the repositories declared in `settings.gradle.kts`.
