# Wrangler Air: приложение для телефона

Готовый файл: [WranglerAir.apk](https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest/download/WranglerAir.apk) из [последнего релиза](https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest). Ставится файлом, без Play Store.

## 12.12.2026

APK 0.9.1 собран под прошивку 0.8.3: тексты 4 новых ошибок, красный/оранжевый цвет, фаза «Checking hoses».

## 20.12.2026

APK 0.9.4: трещотка PURGE глохнет сразу, как палец отпущен.

## 30.12.2026, 1.1.0

APK 1.1.0: нажатие на строку статуса открывает «Versions»: версии приложения, основного и последнего релиза; обновить приложение, основной блок (по его Wi-Fi), пульт (код с его экрана), сохранить файл основного в «Загрузки» для обновления по-старому.

## 30.12.2026, релиз 1.0.0

APK 1.0.0: с этого релиза у приложения тот же номер, что у основного блока и пульта (одна сборка из трёх). По коду это 0.9.8.

## 30.12.2026, позже

APK 0.9.8 под прошивку 0.9.1: картинки новых пунктов меню (SOUND, REMOTE SOUND, REMOTE OFF), PURGE заново: шина, шланг
и клапан сброса с катушкой (открыт: катушка голубая, из выхода бьют струи), как на DinMeter. Свои экраны пунктов меню
и списки DinMeter рисует сам, телефон показывает их кадром как есть.

## 30.12.2026

APK 0.9.5 под прошивку 0.9.0: главный экран и меню каруселью, как на DinMeter. Большая карточка сверху, следующие маленькими
внизу, пружинка 600 мс. Свайп листает, касание маленькой карточки переходит к ней, касание большой MENU или пункта меню
нажимает. На ручке отметки по кольцу (по часовой следующая карточка), есть MNU. Звук конца карусели (MENU, EXIT, BACK).
С прошивкой до 0.9.0 карточку MENU телефон показывает, а DinMeter на неё не встаёт.

APK 0.9.3: своя картинка PURGE (шина, из вентиля клубами выходит воздух).

APK 0.9.2 под прошивку 0.8.5: главный экран повторяет DinMeter полностью. Добавлены позиция PURGE (клапан открыт, пока палец на ручке), фаза проверки шлангов (раньше при ней был экран ожидания), CLEAN FILTERS, число колёс у CUSTOM, строка двигателя перед стартом. Со старой прошивкой работает как 0.9.1.

## Как собрать (на Маке)

Собирать только на Маке: там SDK из Homebrew и debug-ключ `~/.android/debug.keystore`, которым подписан установленный APK. С другим ключом Android не поставит APK поверх, придётся удалять приложение.

```
git clone https://github.com/avolkoff-wq/wrangler-onboard-air.git ~/Projects/wrangler-onboard-air
cd ~/Projects/wrangler-onboard-air/android
echo "sdk.dir=/opt/homebrew/share/android-commandlinetools" > local.properties
./gradlew assembleRelease
mkdir -p bin && cp app/build/outputs/apk/release/app-release.apk bin/WranglerAir.apk
adb install -r bin/WranglerAir.apk        # телефон по USB, или скопировать файл на телефон
```

APK в git не коммитится (`bin/` в `.gitignore`). Публикация: прикрепить к релизу, см. [AGENTS.md](../AGENTS.md#binary-releases):

```
gh release upload vX.Y.Z bin/WranglerAir.apk --clobber    # или новый релиз: gh release create
```

Требования: JDK 17, Gradle 8.11.1 (wrapper), AGP 8.7.3, Android SDK platform 34.
