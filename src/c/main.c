// Cifra: carátula al estilo de Bold Hour. La hora (12 h) es un bloque
// macizo con huecos y ranuras; los minutos van en el hueco de arriba y la
// fecha y el clima en el de abajo, seguidos de avisos (lluvia, batería del
// teléfono) y de hasta cuatro renglones elegibles. El número puede llenarse
// según un indicador. Se comprime hacia arriba cuando la timeline muestra un
// aviso.
//
// Se dibuja en tres capas: el número, el llenado (la misma figura en otro
// color, recortada a la parte de abajo) y los textos.
#include <pebble.h>

// ------------------------------------------------------------ ajustes ----
// El modo Legacy/Plus ya no existe; su campo se queda en el struct guardado.
enum { CLIMA_ACTUAL = 0, CLIMA_MAXMIN = 1, CLIMA_AMBOS = 2, CLIMA_NADA = 3 };
enum { REL_NADA = 0, REL_PASOS, REL_FC, REL_BAT_RELOJ, REL_BAT_TEL };
enum { REN_NADA = 0, REN_PASOS, REN_FC, REN_BAT_RELOJ, REN_BAT_TEL, REN_HUMEDAD, REN_MAXMIN,
       REN_NOTIF };
#define RENGLONES_ELEGIBLES 4

// Solo se agregan campos al final: así los ajustes guardados siguen valiendo.
typedef struct {
  uint8_t modo;
  GColor fondo, numero, texto;
  uint8_t clima_vista;
  bool aviso_lluvia;
  uint8_t umbral;   // %
  uint8_t ventana;  // horas
  bool humedad;
  // fase 2
  uint8_t relleno;
  GColor color_relleno;
  uint16_t meta_pasos;
  bool fila_pasos, fila_fc, fila_bat_reloj, fila_bat_tel;
  bool punto_notif;
  bool aviso_bat_tel;
  uint8_t umbral_bat_tel;
  // 1.1: renglones elegibles (sustituyen a fila_*, humedad y punto_notif)
  uint8_t renglon[RENGLONES_ELEGIBLES];
  // 1.2: idioma de los días. Cae en un byte que antes era relleno del
  // struct (y valía 0), así que quien venía de antes se queda en español.
  uint8_t idioma;
  // 1.3: la fecha se puede quitar (un guardado viejo no llega aquí: queda en true)
  bool fecha;
} Ajustes;

static Ajustes s_aj = {
    .fondo = {.argb = GColorBlackARGB8},
    .numero = {.argb = GColorWhiteARGB8},
    .texto = {.argb = GColorWhiteARGB8},
    .clima_vista = CLIMA_ACTUAL,
    .aviso_lluvia = false,
    .fecha = true,
    .umbral = 50,
    .ventana = 3,
    .humedad = false,
    .relleno = REL_NADA,
    .color_relleno = {.argb = GColorPictonBlueARGB8},
    .meta_pasos = 8000,
    .punto_notif = false,
    .aviso_bat_tel = false,
    .umbral_bat_tel = 20,
    .idioma = 1,  // instalación nueva: el idioma del reloj
};

// --------------------------------------------------------------- clima ----
// cielo: 0 desconocido, 1 sol, 2 nubes, 3 lluvia, 5 nieve, 7 luna, 8 parcial
#define HORAS_LLUVIA 12
typedef struct {
  bool hay;
  int16_t temp;
  bool hay_maxmin;
  int16_t maxt, mint;
  uint8_t cielo;
  int32_t lluvia_inicio;          // epoch de la primera hora
  uint8_t lluvia[HORAS_LLUVIA];   // % de lluvia por hora; 255 = sin dato
  int8_t humedad;                 // %; -1 = sin dato
} Clima;
static Clima s_clima;

enum { CLAVE_CLIMA = 1, CLAVE_AJUSTES = 2 };

// --------------------------------------------------------------- estado ----
static Window *s_ventana;
static Layer *s_lienzo, *s_relleno, *s_textos;
static int s_hora = 0, s_min = 0, s_dia_sem = 0, s_dia_mes = 1;
static int s_bateria = 100;
static bool s_conectado = true;
static int s_pasos = -1, s_fc = -1;      // del reloj
static int s_bat_tel = -1, s_notif = 0;  // del teléfono

// ------------------------------------------------------------ idiomas ----
enum { ID_ES = 0, ID_AUTO, ID_EN, ID_FR, ID_DE, ID_IT, ID_PT, ID_TOTAL };
typedef struct {
  const char *dias[7];
  const char *ahora;
} Idioma;
static const Idioma IDIOMAS[ID_TOTAL] = {
    [ID_ES] = {{"DOM", "LUN", "MAR", "MIE", "JUE", "VIE", "SAB"}, "AHORA"},
    [ID_EN] = {{"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"}, "NOW"},
    [ID_FR] = {{"DIM", "LUN", "MAR", "MER", "JEU", "VEN", "SAM"}, "MAINT"},
    [ID_DE] = {{"SO", "MO", "DI", "MI", "DO", "FR", "SA"}, "JETZT"},
    [ID_IT] = {{"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"}, "ORA"},
    [ID_PT] = {{"DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"}, "AGORA"},
};

