# Ideas for later

## Hardware (next board / enclosure revision)
- **Light sensor for automatic brightness.** A photoresistor (e.g. GL5528) in a
  divider with a ~10 kOhm resistor on the D1 mini's A0 pin. The firmware would
  map the reading to brightness (with smoothing and hysteresis) as a fourth
  brightness mode next to Manual / Day-Night / Curve. Needs a window or light
  pipe in the enclosure front.

## Display notes (Futaba 8-MD-06INKM, see docs/8-MD-06INKM_manual_cn.pdf)
- Brightness register: 0..240 are distinct, 240..255 all equal 240/255.
- CGRAM holds 8 user 5x7 characters (codes 0x00..0x07), one byte per column,
  bit 0 = top row.
- CGROM (general-purpose code 02) has CP437-like Latin in 0x80..0xBF and
  Russian capitals in 0xDA..0xED; there is no lowercase Cyrillic and no Ь.
- Futaba recommends refreshing the whole setup periodically against noise.
