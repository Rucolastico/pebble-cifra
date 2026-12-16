// Ajustes de Cifra, ordenados por el lugar de la pantalla donde se ven.
// En español o inglés según el idioma del reloj: module.exports(en).
module.exports = function (en) {
  function t(es, ing) { return en ? ing : es; }

  var RENGLON = [
    { "label": t("Nada", "Nothing"), "value": "0" },
    { "label": t("Pasos", "Steps"), "value": "1" },
    { "label": t("Frecuencia cardiaca", "Heart rate"), "value": "2" },
    { "label": t("Batería del reloj", "Watch battery"), "value": "3" },
    { "label": t("Batería del teléfono", "Phone battery"), "value": "4" },
    { "label": t("Humedad", "Humidity"), "value": "5" },
    { "label": t("Máxima y mínima", "High and low"), "value": "6" },
    { "label": t("Notificaciones pendientes", "Pending notifications"), "value": "7" }
  ];

  function renglon(n) {
    return { "type": "select", "messageKey": "RENGLON_" + n, "defaultValue": "0",
             "label": t("Renglón ", "Line ") + n, "options": RENGLON };
  }

  return [
    { "type": "heading", "defaultValue": "Cifra" },
    {
      "type": "section",
      "items": [
        { "type": "heading", "defaultValue": t("Colores", "Colors") },
        { "type": "color", "messageKey": "COLOR_FONDO", "defaultValue": "0x000000", "label": t("Fondo", "Background"), "sunlight": false },
        { "type": "color", "messageKey": "COLOR_NUMERO", "defaultValue": "0xFFFFFF", "label": t("Número", "Number"), "sunlight": false },
        { "type": "color", "messageKey": "COLOR_TEXTO", "defaultValue": "0xFFFFFF", "label": t("Minutos, fecha y renglones", "Minutes, date and lines"), "sunlight": false }
      ]
    },
    {
      "type": "section",
      "items": [
        { "type": "heading", "defaultValue": t("Idioma de los días", "Day names") },
        {
          "type": "select", "messageKey": "IDIOMA", "defaultValue": "1", "label": t("Días de la semana", "Days of the week"),
          "options": [
            { "label": t("El del reloj", "Watch language"), "value": "1" },
            { "label": "Español (LUN, MAR…)", "value": "0" },
            { "label": "English (MON, TUE…)", "value": "2" },
            { "label": "Français (LUN, MAR…)", "value": "3" },
            { "label": "Deutsch (MO, DI…)", "value": "4" },
            { "label": "Italiano (LUN, MAR…)", "value": "5" },
            { "label": "Português (SEG, TER…)", "value": "6" }
          ]
        }
      ]
    },
    {
      "type": "section",
      "items": [
        { "type": "heading", "defaultValue": t("Número", "Number") },
        {
          "type": "select", "messageKey": "RELLENO", "defaultValue": "0",
          "label": t("Llenar el número según", "Fill the number with"),
          "description": t("El número se pinta de abajo hacia arriba con otro color, como un medidor.",
                           "The number fills up from the bottom in another color, like a gauge."),
          "options": [
            { "label": t("Nada", "Nothing"), "value": "0" },
            { "label": t("Pasos (meta del día)", "Steps (daily goal)"), "value": "1" },
            { "label": t("Frecuencia cardiaca", "Heart rate"), "value": "2" },
            { "label": t("Batería del reloj", "Watch battery"), "value": "3" },
            { "label": t("Batería del teléfono", "Phone battery"), "value": "4" }
          ]
        },
        { "group": "relleno-pasos", "type": "slider", "messageKey": "META_PASOS", "label": t("Meta de pasos", "Step goal"), "defaultValue": 8000, "min": 2000, "max": 20000, "step": 500 },
        { "group": "relleno", "type": "color", "messageKey": "COLOR_RELLENO", "defaultValue": "0x55AAFF", "label": t("Color del llenado", "Fill color"), "sunlight": false }
      ]
    },
    {
      "type": "section",
      "items": [
        { "type": "heading", "defaultValue": t("Abajo", "Bottom") },
        { "type": "toggle", "messageKey": "FECHA", "label": t("Mostrar la fecha", "Show the date"), "defaultValue": true,
          "description": t("Sin fecha, clima, renglones ni avisos quedan solo la hora y los minutos.",
                           "With no date, weather, lines or alerts, only the hour and minutes are left.") },
        {
          "type": "select", "messageKey": "CLIMA_VISTA", "defaultValue": "0", "label": t("Clima, debajo de la fecha", "Weather, below the date"),
          "options": [
            { "label": t("Temperatura actual", "Current temperature"), "value": "0" },
            { "label": t("Máxima y mínima", "High and low"), "value": "1" },
            { "label": t("Nada", "Nothing"), "value": "3" }
          ]
        },
        { "type": "text", "defaultValue": t(
          "Renglones extra, en este orden. Si no caben todos, se quedan fuera los últimos; uno sin dato (p. ej. sin notificaciones) no ocupa lugar.",
          "Extra lines, in this order. If they don't all fit, the last ones are left out; a line with nothing to show (e.g. no notifications) takes no space.") },
        renglon(1), renglon(2), renglon(3), renglon(4)
      ]
    },
    {
      "type": "section",
      "items": [
        { "type": "heading", "defaultValue": t("Avisos", "Alerts") },
        { "type": "text", "defaultValue": t("Salen arriba de los renglones extra solo cuando hace falta.",
                                            "They show up above the extra lines only when needed.") },
        { "type": "toggle", "messageKey": "AVISO_LLUVIA", "label": t("Avisar si va a llover", "Warn when rain is coming"), "defaultValue": false },
        { "group": "lluvia", "type": "slider", "messageKey": "VENTANA_LLUVIA", "label": t("Con anticipación de (horas)", "Hours ahead"), "defaultValue": 3, "min": 1, "max": 12, "step": 1 },
        { "type": "toggle", "messageKey": "AVISO_BAT_TEL", "label": t("Avisar batería baja del teléfono", "Warn when the phone battery is low"), "defaultValue": false },
        { "group": "bat-tel", "type": "slider", "messageKey": "UMBRAL_BAT_TEL", "label": t("Por debajo de (%)", "Below (%)"), "defaultValue": 20, "min": 5, "max": 50, "step": 5 }
      ]
    },
    {
      "type": "section",
      "items": [
        { "group": "notif", "type": "heading", "defaultValue": t("Notificaciones", "Notifications") },
        { "group": "notif", "type": "checkboxgroup", "id": "apps-vistas",
          "label": t("Apps recientes: marca las que no cuentan", "Recent apps: check the ones to ignore"),
          "options": [], "description": "" },
        { "group": "notif", "type": "input", "messageKey": "NOTIF_EXCLUIDAS", "label": t("Apps que no cuentan", "Ignored apps"), "defaultValue": "",
          "description": t("Se llena con las que marques arriba; también puedes escribir nombres o paquetes separados por comas.",
                           "Filled in from the boxes above; you can also type app names or packages, separated by commas."),
          "attributes": { "placeholder": "Spotify, Gmail" } }
      ]
    },
    { "type": "submit", "defaultValue": t("Guardar", "Save") }
  ];
};
