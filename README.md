# Cifra

Carátula tipográfica para el Pebble Time 2. *A typographic watchface for the Pebble Time 2* — [English below](#english).

<p align="center">
  <img src="tienda/promo_es.gif" alt="Cifra en el Pebble Time 2" width="300">
</p>

[Instálala desde la tienda de Pebble](https://apps.repebble.com/29549dd8ba2c481ebc1cb760).

La hora es un bloque gigante. Los minutos van en el hueco de arriba; la fecha y el clima, en el de abajo. Cuando hay más cosas que mostrar, los huecos crecen y el número se acomoda alrededor.

## Qué hace

- **Hora en bloque** (formato de 12 h), con fecha y clima debajo. Los días salen en el idioma del reloj o en el que elijas: español, inglés, francés, alemán, italiano o portugués.
- **Llenado del número**, como un medidor: pasos (contra tu meta del día), frecuencia cardiaca, batería del reloj o batería del teléfono.
- **Hasta cuatro renglones extra**, en el orden que quieras: pasos, frecuencia cardiaca, baterías, humedad, máxima y mínima o notificaciones pendientes. Un renglón sin dato no ocupa lugar.
- **Avisos** que salen solo cuando hace falta: lluvia en las próximas horas y batería baja del teléfono.
- **Notificaciones**: cuenta las pendientes, sin leer su contenido, y puedes excluir apps marcándolas en los ajustes.
- **Se comprime hacia arriba** cuando la timeline muestra un aviso.
- **Sin teléfono**, los minutos se atenúan.
- **Colores** de fondo, número, textos y llenado a tu gusto.
- **Solo la hora**, si quieres: la fecha, el clima y los renglones se pueden quitar.

El clima, la batería del teléfono y las notificaciones vienen de los plugins de la app Pebble (`Pebble.subscribeToSource`), así que no hace falta una clave de API.

## Compilar

Con el [SDK de Pebble](https://developer.repebble.com/sdk/):

```sh
pebble build
pebble install --emulator emery
```

Herramientas:

- `herramientas/vista.sh HORA MIN …` compila con datos fijos y saca una captura del emulador.
- `herramientas/promo.sh [en]` genera las escenas de demostración.
- `herramientas/promo_gif.py [en]` arma el GIF promocional.
- `herramientas/tienda.py` saca las capturas y los iconos de la tienda.

## Créditos y licencia

Inspirada en [Bold Hour](https://github.com/yanatan16/pebble-bold-hour) de Jon Eisen (yanatan16). El código es propio, con licencia [MIT](LICENSE).

---

<a id="english"></a>

# Cifra (English)

A typographic watchface for the Pebble Time 2. *Cifra* is Spanish for "digit".

<p align="center">
  <img src="tienda/promo_en.gif" alt="Cifra on the Pebble Time 2" width="300">
</p>

[Get it on the Pebble appstore](https://apps.repebble.com/29549dd8ba2c481ebc1cb760).

The hour is one giant block. The minutes sit in the top hole, and the date and weather in the bottom one. When there's more to show, the holes grow and the number makes room.

## Features

- **Block hour** (12 h) with the date and weather below. Day names follow the watch language, or the one you pick: English, Spanish, French, German, Italian or Portuguese.
- **Fill the number** like a gauge: steps (toward your daily goal), heart rate, watch battery or phone battery.
- **Up to four extra lines**, in any order: steps, heart rate, batteries, humidity, high and low, or pending notifications. A line with nothing to show takes no space.
- **Alerts** that show up only when needed: rain in the next few hours, and low phone battery.
- **Notifications**: counts the pending ones without reading their content. You can ignore apps by checking them in the settings.
- **Squeezes up** when a timeline peek is on screen.
- **Phone disconnected?** The minutes dim.
- **Your colors** for the background, number, text and fill.
- **Just the time**, if you like: the date, weather and lines can all be turned off.

Weather, phone battery and notifications come from the Pebble app's plugins (`Pebble.subscribeToSource`), so no API key is needed.

## Build

With the [Pebble SDK](https://developer.repebble.com/sdk/):

```sh
pebble build
pebble install --emulator emery
```

Tools:

- `herramientas/vista.sh HOUR MIN …` builds with fixed data and takes an emulator screenshot.
- `herramientas/promo.sh [en]` renders the demo scenes.
- `herramientas/promo_gif.py [en]` builds the promo GIF.
- `herramientas/tienda.py` makes the store screenshots and icons.

## Credits and license

Inspired by [Bold Hour](https://github.com/yanatan16/pebble-bold-hour) by Jon Eisen (yanatan16). The code is original and released under the [MIT](LICENSE) license.
