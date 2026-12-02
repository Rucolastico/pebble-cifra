// Muestra cada opción solo cuando aplica, y sincroniza las casillas de apps
// recientes con el texto de apps excluidas.
module.exports = function () {
  var clayConfig = this;
  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var item = function (k) { return clayConfig.getItemByMessageKey(k); };
    var aviso = item('AVISO_LLUVIA'), relleno = item('RELLENO'), batTel = item('AVISO_BAT_TEL');
    var renglones = [1, 2, 3, 4].map(function (n) { return item('RENGLON_' + n); });
    var excluidas = item('NOTIF_EXCLUIDAS'), casillas = clayConfig.getItemById('apps-vistas');

    var reglas = {
      'lluvia': function () { return aviso.get(); },
      'relleno': function () { return relleno.get() !== '0'; },
      'relleno-pasos': function () { return relleno.get() === '1'; },
      'bat-tel': function () { return batTel.get(); },
      'notif': function () {
        return renglones.some(function (r) { return r.get() === '7'; });
      }
    };

    function visible(it, si) { if (si) it.show(); else it.hide(); }
    function actualizar() {
      Object.keys(reglas).forEach(function (g) {
        var si = reglas[g]();
        clayConfig.getItemsByGroup(g).forEach(function (it) { visible(it, si); });
      });
      // la sección de notificaciones entera
      var s = excluidas.$element[0].parentNode;
      if (s && s.classList && s.classList.contains('section'))
        s.style.display = reglas.notif() ? '' : 'none';
      // sin apps recientes no hay casillas que mostrar
      if (casillas && !casillas.$element[0].querySelector('input')) casillas.hide();
    }

    // ---- casillas ⇄ texto
    function lista() {
      return String(excluidas.get() || '').split(',')
        .map(function (x) { return x.trim(); }).filter(function (x) { return x; });
    }
    function nombres() {
      var out = [];
      if (!casillas) return out;
      var spans = casillas.$element[0].querySelectorAll('.checkbox-group .label');
      for (var i = 0; i < spans.length; i++) out.push(spans[i].textContent);
      return out;
    }
    var sincronizando = false;
    function textoACasillas() {
      if (!casillas) return;
      var l = lista().map(function (x) { return x.toLowerCase(); });
      sincronizando = true;
      casillas.set(nombres().map(function (n) { return l.indexOf(n.toLowerCase()) !== -1; }));
      sincronizando = false;
    }
    function casillasATexto() {
      if (sincronizando) return;
      var marcadas = casillas.get(), todas = nombres();
      var todasMin = todas.map(function (n) { return n.toLowerCase(); });
      // se conservan las escritas a mano que no son casillas
      var resto = lista().filter(function (x) { return todasMin.indexOf(x.toLowerCase()) === -1; });
      var elegidas = todas.filter(function (n, i) { return marcadas[i]; });
      excluidas.set(elegidas.concat(resto).join(', '));
    }

    [aviso, relleno, batTel].concat(renglones).forEach(function (it) { it.on('change', actualizar); });
    if (casillas) {
      textoACasillas();
      casillas.on('change', casillasATexto);
      excluidas.on('change', textoACasillas);
    }
    actualizar();
  });
};