static const Idioma *idioma(void) {
  int i = s_aj.idioma;
  if (i == ID_AUTO || i >= ID_TOTAL) {
    const char *l = i18n_get_system_locale();
    i = ID_EN;
    if (strncmp(l, "es", 2) == 0) i = ID_ES;
    else if (strncmp(l, "fr", 2) == 0) i = ID_FR;
    else if (strncmp(l, "de", 2) == 0) i = ID_DE;
    else if (strncmp(l, "it", 2) == 0) i = ID_IT;
    else if (strncmp(l, "pt", 2) == 0) i = ID_PT;
  }
  return &IDIOMAS[i];
}

static GColor color_tenue(void) {
  // los minutos se atenúan si se pierde el teléfono
  bool oscuro = gcolor_equal(gcolor_legible_over(s_aj.fondo), GColorWhite);
  return oscuro ? GColorDarkGray : GColorLightGray;
}

// ------------------------------------------------- fuente de bloque ----
// Rejilla de 3 × 5 cuadritos (los iconos, de 5 × 5). Cada fila es un byte
// con los bits de izquierda a derecha.
typedef struct {
  char c;
  uint8_t ancho;
  uint8_t filas[5];
} Glifo;

#define F3(a, b, c, d, e) 3, {0b##a, 0b##b, 0b##c, 0b##d, 0b##e}
static const Glifo s_glifos[] = {
    {'0', F3(111, 101, 101, 101, 111)}, {'1', F3(010, 110, 010, 010, 111)},
    {'2', F3(111, 001, 111, 100, 111)}, {'3', F3(111, 001, 111, 001, 111)},
    {'4', F3(101, 101, 111, 001, 001)}, {'5', F3(111, 100, 111, 001, 111)},
    {'6', F3(111, 100, 111, 101, 111)}, {'7', F3(111, 001, 001, 001, 001)},
    {'8', F3(111, 101, 111, 101, 111)}, {'9', F3(111, 101, 111, 001, 111)},
    {'A', F3(111, 101, 111, 101, 101)}, {'B', F3(110, 101, 110, 101, 110)},
    {'D', F3(110, 101, 101, 101, 110)}, {'E', F3(111, 100, 110, 100, 111)},
    {'H', F3(101, 101, 111, 101, 101)}, {'I', F3(111, 010, 010, 010, 111)},
    {'J', F3(001, 001, 001, 101, 111)}, {'L', F3(100, 100, 100, 100, 111)},
    {'M', F3(101, 111, 111, 101, 101)}, {'N', F3(110, 101, 101, 101, 101)},
    {'O', F3(111, 101, 101, 101, 111)}, {'R', F3(110, 101, 110, 101, 101)},
    {'S', F3(111, 100, 111, 001, 111)}, {'U', F3(101, 101, 101, 101, 111)},
    {'V', F3(101, 101, 101, 101, 010)}, {'-', F3(000, 000, 111, 000, 000)},
    {'{', F3(010, 111, 010, 010, 010)},  // flecha arriba (máxima)
    {'}', F3(010, 010, 010, 111, 010)},  // flecha abajo (mínima)
    {'%', F3(101, 001, 010, 100, 101)}, {':', 1, {0, 1, 0, 1, 0}},
    {'^', 2, {0b11, 0b11, 0, 0, 0}},  // ^ = °
    {'C', F3(111, 100, 100, 100, 111)}, {'F', F3(111, 100, 110, 100, 100)},
    {'G', F3(111, 100, 101, 101, 111)}, {'K', F3(101, 101, 110, 101, 101)},
    {'P', F3(111, 101, 111, 100, 100)}, {'Q', F3(111, 101, 101, 110, 011)},
    {'T', F3(111, 010, 010, 010, 010)}, {'W', F3(101, 101, 111, 111, 101)},
    {'X', F3(101, 101, 010, 101, 101)}, {'Y', F3(101, 101, 010, 010, 010)},
    {'Z', F3(111, 001, 010, 100, 111)},
    {' ', 1, {0, 0, 0, 0, 0}},
};

#define F5(a, b, c, d, e) {0b##a, 0b##b, 0b##c, 0b##d, 0b##e}
enum { IC_LLUVIA = 3, IC_GOTA = 9, IC_PASOS, IC_CORAZON, IC_BATERIA, IC_TELEFONO, IC_CAMPANA };
static const uint8_t s_iconos[15][5] = {
    F5(00110, 01111, 11111, 11111, 00000),  // 0 desconocido (nube)
    F5(10101, 01110, 11111, 01110, 10101),  // 1 sol
    F5(00110, 01111, 11111, 11111, 00000),  // 2 nubes
    F5(01110, 11111, 11111, 00000, 10101),  // 3 lluvia
    F5(01110, 11111, 00110, 01100, 00100),  // 4 tormenta
    F5(10101, 01010, 10101, 01010, 10101),  // 5 nieve
    F5(11111, 00000, 11111, 00000, 11111),  // 6 niebla
    F5(01110, 11000, 11000, 11000, 01110),  // 7 luna
    F5(10100, 01011, 10111, 01111, 00000),  // 8 parcialmente nublado
    F5(00100, 01110, 11111, 11111, 01110),  // 9 gota (humedad)
    F5(00000, 01000, 01110, 11111, 00000),  // 10 pasos (tenis)
    F5(01010, 11111, 11111, 01110, 00100),  // 11 corazón
    F5(01110, 11111, 10001, 11111, 11111),  // 12 batería del reloj
    F5(01110, 01010, 01010, 01110, 01110),  // 13 teléfono
    F5(00100, 01110, 01110, 11111, 00100),  // 14 campana (notificaciones)
};

