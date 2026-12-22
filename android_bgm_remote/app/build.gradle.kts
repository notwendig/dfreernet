plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }
// Local installations share the Linux BGM key without committing it to source control.
val localBgmKey = providers.gradleProperty("bgmConnectionKey").orElse(
    providers.fileContents(layout.projectDirectory.file(System.getProperty("user.home") + "/.config/LocalRNet/qt_attendant/ble-key")).asText
).orElse("").get().trim()
require(localBgmKey.isEmpty() || localBgmKey.matches(Regex("[0-9a-fA-F]{32}"))) {
    "Invalid local BGM connection key"
}
android {
    namespace = "org.dfreernet.bgmremote"
    compileSdk = 35
    defaultConfig {
        applicationId = "org.dfreernet.bgmremote"
        minSdk = 28
        targetSdk = 35
        versionCode = 5
        versionName = "2.0.2"
        buildConfigField("String", "BGM_CONNECTION_KEY", "\"$localBgmKey\"")
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    buildFeatures { buildConfig = true }
    buildTypes { release { isMinifyEnabled = false } }
    testOptions { unitTests.isReturnDefaultValues = false }
}
kotlin { compilerOptions { jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17) } }
dependencies { testImplementation("junit:junit:4.13.2") }
