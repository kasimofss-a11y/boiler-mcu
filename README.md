# boiler-mcu — прошивка и компоненты парового котла

Репозиторий для **прошивки Arduino Mega 2560 PRO** и вспомогательных материалов (протокол Bluetooth, HTML-генераторы иконок).  
Android-приложение лежит в отдельном репозитории: [`boiler`](https://github.com/kasimofss-a11y/boiler).

---

## Структура

```
boiler-mcu/
├── control_mega2560/          # Прошивка Arduino Mega 2560 PRO
│   ├── control_mega2560.ino   # Главный скетч (setup/loop)
│   ├── config.h               # Пины, адреса I2C, диапазоны, константы
│   ├── pid.h                  # ПИД-регуляторы (газ, воздух, дымосос)
│   ├── menu.h                 # 75 параметров, 11 групп, EEPROM
│   ├── state_machine.h        # 17 состояний, переходы, таймеры
│   ├── screens.h              # 31 экран TFT 320×480
│   ├── logs.h                 # SD-логи LOG_*.CSV, EVENTS.CSV
│   └── bt_protocol.h          # Протокол HC-05
├── hmi_android/
│   └── protocol.md            # Описание Bluetooth-протокола
├── components/
│   ├── icons_preview.html     # Превью всех иконок интерфейса
│   ├── fan_gen.html           # Генератор вентилятора (SVG)
│   └── valve_gen.html         # Генератор клапана МЭО (SVG)
├── .github/workflows/pack.yml # Автосборка ZIP в Actions
└── README.md
```

---

## Железо

| Компонент | Назначение |
|---|---|
| Arduino Mega 2560 PRO (CH340G, 5 В) | Контроллер |
| TFT ST7796S 3.5" 480×320 SPI | Экран (портрет 320×480) |
| RTC DS3231 (I2C 0x68) | Дата/время |
| MicroSD (SPI, CS = D48) | Логи |
| HC-05 (Serial1, D18/D19, 115200) | Bluetooth |
| TCA9548A (0x70) | Мультиплексор I2C |
| MCP23017 32-кан. (0x21 + 0x22) | Реле + входы |
| MCP23017 0x20 (TCA канал 2) | Уровнемер (10 электродов) |
| P82B715TD.112 ×6 | Удлинитель I2C (10 м) |
| AS5600 ×2 (0x36, TCA каналы 0/1) | Положение МЭО |
| DAC8563 ×2 (CS D46 / D47) | ЦАП 0–10 В → ESQ-760 |
| 10 реле (2 КЭГ-15, 2 ИВН, 4 МЭО, 2 резерв) | Исполнительные |
| XY-IT0V ×6, SBWZ-2280 ×2 | 4–20 мА → 0–10 В |
| MOSFET IRLZ44N | Импульсное питание электродов |

Полное описание — в репозитории `boiler` (инструкции инженера/оператора, схемы).

---

## Зависимости Arduino IDE / ArduinoDroid

Установить через **Library Manager**:

| Библиотека | Автор |
|---|---|
| `TFT_eSPI` | Bodmer |
| `RTClib` | Adafruit |
| `Adafruit MCP23X17` | Adafruit |

Встроенные: `Wire`, `SPI`, `SD`, `EEPROM`, `math.h`.

### Настройка `User_Setup.h` (TFT_eSPI)

Открой файл `libraries/TFT_eSPI/User_Setup.h` и пропиши:

```cpp
#define ST7796_DRIVER
#define TFT_WIDTH  320
#define TFT_HEIGHT 480

#define TFT_CS   49
#define TFT_DC   44
#define TFT_RST  45
#define TFT_MOSI 51
#define TFT_SCLK 52
#define TFT_MISO 50

#define SPI_FREQUENCY  40000000
```

> Без этого экран не заработает.

---

## Прошивка через ArduinoDroid (Android)

1. Установи **ArduinoDroid** из Google Play.
2. Подключи Arduino Mega 2560 PRO к телефону через **OTG-переходник** (кабель с линиями данных, не только зарядка).
3. В ArduinoDroid:
   - **Settings → Board Type → Arduino Mega or Mega 2560**
   - **Libraries → Manage libraries** → установи `TFT_eSPI`, `RTClib`, `Adafruit MCP23X17`.
4. Отредактируй `User_Setup.h` (см. выше) — обычно в `/ArduinoDroid/libraries/TFT_eSPI/`.
5. Скопируй папку `control_mega2560` в `/ArduinoDroid/` (или открой её через «Open»).
6. Открой `control_mega2560.ino` → **Compile** → **Upload**.
7. Не выключай экран телефона во время загрузки.

> **Кириллица на TFT:** стандартные шрифты `TFT_eSPI` её не содержат. Пока экран будет показывать латиницу/цифры; для русских подписей нужен пользовательский шрифт (например, `FreeSans9pt7b` с кириллицей или `tft.loadFont(...)`).

---

## Протокол Bluetooth

Полное описание — в [`hmi_android/protocol.md`](hmi_android/protocol.md).

Кратко:
- **115200**, 8N1, строки через `\n`
- `GET STATUS` → `MODE=...;GAS=...;AIR=...;ADR=...;STM=...;WATER=...;WT=...;FT=...`
- `GET PARAM <id>` → `OK;<id>=<value>`
- `SET PARAM <id> <value>` → `OK` / `ERR`
- `STOP`, `RESET`, `OPEN WATER`, `CLOSE WATER` → `OK`
- `GET LOG ДД-ММ-ГГГГ` → `LOG_START` … CSV … `LOG_END`
- 75 параметров, 11 групп; 63–75 — только чтение
- 17 состояний (`MODE` 0…16), 13 кодов аварий (`LAST_ALARM_CODE`, параметр 71)

---

## Компоненты (HTML-генераторы)

Открываются в **Chrome** на телефоне (Acode → три точки → «Открыть в браузере»):

- **`icons_preview.html`** — галерея всех иконок интерфейса (SVG)
- **`fan_gen.html`** — генератор вентилятора (частота, лопасти, размер, цвет; скачивание SVG/PNG)
- **`valve_gen.html`** — генератор клапана МЭО (положение 0–100%, угол полного хода, тип «вода/газ»)

Эти файлы **не входят** ни в APK, ни в прошивку — это подготовительные инструменты. Когда иконки утверждены, делаем `icons.h` (C-массивы для `TFT_eSPI`).

---

## Автосборка ZIP

При каждом `push` в `main` GitHub Actions собирает артефакт **`boiler-zip`** (внутри — `boiler-mcu.zip` со всем содержимым репозитория).

**Как скачать:**
- Вкладка **Actions** → последний запуск **Pack MCU repo to ZIP** → внизу **Artifacts** → `boiler-zip`.

**Без Actions:**
- **Code ▾ → Download ZIP** → `boiler-mcu-main.zip`.

---

## Версии

| Что | Версия |
|---|---|
| Прошивка | 3.1 |
| Протокол Bluetooth | 1.0 |
| README | 1.0 (23-12-2026) |

---

## Связанные репозитории

- [`boiler`](https://github.com/kasimofss-a11y/boiler) — Android-приложение «Котёл · Инженер» (Kotlin + Jetpack Compose)