static const Glifo *glifo(char c) {
  for (unsigned i = 0; i < ARRAY_LENGTH(s_glifos); i++)
    if (s_glifos[i].c == c) return &s_glifos[i];
  return &s_glifos[ARRAY_LENGTH(s_glifos) - 1];
}

static void pintar_filas(GContext *ctx, const uint8_t *filas, int ancho, int x, int y,
                         int c) {
  for (int f = 0; f < 5; f++)
    for (int k = 0; k < ancho; k++)
      if (filas[f] & (1 << (ancho - 1 - k)))
        graphics_fill_rect(ctx, GRect(x + k * c, y + f * c, c, c), 0, GCornerNone);
}

static int ancho_texto(const char *s, int c, bool icono) {
  int w = icono ? 6 * c : 0;
  for (; *s; s++) w += (glifo(*s)->ancho + 1) * c;
  return w - c;
}

// Texto centrado en r; icono < 0 = sin icono.
static void escribir(GContext *ctx, const char *s, GRect r, int c, int icono) {
  int x = r.origin.x + (r.size.w - ancho_texto(s, c, icono >= 0)) / 2;
  int y = r.origin.y + (r.size.h - 5 * c) / 2;
  if (icono >= 0) {
    pintar_filas(ctx, s_iconos[icono], 5, x, y, c);
    x += 6 * c;
  }
  for (; *s; s++) {
    const Glifo *g = glifo(*s);
    pintar_filas(ctx, g->filas, g->ancho, x, y, c);
    x += (g->ancho + 1) * c;
  }
}

// ------------------------------------------------------ hora de bloque ----
#define MARGEN 2
#define RADIO 8
#define RADIO_HUECO 14  // esquinas de los huecos de las cifras de bloque
#define RANURA 12
#define RESPIRO 5
#define CAJA_AN 76
#define U_AL 36
#define FILA 15  // alto de un renglón de la fuente de 3 px
#define MAX_RENGLONES 8

// Alturas de la hora según el espacio libre y los renglones del hueco de
// abajo. Con 2 renglones y la pantalla completa da la geometría original.
typedef struct {
  int u_y, l_y, l_al;
  int barra;  // grosor de los trazos horizontales
} Geo;

static int alto_l(int filas) {
  if (filas <= 2) return 48;
  return FILA * filas + 3 * (filas - 1) + 8;
}

static int barra_de(int alto, int filas) {
  int h = alto - 2 * MARGEN;
  return (h - (U_AL + 2 * RESPIRO) - (alto_l(filas) + 2 * RESPIRO)) / 3;
}

// Cuántos renglones caben dejando barras de al menos 8 px.
static int renglones_que_caben(int alto) {
  int n = 2;
  while (n < MAX_RENGLONES && barra_de(alto, n + 1) >= 8) n++;
  return n;
}

static Geo geometria(int alto, int filas) {
  Geo g = {.l_al = alto_l(filas)};
  int barra = barra_de(alto, filas);
  if (barra < 8) barra = 8;
  g.barra = barra;
  g.u_y = MARGEN + barra + RESPIRO;
  g.l_y = g.u_y + U_AL + RESPIRO + barra + RESPIRO;
  return g;
}

// Grosor de la barra de arriba del 7: su palo mide el ancho de la pantalla
// menos el borde derecho del hueco de los minutos, y la barra 7 px menos para
// que se vean parejos (un trazo horizontal se ve más grueso que uno vertical).
static int barra_siete(int ancho, int x) {
  return ancho - MARGEN - (x + CAJA_AN + RESPIRO) - 7;
}

// Todo el dibujo del número pasa por aquí: s_dy desplaza hacia arriba para
// la capa del llenado, cuyo origen no es el de la pantalla.
static int s_dy = 0;
static void rect(GContext *ctx, GRect r, uint16_t radio) {
  r.origin.y -= s_dy;
  graphics_fill_rect(ctx, r, radio, radio ? GCornersAll : GCornerNone);
}

