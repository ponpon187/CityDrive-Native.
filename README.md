# CityDrive Native — Stage 1

This is a minimal native Android application using the Android NativeActivity, C++ and Vulkan. It is **not yet the complete CityDrive game**: Stage 1 currently creates a Vulkan surface and clears it with a touch-adjustable colour.

## Build an APK with GitHub Actions

1. Create a new, empty repository on GitHub.
2. Upload the **contents** of this folder to the repository root (the `.github/workflows/apk.yml` file must remain in that exact path).
3. Open the repository's **Actions** tab and allow GitHub Actions if prompted.
4. Select **Build Android APK** and press **Run workflow**. A push to `main` or `master` also starts a build automatically.
5. When the run finishes successfully, open that run and download the artifact named **CityDrive-Native-arm64-debug**.
6. Extract the downloaded artifact ZIP. Install `app-debug.apk` on an Android device. If Android asks, allow installation from that file manager/browser.

## Build configuration

- Application ID: `com.citydrive.nativecore`
- ABI: `arm64-v8a`
- Minimum Android: 8.0 (API 26)
- Compile/target SDK: 35
- Android Gradle Plugin: 8.7.3
- Gradle: 8.9
- Android NDK: 27.2.12479018
- CMake: 3.22.1

The workflow builds a debug APK for testing. It does not create a signed Play Store release.
