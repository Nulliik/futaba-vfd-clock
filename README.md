# Часы на VFD-индикаторе Futaba

Настольные Wi-Fi часы на 8-символьном вакуумно-люминесцентном индикаторе
Futaba 8-MD-06INKM и Wemos D1 mini (ESP8266). Время по NTP, погода, таймеры,
анимации и сообщения из Home Assistant. Всё настраивается с телефона в браузере.

| Наклонный корпус | Симметричный корпус |
|---|---|
| ![](cad/tilted-v1-d1-cradle/previews/00_case_iso.png) | ![](cad/symmetric-v1-d1-cradle/previews/00_case_iso.png) |

## Возможности

- Часы с секундами или без, дата, ночью дисплей гаснет.
- Яркость вручную, день/ночь или по часам.
- Погода OpenWeatherMap: температура, описание, ветер, влажность, прогноз.
- Таймер, секундомер, помодоро.
- Бегущие сообщения и анимации, свои символы рисуются в браузере.
- Русские буквы.
- Сообщения из Home Assistant (MQTT или HTTP).
- Обновление прошивки по Wi-Fi, резервная копия настроек.

## Веб-интерфейс

![](docs/images/web-ui.png)

## Что нужно

- Модуль VFD Futaba 8-MD-06INKM (8 символов, SPI).
- Wemos D1 mini.
- Корпус из [cad/](cad), печать PETG.

## Подключение

![](docs/images/wiring.svg)

| VFD | D1 mini |
|---|---|
| DIN | D7 |
| CLK | D5 |
| CS | D8 |
| RESET | D2 |
| VCC 5V | 5V |
| GND | G |

На плате модуля замкнуть перемычку J1 (EN = VCC), иначе дисплей не включится.

## Прошивка

1. Установить [PlatformIO](https://platformio.org/) (VS Code или CLI).
2. Открыть папку `firmware/` и выполнить `pio run -t upload`.
3. Часы поднимут точку доступа `VFD_Config`. Подключиться к ней, открыть
   `http://192.168.4.1/` и ввести имя и пароль своей Wi-Fi сети.
4. Дальше часы доступны по адресу `http://vfd-clock.local/`.

Ключ погоды берётся бесплатно на [openweathermap.org](https://home.openweathermap.org/api_keys)
и вводится на странице «Погода».

## Структура

| Папка | Что там |
|---|---|
| [firmware](firmware) | Прошивка (PlatformIO) |
| [cad](cad) | Корпус: файлы для печати и модели |
| [docs](docs) | Даташит индикатора, картинки, идеи на будущее |
| [licenses](licenses) | Тексты лицензий сторонних компонентов |

## Лицензия

Свой код под [WTFPL+](LICENSE). Сторонний код и библиотеки — в
[THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
Проект вырос из [3KUdelta/FutabaVFD](https://github.com/3KUdelta/FutabaVFD).
