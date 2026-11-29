plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }
android {
    namespace = "org.dfreernet.bgmremote"
    compileSdk = 35
    defaultConfig {
        applicationId = "org.dfreernet.bgmremote"
        minSdk = 28
        targetSdk = 35
        versionCode = 1
        versionName = "1.5.1"
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    buildFeatures { buildConfig = true }
    buildTypes { release { isMinifyEnabled = false } }
    testOptions { unitTests.isReturnDefaultValues = false }
}
kotlin { compilerOptions { jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17) } }
dependencies { testImplementation("junit:junit:4.13.2") }
