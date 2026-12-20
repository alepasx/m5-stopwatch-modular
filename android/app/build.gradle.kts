plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}
// Signing material is local build configuration and never packaged in the app.
val signingFields = setOf("ANDROID_SIGNING_STORE_FILE", "ANDROID_SIGNING_STORE_PASSWORD", "ANDROID_SIGNING_KEY_ALIAS", "ANDROID_SIGNING_KEY_PASSWORD")
val localSigning = rootProject.projectDir.parentFile.resolve(".env").takeIf { it.isFile }
    ?.readLines()?.mapNotNull { line ->
        val parts = line.split('=', limit = 2)
        if (parts.size == 2 && parts[0].trim() in signingFields)
            parts[0].trim() to parts[1].trim().removeSurrounding("\"").removeSurrounding("'")
        else null
    }?.toMap().orEmpty()
fun signingValue(name: String): String? = System.getenv(name) ?: localSigning[name]
val releaseSigningReady = signingFields.all { !signingValue(it).isNullOrBlank() }
android {
    namespace = "dev.m5stopwatch.modular"
    compileSdk = 35
    defaultConfig {
        applicationId = "dev.m5stopwatch.modular"
        minSdk = 28
        targetSdk = 35
        versionCode = 7
        versionName = "1.1.0-beta.1"
    }
    buildFeatures { compose = true }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
    signingConfigs {
        if (releaseSigningReady) create("privateRelease") {
            storeFile = rootProject.projectDir.parentFile.resolve(signingValue("ANDROID_SIGNING_STORE_FILE")!!)
            storePassword = signingValue("ANDROID_SIGNING_STORE_PASSWORD")
            keyAlias = signingValue("ANDROID_SIGNING_KEY_ALIAS")
            keyPassword = signingValue("ANDROID_SIGNING_KEY_PASSWORD")
        }
    }
    buildTypes {
        release {
            isMinifyEnabled = false
            if (releaseSigningReady) signingConfig = signingConfigs.getByName("privateRelease")
        }
    }
    testOptions { unitTests.isReturnDefaultValues = true; unitTests.isIncludeAndroidResources = true }
}
dependencies {
    implementation(platform("androidx.compose:compose-bom:2025.04.01"))
    implementation("androidx.activity:activity-compose:1.10.1")
    implementation("androidx.lifecycle:lifecycle-viewmodel-compose:2.8.7")
    implementation("androidx.lifecycle:lifecycle-runtime-compose:2.8.7")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.material:material-icons-extended")
    implementation("androidx.compose.ui:ui-tooling-preview")
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.10.1")
    implementation("com.squareup.okhttp3:okhttp:4.12.0")
    implementation("com.google.zxing:core:3.5.3")
    implementation("com.alphacephei:vosk-android:0.3.75@aar")
    implementation("net.java.dev.jna:jna:5.19.1@aar")
    testImplementation("androidx.compose.ui:ui-test-junit4")
    debugImplementation("androidx.compose.ui:ui-test-manifest")
    testImplementation("junit:junit:4.13.2")
    testImplementation("org.robolectric:robolectric:4.14.1")
    testImplementation("androidx.test:core:1.6.1")
    testImplementation("org.json:json:20240303")
    testImplementation("org.jetbrains.kotlinx:kotlinx-coroutines-test:1.10.1")
}
