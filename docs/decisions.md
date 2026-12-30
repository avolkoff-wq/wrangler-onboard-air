# Решения и текущее состояние

Журнал решений, чтобы с любого компьютера было видно, где мы. Новое сверху.

## 30.12.2026 Релиз v0.9.1 основным

- Основной прошит на 0.9.1 (до этого 0.8.7, копия в `~/Projects/m5-stock-backup/main_c04e301326a0_*`), пульт привязан (запомнил основной `c0:4e:30:13:26:a1`), SOUND основного OFF, REMOTE SOUND ON. Владелец: «проверил». v0.9.1 снят с pre-release и стал последним релизом: ссылки `releases/latest/download/...` в README, в том числе `wrangler_remote.bin`, ведут на него.

## 30.12.2026 Внутренние экраны карточками, новый PURGE, связь трёх программ (0.9.1 / 0.2.1 / 0.9.8)

- **Владелец:** «посмотри в основном, надо ли похожие изменения», ответ «да, все три пункта».
- **Списки каруселью** (как меню): LEARN TEST (INFLATE / DEFLATE / BACK), OUTPUT TEST (COMPRESSOR / VALVE с ON/OFF, в панели давление, AUX1 и секунды импульса), BLUETOOTH (BT ON, PAIR A PHONE, BIND REMOTE, FORGET ALL; без BT серые; в панели PAIRED / ON LINE). Свои иконки (`IC_SUB`), карточки id 60 / 66 / 72. Большая карточка общая с меню (`carBig`, новый вид 7 = серый).
- **Свои экраны в карточке** (`cardScreen`): сверху иконка пункта и заголовок (в портрете иконка над заголовком, длинный заголовок в две строки), строки внутри карточки, подсказка в отдельной карточке снизу одной строкой (`hintLine`: сколько групп влезает, жирным, иначе 16 px). CALIBRATE (время в углу), LEARN, правка смещений, AUX1 TRIM, ENGINE ON VOLTS, пресет (сцена пресета, размер шин в углу), UPDATE, VERSION и SENSOR (без подсказки: любое нажатие назад, места больше), HOURS, WIFI PASSWORD (позиция в углу), PIN и BIND REMOTE. `drawLines` в карточке сжимает шаг строк до 72 %, прежде чем им налезть друг на друга. Рисуется через fx, как карусели: иконки из пула, телефон и пульт получают тот же кадр.
- **DEMO / FAKE**: маленький ярлык 8 px в правом верхнем углу, над скруглением карточек (старый 17 px закрывал «PRESSURE SENSOR» и счётчики BT).
- **Найдено:** иконки SOUND, REMOTE SOUND, REMOTE OFF не собирались при старте (цикл до M_RUNCHK). Теперь до `M_COUNT`, `static_assert` на пересечение с иконками групп.
- **PURGE, владелец:** старая картинка (латунный вентиль и цепочка дымков) «как сигарета», вторая (струи и облако у протектора) «как прокол»; «нарисуй шину и клапан». Теперь шина, шланг к клапану сброса, латунный корпус со знаком клапана и катушка сверху. Открыт: катушка голубая, из выхода бьют струи. Закрыт: катушка серая. Одинаково в основном (`ui_draw.h`), на пульте (`render.h`, копия) и в приложении (`SceneArt.kt`, в тех же единицах от шины).
- **Владелец: «как управлять тремя прошивками, чтобы понимать взаимосвязи… через гит».** `docs/links.md`: что общее (протокол, `common/fx`), что скопировано (звуки, PURGE, места карточек, картинки меню), что своё; правило «байты STATE только в конец»; таблица совместимости; префиксы коммитов `main:` / `remote:` / `app:` / `proto:`; один релиз на связку, пульт отдельным файлом `wrangler_remote.bin`. `tools/check_links.py` сверяет: id и ноты звуков в трёх местах, коды INPUT отправленные и обработанные, байты STATE читаемые и записанные, копии PURGE и мест карточек, картинку в приложении у каждого пункта меню, строку версий. Запуск: git-хук `.githooks/pre-commit` (`git config core.hooksPath .githooks`, на этом Маке включено) и GitHub Actions `.github/workflows/check.yml` (проверка и оба настольных теста) при каждом push. Правило в AGENTS.md, раздел 5.
- **Владелец: выключение пульта удержанием «слишком долго, чуть ли не 5 секунд».** Теперь 3 с (`proto.h OFF_MS`): до 2 с белая полоса (отпустить: меню основного), 2-3 с красная, на 3-й секунде OFF. Без связи тоже 3 с. Тест кнопки поправлен.
- **Стенд: пульт пропадал с USB.** У этого DinMeter USB не держит чип, когда HOLD опущен: автовыключение без связи (2 мин) гасило пульт целиком прямо на компьютере. Теперь, пока порт USB открыт компьютером (`Serial`), пульт сам не выключается; на зарядке и на батарейке как было. Проверено: больше 2 минут без связи, пульт на месте.
- **`bench/flash_and_bind.py`**: оба DinMeter на USB, кто есть кто по `id`; копия основного целиком (8 МБ) и NVS в `~/Projects/m5-stock-backup`; прошивка основного `firmware/bin/wrangler_air.bin` (настройки и привязки остаются); по USB-командам MENU > CONNECT > BLUETOOTH, BT ON, BIND REMOTE; ждёт у пульта `bound=1 link=1`; проверяет REMOTE SOUND туда и обратно. `--no-flash`: только привязка и проверка.
- **Проверено:** все экраны сняты с M5 на прошивке основного (широкий и портрет), PURGE закрытый снят на устройстве, открытый нарисован на ПК по тем же формулам (на стенде клапан по USB не открывается). Сценарий проверки ловит подмену ноты звука. M5 вернул в пульт 0.2.1, настройки стёрты. **Не проверено:** PURGE в приложении на экране (нужен DinMeter на связи), основной блок не прошит.

## 30.12.2026 Настройка звука, экраны и автовыключение пульта: прошивка 0.9.1, пульт 0.2.1, приложение 0.9.8

- **Владелец:** у основного блока нужна настройка звука: всегда включён, всегда выключен, выключен, пока подключён пульт или телефон. На пульте только включён / выключен.
- **Основной:** пункт SETUP > SOUND (нажатие по кругу): `ON`, `OFF`, `MUTE ON BT` (тишина, пока `ble::connected() > 0`: телефон или пульт). Ключ NVS `snd`, по умолчанию ON. Тихо только у зуммера: ноты идут своё время, id каждого звука по-прежнему уходит в STATE, поэтому телефон и пульт играют всё как раньше. Тройной писк после сброса сторожем тоже молчит при OFF.
- **Пульт:** в своём меню без связи строка `[x] SOUND` (вторая, после FLIP SCREEN), USB `sound`. Ключ `snd`, по умолчанию включён. Выключен: молчит всё, включая писк при включении и выключении. Со связью меню пульта не открывается (ручка ведёт основной), переключать без связи.
- **Приложение:** звуков не глушит, играет каждый id от DinMeter; добавлена картинка SOUND (динамик) для карточки меню.
- **Владелец (следом):** со связью нужно отдельно включать и выключать звук пульта и основного (пример: пульт звучит, основной молчит). Меню пульта без связи только сервисное.
- **REMOTE SOUND** в SETUP основного, рядом с SOUND: переключатель звука пульта, `NO REMOTE` и отказ, если пульта на связи нет. Пульт сообщает свой звук INPUT 10 (выкл) / 11 (вкл) при подключении, каждые 5 с и после смены. Основной считает пульт на связи, пока сообщение не старше 12 с (кто из клиентов отключился, сервер не знает). Нажатие пишет в новый байт STATE 62 `seq << 1 | значение` (STATE теперь 63 байта, старые читатели берут первые 62). Пульт применяет значение при смене seq, кроме первого STATE после подключения, и сохраняет в NVS. Пример владельца: SOUND = `MUTE ON BT` (или OFF), REMOTE SOUND = ON.
- **Приложение 0.9.7:** картинка REMOTE SOUND (пульт и динамик), короткое имя R SOUND.
- **Владелец:** сервисное меню пульта (без связи) тоже «каруселькой красивой». `lmenu.h`: те же места карточек, панель и пружинка, что у меню основного (fx.h / fx_draw.h, свой Tweener, id карточек 100..). Пять карточек: FLIP SCREEN и SOUND с ON/OFF, FORGET MAIN UNIT (корзина, серая и NONE BOUND без привязки, PRESS AGAIN красным), SWITCH OFF (знак питания), BACK. Панель: REMOTE, n/5, версия. Картинки 48x48 рисует сам пульт. USB `menu` / `next` для стенда. Проверено снимками экрана на пульте (широкий экран); портрет без связи не снят.
- **Владелец: «наведи красоту ещё».** Экран ожидания пульта тоже карточками: большая карточка с картинкой пульта (корпус, экран, ручка) и текстом, под ней карточка-подсказка (PRESS: MENU / HOLD 5 S: OFF, перед автовыключением OFF IN N S на коричневом). NOT BOUND / REFUSED оранжевым с подсказкой BLUETOOTH > BIND REMOTE; SEARCHING / CONNECTING синим, от пульта бегут три дуги (20 кадров/с, только пока пульт привязан и ищет); LINK LOST оранжевым. Большая карточка сервисного меню сжимается, пока ручка нажата (как у основного: A_PRESS, раскладка переносится в сжатую рамку). Экран выключения: красный знак питания и OFF. USB `wait N` (0..4) показывает экран ожидания N для снимков, `wait 9` выключает. Залито на пульт, экраны ожидания сняты (широкий экран); портрет и сжатие при нажатии не сняты.
- **Владелец: автовыключение пульта.** Было: со связью через 3 мин без касаний и без прогона, без связи через 2 мин. Стало: со связью пульт сам не выключается никогда; выключить можно удержанием ручки 5 с или из меню основного CONNECT > REMOTE OFF (новый байт STATE 63, счётчик нажатий; пульт выключается при смене, кроме первого STATE после подключения; без пульта на связи `NO REMOTE` и отказ). Без связи пульт выключается через AUTO OFF минут: новая карточка сервисного меню (часы), нажатие по кругу 1 / 2 / 5 / 10 / 30 MIN, по умолчанию 2, ключ NVS `offm`. Предупреждение OFF IN N S за 10 с осталось. Приложение 0.9.8: картинка REMOTE OFF, имя R OFF. Пульт прошит, карточка AUTO OFF снята; REMOTE OFF без основного не проверен.
- **Проверено:** настольные тесты, обе сборки, пульт прошит на 0.2.1 и переключает `sound` по USB, приложение 0.9.7 стоит на телефоне. **Не проверено:** основной блок (не прошит), REMOTE SOUND и MUTE ON BT вживую.

## 30.12.2026 Карусели как в штатной прошивке M5: прошивка 0.9.0, пульт 0.2.0

Владелец: понравилось, как листается меню штатной прошивки M5 (следующие пункты видны маленькими карточками внизу и
выпрыгивают пружинкой наверх). Исходник штатной: github.com/m5stack/M5DinMeter-UserDemo (MIT), библиотека SmoothUIToolKit,
шаг 600 мс easeOutBack, нажатие 200 мс, открытие 300 мс. Библиотеку не берём, своё в `firmware/common/fx.h`.

| Где | Что |
|---|---|
| Главный экран в покое | карусель режимов: пресеты, CUSTOM, PURGE (с клапаном), **MENU**. Большая карточка: сцена, цель, название; слева внизу плашка: давление сейчас и что сделает старт; справа мини-карточки следующих |
| MENU на главном | нажатие: карточка раскрывается на экран, открывается меню. Удержание 2 с работает как раньше |
| Меню, все уровни | карточками: у каждого пункта своя иконка 48 × 48 (`icons.h`), значение или ON/OFF на большой карточке, плашка: где в меню (4/8) |
| Ручка | по часовой: следующая карточка (первая из маленьких). **Было до 0.9.0 на главном: по часовой к большему давлению.** В меню по часовой было и раньше |
| Нажатие | карточка сжимается, пока ручка нажата; пункт с экраном или группой сначала раскрывается (300 мс) |
| Портрет | большая карточка сверху, мини-карточки под ней, плашка в самом низу (владелец) |

- Как это доходит до пульта и телефона: экран записывается в покое (display list), у карточек метки, у кадра класс анимации.
  Метки и класс идут хвостом после элементов, старые читатели (приложение 0.9.4, пульт 0.1.0) их пропускают. Кто рисует
  (основной блок, пульт), сам ведёт пружинку по меткам (`fx::Tweener`), рисование общее (`common/fx_draw.h`). По Bluetooth уходит
  один кадр на шаг, а не 30 кадров анимации.
