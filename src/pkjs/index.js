// Cifra: clima desde el plugin de clima de la app Pebble y página de ajustes.
var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var customClay = require('./config-custom');
var clay = new Clay(clayConfig(false), customClay);

// La página de ajustes se ve en el teléfono: va en español si el teléfono o
// el reloj están en español, y en inglés si no.
function enIngles() {
  var w = Pebble.getActiveWatchInfo && Pebble.getActiveWatchInfo();
  var idiomas = [w && w.language, typeof navigator !== 'undefined' && navigator.language];
  return !idiomas.some(function (l) { return l && String(l).toLowerCase().indexOf('es') === 0; });
}

var HORAS = 12;
// 0 desconocido, 1 sol, 2 nubes, 3 lluvia, 5 nieve, 7 luna, 8 parcial
var CIELO = {
  sun: 1, partly_cloudy: 8, cloudy: 2, light_rain: 3, heavy_rain: 3,
  rain_and_snow: 3, light_snow: 5, heavy_snow: 5, unknown: 0
};
var LLUEVE = { light_rain: 1, heavy_rain: 1, rain_and_snow: 1 };
var ultimo = null;

function texto(p) {
  var t = p && (p.shortText || p.longText);  // condition_code llega como longText
  return t ? String(t.text).toLowerCase() : null;
}
function numero(p) {
  return p && p.numericValue ? Math.round(p.numericValue.value) : null;
}

function serieDesdeAhora(p, forma) {
  if (!p || !p.series || !p.series[forma]) return null;
  var s = p.series, ahora = Date.now() / 1000;
  var paso = s.stepSec || 3600, inicio = s.start || ahora;
  var i = Math.max(0, Math.floor((ahora - inicio) / paso));
  return { inicio: Math.round(inicio + i * paso), valores: s[forma].values.slice(i, i + HORAS) };
}

function enviar() {
  if (ultimo) Pebble.sendAppMessage(ultimo, null, function () { console.log('clima: no se pudo enviar'); });
}

function alRecibir(update) {
  var aqui = update.instances && update.instances[0];
  if (!aqui) return;
  var p = aqui.properties || {};
  var msg = {};
  var temp = numero(p.temperature);
  if (temp === null) return;
  msg.TEMP = temp;
  var codigo = texto(p.condition_code);
  var cielo = codigo in CIELO ? CIELO[codigo] : 0;
  var ahora = Date.now() / 1000;
  if (cielo === 1 && p.sunrise && p.sunset && p.sunrise.timestamp && p.sunset.timestamp &&
      (ahora < p.sunrise.timestamp.value || ahora > p.sunset.timestamp.value)) cielo = 7;
  msg.CIELO = cielo;
  var max = numero(p.high), min = numero(p.low);
  if (max !== null && min !== null) { msg.MAXT = max; msg.MINT = min; }
  var humedad = numero(p.humidity);
  if (humedad !== null) msg.HUMEDAD = humedad;

  // lluvia por hora: probabilidad si el plugin la da; si no, el tipo de cielo
  var serie = serieDesdeAhora(p.hourly_precipitation, 'numericValue');
  var lluvia = [];
  if (serie) {
    lluvia = serie.valores.map(function (v) { return v === null ? 255 : Math.round(v); });
  } else {
    serie = serieDesdeAhora(p.hourly_condition_code, 'longText') ||
            serieDesdeAhora(p.hourly_condition_code, 'shortText');
    if (serie) lluvia = serie.valores.map(function (v) {
      return v === null ? 255 : (LLUEVE[String(v).toLowerCase()] ? 100 : 0);
    });
  }
  if (serie && lluvia.length) { msg.LLUVIA = lluvia; msg.LLUVIA_INICIO = serie.inicio; }
  ultimo = msg;
  enviar();
}

// ------------------------------------------------ teléfono y avisos ----
var extra = {};  // BAT_TEL y NOTIF, se mandan aparte del clima

