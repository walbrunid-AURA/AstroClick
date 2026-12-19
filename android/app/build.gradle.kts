plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.astroclicker.app"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.astroclicker.app"
        minSdk = 24
        targetSdk = 34
        versionCode = (project.findProperty("buildNumber") as String?)?.toIntOrNull() ?: 1
        versionName = "1.0"
    }

    signingConfigs {
        create("astro") {
            storeFile = file("../astroclicker.keystore")
            storePassword = "astroclicker"
            keyAlias = "astroclicker"
            keyPassword = "astroclicker"
        }
    }

    buildTypes {
        getByName("debug") {
            signingConfig = signingConfigs.getByName("astro")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}