// Cifra (0, 2–9) en la celda c, con los huecos en la columna x.
static void cifra_bloque(GContext *ctx, int d, GRect c, int x, const Geo *g, GColor tinta) {
  graphics_context_set_fill_color(ctx, tinta);
  rect(ctx, c, RADIO);
  graphics_context_set_fill_color(ctx, s_aj.fondo);
  GRect u = GRect(x - RESPIRO, g->u_y - RESPIRO, CAJA_AN + 2 * RESPIRO, U_AL + 2 * RESPIRO);
  GRect l = GRect(x - RESPIRO, g->l_y - RESPIRO, CAJA_AN + 2 * RESPIRO, g->l_al + 2 * RESPIRO);
  int izq = c.origin.x - 4, der = c.origin.x + c.size.w + 8;
  int u_der = u.origin.x + u.size.w, l_der = l.origin.x + l.size.w;
  int u_abajo = u.origin.y + u.size.h, abajo = c.origin.y + c.size.h + 8;
  GRect u_a_der = GRect(u_der - RADIO, u_abajo - RANURA, der - u_der + RADIO, RANURA);
  GRect u_a_izq = GRect(izq, u_abajo - RANURA, u.origin.x - izq + RADIO, RANURA);
  GRect l_a_der = GRect(l_der - RADIO, l.origin.y, der - l_der + RADIO, RANURA);
  GRect l_a_izq = GRect(izq, l.origin.y, l.origin.x - izq + RADIO, RANURA);
  switch (d) {
    case 0:
      rect(ctx, GRect(u.origin.x, u.origin.y, u.size.w, l.origin.y + l.size.h - u.origin.y),
           RADIO_HUECO);
      break;
    case 4:
      // palos tan anchos como el resto de las cifras
      rect(ctx, GRect(u.origin.x, c.origin.y - 8, u.size.w, u_abajo - c.origin.y + 8), RADIO_HUECO);
      rect(ctx, GRect(izq, l.origin.y, l_der - izq, abajo - l.origin.y), RADIO_HUECO);
      break;
    case 7: {
      int arriba = c.origin.y + barra_siete(c.origin.x + c.size.w + MARGEN, x);
      if (arriba < u.origin.y) arriba = u.origin.y;
      rect(ctx, GRect(izq, arriba, u_der - izq, abajo - arriba), RADIO_HUECO);
      break;
    }
      break;
    default:
      rect(ctx, u, RADIO_HUECO);
      rect(ctx, l, RADIO_HUECO);
      // donde sale una ranura, la esquina del hueco va recta para unirse a ella
      const int R = RADIO_HUECO;
      if (d == 6 || d == 5) {
        rect(ctx, u_a_der, RADIO);
        rect(ctx, GRect(u_der - R, u_abajo - R, R, R), 0);
      }
      if (d == 2 || d == 3) {
        rect(ctx, u_a_izq, RADIO);
        rect(ctx, GRect(u.origin.x, u_abajo - R, R, R), 0);
      }
      if (d == 2) {
        rect(ctx, l_a_der, RADIO);
        rect(ctx, GRect(l_der - R, l.origin.y, R, R), 0);
      }
      if (d == 3 || d == 5 || d == 9) {
        rect(ctx, l_a_izq, RADIO);
        rect(ctx, GRect(l.origin.x, l.origin.y, R, R), 0);
      }
      break;
  }
}

// Columna de los huecos para la hora (1–12).
static int columna(int ancho, int hora) {
  const int an = ancho - 2 * MARGEN, uno = 44, sep = 8;
  if (hora == 1) return (MARGEN + 48 + ancho - CAJA_AN) / 2;  // centro del hueco
  if (hora == 11) {
    int libre = MARGEN + 2 * uno + sep;
    return libre + (ancho - MARGEN - libre - CAJA_AN) / 2;
  }
  if (hora >= 10) {
    int x2 = MARGEN + uno + sep, w2 = an - uno - sep;
    return x2 + (w2 - CAJA_AN) / 2;
  }
  return MARGEN + (an - CAJA_AN) / 2;
}

static int hora12(void) {
  int h = s_hora % 12;
  return h == 0 ? 12 : h;
}


static void pintar_numero(GContext *ctx, GRect b, const Geo *g, GColor tinta) {
  int hora = hora12();
  const int an = b.size.w - 2 * MARGEN, al = b.size.h - 2 * MARGEN;
  const int uno = 44, sep = 8;
  int x = columna(b.size.w, hora);
  graphics_context_set_fill_color(ctx, tinta);
  if (hora == 1) {
    rect(ctx, GRect(MARGEN, MARGEN, 48, al), RADIO);
  } else if (hora >= 10) {
    rect(ctx, GRect(MARGEN, MARGEN, uno, al), RADIO);
    GRect c2 = GRect(MARGEN + uno + sep, MARGEN, an - uno - sep, al);
    if (hora == 11)
      rect(ctx, GRect(c2.origin.x, MARGEN, uno, al), RADIO);
    else
      cifra_bloque(ctx, hora % 10, c2, x, g, tinta);
  } else {
    cifra_bloque(ctx, hora, GRect(MARGEN, MARGEN, an, al), x, g, tinta);
  }
}

// ------------------------------------------------- renglones de abajo ----
typedef struct {
  char txt[12];
  int icono;  // -1 = sin icono
} Renglon;

// Primera hora con lluvia dentro de la ventana; -1 si no hay.
static int32_t hora_de_lluvia(void) {
  if (!s_clima.hay || !s_clima.lluvia_inicio) return -1;
  time_t ahora = time(NULL);
  for (int i = 0; i < HORAS_LLUVIA; i++) {
    int32_t t = s_clima.lluvia_inicio + i * 3600;
    if (t + 3600 <= ahora) continue;
    if (t > ahora + s_aj.ventana * 3600) break;
    // el plugin solo dice si llueve (100) o no (0) en cada hora
    if (s_clima.lluvia[i] != 255 && s_clima.lluvia[i] >= 50) return t;
  }
  return -1;
}

static void agregar(Renglon *r, int *n, int icono, const char *txt) {
  if (*n >= MAX_RENGLONES) return;
  snprintf(r[*n].txt, sizeof r[*n].txt, "%s", txt);
  r[*n].icono = icono;
  (*n)++;
}

static void agregar_maxmin(Renglon *r, int *n) {
  if (!s_clima.hay || !s_clima.hay_maxmin) return;
  char t[12];
  snprintf(t, sizeof t, "{%d }%d", s_clima.maxt, s_clima.mint);
  agregar(r, n, -1, t);
}