function ajustes() {
  try { return JSON.parse(localStorage.getItem('clay-settings')) || {}; } catch (e) { return {}; }
}

function excluidas() {
  var txt = String(ajustes().NOTIF_EXCLUIDAS || '');
  return txt.split(',').map(function (s) { return s.trim().toLowerCase(); })
    .filter(function (s) { return s.length > 0; });
}

// Todo el texto que identifica la app de una notificación (paquete y nombre).
function idsDe(inst) {
  var ids = [], p = inst.properties || {};
  if (inst.package) ids.push(String(inst.package));
  Object.keys(p).forEach(function (k) {
    if (k === 'package' || k.indexOf('app') === 0) {
      var v = p[k];
      if (typeof v === 'string') ids.push(v);
      else if (v) ['shortText', 'longText'].forEach(function (f) {
        if (v[f] && v[f].text) ids.push(String(v[f].text));
      });
    }
  });
  return ids.join(' ').toLowerCase();
}

// Apps que han mandado notificaciones, para ofrecerlas como casillas.
var MAX_APPS = 15;
function appsVistas() {
  try { return JSON.parse(localStorage.getItem('cifra-apps')) || []; } catch (e) { return []; }
}
function nombreDe(inst) {
  var p = inst.properties || {}, a = p.app_name;
  var t = a && (typeof a === 'string' ? a : (a.shortText || a.longText || {}).text);
  if (!t) t = inst.package || (typeof p.package === 'string' ? p.package : texto(p.package));
  return t ? String(t).trim() : null;
}
function escapar(t) {
  return t.replace(/[&<>"']/g, function (c) {
    return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
  });
}
// Pone las apps recientes como opciones de las casillas de la página de ajustes.
function ofrecerApps() {
  var apps = appsVistas().slice().sort(function (a, b) { return a.localeCompare(b); });
  (function buscar(items) {
    items.forEach(function (it) {
      if (it.id === 'apps-vistas') {
        it.options = apps.map(escapar);
        it.description = apps.length ? '' : (enIngles() ? 'No notifications have arrived yet.'
                                                        : 'Todavía no ha llegado ninguna notificación.');
      }
      if (it.items) buscar(it.items);
    });
  })(clay.config);
}
function recordarApps(instancias) {
  var apps = appsVistas(), cambio = false;
  instancias.forEach(function (inst) {
    var n = nombreDe(inst);
    if (!n) return;
    var i = apps.indexOf(n);
    if (i === 0) return;
    if (i > 0) apps.splice(i, 1);
    apps.unshift(n);
    cambio = true;
  });
  if (!cambio) return;
  apps = apps.slice(0, MAX_APPS);
  try { localStorage.setItem('cifra-apps', JSON.stringify(apps)); } catch (e) {}
  ofrecerApps();
}

var ultimasNotif = [];
function contarNotif() {
  var fuera = excluidas();
  var n = ultimasNotif.filter(function (inst) {
    var ids = idsDe(inst);
    return !fuera.some(function (e) { return ids.indexOf(e) !== -1; });
  }).length;
  if (extra.NOTIF !== n) {
    extra.NOTIF = n;
    Pebble.sendAppMessage({ NOTIF: n });
  }
}

function suscribirTelefono() {
  Pebble.subscribeToSource({
    category: 'phone', item: 'phone_state', properties: ['battery_level'],
    onData: function (u) {
      var i = u.instances && u.instances[0];
      var b = i && numero((i.properties || {}).battery_level);
      if (b !== null && b !== undefined && extra.BAT_TEL !== b) {
        extra.BAT_TEL = b;
        Pebble.sendAppMessage({ BAT_TEL: b });
      }
    },
    onError: function (err) { console.log('teléfono: ' + err.code + ' ' + err.message); }
  });
}

