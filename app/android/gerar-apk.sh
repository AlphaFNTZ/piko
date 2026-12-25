#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
base="${XDG_CACHE_HOME:-$HOME/.cache}/piko-android"
mkdir -p "$base"
export ANDROID_HOME="$base/sdk"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
jdk="$base/jdk"
for candidato in "${JAVA_HOME:-}" /usr/lib/jvm/java-{17,21}-openjdk-amd64; do
    if [[ -n "$candidato" && -x "$candidato/bin/javac" ]] &&
        "$candidato/bin/javac" -version 2>&1 | grep -Eq '^javac (17|21)[.]'; then
        jdk="$candidato"
        break
    fi
done
export JAVA_HOME="$jdk"
export PATH="$JAVA_HOME/bin:$PATH"
baixar() {
    echo "Baixando $1"
    curl -fL --retry 2 "$1" -o "$base/$2"
}
if [[ ! -x "$JAVA_HOME/bin/javac" ]]; then
    baixar https://corretto.aws/downloads/latest/amazon-corretto-17-x64-linux-jdk.tar.gz java.tar.gz
    mkdir -p "$JAVA_HOME"
    tar -xzf "$base/java.tar.gz" --strip-components=1 -C "$JAVA_HOME"
fi
sdkmanager="$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager"
if [[ ! -x "$sdkmanager" ]]; then
    baixar https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip sdk.zip
    mkdir -p "$ANDROID_HOME/cmdline-tools"
    unzip -qo "$base/sdk.zip" -d "$base"
    mv "$base/cmdline-tools" "$ANDROID_HOME/cmdline-tools/latest"
fi
"$sdkmanager" --sdk_root="$ANDROID_HOME" "platforms;android-35" "build-tools;34.0.0"
if [[ ! -x "$base/gradle-8.9/bin/gradle" ]]; then
    baixar https://downloads.gradle.org/distributions/gradle-8.9-bin.zip gradle.zip
    unzip -qo "$base/gradle.zip" -d "$base"
fi
"$base/gradle-8.9/bin/gradle" --no-daemon :app:assembleDebug
apk=app/build/outputs/apk/debug/app-debug.apk
"$ANDROID_HOME/build-tools/34.0.0/apksigner" verify "$apk"
realpath "$apk"