// Un renglón elegible; si no hay dato, no ocupa lugar.
static void agregar_elegido(Renglon *r, int *n, int cual) {
  char t[12];
  switch (cual) {
    case REN_PASOS:
      if (s_pasos < 0) return;
      snprintf(t, sizeof t, "%d", s_pasos);
      agregar(r, n, IC_PASOS, t);
      break;
    case REN_FC:
      if (s_fc <= 0) return;
      snprintf(t, sizeof t, "%d", s_fc);
      agregar(r, n, IC_CORAZON, t);
      break;
    case REN_BAT_RELOJ:
      snprintf(t, sizeof t, "%d%%", s_bateria);
      agregar(r, n, IC_BATERIA, t);
      break;
    case REN_BAT_TEL:
      if (s_bat_tel < 0) return;
      snprintf(t, sizeof t, "%d%%", s_bat_tel);
      agregar(r, n, IC_TELEFONO, t);
      break;
    case REN_HUMEDAD:
      if (!s_clima.hay || s_clima.humedad < 0) return;
      snprintf(t, sizeof t, "%d%%", s_clima.humedad);
      agregar(r, n, IC_GOTA, t);
      break;
    case REN_MAXMIN: agregar_maxmin(r, n); break;
    case REN_NOTIF:
      if (s_notif <= 0) return;
      snprintf(t, sizeof t, "%d", s_notif);
      agregar(r, n, IC_CAMPANA, t);
      break;
  }
}

static int armar_renglones(Renglon *r) {
  int n = 0;
  char t[12];
  if (s_aj.fecha) {
    snprintf(t, sizeof t, "%s %d", idioma()->dias[s_dia_sem], s_dia_mes);
    agregar(r, &n, -1, t);
  }
  int vista = s_aj.clima_vista;
  if (s_clima.hay && (vista == CLIMA_ACTUAL || vista == CLIMA_AMBOS)) {
    snprintf(t, sizeof t, "%d^", s_clima.temp);
    agregar(r, &n, s_clima.cielo < 9 ? s_clima.cielo : 0, t);
  }
  if (vista == CLIMA_MAXMIN || vista == CLIMA_AMBOS) agregar_maxmin(r, &n);
  // avisos primero, para que no se queden fuera si no cabe todo
  if (s_aj.aviso_lluvia) {
    int32_t tl = hora_de_lluvia();
    if (tl >= 0) {
      time_t tt = tl;
      if (tl <= time(NULL)) snprintf(t, sizeof t, "%s", idioma()->ahora);
      else {
        int h = localtime(&tt)->tm_hour;
#ifdef DEMO_HORA
        h = (s_hora + (tl - time(NULL) + 1800) / 3600) % 24;  // relativa a la hora fija
#endif
        snprintf(t, sizeof t, "%d:00", h);
      }
      agregar(r, &n, IC_LLUVIA, t);
    }
  }
  bool bat_tel_baja = s_aj.aviso_bat_tel && s_bat_tel >= 0 && s_bat_tel <= s_aj.umbral_bat_tel;
  bool tel_elegido = false;
  for (int i = 0; i < RENGLONES_ELEGIBLES; i++)
    if (s_aj.renglon[i] == REN_BAT_TEL) tel_elegido = true;
  if (bat_tel_baja && !tel_elegido) agregar_elegido(r, &n, REN_BAT_TEL);
  for (int i = 0; i < RENGLONES_ELEGIBLES; i++) agregar_elegido(r, &n, s_aj.renglon[i]);
  return n;
}

// Estado común de las tres capas, calculado una vez por cuadro.
typedef struct {
  GRect b;
  Geo g;
  Renglon r[MAX_RENGLONES];
  int n;
  int x;  // columna de los minutos y los renglones, siempre alineados
} Lamina;

static void calcular(Lamina *l, Layer *capa_raiz) {
  l->b = layer_get_unobstructed_bounds(capa_raiz);
  l->n = armar_renglones(l->r);
  int cabe = renglones_que_caben(l->b.size.h);
  if (l->n > cabe) l->n = cabe;
  l->g = geometria(l->b.size.h, l->n < 2 ? 2 : l->n);
  l->x = columna(l->b.size.w, hora12());
  // en el 7 el texto se centra en el hueco, que llega hasta el borde izquierdo
  if (hora12() == 7) l->x = (l->x + RESPIRO) / 2;
}

// ------------------------------------------------------------ llenado ----
// Fracción (0–1000) del número que se llena, o -1 si no aplica.
static int fraccion_relleno(void) {
  int f = -1;
  switch (s_aj.relleno) {
    case REL_PASOS:
      if (s_pasos >= 0 && s_aj.meta_pasos) f = s_pasos * 1000 / s_aj.meta_pasos;
      break;
    case REL_FC:  // de 40 a 180 lpm
      if (s_fc > 0) f = (s_fc - 40) * 1000 / 140;
      break;
    case REL_BAT_RELOJ: f = s_bateria * 10; break;
    case REL_BAT_TEL:
      if (s_bat_tel >= 0) f = s_bat_tel * 10;
      break;
  }
  if (f < 0) return -1;
  return f > 1000 ? 1000 : f;
}