- Иконки собираются один раз при старте в пул (`dlist.h poolAdd`), каждая уходит клиенту один раз за подключение, рисуется с масштабом.
- STATE байт 58 бит 32: выбрана карточка MENU.
- Эмулятор в браузере: `ui/screens/carousel_sim.html` (колесо мыши, пробел, R портрет).
- Проверено: `firmware/test/run.sh` всё ok; `firmware/remote/test/run.sh` всё ok, новые тесты меток, пружинки (перелёт easeOutBack,
  дети карточки, скрытый текст в движении) и иконок пула. Обе прошивки собираются (основная 1,61 МБ, пульт 0,84 МБ).
  Основная 0.9.0 временно залита в пульт (MAC 70:af:09:df:9a:38, без реле) для просмотра на железе: широкий и портрет, главный экран,
  MENU, меню и группа сняты командой `shot`, наложения поправлены.
- Перед этим снята копия штатной прошивки пульта (8 МБ, verify-flash совпал), хранится локально вне репо.
- Владелец (через вторую сессию): текст сразу крупнее, не ждать пульта. Подписи мини-карточек Font2 (16 px) с короткими
  именами (до 7 букв, что не влезло, обрезается), мини-карточки шире (64 px, видно две и край третьей), иконки на них меньше.
  Названия на большой карточке F_MID (на главном крупнее нельзя: упирается в цифры), в меню F_LARGE или F_MID в две строки,
  значения F_TEXT и крупнее, ON/OFF F_TEXT. Подсказка «hold: exit» 8 px из плашки меню убрана.
- Владелец: конец карусели звучит иначе. MENU на главном, EXIT в меню, BACK в группе и в списках (BLUETOOTH, LEARN, OUTPUT TEST):
  вместо тика двойной низкий стук (звук 15, пульт повторяет, у пульта и свой список без связи).
- Владелец подтвердил: на главном по часовой следующая карточка (как в меню), не к большему давлению.
- Пульт держат ручкой вниз: его портрет по умолчанию перевёрнутый (поворот 2), FLIP меняет. Пульт 0.2.0 залит в пульт (NVS очищена от
  временной прошивки основного), id отвечает REMOTE 0.2.0.
- Телефон (владелец): своя карусель в стиле приложения, не зеркало кадра. Сцены SceneArt на большой и малых карточках, иконки меню
  нарисованы в приложении (MenuIcons.kt, те же формы), та же пружинка (CardTween.kt).
- Стенд 30.12 (основная 0.9.0 на запасном DinMeter, команды по USB): весь проход меню. Каждый пункт открывает свой экран, возврат в
  свою группу, переключатели меняются на месте, BACK на свою группу, EXIT на главный, удержание выходит с любого уровня, кольцо
  главного 0…7 → MENU → 0, пачка из 25 шагов без сбоя, поворот снимает взвод. Не пройдено: WIFI UPDATE (поднимает точку Wi-Fi).
  По снимкам поправлено: две строки названия делятся по словам ровно и не наезжают на ON/OFF (WIFI UPDATE + LOG целиком), в портрете
  в плашке PRESETS без размера шин.
- Повороты экрана (владелец по запасному DinMeter): у панели 0 широкий ручка справа, 1 портрет ручка вверх, 2 широкий ручка слева,
  3 портрет ручка вниз. В настройке теперь смысл по ручке: 0 вверх, 1 справа, 2 вниз, 3 влево, таблица `panelRot` (у панели, где 0
  портрет, без пересчёта). По умолчанию у основного 3 (широкий, ручка слева, владелец), у пульта широкий ручка слева, портрет ручка вниз.
  Пункт SCREEN показывает KNOB LEFT / KNOB DOWN / ... Старый ключ `rot` не читается (ключ `rot2`), так что `rot 3` по USB не нужен.
- USB: основной `rot N`, строка `UI2` (MENU выбран, группа, открытие, поворот); пульт `shot`.
- Независимая проверка кода (агент): старт и стоп прогона, клапан, компрессор, PURGE, буферы и иконки в порядке. Поправлено: кнопка
  «назад» с телефона во время раскрытия карточки (300 мс) отменяет выбор; MENU не открывается, если за эти 300 мс случилась ошибка;
  поворот хранится под новым ключом NVS `rot2` (смысл поменялся), старый `rot` не читается, основной после обновления встанет
  широким с ручкой слева.
- **Не сделано:** приложение (карусель на телефоне, флаг MENU), пульт 0.2.0 на пульте со связью, основной блок. Релиз не выпускать,
  пока телефон не зеркалит карусель.

## 30.12.2026 Пульт: второй DinMeter на батарейке, прошивка 0.8.8 и пульт 0.1.0

Идея владельца: пульт в руке, на батарейке, связанный с основным блоком. Перебрали готовые
устройства с ручкой и батареей (M5 StickS3, Dial, T-Embed, Waveshare Knob 1.8), остановились на втором DinMeter,
который уже есть: тот же экран, та же библиотека, корпус печатаем.

- Пульт это клиент Bluetooth, как телефон: тот же STATE / INPUT / SCREEN, рисует кадр основного блока пиксель в пиксель.
  Логики в нём нет. `firmware/remote/`, описание в его README.
- Привязка без PIN: BLUETOOTH > BIND REMOTE открывает окно 60 с с фиксированным ключом `REMOTE_BIND_KEY`, пульт вводит
  его сам. Ключ в публичном коде и секретом не является, защита в окне. Владелец согласен.
- Основной блок 0.8.8: пункт BIND REMOTE, реклама Bluetooth продолжается после подключения (телефон и пульт вместе),
  USB-команда `id` (role=MAIN / role=REMOTE, чтобы различать два DinMeter на одном компьютере). Остальное не тронуто.
- Питание пульта (владелец): долгое нажатие включает, очень долгое выключает, с полосой в стиле HOLD FOR MENU.
  Сделано: включение около 1 с, выключение 5 с (белая полоса до 2 с, красная до 5 с). Поэтому меню с пульта открывается
  при отпускании после 2 с, а не на 2-й секунде: на 2-й секунде пульт ещё не знает, меню это или выключение.
- Во время прогона любое нажатие на пульте уходит как стоп сразу по нажатию, выключение удержанием в прогоне и на PURGE отключено.
- PURGE с пульта: тот же сигнал удержания, что у телефона (повтор 0,2 с, основной блок закрывает клапан через 0,8 с без него).
- Само выключается: 2 мин без основного блока, 3 мин без действий при связи и без прогона.
- Корпус `hardware/remote_case/`: к двум магнитам в задней стенке добавлены два в нижней длинной стенке (владелец),
  тоже изнутри, снаружи гладкая стенка 0,8 мм (владелец: снаружи ничего не монтировать).
- Корпус после фото DinMeter владельца (30.12): батарея 602025 лежит сзади у ручки, поэтому место за корпусом общее 5,2 мм (батарея выступает на 4,4),
  винты M2 в торцах, корпус 57,8 × 34 × 32,4 мм. USB-C в торце у ручки (чертёж и владелец); перенос прорези в нижнюю стенку был ошибкой чтения фото, отменён.
- Проверено на столе: обе прошивки собираются (основная 1,64 МБ, пульт 0,85 МБ), `firmware/test/run.sh` всё ok,
  новый `firmware/remote/test/run.sh` (кадр и иконка из настоящего `dlist.h` через куски в разбор пульта, STATE, кнопка) всё ok,
  обе половины корпуса режутся слайсером без предупреждений.
- **Не залито, на устройствах не проверено**: включение от батареи, привязка, вид экрана, задержка, PURGE, два клиента сразу.
  Список в `firmware/remote/README.md`. Релиз 0.8.8 не выпущен: сначала залить и проверить, APK не менялся (0.9.4).

## 10.12.2026 Прошивка 0.8.3: проверка шлангов, проверки по ходу цикла, полноэкранные ошибки

Проблема владельца: у манифольда ARB муфты с клапаном. Со снятыми шлангами в нём остаётся давление (последнее колёсное или отсечка ARB после AUX2), объём ~0,2 л вместо ~210 л. Цикл видел «колёса» и запускался, обучение могло записать мусор.

| Проверка | Как | Меню (SAFETY) |
|---|---|---|
| Колёса подключены | Перед стартом при давлении > 0,15 бар: клапан на 0,3 с, пауза, замер. Упало > 0,2 бар: CONNECT HOSES, компрессор не включается. Колёса теряют ~0,005 бар | HOSE CHECK, вкл. |
| Старт с нуля без колёс | В 0,5-1,5 с после включения компрессора рост > 1,5 бар/с или линия выше 3,1 бар при старте < 1,5 бар: CONNECT HOSES | HOSE CHECK |
| Шланг слетел / утечка | Компрессор работает, давление падает 2 с подряд: HOSE OFF? (было: ERR LEAK через 60 с) | RUN CHECK, вкл. |
| Соскочила закрытая муфта | В MAIN темп роста выше в 1,2 раза, чем 5 с назад, 2 с подряд: WHEEL OFF? | RUN CHECK |
| Стравливание быстрее обычного | tau после стравливания < 0,8 выученного: VENT TOO FAST | RUN CHECK |
| AUX2 во время цикла или перед стартом | Выходы выключены, в паузе давление растёт > 0,03 бар/с 2 с подряд: COMPRESSOR ON | STUCK PUMP ALARM (PUMP CHECK) |
| Обучение | Цикл остановлен любой проверкой: ничего не обучается | всегда |

