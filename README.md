# Wrangler Onboard Air

Контроллер бортового компрессора ARB Twin (CKMTA12) для Jeep Wrangler JL на M5Stack DinMeter.
Задаёшь целевое давление энкодером, нажимаешь, система подкачивает 4 колеса сама и останавливается на цели.

## Как устроено

- **AUX3** питание контроллера: через -F1 3 A питает коробку (разъём -X7). DinMeter читает датчик давления (G13) и напряжение AUX3
  (G15, делитель 1:5), своя плата реле -A2 ([hardware/relay_board](hardware/relay_board/README.md), с 04.12 вместо Unit 2Relay и модуля 0-25 V)
  включает реле компрессора ARB (K2 платы, в прошивке K1) и клапан (K1 платы, в прошивке K4), выход через -X8 2P, датчик на своём -X6 JWPF 3P.
- **AUX4** обход запуска компрессора: идёт мимо коробки прямо на катушку реле ARB и включает компрессор без контроллера
  (если контроллер выключен или вышел из строя).
- **Потолок** 3.0 bar в программе, защиты и проверки описаны в [firmware/README.md](firmware/README.md).

## Где что лежит

```
docs/          решения, закупка, распиновка, проводка, стенд
hardware/
  electrical/  электросхема и распиновка разъёмов
  relay_board/ своя плата реле -A2: раскладка, схема, порядок пайки
  enclosure/   коробка: раскладка, провода, STL, ручка knob24
  mounts/      крепления (DinMeter на передней стойке)
  remote_case/ корпус пульта: две половины, магниты сзади и сбоку
firmware/      прошивка DinMeter, настольный тест (готовый bin: в Releases)
  remote/      прошивка пульта: второй DinMeter на батарейке
  common/      общий код основного и пульта (карусели)
android/       приложение для телефона (готовый APK: в Releases)
ui/            макеты экранов, заставка, силуэт Jeep, видео-демо
bench/         стенд: приложение в Chrome, скрипты по USB и BLE, логи
tools/         check_links.py: сходятся ли основной, пульт и приложение
archive/       старые варианты, только для истории
```

| Папка | Главный файл |
|---|---|
| [docs/](docs) | [decisions.md](docs/decisions.md), [links.md](docs/links.md) (три программы и их связи), [bom.md](docs/bom.md), [pinout.md](docs/pinout.md), [bench_test.md](docs/bench_test.md) |
| [hardware/electrical/](hardware/electrical) | [power_schematic_m5_modules.png](hardware/electrical/power_schematic_m5_modules.png) (как собрано, на модулях M5), [power_schematic_def.png](hardware/electrical/power_schematic_def.png) (вариант с платой реле), [connectors_pinout.png](hardware/electrical/connectors_pinout.png) |
| [hardware/relay_board/](hardware/relay_board) | [README.md](hardware/relay_board/README.md), [relay_board_layout.png](hardware/relay_board/relay_board_layout.png) |
| [hardware/enclosure/](hardware/enclosure) | [box_cust_def.png](hardware/enclosure/box_cust_def.png) (печатная 60 × 100 × 36, будет перерисована под покупную 100 × 68 × 50) |
| [hardware/mounts/apillar/](hardware/mounts/apillar) | [apillar_wedge.stl](hardware/mounts/apillar/apillar_wedge.stl) |
| [firmware/](firmware) | [README.md](firmware/README.md), [wrangler_air.bin](https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest/download/wrangler_air.bin) (последний релиз) |
| [firmware/remote/](firmware/remote) | [README.md](firmware/remote/README.md): пульт, привязка, питание; [wrangler_remote.bin](https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest/download/wrangler_remote.bin) (с релиза 0.9.1) |
| [hardware/remote_case/](hardware/remote_case) | [README.md](hardware/remote_case/README.md), [remote_case_views.png](hardware/remote_case/remote_case_views.png) |
| [android/](android) | [WranglerAir.apk](https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest/download/WranglerAir.apk) (последний релиз) |
| [ui/](ui) | [screens/storyboard.html](ui/screens/storyboard.html), [screens/menu.png](ui/screens/menu.png) |
| [bench/](bench) | [bench_app.html](bench/bench_app.html), [logs/](bench/logs) |
| [archive/](archive) | только для истории; скрипты оттуда не запускаются, они ссылаются на старые пути |

## Работа с репозиторием

- Основной блок, пульт и приложение связаны протоколом и копиями кода: перед правкой одного смотри [docs/links.md](docs/links.md).
- Один раз после клонирования включить проверку перед коммитом: `git config core.hooksPath .githooks`.
  На GitHub та же проверка и настольные тесты идут при каждом push (вкладка Actions).
- Готовые bin и APK только в Releases, в репозиторий не кладутся ([AGENTS.md](AGENTS.md)).
