# Wrangler Air: приложение для телефона

Готовый файл: [bin/WranglerAir.apk](bin/WranglerAir.apk). Ставится файлом, без Play Store.

## 12.12.2026

APK 0.9.1 собран под прошивку 0.8.3: тексты 4 новых ошибок, красный/оранжевый цвет, фаза «Checking hoses».

## Как собрать (на Маке)

Собирать только на Маке: там SDK из Homebrew и debug-ключ `~/.android/debug.keystore`, которым подписан установленный APK. С другим ключом Android не поставит APK поверх, придётся удалять приложение.

```
git clone https://github.com/avolkoff-wq/wrangler-onboard-air.git ~/Projects/wrangler-onboard-air
cd ~/Projects/wrangler-onboard-air/android
echo "sdk.dir=/opt/homebrew/share/android-commandlinetools" > local.properties
./gradlew assembleRelease
cp app/build/outputs/apk/release/app-release.apk bin/WranglerAir.apk
adb install -r bin/WranglerAir.apk        # телефон по USB, или скопировать файл на телефон
git add bin/WranglerAir.apk && git commit -m "APK 0.8.3" && git push
```

Требования: JDK 17, Gradle 8.11.1 (wrapper), AGP 8.7.3, Android SDK platform 34.