// Ajusta el marco de la capa del llenado a la parte de abajo del número.
static void ubicar_relleno(void) {
  if (!s_relleno) return;
  Layer *raiz = window_get_root_layer(s_ventana);
  GRect b = layer_get_unobstructed_bounds(raiz);
  int f = fraccion_relleno();
  if (f <= 0) {
    layer_set_hidden(s_relleno, true);
    return;
  }
  int al = b.size.h - 2 * MARGEN;
  int alto = al * f / 1000;
  layer_set_frame(s_relleno, GRect(0, MARGEN + al - alto, b.size.w, alto));
  layer_set_hidden(s_relleno, false);
}

static void redibujar(void) {
  ubicar_relleno();
  layer_mark_dirty(s_lienzo);
}

// ------------------------------------------------------------- dibujo -----
static void dibujar_numero(Layer *capa, GContext *ctx) {
  Lamina l;
  calcular(&l, capa);
  graphics_context_set_fill_color(ctx, s_aj.fondo);
  graphics_fill_rect(ctx, layer_get_bounds(capa), 0, GCornerNone);
  s_dy = 0;
  pintar_numero(ctx, l.b, &l.g, s_aj.numero);
}

static void dibujar_relleno(Layer *capa, GContext *ctx) {
  Lamina l;
  calcular(&l, window_get_root_layer(s_ventana));
  s_dy = layer_get_frame(capa).origin.y;
  pintar_numero(ctx, l.b, &l.g, s_aj.color_relleno);
  s_dy = 0;
}

// ------------------------------------------------- texto flotante ----
// El texto flota en el espacio que deja cada número: si los minutos y los
// renglones comparten un solo hueco (el 0, el 7, la 1, el 11), se reparten
// con la misma separación arriba, en medio y abajo; si tienen huecos
// distintos, cada cosa se centra en el suyo.
#define ALTO_MIN 35  // 5 cuadritos de 7 px
#define ALTO_REN 15  // 5 cuadritos de 3 px
#define ENTRE_REN 3

typedef struct {
  int y_min, y_ren;
  int c_min;  // tamaño del cuadrito de los minutos
} Colocacion;

// A la 1, las 7 y las 11 les sobra espacio: ahí los minutos crecen hasta 13 px
// por cuadrito (9 px a las 11), con al menos 10 px a cada lado y
// 6 px entre cosas.
#define C_MIN 7
#define C_MIN_GRANDE 13
#define C_MIN_ONCE 9
#define ANCHO_MIN(c) (7 * (c))

static int alto_renglones(int n) { return n > 0 ? n * ALTO_REN + (n - 1) * ENTRE_REN : 0; }

static Colocacion colocar(const Lamina *l) {
  const Geo *g = &l->g;
  int alto = l->b.size.h, hr = alto_renglones(l->n);
  int hora = hora12(), d = hora >= 10 ? hora % 10 : hora;
  // huecos: [a1, b1] para los minutos y [a2, b2] para los renglones
  int a1 = g->u_y - RESPIRO, b1 = g->u_y + U_AL + RESPIRO;
  int a2 = g->l_y - RESPIRO, b2 = g->l_y + g->l_al + RESPIRO;
  bool uno_solo = false;
  if (hora == 1 || hora == 11) {
    a1 = 0, b2 = alto, uno_solo = true;
  } else if (d == 0) {
    uno_solo = true;
  } else if (d == 7) {
    int arriba = MARGEN + barra_siete(l->b.size.w, columna(l->b.size.w, hora));
    if (arriba > a1) a1 = arriba;
    b2 = alto, uno_solo = true;
  } else if (d == 4) {
    a1 = 0, b2 = alto;
  }
  Colocacion c = {.c_min = C_MIN};
  if (hora == 1 || hora == 11 || hora == 7) {
    int libre = hora == 7 ? columna(l->b.size.w, 7) + CAJA_AN + RESPIRO
              : l->b.size.w - MARGEN - (hora == 1 ? MARGEN + 48 : MARGEN + 2 * 44 + 8);
    for (int k = hora == 11 ? C_MIN_ONCE : C_MIN_GRANDE; k > C_MIN; k--)
      if (ANCHO_MIN(k) <= libre - 20 && 5 * k + hr + 3 * 6 <= b2 - a1) {
        c.c_min = k;
        break;
      }
  }
  int alto_min = 5 * c.c_min;
  if (uno_solo) {
    int hueco = (b2 - a1 - alto_min - hr) / 3;
    c.y_min = a1 + hueco;
    c.y_ren = c.y_min + alto_min + hueco;
  } else {
    c.y_min = (a1 + b1 - ALTO_MIN) / 2;
    c.y_ren = (a2 + b2 - hr) / 2;
  }
  return c;
}

static void dibujar_textos(Layer *capa, GContext *ctx) {
  Lamina l;
  calcular(&l, capa);
  Colocacion c = colocar(&l);
  int x = l.x, n = l.n;

  // minutos
  char txt[4];
  snprintf(txt, sizeof txt, "%02d", s_min);
  graphics_context_set_fill_color(ctx, s_conectado ? s_aj.texto : color_tenue());
  escribir(ctx, txt, GRect(x, c.y_min, CAJA_AN, 5 * c.c_min), c.c_min, -1);

  // renglones
  graphics_context_set_fill_color(ctx, s_aj.texto);
  int y = c.y_ren;
  for (int i = 0; i < n; i++, y += ALTO_REN + ENTRE_REN)
    escribir(ctx, l.r[i].txt, GRect(x, y, CAJA_AN, ALTO_REN), 3, l.r[i].icono);

  // batería baja del reloj: una rayita debajo de los renglones
  if (s_bateria <= 20)
    graphics_fill_rect(ctx, GRect(x + CAJA_AN / 4, y + 1, CAJA_AN / 2, 2), 0, GCornerNone);
}