var notifSuscrito = false;
function quiereNotif(a) {
  return [1, 2, 3, 4].some(function (n) { return String(a['RENGLON_' + n]) === '7'; });
}
function suscribirNotificaciones() {
  if (notifSuscrito || !quiereNotif(ajustes())) return;
  notifSuscrito = true;
  Pebble.subscribeToSource({
    category: 'notifications', item: 'notification', properties: ['app_name', 'package'],
    onData: function (u) {
      ultimasNotif = u.instances || [];
      recordarApps(ultimasNotif);
      contarNotif();
    },
    onError: function (err) { console.log('notificaciones: ' + err.code + ' ' + err.message); }
  });
}

// ---------------------------------------------------- migración -------
// Hasta la 1.0 había modo Legacy/Plus, interruptores por renglón y un punto
// de notificaciones. Se pasa todo a renglones elegibles una sola vez.
migrar.intentos = 0;
// 1.2: quien ya tenía ajustes guardados se queda con los días en español
// (el reloj ya lo asume); sin esto la página mostraría «El del reloj».
function migrarIdioma() {
  var a = ajustes();
  if (Object.keys(a).length && !('IDIOMA' in a)) clay.setSettings('IDIOMA', '0');
}

function migrar() {
  var a = ajustes();
  if (a.MIGRADO_2 || !('MODO' in a)) return;   // ya migrado, o instalación nueva
  var m = {};
  var plus = String(a.MODO) === '1';
  var slots = [];
  if (plus) {
    if (String(a.CLIMA_VISTA) === '2') { m.CLIMA_VISTA = 0; slots.push(6); }
    if (a.FILA_BAT_TEL) slots.push(4);
    if (a.MOSTRAR_HUMEDAD) slots.push(5);
    if (a.FILA_PASOS) slots.push(1);
    if (a.FILA_FC) slots.push(2);
    if (a.FILA_BAT_RELOJ) slots.push(3);
    if (a.PUNTO_NOTIF) slots.push(7);
  } else {
    // Legacy: lo de Plus no se veía, así que se apaga
    m.CLIMA_VISTA = 0; m.AVISO_LLUVIA = 0; m.RELLENO = 0; m.AVISO_BAT_TEL = 0;
  }
  for (var n = 1; n <= 4; n++) m['RENGLON_' + n] = slots[n - 1] || 0;
  var guardado = {};
  Object.keys(m).forEach(function (k) {
    guardado[k] = k.indexOf('RENGLON_') === 0 || k === 'CLIMA_VISTA' || k === 'RELLENO'
      ? String(m[k]) : !!m[k];
  });
  Pebble.sendAppMessage(m, function () {
    guardado.MIGRADO_2 = true;
    clay.setSettings(guardado);
    console.log('ajustes migrados: ' + JSON.stringify(m));
    suscribirNotificaciones();
  }, function () {
    if (++migrar.intentos < 5) setTimeout(migrar, 5000);
  });
}

Pebble.addEventListener('webviewclosed', function () {
  // pudo cambiar qué renglones hay o qué apps se excluyen
  setTimeout(function () { suscribirNotificaciones(); contarNotif(); }, 200);
});

Pebble.addEventListener('ready', function () {
  migrarIdioma();
  clay.config = clayConfig(enIngles());
  console.log('idioma de ajustes: ' + (enIngles() ? 'en' : 'es') + ' (teléfono ' +
              (typeof navigator !== 'undefined' && navigator.language) + ')');
  ofrecerApps();
  suscribirTelefono();
  suscribirNotificaciones();
  Pebble.subscribeToSource({
    category: 'weather',
    item: 'location',
    properties: ['temperature', 'condition_code', 'high', 'low', 'humidity', 'sunrise', 'sunset',
                 'hourly_precipitation', 'hourly_condition_code'],
    onData: alRecibir,
    onError: function (err) { console.log('clima: ' + err.code + ' ' + err.message); }
  });
  setTimeout(migrar, 1500);
});

Pebble.addEventListener('appmessage', function (e) {
  if (e.payload.PEDIR) enviar();
});
