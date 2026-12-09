# Прошивка

PlatformIO, окружение `nodemcuv2` (Wemos D1 mini, ESP8266).

```
pio run              # собрать
pio run -t upload    # залить по USB
pio device monitor   # лог, 115200
```

Обновление по Wi-Fi: в веб-интерфейсе меню ☰ → значок облака →
`.pio/build/nodemcuv2/firmware.bin`. Настройки сохраняются.

`lib/ESP8266WebServer` — копия библиотеки из ядра ESP8266 с короткими
таймаутами, изменения описаны в `lib/ESP8266WebServer/VFD_CLOCK_CHANGES.md`.

## Праздничные темы

`src/holiday.cpp`: таблица тем в PROGMEM (даты, 7 символов, разделитель
вместо двоеточия, «падающие» частицы, тексты). Символы темы не затирают
свои символы ①–⑦: каждая запись на дисплей выбирает банк CGRAM
(`glyphsUse()` в `glyphs.cpp`), и обычные символы возвращаются, как только
праздничное ушло с дисплея. Новая тема: ещё одна запись в `THEMES` и блок
CSS `vfdh_<key>` в виджете `VfdHoliday` (`anim_editor_js.h`).

## HTTP API

- `/api/show?text=ПРИВЕТ&sec=5` — показать сообщение (GET, или POST с текстом в теле);
  `quiet=1` не показывать ночью, `center=0` выровнять влево.
- `/api/timer?mode=timer|stopwatch|pomodoro&dur=СЕКУНДЫ&cmd=start|pause|reset|skip`
- `/api/status` — состояние в JSON.
- Если задан пароль веб-интерфейса, добавить `&pass=<пароль>`.

Home Assistant: `rest_command` с
`url: "http://<ip часов>/api/show?sec=5&text={{ text | urlencode }}"`,
или MQTT на странице «Home Assistant».

Пароль веб-интерфейса сбрасывается командой `pass-reset` в USB-консоли.