- Ошибки на весь экран: знак, заголовок, пояснение, «press: OK». Красный = стоп, неисправность (COMPRESSOR ON, OVER 3.0 BAR, SENSOR, VALVE OPEN), быстрая серия сигналов. Оранжевый = внимание, поправить и запустить снова (CONNECT HOSES, HOSE OFF?, WHEEL OFF?, VENT TOO FAST, NO RISE, LOW VOLTAGE, TIMEOUT, PUMP UP FIRST), три сигнала. Макет `ui/screens/error_screens_*.png`.
- Подсчёт колёс по пробному выпуску обсуждали и отказались (владелец: лишнее).
- Приложение: тексты новых ошибок, цвет красный/оранжевый как на DinMeter, фаза «Checking hoses».
- Настольный тест: 13 новых проверок, включая 20 обычных циклов с шумом датчика 0,004 / 0,01 / 0,02 бар без ложных срабатываний. Пороги проверить на машине по логам (RUN_CHECK, PROBE, HOSE_JUMP, AUX_RISE).
- Не залито, на устройстве не проверено. APK 0.8.3 не собран: здесь нет Android SDK. Как собрать на Маке: `android/README.md`.
- 12.12 на Маке: test/run.sh всё ok, `pio run` (PlatformIO espressif32, IDF 5.5.5), bin пересобраны тем же тулчейном, что и 0.8.2 (прежний bin 0.8.3 был собран другим тулчейном, 1,67 МБ против 1,59 МБ). APK 0.9.1 (versionCode 11) собран, подписан тем же debug-ключом, что и стоящий на телефоне.
- Стенд 05.12, после полудня: реле молчали при k1=1 / valve=1 в `io` и fault=0, после перетыкания Grove на PORT.B заработали. Программные защиты не причина (LOW VOLTAGE режет только K1 и через 2 с, блокировки отвечают «# blocked»). Вероятно, контакт Grove; на плате -A2 разъёмы с защёлкой.

## 04.12.2026 Своя плата реле вместо Unit 2Relay и модуля 0-25 V

Решение владельца. Плата -A2 на макетке 5 × 7 см: `hardware/relay_board/` (раскладка, схема платы, README со сборкой). Общая схема `hardware/electrical/power_schematic_def.png`, ред. 04.12.2026.

| Что | Как |
|---|---|
| Реле | 2 × SRD-12VDC-SL-C: K1 клапан (G1), K2 компрессор (G2), ключи BC337, 1 кОм в базу, 10 кОм база-GND, 1N4007 на катушках |
| Выход ARB | K2 NO → -V1 1N4007 на плате → X3:2 VT; OG от K1 NO на X3:1 |
| AUX1 | делитель 30k / 7,5k (1:5, как модуль) + 100 нФ → G15, прошивка без изменений |
| Датчик | -R1 10 кОм в G13 на плате, -C1 100 нФ по желанию; X4 3P на Grove 2 м -W2 |
| Питание | X1 вход с правого ввода, X2 к DinMeter по одной жиле в клемме; TVS -V4 по желанию на плате |
| DinMeter | Grove PORT.B (-W1) и PORT.A (-W3) отрезаны у платы и впаяны |

- Почему: все мосты +12 В и GND дорожками на плате; -V1, -R1 и делитель на плате, а не в проводах; нет сплайсов, скруток и сдвоенных гильз; цепочка «ослабла клемма DinMeter, пропало всё» больше не нужна.
- Unit 2Relay и модуль 0-25 V остаются запасными и для стенда.
- Заменяет запись 03.12 (цепочка через сдвоенные гильзы) и строку K1 / модуль в записи 19.11. -X6a (разрез WH у PORT.A) снят: WH G15 идёт по -W3 прямо на плату.
- Открыто: раскладка коробки `hardware/enclosure/box_cust_def.*` ещё под 2Relay и модуль, плату 70 × 50 туда вписать и проверить высоту (реле ~15,5 мм + клеммники).

## 03.12.2026 Питание цепочкой (мосты) вместо WAGO *(заменено 04.12.2026 платой реле -A2)*

Внутри коробки нет WAGO и нет сплайсов. Питание идёт от винтовой клеммы к клемме, где нужно, по 2 провода на клемму. Схема `hardware/electrical/power_schematic_def.png`, ред. 03.12.2026.

| Цепь | Цепочка |
|---|---|
| +12 В | RD с правого ввода → DinMeter +12 V → модуль 0-25 V VCC → 2Relay A1 → перемычка A1-A2 |
| масса | BK с правого ввода → DinMeter GND → модуль GND |

- Два провода в одной винтовой клемме (DinMeter +12 V и GND, модуль VCC, 2Relay A1) обжимаются в одну сдвоенную гильзу 2×0,5 мм². Конец перемычки на A2 и одиночные концы в одинарных гильзах. Клеммы 2Relay винтовые (проверено на детали).
- Почему: владелец не хочет WAGO и скруток в коробке; сплайс 1 в 4 не влез в гильзу 0,5-1,5.
- Риск: ослабла клемма DinMeter, пропало питание всего, что после неё (модуль, реле). Гильзы обжимать нормально, винты затягивать, каждый провод проверить подёргиванием.
- TVS -V4 1.5KE27A теперь по желанию, на схеме остаётся на клеммах DinMeter.
- Заменяет строку 4 записи 29.11 (WAGO -X1 / -X2). Обозначения -X1 / -X2 сняты.

## 29.11.2026 Ревизия схемы C по ревью

DinMeter остаётся в коробке -A0 (перенос в ручку пока не делаем). Схема `hardware/electrical/power_schematic_def.png`, разъёмы `hardware/electrical/connectors_pinout.png`.

| # | Что | Почему |
|---|---|---|
| 1 | -V3 1N4007 на катушке клапана развёрнут: полоска (катод) к OG, анод на массу | был нарисован в прямом направлении, это КЗ OG на массу при включении клапана |
| 2 | AUX2 и -V2 остаются на схеме (AUX2 → -V2 → -X3 VT ARB вместе с -V1 от реле), AUX2 помечен как своя цепь, F2 на этой схеме нет | чтобы не забыть второй диод; предохранитель AUX2 по своей схеме |
| 3 | -R1 10 кОм последовательно в YE (G13) внутри коробки у PORT.A; -C1 100 нФ от G13 на GND по желанию | защита входа АЦП от выбросов на 2 м провода |
| 4 | *(Заменено 03.12.2026: цепочка DinMeter → модуль → реле, без WAGO.)* Через правый ввод M12 только 2 провода (RD +12 В после -F1, BK масса). Внутри -X1 WAGO 221-415 (+12 В: вход, DinMeter, модуль VCC, K1 A1, K1 A2) и -X2 WAGO 221-413 (масса: вход, DinMeter, модуль GND). Прежние клеммник -X1 и сплайсы -X2 / -X2a убраны | тонкий жгут через ввод, ввод уплотняется, разборно без пайки |
| 5 | TVS -V4 1.5KE27A (однонаправленный) на клеммах DinMeter +12 В / GND, катод к +12 В, после -F1 | гасит выбросы load dump; при переполюсовке проводит и сжигает -F1 |
| 6 | -X8 5P заменён на -X8 2P из набора (1 VT ARB, 2 OG клапан) через левый ввод; датчик на своём -X6 JST JWPF 3P на конце Grove 2 м (1 RD +5 В, 2 BK GND, 3 YE сигнал). WH Grove отрезана у -X6a и идёт на G15, модуль S → G15 как раньше | жилы Grove 28 AWG: контакты JWPF под AWG 22-28, Super Seal 5P (0,5-1,5 мм²) тонкую жилу не обжимает и не уплотняет |
| 7 | Масса клапана на шпильку у манифолда, без изменений | короткий путь тока катушки, не через коробку |

- Заменяет решения 19.11 (сплайсы снаружи коробки, 6 проводов через правый ввод) и 21.11 (один -X8 5P, -X6 убран). Пара Super Seal 5P больше не нужна, оранжевый провод через ввод питания не идёт.
- Названия: в прошивке реле называются K1 / K4, на схеме K1.2 / K1.1. Соответствие: K1.1 = клапан = G1 (в прошивке K4 / VALVE), K1.2 = компрессор = G2 (в прошивке K1). Прошивку не меняем.

## 19.11.2026 (графики работ)

- **Каждая работа пишется в файл** `/runs/r<загрузка>_<номер>.csv`: раз в 0,5 с давление, оценка, фаза, компрессор, клапан, статические замеры отдельными строками.
  В памяти до конца работы, на флеш одной записью. Последние 20 работ, до ~8 kB на работу (дальше `truncated`).
- **Страница Wi-Fi** 192.168.4.1: список работ и график по ссылке (SVG и простой JS, без библиотек, без интернета), скачать CSV, «Clear runs».
  Живого графика нет, ADC2 при Wi-Fi не читается. Пример: `ui/screens/run_graph_example.html`.

## 18.11.2026 (этап 3: спуск)

- **Типовые давления вместо шага 0,1:** HIGHWAY 2.5, ROUGH ROAD 1.8, GRAVEL 1.5, TRAIL 1.2, ROCK 1.0, SAND 0.8, RECOVERY 0.5 bar, последним CUSTOM со своим значением, которое ставится ручкой с шагом 0,1 bar и проверяется перед каждым запуском (список владельца, `config.h` PRESETS).
- **Гибрид:** качает компрессор, как раньше, клапан только стравливает. Одна цель, контроллер сам выбирает подкачку или спуск,
  в пределах ±0,1 bar ничего не делает. Ниже 0,8 bar на экране LOW.
- **Схема C** `power_schematic_def.png` = A + Unit 2Relay: канал 1 (G2, жёлтый PORT.B) → ARB, канал 2 (G1, белый) → клапан -Y1.
  COM2 перемычкой от COM1, F1 3 A на всё (DinMeter 0,15 + катушка ARB 0,2 + клапан ≤ 1,7 A; компрессор и клапан никогда вместе).
  Диод 1N4007 на клапане, масса клапана у манифолда. Оранжевый провод клапана через ввод питания M12.
- **Коробка та же** 60 × 100 × 36 (`box_cust_adc_body/lid.stl`), раскладка `box_cust_def.png` / `box_cust_def_3d.html`:
  2Relay 56 × 24 вдоль левой стенки, клеммы к середине. Сторону клемм и Grove проверить на живом модуле.
- **Клапан** 2W040-10 латунь DC12V в свободный порт 1/8 BSPP манифолда через ниппель 1/8 × 3/8, глушитель 3/8.
  Клапана 12 В с наружной 1/8, который вкручивается прямо в порт, не нашли.
- **Прошивка 0.4.0** (`pio run -e dinmeter-deflate`, `bin/wrangler_air_deflate.bin`): спуск по модели p_абс(t) = p_абс0 · e^(−t/τ),
  τ из размера шины (≈ 179 с для 4 × 255/75R17), первый спуск 60 % пути, потом короткие; две раздельные калибровки (подкачка и спуск),
  обучение на каждом цикле. Меню TYRE: 255/75R17 или 285/70R17, выученное пересчитывается по объёму. Температуру не учитываем.
- **Лог во всех сборках:** CSV на флеше, скачивается по Wi-Fi (меню WIFI: UPDATE + LOG → 192.168.4.1/log). Калибровка, каждый цикл, поправки и их обучение.

## 18.11.2026 (своя коробка)

- **Своя печатная коробка с крышкой на защёлках, одна на обе схемы:** 60 x 100 x 36, печатные файлы `box_cust_adc_body` / `box_cust_adc_lid` (.stl для печати, .step для CAD).
  Чертежи раскладки отдельно: `box_cust.png` / `box_cust_3d.html` (схема A, без ADC, место ADC пустое), `box_cust_adc.png` / `box_cust_adc_3d.html` (схема B, с ADC).
  Узкий вариант 54 мм убран: печатаем один корпус, при переходе A → B перепечатывать не надо.
  Стенки и дно 2 мм, крышка 2 мм с бортиком 1,5 x 3,5 и 4 защёлками (крючок 1,2 мм, зуб 0,8, гнёзда в стенке 1,0), паз под отвёртку.
  DinMeter в верхнем торце (окно 46 x 22,8, просто вставляется), два ввода M12 в нижнем торце (±12 мм, высота 18). Печать PETG или ASA.
  Модель: `WA_BOX=cust` / `cust_adc` в `layout_box.py`, провода `cables_f100.py`, чертёж `draw_f100.py`, STL/STEP `WA_BOX=cust_adc python3 export_cust_stl.py`.
- **Длины проводов (мм):** cust: GND 140, +12 V 140, COM 100, VT 70.
  cust_adc: GND 145, +12 V 140, COM 75, VT 100, датчик GND/IN 85, +5 V к X4 135.

## 18.11.2026

- **Закупка:** всё на AliExpress одним заказом, список в [bom.md](bom.md). На Galaxus только 3M VHB.
- **Корпус:** коробка IP65 F-100x68x50, чёрное основание 36 + прозрачная крышка 14, без ушек.
  DinMeter в торце, окно 46 x 22,8 целиком в основании (7,6 от дна, 5,6 до кромки), бобышки не режем.
  Внутренние размеры (~63 x 95 x 45) и высота бобышек на дне сняты с картинки продавца: замерить на коробке до резки окна.
  Модель: `WA_BOX=f100` в `hardware/enclosure/layout_box.py`, чертёж `draw_f100.py` → `box_f100.png`.
  Hammond 1591CBK (Distrelec) остаётся запасным вариантом, чертежи `hammond_1591c.html`.
- **Раскладка в F100, два варианта (оба в git):**
  A1 `box_f100.png` / `box_f100_3d.html`: реле вдоль слева, Grove 5 см. Левый ввод = датчик (Grove 2 м) + фиолетовый прямо с NO, правый = питание.
  A2 `box_f100x.png` / `box_f100x_3d.html`: реле поперёк у вводов, клеммы справа, Grove 10 см к реле, две бобышки на дне под реле срезать.
  Правый ввод = датчик + фиолетовый, левый = питание. Свободное место одним куском ~40 мм в середине. Запас по ширине у реле ~4 мм с каждой стороны.
- **Ввод проводов:** вместо паза два кабельных ввода M12 IP68 (чёрные) в нижнем торце, отверстия Ø12 на высоте 18,
  в 22 мм от края и 24 мм между собой. Какой ввод под что, зависит от раскладки (см. выше).
  Под гайкой ввода на жгут кусок термоусадки 3:1 с клеем 9,5 мм, чтобы сечение было круглым (ввод обжимает 3-6,5 мм).
- **Провод:** силикон 20 AWG (0,5 мм²), механическая прочность в машине. Цвета: RD +12 V, VT компрессор, BK масса,
  OG +5 V датчика, BU масса датчика, YE сигнал.
- **Жгуты:** два жгута в термоусадке 2:1 6,4 мм без клея (вход 12 V + масса; датчик + управление ARB).
  На выходе из паза и на концах кольца 3:1 с клеем.
- **Grove:** 5 см к реле (PORT.B), 2 м к датчику (PORT.A). ADC v1.1 и Grove 10 см в запасе.
- **Две схемы хранятся обе:** вариант A `power_schematic.png` (датчик 0-3,3 V прямо на PORT.A, `power_svg_iec()`),
  вариант B `power_schematic_adc.png` (датчик 0,5-4,5 V через ADC v1.1, `power_svg_iec_adc()`), обе в `archive/hardware/electrical/`.
- **Датчик (основной вариант):** 5 V питание, выход **0-3,3 V**, 0-1,2 MPa, G1/8 на бондовой шайбе в порт 1/8 BSPP манифолда ARB 171503.
  Подключение без ADC и без делителя: кабель Grove 2 м прямо из PORT.A, чёрный GND, красный +5 V, жёлтый G13 (вход АЦП), белый не подключён.
  У датчика разъём JWPF 3P (-X6). Обрыв провода ловит прошивка: компрессор работает N секунд, а давление не растёт → стоп и ошибка;
  резкий провал давления до нуля → стоп. Куплен и вариант 0,5-4,5 V: он идёт через ADC v1.1, если АЦП ESP32 окажется слишком шумным.
  G13 на ESP32-S3 это ADC2: не читается, пока включён Wi-Fi (только режим обновления OTA), в работе Wi-Fi выключен.
- **Диоды:** берём оба варианта, 1N4007 в соединителе с припоем и диоды в корпусе мини-реле в колодках.

## Ранее

- **Схема питания:** IEC-схема `archive/hardware/electrical/power_schematic.png` (`power_svg.py`).
  AUX1 → F1 3 A → Y снаружи: DinMeter +12 V и COM реле. NO реле → VT → V1. AUX2 → V2. Катоды V1/V2 вместе
  с фиолетовым проводом ARB (X3). AUX2 в коробку не заходит никогда.
- **D3 не нужен:** у ARB CKMTA12 свои реле внутри ([manual](https://store.arbusa.com/content/CKMTA12_Installation%20Guide.pdf)).
- **Датчик 5 V + ADC v1.1:** вход ESP32 до 3,3 V, G1 занят на PORT.B. +5 V датчика от красного провода Grove PORT.A
  (единственная пайка, X4).
- **Не использовать** запчасти Crown Automotive. Текст на экране DinMeter только латиницей.

## 2026-11-19 Boot splash
- VOLKOV AIR (AIR amber), version below, a generic SUV drives over two bumps; 1.6 s, a press skips it. No Jeep grille or logo. Mock-up: ui/screens/splash.gif. Outputs stay off during the splash.
- Power off by switching AUX1 is fine: NVS and LittleFS survive a cut; mid-run the relays drop, the NC valve closes, only that run's hour-meter minutes and trace tail are lost.

## 2026-11-19 CUSTOM wheel count, hours labels, splash
- CUSTOM: after the pressure, a second step picks 1-4 wheels on the line. The run scales the learned values to that air volume (rate, kTop x4/n, tauD, c x n/4); NVS always keeps the 4-wheel values, so learning carries over and a power cut mid-run leaves nothing scaled. Main screen shows "CUSTOM  2 WHEELS" (portrait "CUSTOM x2") when below 4.
- HOURS: "compressor total" and "since cleaning".
- Splash: no firmware version.
- Silhouette (21.11): the owner's white-on-black reference image, used as a mask for all icons and the splash: ui/screens/suv_mask.png (512 px) for the mock-ups, firmware/wrangler_air/suv_bitmap.h (128x51, 1 bit) pushed rotated and zoomed with pushRotateZoomWithAA. 40 units long, pivot = ground under the rear wheel, nose to the right. Wheels about 27 % smaller relative to the body than the earlier hand-drawn one.

## 2026-11-19 Over-pressure
- The owner has a 4 bar relief valve on the wheel line, so the firmware over-pressure stop is a second layer, not the only protection.
- Supply-voltage monitor dropped: no divider resistors wanted, and the DinMeter only measures its own battery.

## 2026-11-19 Supply voltage: ready 0-25 V module
- The owner wanted no loose resistors. The ADC Unit v1.1 reads only 0-12 V (docs.m5stack.com), so 12.4-14.4 V would clip at 12.0 and could not tell engine off from engine on.
- Taken instead: a ready 0-25 V voltage module (30k / 7.5k divider on the board, 1:5), flat on the floor in the free right half of the cust_def box on 3M VHB. VCC and GND by jumpers from the DinMeter terminal, output S on G15 = the white conductor of the PORT.A Grove (cut inside the box, solder-seal splice -X6a; the white wire is unused at the sensor). 14.4 V gives 2.9 V on G15.
- G15 is ADC2 like G13: not readable while Wi-Fi is on. Firmware (21.11): AUX1 >= 13.2 V = engine runs, no question before inflating; below it red ENGINE OFF and the second press of the two-press start confirms; no module (< 6 V) = the old ENGINE ON? reminder. Voltage in SENSOR and USB status. Log and run graphs not yet.
- *(Заменено 29.11.2026: 2 провода через ввод, деление внутри на WAGO.)* Change the same day (owner): every +12 V and ground splice is made outside the box at -X2 / -X2a, ready wires go into the box. Right gland now carries 6 wires (BK DinMeter, BK module, RD DinMeter, RD relay COM, RD module, OG valve), ~5.3 mm bundle; a 9.5 mm 3:1 adhesive heat-shrink jacket over the bundle at the gland makes it round so the M12 (3-6.5 mm) seals.

## 2026-11-19 Deflate flow check: is the vent valve the bottleneck?
- Path: 4 valve cores with chucks in parallel, then hoses, tee, manifold, 1/8 x 3/8 nipple, valve 2W040-10 (4 mm), muffler. Isentropic orifice model, choked and subsonic, 4 x 255/75R17 = 210 L:

| core, each | valve chain (valve + nipple + muffler) | total | valve chain slows by | 2.5 -> 1.2 | 2.5 -> 0.8 | 2.5 -> 0.5 bar |
|---|---|---|---|---|---|---|
| 1.0 mm2 | 7.1 mm2 | 3.5 mm2 | 13 % | 140 s | 201 s | 256 s |
| 2.0 mm2 | 7.1 mm2 | 5.3 mm2 | 33 % | 92 s | 131 s | 168 s |
| 2.0 mm2 | 4.0 mm2 (valve Cv 0.23) | 3.6 mm2 | 56 % | 137 s | 197 s | 251 s |

- Conclusion: the 4 cores are the main restriction; the valve chain adds 13-33 % with the expected valve, up to ~56 % if the seller's Cv 0.23 is true. Not a blocker: deflate takes 2-4 min, and tau is learned on the real system.
- The exponential choked model stays within 1 % of the full model down to 0.5 bar (subsonic only at the very end).
- Bug fixed: a CUSTOM run on fewer wheels scaled tau by n/4 (valve-limited assumption). With cores in parallel tau(1 wheel) is ~0.69 x tau(4), not 0.25 x. Now tauWheels(n) from the core/valve split, and such a run never writes its learning: the 4-wheel values are set aside and restored after the run.
- Field check (bench step 5 and 6): LEARN DEFLATE on 1 wheel and on 4 wheels. tau4 / tau1 near 1.4 = cores dominate as assumed; near 4 = the valve dominates.

## 2026-11-19 Unit 2Relay as it really is, entries grouped by gland *(заменено 29.11.2026, см. «Ревизия схемы C по ревью»)*
- From docs.m5stack.com/en/unit/Unit_2Relay (owner noticed the contacts were drawn wrong): Grove pin order GND, 5V, RELAY-2 (yellow), RELAY-1 (white). Relay 1 sits at the far end, relay 2 next to the Grove plug. Each relay has a VH3.96-4P header right behind it, pins across the module C A B C: the contact switches A-B, the two C pins are only linked to each other.
- Same firmware pins: compressor on G2 (yellow) = relay 2, valve on G1 (white) = relay 1. Wiring: +12 V to A of relay 2, jumper A2 -> A1; B2 violet to the ARB, B1 orange to the valve. C pins unused.
- The relay bodies are about as wide as the module, so the left gland at x -12 would sit right behind relay 1. Glands moved to x -2 (sensor + ARB) and x +17.5 (power + valve); 2Relay back at the gland end (y -42). Printed box exported again (box_cust_adc_body/lid .stl/.step).
- Schematic C redrawn with the entries grouped exactly as they pass the glands: -X1 right gland 1-6 (RD DinMeter, RD module, BK module, BK DinMeter, RD relay 2 A, OG valve), -X5 left gland 7 (VT) + -W2 Grove.
- Same day, owner: no splice inside the box at all. Relay 1 A gets its own red wire from -X2 (no A2-A1 jumper). -X1 order: 1-2 grounds (DinMeter, module), 3-6 +12 V (module, DinMeter, relay 2 A, relay 1 A), 7 output OG to the valve; -X5: 8 output VT to the ARB plus the Grove to the sensor. Right gland now 7 wires (hex bundle ~5.3 mm, same as 6) in the 9.5 mm adhesive heat-shrink jacket.
- -X2 splice outside: AUX1 after -F1 into 4 wires; -X2a: ground into 2 wires.
- Owner: the valve wire is an output, so it moves to the outputs. Right gland = power in only, 6 wires (1-2 grounds, 3-6 +12 V). Left gland = outputs 7 OG (valve) and 8 VT (ARB) plus the Grove to the sensor; valve and sensor both sit at the manifold, so they leave together.

## 2026-11-19 Box disconnect: Deutsch DT connectors on the pigtails
- Owner: glands stay, no connectors in the box wall. The wires leave the glands as ~20 cm pigtails ending in Deutsch DT connectors, so the box unplugs from the car harness.
- -X7 input, DT 8-way (6 used): 1 BK DinMeter, 2 BK module, 3 RD module, 4 RD DinMeter, 5 RD relay 2 A, 6 RD relay 1 A, 7-8 spare with seal plugs. Box pigtail DT04-08P (pins), car side DT06-08S (sockets): the always-live car side has the shrouded sockets.
- -X8 output, DT 6-way (5 used): 1 OG valve, 2 VT ARB, 3 BK sensor GND, 4 RD sensor +5 V, 5 YE sensor signal, 6 spare. Box pigtail DT06-6S (sockets), car side DT04-6P (pins). Different size and gender, so the two cannot be swapped.
- DT: 13 A per contact, IP68, needs the DT crimp tool. Splices -X2 (+12 V, 1 to 4) and -X2a (ground, 1 to 2) stay in the car harness before -X7.

## 2026-11-21 Connectors: kit 1-6 pin instead of Deutsch DT, split by destination *(заменено 29.11.2026, см. «Ревизия схемы C по ревью»)*
- Kit ordered (254PCS, 1/2/3/4P pairs). Replaces the DT 8 / DT 6 plan above.
- -X7 input 2P: 1 RD +12 V after -F1, 2 BK ground. Splices -X2 / -X2a now sit on the box pigtail behind -X7. Car side sockets (female), box side pins.
- -X8 manifold 4P: 1 OG valve, 2 RD +5 V, 3 BK GND, 4 YE signal. The signal sits at the edge next to ground only, +12 V farthest from it. Box side sockets, manifold harness pins.
- -X9 at the valve 2P: 1 OG, 2 BK (ground at the manifold). Harness sockets, valve pigtail pins, -V3 on the coil.
- -X10 compressor 1P: VT. Box side socket, ARB side pin; that pin is not live when unplugged because -V1 blocks AUX2.
- Rule: the half that stays live when unplugged has the sockets. Pinout sheet: connectors_pinout.png; schematic C updated.

## 2026-11-21 Fewer connectors at the manifold *(заменено 29.11.2026, см. «Ревизия схемы C по ревью»)*
- -X8 already hangs at the manifold, so the sensor connector -X6 (JWPF) and the valve connector -X9 are dropped: the sensor and valve pigtails are crimped straight into the -X8 pins. 2 connectors and 5 contact pairs less in series, the sensor signal benefits most.
- Valve ground stays its own wire to a stud at the manifold, it does not pass -X8. To swap the sensor or the valve, its pins come out of -X8 with the extractor.
- JWPF kit and IWS-2820 already ordered, now spare.

## 2026-11-21 One output connector *(заменено 29.11.2026, см. «Ревизия схемы C по ревью»)*
- Owner: all outputs in one connector. -X8 5P on the left gland pigtail: 1 VT (ARB), 2 OG (valve), 3 RD +5 V, 4 BK GND, 5 YE signal. Behind the pins the harness splits: VT to the ARB (-V1 / -V2 there), OG to the valve, the sensor pigtail. -X10 dropped.
- The 254PCS kit has 1P-4P only; a 5P pair comes separately.

## 2026-11-21 One firmware, options in the menu; engine confirmation
- Owner: merge the 7 builds. bin/wrangler_air.bin (0.5.0) for schematic C only. Menu: [x] VALVE (saved), [ ] DEMO (virtual tyres, never saved, off at power-up, magenta DEMO tag), [x] VOLT CHECK, [x] ENGINE CONFIRM (saved). USB log always on.
- The stage-1 wiring (sensor on G1 through a divider) is dropped: it swaps G1 and G13, a wrong menu choice would drive the pin the sensor output sits on.
- Inflate start: engine runs (AUX1 >= 13.2 V) = 2 presses. Engine off or no module (owner: also 3) with ENGINE CONFIRM = 3 presses, the second shows ENGINE OFF / NO VOLTAGE and PRESS AGAIN: CONFIRM (log ENGINE_CONFIRM). VOLT CHECK off = ENGINE ON?. LEARN INFLATE the same.
- Battery guard: VOLT CHECK on, module fitted, compressor on, AUX1 < 11.5 V for 2 s = stop, ERR LOW VOLTAGE (log LOW_VOLTAGE, END ERR_LOW_V).

## 2026-11-21 Review of PR #1 (UI split)
- Accepted: ui_draw.h / ui_screens.h header-only split, char buffers instead of String in the formatters, error beeps, WIFI PASSWORD in the menu (NVS), Wi-Fi off after 10 min without requests, docs/pinout.md.
- Removed: the sensor probe before inflating. It drove K1 directly, bypassing Pump (no stop button, no LOW VOLTAGE guard, no hours), blocked the loop 2.3 s, and could only fire between 0.05 and 0.08 bar because CONNECT SYSTEM blocks lower. Open line and dead sensor are already caught by ERR SENSOR (3 s) and LEAK.
- Fixed: the OTA screen now returns to MAIN after the Wi-Fi timeout; README restored (the branch had cut it to 38 lines) and the wrong "no K4" line corrected; beep pauses longer than the tones; desk test stub gets getString / putString.

## 2026-11-21 Sounds: three, not seven
- High tone = good: one long (1.5 s) target reached, two short already within 0.1. Low tone (1800 Hz) = look at the screen: any error three short; ERR OVER a fast low series ~2 s, the only error that needs you at once. The screen tells which error.

## 2026-11-21 Fail-safes: watchdog
- Main loop watchdog (ESP32 task WDT) 5 s: a hung firmware restarts and the restart drops both outputs. 3 s was too tight next to the ~2 s ERR OVER sound; 5 s costs nothing (about 0.05 bar more if the compressor were on). After such a restart: WATCHDOG RESET (or CRASH RESET) on screen with the error sound, log WATCHDOG_RESET / CRASH_RESET.
- Menu [x] WATCHDOG (saved, on by default): off only for debugging.
- "Disconnect hoses" reminder: owner said no.
- Valve stuck open (menu [x] VALVE CHECK, saved, only with VALVE): idle, both outputs off, 10 s after any run or pulse, line above 0.3 bar and falling 0.008-0.1 bar/s over 15 s, mostly every second, no single step over 0.15 bar (a hose pulled off is a step). Then ERR VALVE OPEN, three low beeps, log VALVE_STUCK, outputs off. Helps when the relay or firmware holds the valve; a mechanically jammed valve is only reported.
- Compressor stuck on (menu [x] PUMP CHECK, saved). Owner: describe it as "the controller gives no signal, yet the pressure rises", and only on a clear, longer rise. Idle, both outputs off, 10 s after any run: the line rose > 0.5 bar over 20 s in at least 6 rising seconds with no single second carrying 80 % of it (hooking a hose to a tyre is one step), or the line stays above 5 bar for 3 s (hoses off, closed manifold). Screen NO SIGNAL, PRESSURE RISING, hint AUX2 ON? ELSE A RELAY IS STUCK in red, the fast low series, log PUMP_STUCK. Owner: the air then comes from another source, so the message names the sources: AUX2 bypass (on purpose or forgotten), a welded Unit 2Relay contact (AUX1 off stops it), the ARB relay (pull the ARB fuse). One alarm per episode: the next only after the line held still 30 s or after a run, so using AUX2 on purpose costs one alarm.

- Owner: every error screen shows the live line pressure (big number), not the last static value, so a falling or rising pressure is visible at once.

## 2026-11-22 IO TEST and the Mac bench app
- Menu OUTPUT TEST became IO TEST: press = output on (max 30 s, countdown), press again = off, one output at a time; live pressure, G13 volts, AUX1.
- USB: k1 on|off, valve on|off (same 30 s cap, Pump pulse path, all safety checks), fake <bar>|off (the sensor reads a typed pressure, FAKE tag, RAM only), io (one CSV line for the app).
- bench/bench_app.html: Chrome + Web Serial on the Mac, no install. Output buttons, FAKE slider, live tiles, 2-minute chart with compressor / valve bands, console, save log. Claude cannot reach the USB port itself, so this is how the owner drives the bench.
- 0.5.1 (23.11): AUTO settle reads the slope by least squares over the last 1 s and needs 2 checks in a row (every 0.25 s) below 0.005 bar/s; min 1 s, max 6 s as before. The old two-point slope over 0.25 s let sensor noise end the pause early: in a simulated 0.1 bar / 1 s relax with 2-4 mbar noise it stopped with 8-13 mbar still settling; the new one stops with ~1.5-2 mbar, about 1.5 s later. Check settle_s in the log on the bench.
- 23.11: the DinMeter LiPo (3.7 V 250 mAh) stays out, BATTERY SOCKET empty: AUX1 off must switch everything off, and a LiPo under the windscreen / on the A-pillar sees 60-80 C in summer. Hours are saved at the end of each run.

## 2026-11-23 Code review, firmware 0.5.2
- Full review of 0.5.1 (two reviewers, every finding checked against the code, desk test extended with 12 regression checks that fail the build script). All fixed in 0.5.2; normal desk runs give the same result as 0.5.1.
- ERR OVER after our pumping is read on the static measurement, not on the live line right after a stop (it still carries the ~0.4 bar flow offset): targets 2.7-3.0 always ended in a false ERR OVER.
- New limit OFFSET_MAX 0.6 bar on the AUTO flow offset, raw line backstop 3.0 + 0.6 + 0.1 bar. Desk test with c x4: 3.16 bar uncapped, 3.13 with 1.0, 2.71 with 0.6 (target 2.5). Too low a cap only stops early (top-up, bias learns it). Check STOP offset= in the car log; raise if it sits at 0.60.
- New limit CAL_FIT_MAX 0.1 bar: a gauge point farther from the fitted line fails the calibration (a mis-dialled 3 bar as 2 was saved with a = 0.70).
- Hold 2 s during a run now stops it (the LONG was ignored and the run went on). Medium press stops calibration pumping and switches IO TEST off.
- Calibration pumping counts as busy for PUMP / VALVE CHECK (PUMP CHECK stopped it as "no signal, pressure rising"), gets the battery guard and the ENGINE CONFIRM press like LEARN INFLATE.
- Pump: valve(false) always drives K4 LOW (VALVE off with the valve open left K4 latched); run start ends an IO TEST / USB pulse; a valve pulse is not cut above 3.05 bar; LOW_V switches a K1 pulse off; open wire caught on raw 0 V as well (calB could hide it).
- Run trace: ERR LOW VOLTAGE read past the end of the error name table (one table now, errName). Trace 24 kB (~8 min) instead of 8 kB (~165 s).
- PUMP CHECK "above 5 bar for 3 s" fires after 3 s, not ~21 s. VALVE CHECK one alarm per episode (it repeated every ~26 s).
- Settings from NVS are range-checked on load (NaN calA disabled every pressure check). CUSTOM clamped to 0.5 bar when VALVE is switched on.
- Wi-Fi: watchdog fed during upload and log download (a 1.3 MB upload blocks loop far longer than 5 s), aborted upload reset, handlers registered once, ADC2 not read and USB output commands refused while Wi-Fi is on. Real OTA rollback: a Wi-Fi image is marked valid after 30 s of normal running, a crash or hang before that boots the old one.
- 0.5.3 (23.11), owner: the offset cap is a setting, computed automatically. Menu OFFSET MAX: AUTO (default) = 1.5 x learned offset + 0.1 bar within 0.3-1.5, 0.6 until learned; or a fixed 0.30-1.50 bar. The learned offset is measured at every stop (line at stop minus the static after it), not derived from c, so a wrong c can not raise the cap. Desk test: c x4 at target 2.5 ends at 2.68 bar (cap 0.56); cap 0.30 under the real offset still ends DONE at 2.38 with one more start. Log: offcap in BOOT and STOP, OFFSET_MAX on change.

## 2026-11-24 Android app over Bluetooth (planned, after the 0.5.3 bench test)
- Owner: an Android APK (Kotlin, installed as a file, no Play Store) that shows the same screens as the DinMeter. Owner phone: Android 14 (API 34); minSdk 31, permissions BLUETOOTH_SCAN (neverForLocation) and BLUETOOTH_CONNECT, no location permission. BLE only (ESP32-S3 has no classic Bluetooth), NimBLE in the firmware.
- Variant B, owner: the DinMeter sends the screen id and its values, the phone draws the same layout itself. A pixel mirror was rejected: ~65 kB per 240x135 frame, 1-2 frames/s over BLE.
- One shared screen, owner: the UI state lives only in the DinMeter. The phone sends the same inputs as the encoder (left, right, short, medium, long press) into the same handler, so scrolling on the phone scrolls the DinMeter and back; the last input wins. Menus, confirmations and all protections stay in the firmware, nothing is duplicated in the app. A small BT mark on the idle screen when a phone is connected.
- Link lost during a run, owner: the DinMeter finishes the run on its own with all its protections; any button on the phone stops a run, as on the device.
- Menu BLUETOOTH: BT ON/OFF (OFF by default until the bench shows BLE does not disturb the G13 sensor on ADC2), PAIR (the DinMeter shows a 6-digit PIN for 60 s, typed on the phone), FORGET ALL, status PAIRED n / CONNECTED. Up to 3 phones; an unpaired phone may only watch, its inputs are ignored.
- 0.5.4 (24.11): G13 and G15 are read through ESP-IDF adc_oneshot on ADC2 with an error code (adc2.h). analogReadMilliVolts() returned 0 on a driver error, and ADC2 is shared with the radio: one failed sample in 8 at 2.50 bar read 2.19, so the pump would over-inflate. Failed samples are dropped; fewer than 6 of 8 confirmed for 0.5 s is ERR SENSOR; AUX1 with no confirmed reading for 1 s counts as "no module". Failed samples per run go to END (adc_fail) and the last field of `io`: the bench check for Wi-Fi now and BLE later. Found by the Fable review, item 1 of 10.
- 0.6.0 (24.11): the rest of the Fable review, all 9 items. (2) TOPUP stops on the estimate like MAIN (after 1.5 s), and a run that ends outside DONE_TOL is OFF TARGET with low beeps instead of DONE; with the valve an inflate overshoot is vented back. Desk: 1 wheel on the line with 4 learned went 1.0 -> 1.85 bar DONE on a 1.2 target, now 1.22 DONE with the valve, 1.35 OFF TARGET without. (3) VALVE CHECK, PUMP CHECK and the battery guard moved to guards.h, replayed in the desk test. (4) one input queue for the knob and the phone (input::send / take), UiSnapshot in ui_state.h filled once per pass (USB `ui`, `io`; the BLE notify will send it), non-blocking sounds (sound.h). The draw functions still read the globals: they run on the main loop, the BLE task only reads the snapshot and writes the queue. (5) CALIBRATE and UPDATE stop the pump first; USB outputs blocked during calibration. (6) errors announce on any screen and bring MAIN up (not in CAL / OTA). (7) reset reason in BOOT, BROWNOUT_RESET event. (8) sensor / AUX1 filters on measured time (tau 90 / 390 ms), loop_max_ms in END. (9) AUX1 TRIM menu (NVS vtrim 0.85-1.15) and 0.2 V hysteresis on the engine threshold. (10) MAIN / TOPUP stop by 2.98 bar at the latest. Desk test: 26 checks, all pass.
- 0.6.1 (24.11): HIGHWAY follows the TYRE menu: 255/75R17 2.5 bar (door placard 37 psi), 285/70R17 2.3 bar (owners of C-load 285/70 on JL / JK run 30-35 psi on the road; chalk test for the exact value). Switching TYRE while HIGHWAY is selected moves the target. Other presets unchanged.
- 0.6.2 (24.11), stage A bench on the real DinMeter (bench/logs/bench_20261124.txt, table at the end of bench_test.md). (1) AUTO settle: with a perfectly steady line (`fake`) and in DEMO every pause after the compressor or the valve ran to the 6.0 s limit. The loop pass on the hardware is 46-48 ms, so the slope samples come every ~140 ms, and the "window is full" test (newest minus oldest sample >= 850 ms) did not hold on two checks in a row. Now the window is full when its oldest sample is >= 750 ms old. SETTLE_SLOPE and the other limits are unchanged. Bench: `fake` 6.0 -> 1.3 s, DEMO 6.0 / 6.0 / 6.0 -> 4.0 / 4.0 / 4.2 s (the DEMO line really settles that long), run 46.6 -> 40.7 s. Desk check 27: a steady line settles within 2 s at any loop pass from 5 to 70 ms (was 6.05 s). (2) Owner, sounds, replaces "three, not seven" for input: a turn ticks, a press clicks, a hold is a lower tone, opening the menu is a rising three-note call; while a run pumps a fast high rattle (2800 Hz every 150 ms), while it vents a slow low knock (1000 Hz every 700 ms); the first version with the same pace and 2100 / 1500 Hz could not be told apart by ear. Input and working sounds never cut a result or error sound. Speaker volume 255. (3) Owner: the menu goes round (CALIBRATE <-> EXIT). (4) Owner: the status line (DONE ...) keeps 6 px free at each side, else the small font. (5) Owner: the bottom hint was too small: one line, bold 9 pt, capitals, the main action first (PRESS: START  HOLD: MENU), trailing groups dropped when they do not fit; only the long PUMP CHECK advice keeps the wrapped small font.
- Bench notes, not changed: with USB plugged in and no program reading the port a loop pass takes up to 2 s (loop_max_ms=2043), with the port read 85-310 ms; `io` / `ui` keep the last error code after the error screen is dismissed (state 0, err 8); END after a manual stop reports the last static p, not the line.
- 0.6.2, later the same day, owner: (6) CUSTOM starts from an empty line: CONNECT SYSTEM blocks only the fixed presets, a sensor fault still blocks every start. The open-wire check stays: compressor on for 3 s and the line still under 0.1 bar is ERR SENSOR, so a CUSTOM start with nothing connected ends there. Whether a really flat tyre lifts the line above 0.1 bar within 3 s must be checked with the real sensor (stage F); DEAD_AFTER_MS / DEAD_BAR are not changed without that log. (7) Portrait (135 px wide): the status line did not fit even in the small font (the owner's "DONE does not fit" was portrait). DONE drops the run time there (it is in the top row); a line still too wide is split in two small lines and takes the row of the starts / vents line. Not yet confirmed by eye on the device.
- 0.7.0 (24.11), owner: Bluetooth now, firmware side first (ble.h, NimBLE-Arduino 2.x). Service 7a1f0001-5c0e-4b6a-9d2f-57a1e5a1c0de. STATE 7a1f0002 (read + notify, open, so an unpaired phone can watch): 36 bytes little endian: proto 1, screen, menuPos, preset, state, err, armStage, flags (k1, valve, noAir, inBand, offTarget, fake, demo), then int16 bar, est, target, static in mbar, aux1 in 0.01 V, uint32 runMs, phaseMs, seq, adcFails; sent on a change at most every 200 ms, else once a second. INPUT 7a1f0003 (write, only over an authenticated encrypted link): 1 byte, 1 left, 2 right, 3 press, 4 medium press, 5 hold, into the same queue as the knob (input::Src::PHONE). Pairing by passkey, the DinMeter is display-only: menu BLUETOOTH > PAIR A PHONE shows a random 6-digit PIN for 60 s; outside that window the passkey is random and never shown, so nothing new can bond. 3 bonds at most (NimBLE default), FORGET ALL with two presses. BT ON is saved (NVS bt), off by default. Wi-Fi UPDATE switches BLE off for its session and back on after it. Blue BT mark top left on the main screen while a phone is connected. Log: BT, BT_PAIR, BT_PAIRED, BT_DENIED, BT_CONNECT, BT_DISCONNECT, BT_FORGET; `status` has a BT line. Flash 45.7 % (was 39.7 %).
- 0.7.0 bench: BT on and advertising, a 36 s run: adc_fail 0, `io` 0. Not checked yet: a real connection, pairing and phone inputs (macOS refuses Bluetooth to the tool that ran the bench; bench/ble_check.py is the check to run from Terminal or to repeat with nRF Connect on the phone), ADC2 fails with a phone connected. STATE carries the UiSnapshot only: menus, editors, calibration and LEARN screens need more fields before the phone can draw them (next step, with the Android app).
- 0.7.0, owner: the boot splash title is squeezed sideways in portrait (VOLKOV touched both edges). Open, owner: the menu is too long to turn through, group it into submenus (to be designed).
- 0.7.0 bench, BLE link checked from the Mac (bench/ble_check.py through bench/BleCheck.app, bench/logs/ble_check_20261124.txt): found by service UUID and by name, STATE read 36 bytes and decoded right, ~3.5 notifies a second (the sensor noise of 1 mbar counts as a change), INPUT refused without pairing (Insufficient Encryption), macOS asked for the PIN shown by PAIR A PHONE, then BT_PAIRED bonds=1 auth=107 (encrypted, authenticated, bonded, 16-byte key), a new link wrote inputs without a PIN, `status` phone inputs 3, adc_fail 0 with the link up. Open: the first two pairing attempts ended with BT_PAIRED bonds=0 and a disconnect in the same moment, and no bond was kept; the third, after a reflash and reboot, kept it. Not explained yet (the check script left the link early in the first one, not in the second); repeat with the Android phone, BT switched on from the menu without a reboot. The log now has the disconnect reason and the security state for that. macOS note: Terminal and Homebrew Python have no NSBluetoothAlwaysUsageDescription, a script using Bluetooth is killed (TCC); the wrapper app carries the key.
- 0.7.1 (24.11), phone screen, owner: "the same screens on the phone". Instead of a screen id plus values (the planned variant B, it would need a second layout of every screen in the app), the firmware records what it draws: dlist.h, a display list per push() (text with its measured width and font height, filled / outlined / rounded boxes, circles, direction arrows, the preset icon box), only while a phone is connected. New characteristic SCREEN 7a1f0004 (notify, open): the frame in chunks [frame id, index, count] sized to the smallest MTU, on a change at most every 150 ms, else every 2 s, at once on a new connection. The phone scales it and fits each text into the measured box, so every screen (menus, editors, calibration, LEARN, errors, PIN) reaches the phone without a second layout and never shows anything the DinMeter does not. Not pixels: 0.2-0.6 kB a frame.
- 0.7.1, owner: with no pressure (CONNECT SYSTEM) the preset icon, the target, the name and CLEAN FILTERS keep their colours, only the reading (rule and CONNECT SYSTEM) is grey. The working sound quickens towards the target like a parking sensor: compressor 300 -> 70 ms between ticks, valve 1000 -> 250 ms, by the share of the way from the start pressure to the target.
- Android app 0.1.0 (android/, APK android/bin/WranglerAir.apk, Kotlin, no AndroidX, minSdk 31, target 34; built on the Mac with JDK 17, Gradle 8.11.1, AGP 8.7.3, SDK platform 34 from Homebrew android-commandlinetools, the owner accepted the SDK licences). One screen: status line, the DinMeter screen from SCREEN, buttons < PRESS > (PRESS: tap press, 0.5-2 s medium, 2 s hold), swipe across the screen turns the knob. The first INPUT write is refused until bonded, the app then starts the bond and Android asks for the PIN shown by PAIR A PHONE. Bench 24.11 on the owner's Galaxy Z Fold7 (Android 17): installed over adb, found, screen mirrored (main screen, menu, BT menu, PIN screen), paired with the PIN, the phone moved the menu cursor, left the menu with a hold and turned the presets; the blue BT mark showed on the DinMeter. Bug found and fixed on the bench: the app dropped the link in onPause, so the system PIN dialog broke the pairing and the GATT queue stuck after the return; the link now lives until the app is closed.
- Open: the DinMeter stops advertising while one phone is connected, so a second phone or the Mac can not connect at the same time (a run is never affected). Owner, next: the phone graphics (the real preset icons, a bigger screen with landscape, the 7-segment digits, a round knob).
- 0.7.2 (24.11), owner: the menu in groups, names that explain themselves, hold leaves the menu from any level. Top: TYRE, SETUP > (CALIBRATE GAUGE, LEARN TEST, UNITS, SCREEN, DEMO MODE), SERVICE > (SENSOR LIVE, OUTPUT TEST, COMPRESSOR HOURS, FORGET LEARNING, VERSION + VALUES), CONNECT > (BLUETOOTH, WIFI UPDATE + LOG, WIFI PASSWORD), SAFETY > (VALVE FITTED, STUCK VALVE ALARM, STUCK PUMP ALARM, READ AUX1 VOLTS, ASK IF ENGINE OFF, HANG RESTART, AUX1 VOLT TRIM), PUMP TUNING > (FLOW OFFSET, OFFSET LIMIT, SETTLE TIME), EXIT. In a group the last row is < BACK; every level goes round. A row too wide for the font drops to the regular, then the 16 px font (portrait). Labels only: NVS keys and log names unchanged. Owner: no pin names on screens (G13, K1, K4): the sensor screen is PRESSURE SENSOR (pressure, sensor output volts, before calibration, AUX1 power), OUTPUT TEST shows COMPRESSOR / DEFLATE VALVE, AUX1 TRIM says MATCH THE MULTIMETER.
- 0.7.2, phone: STATE bytes 34-35 carry the run's start pressure (progress ring). The preset icon goes to the phone as its own vector strokes (dlist.h icAdd: lines, triangles, circles, rings, boxes, the SUV with its position, scale and angle), once per connection and icon, keyed by a 16-bit hash in the frame's ICON item; the app has the same SUV mask (generated from suv_bitmap.h). Blobs go out a few chunks per loop pass and a chunk the stack can not take is retried, so a 3 kB icon is not lost (the first version sent it in one burst and lost it, then looped on it). INPUT 6 = the phone back key (one level up in a menu group, else the screen's own way back, nothing on the main screen), INPUT 9 = send the icon again.
- Android app 0.2.0, owner: "Apple style". The DinMeter main screen (idle, run, result, error) is drawn natively: the preset scene from the DinMeter's strokes, big and smooth (the SUV mask upscaled 8x and its edge sharpened), the name, the target in big thin digits, the live line with what a start would do, a pill for armed / result; a progress ring with the live value, phase and time while running; a red card with the error in words and the line pressure. Every other DinMeter screen (menus, editors, calibration, LEARN, PIN) stays a mirror of the device, in a rounded card. The knob is a round control: drag the ring (one step per 18 degrees, a haptic tick), the centre is the button (tap press, 0.5-2 s medium, 2 s hold with a filling ring), its label follows the state (START, STOP, OK, SELECT, MENU). The phone back key goes one level up on the DinMeter, on the main screen it sends the app to the background and keeps the link. Landscape: the knob on the right. The link lives across rotations.
- Bench 24.11: phone adb moved to Wi-Fi (the DinMeter took the USB cable back). Not yet seen on the device: the run ring, the result and error cards, landscape, the iOS-style list for menus (next).
- 0.7.3 (24.11), owner: the presets go round on the knob and the phone (HIGHWAY <-> CUSTOM), like the menu. The menu level goes to the phone whole as an 'M' blob on SCREEN (group, cursor, title, rows with kind, label, value), only when it changes; menuRow() in ui_screens.h builds a row once for the DinMeter and the phone.
- Android app 0.3.0: the menu as an iOS settings list (large title, rows in a rounded card, switches, values in grey, chevrons into groups, "< Menu" and "Done" in the nav bar). A tap moves the DinMeter cursor there with knob steps the short way round, then presses; the DinMeter cursor row is highlighted, so the knob and the list agree.
- Android app 0.4.0-0.5.0, owner: "much better preset pictures, Jeep-style fonts, make it beautiful; animated, the Jeep stands and the ground runs under it, pitching over the relief; RECOVERY spins its wheels and throws sand". The phone draws its own scenes (SceneArt.kt) for the eight presets on the same subjects as the DinMeter icons: dusk highway with a city and lane dashes, overcast broken asphalt with bumps, gravel road with pines and dust, forest trail, alpine boulders the Jeep crawls over, desert dunes, stuck in sand with recovery boards, a studio with a gauge. Layers scroll at different speeds (far slow), haze between them, soft drifting clouds, stars, a pulsing sun, headlights and tail lights at dusk. The Jeep is the DinMeter's mask traced into smooth contours (ui/suv_vector.py -> JeepShape.kt), lit from above and tinted per scene, with a contact shadow; it stands on the ground under both wheels, so it pitches and bounces, and its wheels turn at the ground speed. The name, the target and the line under it are in heavy condensed capitals (Roboto Condensed bold, the nearest to the Jeep lettering on the phone without a downloaded font). 25 frames a second while the main screen is shown.
- Not yet seen on the device: the animated scenes and the iOS menu list (the phone was locked).
- 0.7.3, owner: BT ON by default (bench: no ADC2 fails with the phone connected). The phone Jeep is now traced from the owner's full 512 px reference (ui/screens/suv_mask.png: spare wheel, door lines, the dark gap between wheels and arches), the 128 px firmware copy lost those; ui/suv_vector.py reads the PNG and measures the wheels. The tyres sit inside the mask wheels (0.97), with tread, a five-spoke rim and an opaque body (the first build drew the body with the shadow's 33 % alpha).
- 0.7.4 (24.11): STATE grows to 40 bytes: 36-37 the CUSTOM value being set (mbar), 38 its step (0 value, 1 wheels), 39 the wheels, so the phone draws the CUSTOM editor natively (owner: "it must look like the main screen").
- App, owner and an advisor review (a second model looking at the phone screenshots): the Jeep is the owner's own car from his photo (Sting Gray JL Rubicon, body-colour hardtop, tinted glass, black flare shelves round generous arch gaps, dark wheel wells, rock rails, slim steel bumper, lamps, handles, hinges, mirror, spare tyre on the tailgate, a small red RUBICON on the hood side), 33 in tyres scaled from the JL length, lumpy mud-terrain tread, black wheels with five machined spokes, the wheel spin capped at 7 rad/s so 25 fps never strobes. Larger in the card (0.6 of the width). SAND has saguaros. Main screen: page dots for the eight presets (swipe the picture to change), the link capsule in the card, white heavy numbers, NO PRESSURE instead of CONNECT THE SYSTEM. The knob, owner: military style (olive panel, screws, steel diamond knurl, a pointer fin, engraved preset codes, START / MENU), the pointer settles on the preset.
- App, the Jeep redrawn from the owner's reference photos (24.11, owner: "it gets worse and worse", "look at the photos and redraw the car everywhere"). The earlier versions were drawn from a traced mask and from verbal descriptions and read as a generic SUV. Now ui/jl_blueprint.py holds the car as an ordered list of layers in photo coordinates (body from the photo taken square to the side, details and colour from the grey Rubicon and the owner's own car: Sting Gray, body-colour hardtop, black rubber window frames, tinted glass, rear-door glass divider, door seams round the rear arch, hinges on the B and A pillars, handles, mirror, cowl, antenna, hood joint and latch, flat-topped flare bands round dark wheel wells, fender vent, amber marker, rock rail, steel bumpers with a red tow hook, tail lamp, high-mount stop lamp, spare on the tailgate), lowered 16 photo px because the photo car is lifted, with 33 in tyres to scale. It writes JeepShape.kt (the layers) and an SVG preview of the same layers, so the picture is checked on the Mac before it goes to the phone; SceneArt draws the layers as they are, then RUBICON and Jeep as text, then the turning wheels (Rubicon wheel: black, five machined spokes that split, a polished lip; mud-terrain lugs). Used by every scene, the run and error cards and the CUSTOM editor. Contact sheet: docs/reference/app_scenes_20261124.png.
- App 0.6.0, one style on every screen (owner: "the error screen had the old graphics and fonts, check every sub-screen"; advisor round 2). Idle, run, error and the CUSTOM editor share the scene card, the heavy condensed caps, one number size on one baseline; run shows EST over BAR while pumping and a thin progress capsule with a target tick, error a light red wash, the title on the name line and one line of explanation. The menu list is in the same type in caps with amber as the only accent (no blue). Mirrored service screens sit in the same card, in caps, the device's cyan / lime / orange mapped to white and amber. The knob: pointer white idle, amber armed or running, red on an error; the preset codes are engraved and dim off the main screen; its label is what a press does now, taken from the DinMeter's own hint on service screens (PRESS: BACK -> BACK); idle always says START with HOLD: MENU under it. Sheet: docs/reference/app_screens_20261124.png.
- 0.7.5 (24.11), owner: a start pressed while CONNECT SYSTEM is shown (or with nothing to do) answers with two short low beeps (sound::refuse) instead of the single high one, so it is clear the run did not start. App: the front wheel sits under the middle of its flare as on a stock Rubicon (it was traced from a lifted car, 28 photo px forward); the wheel is the owner's: black, five wide spokes each a machined frame round a black pocket, a polished ring in a black lip, five lug nuts.
- 0.7.6 (24.11), owner: the DinMeter's sounds are repeated on the phone. sound.h mark() gives every sound an id (1 tick, 2 click, 3 hold, 4 menu, 5 beep, 6 done, 7 two beeps, 8 off target, 9 error, 10 fast error series, 11 refused, 12 compressor tick, 13 valve knock, 14 three beeps); STATE is 42 bytes, 40 = a counter, 41 = the id, sent at once when a sound starts. The app (Sounds.kt) synthesises the same tones and plays them on the media stream.
- App, owner's choice from the open list: while a run pumps or vents the Jeep stands (the world eases to a stop in 0.6 s, the amber marker blinks at 1 Hz, an arc round each tyre fills with the progress); the knob ring has straight knurling (90 ridges) instead of the cross-hatch, a longer pointer fin with a shadow, a larger panel.
- 0.7.7 (24.11), automated bench pass over USB (bench/bench_auto.py, owner: "do it automatically over the M5 cable"): new USB command `dl` switches the display list on without a phone (dl::force) and prints every text with its measured box; the script walks 94 screens in both orientations and flags text off the screen or overlapping, then runs DEMO LEARN INFLATE / DEFLATE and CALIBRATE with `fake` as the gauge. Results, bench/logs/bench_auto_20261124.txt: LEARN INFLATE ok (rate 0.0702 -> 0.0662, offset 0.357 -> 0.351, c 6.62), CALIBRATE four points, CAL_DONE a 1.0000 b 0.000 fit_err 0.000, FORGET LEARNING after. LEARN DEFLATE did not run: the script's extra press stopped it at 0.8 s (END STOPPED), not a firmware fault; to repeat. 26 layout issues, fixed here: portrait menu rows wider than 135 px even in the 16 px font (SAFETY: STUCK VALVE ALARM, ASK IF ENGINE OFF ...) now take two lines; LEARN TEST and OUTPUT TEST rows pick the font that fits (portrait OUTPUT TEST says VALVE); BLUETOOTH paired / connected counts moved to a small right-aligned note; VERSION + VALUES had eight 18 px lines on 135 px, now five lines in the 16 px font; armed in portrait: NO VOLTAGE was painted over INFLATE, now it takes its place, and PRESS AGAIN: CONFIRM (145 px) became PRESS: CONFIRM there. Not yet re-run after the fixes.
- 0.7.7, owner on the phone: "I cannot leave FILTERS CLEANED". The phone back key is a hold on service screens, and on COMPRESSOR HOURS a hold opens FILTERS CLEANED? and there resets the service counter, so back looped between them (and reset the counter: since filter service went to 0.00 h on the bench). BACK is now a press on both HOURS screens.
- App 0.7.0, owner: "go through the menu and align the fonts of every sub-item". Service screens are no longer a scaled picture of the 240 x 135 display with its five fonts: ScreenView reads the display list as content. A screen with a selection bar becomes a list like the menu (same card, rows, switches, amber cursor, a tap moves there and presses); any other is a sheet: the menu's large title, the lines in three fixed sizes (value 56, text 19, note 15 dp) with fixed gaps, centred in the card, the DinMeter hint at the bottom, a < BACK button. WIFI PASSWORD shows fixed character cells with the cursor. Anything with graphics it does not know (calibration bars, PIN) stays the scaled mirror. The knob's second line now says what a hold does on that screen (HOLD: EXIT in the menu, HOLD 2 S: RESET SERVICE ...), it said HOLD: MENU everywhere. Seen on the device: COMPRESSOR HOURS / FILTERS CLEANED. Not yet walked through every sub-screen.
- 25.11, automated bench pass repeated on 0.7.7: 94 screens, 0 layout issues; DEMO LEARN INFLATE and DEFLATE ok (the script now presses only until the test runs), CALIBRATE ok. Wi-Fi update U12 done from the Mac in one script (bench/bench_ota.py: join the AP, page, log, upload, reboot, back home): 7.4 s upload, boot counter +1, BLE back by itself. Left from stage A: the PSU on VIN2 (needs the wiring).
- App 0.8.0 (android/design/fold/TASK.md from another session; two columns also at 600 dp and wider), owner and a second model on the unfolded Fold (750 x 830 dp, nearly square, counted as portrait): the picture was stacked over the knob, a long low card cut the Jeep's roof, the number was 190 dp. Now side by side unless the screen is clearly tall (height < 1.3 x width), the Jeep's size is bounded by the card height (a 0.62 frame centred in a wider card), the big number is at most 100 dp, a tall column centres the card and the text as one block, the background glow shows only for a state and fades before the column's sides. The knob's hold line defaults to HOLD: BACK where the narrow DinMeter dropped that group from its hint. Seen on the device: unfolded (main, menus, OUTPUT TEST, BLUETOOTH, WIFI PASSWORD) and the cover screen in portrait.
- 0.8.0 (25.11, docs/tasks/preset_pressures.md), owner: the preset pressures are set from the DinMeter menu, not in the firmware. config.h PRESETS and HIGHWAY_BY_TYRE stay as the factory values. Settings.ptab[tyre][preset] holds the values in use for every tyre size of TYRES (the pressure depends on the tyre), NVS "pt0" / "pt1" as raw float rows; a missing row or one of another length stays factory, each value is checked like "custom" (NaN / inf: factory, else clamped to TARGET_MIN..TARGET_MAX). CUSTOM stays the one value "custom" for both sizes: the PRESETS row and the CUSTOM editor on the main screen write the same value. A tyre change now moves the target of any preset (was HIGHWAY only).
- Menu: PRESETS is a group on the top level right under TYRE (top: TYRE, PRESETS, SETUP, SERVICE, CONNECT, SAFETY, PUMP TUNING, EXIT); its title names the tyre size; rows are the eight presets with their value in the units shown (bar or psi), then RESET ALL (two presses within 3 s: both sizes and CUSTOM back to the factory values), then BACK. A row opens the editor (screen PRESET_EDIT, id 16): turn 0.1 bar (1 psi in psi mode), press saves, a 1 s press (medium) puts the factory value in (DEFAULT, saved by the next press), hold leaves without saving. A save of the active preset moves the target at once. Refused while a run, a pulse or a calibration is on (the menu can not be opened then anyway; Settings.setPresetBar / resetPresets take the busy flag, so the rule is tested). BACK and the phone back key land on the group's own top row (topPos), the old "1 + group" assumed groups start at row 1.
- Log: PRESET_SET name, tyre, bar old>new, target; PRESETS_RESET with the table; BOOT carries p_highway .. p_custom of the size in use. USB command `presets` prints both tables.
- BLE STATE grows to 58 bytes: 42-57 the eight preset pressures of the size in use (mbar), flags bit 7 = psi. App 0.9.0: the big idle number comes from that table, every number and unit follows the DinMeter's units (bar / psi); the PRESETS group shows in the iOS menu list with the values, the editor as a sheet. The knob is unchanged.
- Bench scripts follow the new top level (bench/bench_auto.py checks the PRESETS group and two editors; bench/bench_ota.py goes 4 rows down to CONNECT).
- 0.8.0 bench (25.11, USB): `presets` and BOOT show both tables; menu PRESETS lists the values of the size in use with the size in the title; ROUGH ROAD 1.8 -> 2.0 saved (PRESET_SET), ROCK (active) 1.0 -> 1.1 moved the target at once, CUSTOM DEFAULT by the 1 s press (new USB command `mid`), RESET ALL needed the second press and put the factory values back (PRESETS_RESET), BACK landed on the PRESETS row, TYRE switched both ways, psi mode lists 36 / 26 / 22 psi and the editor steps 1 psi, hold leaves without saving. Left at the owner's values (CUSTOM 3.0, bar). Not done: the layout pass with the PRESETS screens (stopped by the owner mid-way, no summary), the phone screenshots of PRESETS for docs/tasks/ (the phone was in use) and the app 0.9.0 check on the phone (installed, not looked at).

## 2026-12-04 Bench: Unit 2Relay and the 0-25 V module on a lab supply; 0.8.1 ENGINE ON 13.0 V
- Bench, through the phone app (DinMeter on a lab supply, no USB): OUTPUT TEST COMPRESSOR and DEFLATE VALVE each ON with the 30 s count, then off; with USB the same day `pulse k1` / `pulse valve` logged OUTPUT_TEST fault=0. Relay clicks confirmed by the owner on 05.12 (see below). Valve relay on: AUX1 12.3 -> 12.2 V.
- Module 0-25 V against the lab supply (supply -> DinMeter): 12.4 -> 12.3, 12.7 -> 12.6, 13.2 -> 13.0 OFF, 13.3 -> 13.1 ON, 13.1-13.2 (supply wandering) -> 12.9 OFF, 13.5 -> 13.4 ON. The module reads 0.1 V low at 12.4-12.7 and 0.2-0.3 V low near the threshold, so by the supply ENGINE ON came at 13.3 V and OFF already at 13.1-13.2 V.
- 0.8.1, owner: ENGINE_ON_V 13.2 -> 13.0 V, ENGINE_HYST stays 0.2 (off below 12.8). With this module that is about 13.2 V on, 13.0 V off by a multimeter. Running engine 13.8-14.4 V is still clearly ON; risk: right after the engine stops, a surface-charged battery (up to ~13.0 V) can still count as ON for a few minutes, so the engine question is skipped then. The battery guard (11.5 V for 2 s) is unchanged. AUX1 TRIM not set: to be matched in the car against a multimeter.
- Desk test 25 now uses ENGINE_ON_V (on +0.2, stays on -0.1, off -0.3, stays off -0.1). All regressions ok. Not flashed yet (DinMeter not on USB).
- 0.8.2 (04.12), owner: "a menu item to set the voltage". SAFETY > ENGINE ON VOLTS (after ASK IF ENGINE OFF): 12.6-14.0 V in 0.1 V steps, default 13.0 (ENGINE_ON_V is now only the default), 1 s press = default, press saves (NVS "engv", log ENGINE_V on old>new, aux1), hold leaves. Off again below the setting - 0.2 V (ENGINE_HYST unchanged). The editor shows the setting, OFF BELOW, and the AUX1 volts now. Takes effect at once (a lower value under the present volts is ON at once). USB `status` prints "on >= x V". NVS garbage or out of range gives 13.0. Desk check 33 (the Preferences stub keeps floats only for that check). bench/bench_auto.py: SAFETY has 8 rows. Not flashed, not seen on the device or the phone yet.

## 2026-12-05 Bench: relay clicks confirmed
- Phone app OUTPUT TEST, DinMeter on the lab supply (still 0.8.0). At 8.9 V on AUX1 the compressor relay clicked unevenly: LOW VOLTAGE (below LOW_V 11.5 V for 2 s with K1 on) switched K1 off between taps. The valve has no such guard and clicked evenly. The guard did its job; LOW_V unchanged.
- Supply 12.4 V (module 12.2 V): COMPRESSOR 3 x on/off at ~2.5 s, DEFLATE VALVE 3 x; the owner confirms both relays click evenly.
- App, checked in ScreenView.tap(): not a bug. A tap on a row moves the DinMeter cursor there and sends PRESS, so in OUTPUT TEST the row tap itself switches the output on; the knob tap after it switched it off. The "first tap does nothing" on 05.12 was my misreading.
- 0.8.2 flashed over Wi-Fi from the phone (phone on USB to the Mac): menu CONNECT > WIFI UPDATE + LOG, phone joined WranglerAir with `cmd wifi connect-network`, `curl -F fw=@wrangler_air.bin http://192.168.4.1/update` from the phone, 1.58 MB in 12 s, "OK, rebooting"; WranglerAir then forgotten, phone back on home Wi-Fi. VERSION shows 0.8.2, tyre and learned values kept, app reconnected by itself.
- SAFETY > ENGINE ON VOLTS shows 13.0 V; the editor opens (OFF BELOW 12.8 V, AUX1 NOW), a swipe on the phone card turns it 13.0 -> 13.2 (OFF BELOW 13.0), back without saving keeps 13.0. A drag on the knob ring injected by adb did not turn it; to check by finger.
- Threshold on the lab supply (supply -> AUX1, engine): 12.1 -> 12.0 OFF, 12.5 -> 12.3 OFF, 12.9 -> 12.6 OFF, 13.3 -> 13.1 ON, 12.4 -> 12.1 OFF. The module reads 0.1-0.3 V low. Not checked: staying ON at AUX1 12.8-12.9 (hysteresis); the owner stopped the bench there.

## 2026-12-16 ARB plug X1: only PUR is needed, valve ground on BLK, manifold from BR Motors
- Owner, from the IJKP-24 instructions (step 3-A): with a Jeep AUX switch only the Purple wire of the ARB harness is connected. Step 3-D uses the black wire only as the negative of a third-party switch controller.
- The compressor-side plug X1 has three wires: PUR, RED, BLK (owner's photo). The pigtail of loom 180415 carries PUR + BLK, the third cavity is blank.
- BLK of X1 is a ground coming out of the compressor (the coil minus runs in the thin BLK of supply loom 180414 to the fender stud). Source: owners' reports (one quotes ARB by phone: the black wire is not needed), not the ARB guide. Decision: the deflate valve ground goes to this BLK instead of its own wire to a stud at the manifold.
- RED of X1 is tied to the motors' +12 V behind the 40 A fuses (one owner's measurement, not in the ARB guide). Not used, cavity stays plugged. Rejected: feeding the DinMeter box from it (always live, drains the battery, no master switch).
- Before wiring, with the supply loom connected: BLK X1 to battery minus about 0 ohm, RED to BLK about 12.6 V; without it PUR to BLK 40-45 ohm. If BLK does not read ground, it goes to a stud as before and the valve keeps its own ground.
- Drawing: hardware/electrical/arb_stock_wiring.png. Not updated yet: power_schematic / connectors_pinout still show the valve ground on a stud at the manifold; to change after the measurement.
- Air side: ARB 171503 bought from BR Motors (CH, order 183, CHF 93.87) after the Quadratec drop-ship item (order QSP500330, 16104-9006) gave no tracking for a week; cancellation requested by email and chat, vendor answer within 1-4 business days, refund to PayPal. Port use unchanged: 1/4 NPT in from the braided hose, 1/4 NPT out to the IJKP tee and the 3/8" OD tubing, 2 x 1/8 BSPP for the sensor and the 1/8 x 3/8 nipple with the valve. IJKP-24 tubing is 3/8" OD (IJKP-34 conversion kit lists "Pipe Thread to 3/8 Tube" fittings for it).
- PTFE tape: on both JIC4 nipples' NPT ends, the tee into the manifold, the valve on the nipple; none on the JIC flare nuts, the bonded-washer joints or the push-in tubes.

## 2026-12-18 Built on M5 modules, relay board -A2 shelved

Owner's decision, already assembled: the box runs on the stock M5 modules (Unit 2Relay -K1 and the 0-25 V module -A3), not on the relay board -A2.
- As-built schematic: `hardware/electrical/power_schematic_m5_modules.png`, generator `power_svg_m5_modules.py` (schematic C rev 03.12.2026 restored from commit eddf7c7, rev 18.12.2026).
- Only change against rev 03.12: valve -Y1 ground goes to the BLK wire of the ARB plug X1 (fallback: ground stud). Still to be confirmed by the owner's multimeter check from the 2026-12-16 entry.
- Diodes: -V1 sits outside the box in the VT wire next to -X3, -V2 in the AUX2 wire, -V3 across the valve coil (stripe to OG).
- `power_schematic_def.png` and `hardware/relay_board/` stay as the alternative variant. `docs/wiring_dinmeter.md`, `docs/bom.md` and `connectors_pinout.png` still describe the relay board and need a pass.

## 2026-12-19 Firmware 0.8.4: PURGE position after CUSTOM

Owner's request. With the valve fitted the main screen has one more position after CUSTOM: PURGE. While the knob is held down the deflate valve is open, on release it closes; a fast low rattle plays while it is open.
- Not a preset: nothing in NVS, the BLE STATE packet is unchanged and the phone keeps showing the last preset. No app change, APK stays 0.9.1.
- Only the knob's own pin opens the valve, a phone or USB press does nothing on this position. No start and no menu from it (the hold is taken by the valve).
- Implemented as an OUTPUT TEST valve pulse capped at 60 s per hold (`PURGE_MAX_MS`), so the existing interlocks apply: compressor forced off, refused during a run, closed by a sensor fault, idle VALVE / PUMP checks paused.
- No target and no measurement: with the hoses on the wheels a long hold deflates the tyres. That is the owner's call; the 60 s cap only limits one hold.

## 2026-12-20 Firmware 0.8.4 flashed over USB, release v0.8.4

- Desk tests ok, `pio run` ok, release v0.8.4 published (app 0.9.1 unchanged).
- DinMeter was on 0.8.2. Flashed over USB-C with esptool: `boot_app0.bin` at 0xe000 + `wrangler_air.bin` at 0x10000. The 0xe000 part matters after a Wi-Fi update: the block may be running from the second app partition, and the app at 0x10000 alone would then not start.
- After the flash: fw 0.8.4, tyre 285/70R17, presets, calibration, hours and 2 BT bonds kept.
- Relays over USB, K1 5 x and VALVE 5 x: every `io` line shows the right output on, fault=0; the owner confirms both click.
- AUX1 jumps 7.2-9.3 V between readings on this bench, cause not found yet. Not checked on the block: PURGE, HOSE CHECK, RUN CHECK.

## 2026-12-20 Firmware 0.8.5 + app 0.9.2: the phone always mirrors the DinMeter in full

Owner's rule: every position and screen of the DinMeter is on the phone too, always. This replaces the 0.8.4 decision to keep PURGE off the phone.
- PURGE in the app: ninth dial mark PRG and page dot, live line pressure, VALVE OPEN with the seconds left, the rattle. The finger on the app's knob holds the valve open, as the real knob does.
- Dead-man: the app writes INPUT 7 every 200 ms while the finger is down and 8 on release. Without a repeat for 0.8 s (`PURGE_PHONE_MS`), or on a BLE disconnect, the DinMeter shuts the valve itself. The 60 s cap per hold and the OUTPUT TEST interlocks are unchanged. Still needs a bonded phone.
- STATE packet 58 -> 62 bytes: PURGE flags and CLEAN FILTERS, seconds left, wheels of CUSTOM, engine line. Old app + new firmware and new app + old firmware both keep working, without the new items.
- Other gaps found on the main screen and closed: PROBE (hose check, state 9) was drawn as idle; CLEAN FILTERS, the CUSTOM wheel count and the engine line while armed were missing.
- USB: `phold` / `prel` type the phone's hold for the bench; `ui` has four more fields at the end (PURGE selected, open, release first, seconds left).
- Bench 20.12 over USB: press and hold do nothing on PURGE, `phold` opens the valve output, it closes within 0.8 s of the last repeat and at once on `prel`, no effect off PURGE. App screens checked on the phone.

## 2026-12-20 Firmware 0.8.6 + app 0.9.3: a picture for PURGE

- Owner: PURGE gets its own picture on both screens, a tyre with the air puffing out of it. Closed: a still dim cloud on the DinMeter, a thin wisp on the phone; valve open: the cloud streams.
- DinMeter `drawPurgeIcon()` (ui_draw.h), the screen laid out like a preset (picture, value, name). App `SceneArt.purge()`, scene 8. The DinMeter picture is not sent to the phone: a moving icon would be a new icon blob every pass.
- USB `shot`: the DinMeter screen as RGB565, to check the drawing from the Mac.
- Checked on the DinMeter (wide) and the phone (cover screen), valve closed and open. Not checked: the portrait rotation, the unfolded phone, the hold by a real finger.

## 2026-12-20 Firmware 0.8.7 + app 0.9.4: the PURGE rattle ran on after the release

- Owner, holding PURGE by finger on the phone: the relay clicks on press and release, the rattle runs on for a couple of seconds.
- Measured with the hold typed over USB (`phold` / `prel`): the DinMeter buzzer is silent after the release also after a 10 s hold; the phone's looped track stops 0.1-0.3 s after it. So neither player has a tail of its own; what is left is the way finger -> BLE write -> DinMeter -> STATE -> phone. In the owner's 5.3 s hold 18 repeats arrived instead of about 26, so a write with a response often took over 200 ms. The couple of seconds were not reproduced.
- Change: the app stops its rattle at the finger's release, without waiting for the DinMeter. The repeats and the release are written without a response (the first one of a hold still with one, it starts the pairing); INPUT has WRITE_NR.
- The app logs the hold under the logcat tag `Purge` (finger down / up, release sent, valve open / closed). USB `ui` has one more field at the end: the buzzer is playing.
- Confirmed by the owner: the sound stops at once. App log of that hold (0.9 s): valve open 0.16 s after the finger, release sent at once, valve closed on the phone 0.18 s after the finger went up. A long hold by finger is not in the log.
- Release v0.8.7 with app 0.9.4; 0.8.5 and 0.8.6 were bench steps without a release.