// ------------------------------------------------------------- salud -----
static void leer_salud(void) {
#ifndef DEMO_HORA
  time_t ini = time_start_of_today(), fin = time(NULL);
  if (health_service_metric_accessible(HealthMetricStepCount, ini, fin) &
      HealthServiceAccessibilityMaskAvailable)
    s_pasos = (int)health_service_sum_today(HealthMetricStepCount);
  if (health_service_metric_accessible(HealthMetricHeartRateBPM, fin, fin) &
      HealthServiceAccessibilityMaskAvailable)
    s_fc = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
#endif
}

static void al_salud(HealthEventType e, void *ctx) {
  if (e == HealthEventMovementUpdate || e == HealthEventHeartRateUpdate ||
      e == HealthEventSignificantUpdate) {
    leer_salud();
    redibujar();
  }
}

// ----------------------------------------------------------- mensajes ----
static int32_t leer_int(Tuple *t) {
  if (t->type == TUPLE_CSTRING) return atoi(t->value->cstring);
  switch (t->length) {
    case 1: return t->type == TUPLE_INT ? t->value->int8 : t->value->uint8;
    case 2: return t->type == TUPLE_INT ? t->value->int16 : t->value->uint16;
    default: return t->value->int32;
  }
}

#define LEER(clave, destino, bandera) \
  if ((t = dict_find(it, MESSAGE_KEY_##clave))) (destino) = leer_int(t), (bandera) = true
#define LEER_COLOR(clave, destino) \
  if ((t = dict_find(it, MESSAGE_KEY_##clave))) (destino) = GColorFromHEX(leer_int(t)), ajustes = true

static void al_recibir(DictionaryIterator *it, void *ctx) {
#ifdef DEMO_HORA
  return;  // en las capturas mandan los datos de demostración
#endif
  bool clima = false, ajustes = false, otros = false;
  Tuple *t;
  if ((t = dict_find(it, MESSAGE_KEY_TEMP))) {
    s_clima.hay = true;
    s_clima.temp = leer_int(t);
    clima = true;
  }
  LEER(CIELO, s_clima.cielo, clima);
  Tuple *mx = dict_find(it, MESSAGE_KEY_MAXT), *mn = dict_find(it, MESSAGE_KEY_MINT);
  if (mx && mn) {
    s_clima.hay_maxmin = true;
    s_clima.maxt = leer_int(mx);
    s_clima.mint = leer_int(mn);
    clima = true;
  }
  LEER(HUMEDAD, s_clima.humedad, clima);
  LEER(LLUVIA_INICIO, s_clima.lluvia_inicio, clima);
  if ((t = dict_find(it, MESSAGE_KEY_LLUVIA)) && t->type == TUPLE_BYTE_ARRAY) {
    memset(s_clima.lluvia, 255, sizeof s_clima.lluvia);
    memcpy(s_clima.lluvia, t->value->data,
           t->length < HORAS_LLUVIA ? t->length : HORAS_LLUVIA);
    clima = true;
  }
  LEER(BAT_TEL, s_bat_tel, otros);
  LEER(NOTIF, s_notif, otros);

  LEER_COLOR(COLOR_FONDO, s_aj.fondo);
  LEER_COLOR(COLOR_NUMERO, s_aj.numero);
  LEER_COLOR(COLOR_TEXTO, s_aj.texto);
  LEER_COLOR(COLOR_RELLENO, s_aj.color_relleno);
  LEER(CLIMA_VISTA, s_aj.clima_vista, ajustes);
  LEER(AVISO_LLUVIA, s_aj.aviso_lluvia, ajustes);
  LEER(VENTANA_LLUVIA, s_aj.ventana, ajustes);
  LEER(RELLENO, s_aj.relleno, ajustes);
  LEER(META_PASOS, s_aj.meta_pasos, ajustes);
  LEER(RENGLON_1, s_aj.renglon[0], ajustes);
  LEER(RENGLON_2, s_aj.renglon[1], ajustes);
  LEER(RENGLON_3, s_aj.renglon[2], ajustes);
  LEER(RENGLON_4, s_aj.renglon[3], ajustes);
  LEER(IDIOMA, s_aj.idioma, ajustes);
  LEER(FECHA, s_aj.fecha, ajustes);
  LEER(AVISO_BAT_TEL, s_aj.aviso_bat_tel, ajustes);
  LEER(UMBRAL_BAT_TEL, s_aj.umbral_bat_tel, ajustes);

  if (clima) persist_write_data(CLAVE_CLIMA, &s_clima, sizeof s_clima);
  if (ajustes) persist_write_data(CLAVE_AJUSTES, &s_aj, sizeof s_aj);
  if (clima || ajustes || otros) redibujar();
}

// ------------------------------------------------------------- eventos ----
static void actualizar_hora(struct tm *t) {
  s_hora = t->tm_hour;
  s_min = t->tm_min;
  s_dia_sem = t->tm_wday;
  s_dia_mes = t->tm_mday;
#ifdef DEMO_HORA
  s_hora = DEMO_HORA;
  s_min = DEMO_MIN;
#ifndef DEMO_DIA
#define DEMO_DIA 0
#endif
  s_dia_sem = DEMO_DIA;
  s_dia_mes = 29;
#endif
  redibujar();
}

static void al_tic(struct tm *t, TimeUnits cambio) { actualizar_hora(t); }

static void al_bateria(BatteryChargeState e) {
#ifndef DEMO_HORA
  s_bateria = e.charge_percent;
#endif
  redibujar();
}

static void al_conexion(bool conectado) {
  s_conectado = conectado;
  if (!conectado) vibes_double_pulse();
  redibujar();
}

static void al_cambiar_area(AnimationProgress progreso, void *ctx) { redibujar(); }

static void cargar(Window *v) {
  Layer *raiz = window_get_root_layer(v);
  GRect b = layer_get_bounds(raiz);
  s_lienzo = layer_create(b);
  layer_set_update_proc(s_lienzo, dibujar_numero);
  layer_add_child(raiz, s_lienzo);
  s_relleno = layer_create(b);
  layer_set_update_proc(s_relleno, dibujar_relleno);
  layer_set_hidden(s_relleno, true);
  layer_add_child(s_lienzo, s_relleno);
  s_textos = layer_create(b);
  layer_set_update_proc(s_textos, dibujar_textos);
  layer_add_child(s_lienzo, s_textos);
}

static void descargar(Window *v) {
  layer_destroy(s_textos);
  layer_destroy(s_relleno);
  layer_destroy(s_lienzo);
}

static void leer_guardado(void) {
  // los campos nuevos van al final: un guardado más corto deja sus valores
  // por defecto en lo que falta
  int n = persist_get_size(CLAVE_AJUSTES);
  if (n > 0 && n <= (int)sizeof s_aj) persist_read_data(CLAVE_AJUSTES, &s_aj, n);
  n = persist_get_size(CLAVE_CLIMA);
  if (n > 0 && n <= (int)sizeof s_clima) persist_read_data(CLAVE_CLIMA, &s_clima, n);
}

static void iniciar(void) {
  memset(s_clima.lluvia, 255, sizeof s_clima.lluvia);
  s_clima.humedad = -1;
  leer_guardado();
#ifdef DEMO_HORA
  s_aj.clima_vista = DEMO_VISTA;
  s_clima.hay = true;
  s_clima.temp = 19;
  s_clima.cielo = 8;
  s_clima.hay_maxmin = true;
  s_clima.maxt = 24;
  s_clima.mint = 11;
  s_clima.lluvia_inicio = time(NULL) - 600;
  s_clima.lluvia[2] = 80;
  s_clima.humedad = 65;
  s_pasos = 5230;
  s_fc = 72;
  s_bat_tel = 15;
  s_bateria = 80;
#ifdef DEMO_FONDO
  s_aj.fondo = GColorFromHEX(DEMO_FONDO);
  s_aj.numero = GColorFromHEX(DEMO_NUMERO);
  s_aj.texto = GColorFromHEX(DEMO_TEXTO);
  s_aj.color_relleno = GColorFromHEX(DEMO_COLOR_RELLENO);
#endif
#ifdef DEMO_NOTIF
  s_notif = DEMO_NOTIF;
#else
  s_notif = 2;
#endif
#ifdef DEMO_RELLENO
  s_aj.relleno = DEMO_RELLENO;
  s_aj.aviso_lluvia = DEMO_EXTRAS;
#ifdef DEMO_RENGLONES
  {
    const uint8_t demo_r[] = {DEMO_RENGLONES};
    memcpy(s_aj.renglon, demo_r, sizeof demo_r);
  }
  if (0) {
#else
  if (DEMO_EXTRAS) {
#endif
    s_aj.renglon[0] = REN_HUMEDAD;
    s_aj.renglon[1] = REN_PASOS;
    s_aj.renglon[2] = REN_NOTIF;
    s_aj.renglon[3] = REN_FC;
  }
  s_aj.aviso_bat_tel = true;
#endif
#endif

#ifdef DEMO_CODIGO
  DEMO_CODIGO
#endif
  s_ventana = window_create();
  window_set_window_handlers(s_ventana, (WindowHandlers){
                                            .load = cargar,
                                            .unload = descargar,
                                        });
  window_stack_push(s_ventana, false);

  app_message_register_inbox_received(al_recibir);
  app_message_open(512, 64);

#ifndef DEMO_HORA
  s_bateria = battery_state_service_peek().charge_percent;
#endif
  s_conectado = connection_service_peek_pebble_app_connection();
#ifdef DEMO_DESCONECTADO
  s_conectado = false;
#endif
  leer_salud();
  time_t ahora = time(NULL);
  actualizar_hora(localtime(&ahora));

  tick_timer_service_subscribe(MINUTE_UNIT, al_tic);
  battery_state_service_subscribe(al_bateria);
  connection_service_subscribe((ConnectionHandlers){
      .pebble_app_connection_handler = al_conexion});
  health_service_events_subscribe(al_salud, NULL);
  UnobstructedAreaHandlers area = {.change = al_cambiar_area};
  unobstructed_area_service_subscribe(area, NULL);
}

static void terminar(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  health_service_events_unsubscribe();
  unobstructed_area_service_unsubscribe();
  window_destroy(s_ventana);
}

int main(void) {
  iniciar();
  app_event_loop();
  terminar();
}
