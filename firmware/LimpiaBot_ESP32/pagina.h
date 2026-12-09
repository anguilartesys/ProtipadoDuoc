#pragma once
#include <Arduino.h>

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0f1b2a">
<title>LimpiaBot</title>
<style>
:root {
  --tinta: #0f1b2a; --tinta-2: #1b2a3d; --fondo: #f2f5f8; --superficie: #fff; --texto: #0f1b2a; --suave: #5b6878; --linea: #e1e6ec;
  --agua: #13a58f; --agua-claro: #dcf4ef; --ambar: #e79a00; --alto: #e0444e; --alto-claro: #fde7e8; --manual: #4677e6; --manual-claro: #e6edfc;
  --radio: 20px;
}
* { box-sizing: border-box; margin: 0; }
html { -webkit-text-size-adjust: 100%; background: var(--fondo); }
body { font: 16px/1.45 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; color: var(--texto); background: var(--fondo); -webkit-tap-highlight-color: transparent; }
.app { max-width: 480px; margin: 0 auto; padding: 0 16px calc(28px + env(safe-area-inset-bottom)); }
button { font: inherit; color: inherit; cursor: pointer; }
:focus-visible { outline: 3px solid var(--manual); outline-offset: 2px; }

/* cabecera y tarjeta principal sobre fondo tinta */
.cielo { background: var(--tinta); color: #fff; margin: 0 -16px; padding: calc(14px + env(safe-area-inset-top)) 16px 52px; border-radius: 0 0 28px 28px; }
header { display: flex; justify-content: space-between; align-items: center; }
.marca { font-size: 19px; font-weight: 800; letter-spacing: -.01em; }
#conexion { display: flex; align-items: center; gap: 7px; font-size: 13px; color: #b9c4d2; }
#conexion::before { content: ""; width: 8px; height: 8px; border-radius: 50%; background: var(--alto); }
#conexion.ok::before { background: #2fd3b4; }
.estado { margin-top: 18px; }
.chip { display: inline-block; font-size: 12px; font-weight: 700; letter-spacing: .05em; text-transform: uppercase; padding: 4px 10px; border-radius: 99px; background: #24364c; color: #c7d2df; }
[data-modo=AUTOMATICO] .chip { background: rgba(47, 211, 180, .16); color: #5fe3c8; }
[data-modo=MANUAL] .chip { background: rgba(110, 150, 245, .18); color: #a9c1ff; }
#accion { font-size: 28px; font-weight: 800; line-height: 1.15; margin-top: 8px; letter-spacing: -.01em; }

/* sonar: lo que ve el sensor */
.sonar { display: block; width: 100%; max-width: 360px; margin: 14px auto 0; }
.sector { transition: fill .2s ease-out; }
.sonar text { font-family: inherit; font-variant-numeric: tabular-nums; }
.cifras { display: flex; justify-content: center; gap: 28px; margin-top: 6px; }
.cifras div { text-align: center; }
.cifras b { display: block; font-size: 20px; font-variant-numeric: tabular-nums; }
.cifras span { font-size: 12px; color: #94a3b5; }

/* baterías */
.baterias { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-top: 16px; }
.bateria { background: #1b2a3d; border-radius: 14px; padding: 10px 12px; min-width: 0; }
.bateria div { display: flex; justify-content: space-between; gap: 6px; font-size: 12px; color: #94a3b5; }
.bateria b { color: #fff; font-variant-numeric: tabular-nums; white-space: nowrap; }
.barra { height: 6px; border-radius: 3px; background: #2a3c53; margin-top: 8px; overflow: hidden; }
.barra i { display: block; height: 100%; width: 0; border-radius: 3px; background: #2fd3b4; transition: width .3s ease-out; }
.bateria.media .barra i { background: var(--ambar); }
.bateria.baja .barra i { background: var(--alto); }
.bateria.baja b { color: #ff9aa0; }

/* acción principal */
#principal { display: block; width: 100%; min-height: 62px; margin-top: -31px; position: relative; border: 0; border-radius: 18px; font-size: 18px; font-weight: 800;
  background: var(--agua); color: #fff; box-shadow: 0 8px 20px rgba(19, 165, 143, .32); transition: transform .15s ease-out; }
#principal.detener { background: var(--alto); box-shadow: 0 8px 20px rgba(224, 68, 78, .3); }
#principal:active { transform: scale(.98); }

/* pestañas */
.pestanas { display: grid; grid-template-columns: 1fr 1fr 1fr; background: #e4e9ef; border-radius: 14px; padding: 4px; margin: 20px 0 12px; }
.pestanas button { border: 0; background: none; border-radius: 11px; padding: 10px; font-weight: 700; color: var(--suave); }
.pestanas button[aria-selected=true] { background: var(--superficie); color: var(--texto); box-shadow: 0 1px 3px rgba(15, 27, 42, .12); }
.panel { background: var(--superficie); border-radius: var(--radio); padding: 18px; }
.panel[hidden] { display: none; }

/* manual */
.aviso-manual { display: flex; align-items: center; justify-content: space-between; gap: 12px; padding: 12px 14px; border-radius: 14px; background: var(--manual-claro); color: #26449a; font-size: 14px; margin-bottom: 16px; }
.aviso-manual button { border: 0; background: var(--manual); color: #fff; font-weight: 700; padding: 9px 14px; border-radius: 10px; flex: 0 0 auto; }
.control { position: relative; width: 248px; height: 248px; margin: 4px auto 6px; border-radius: 50%; background: radial-gradient(circle at 50% 45%, #fff 0 54%, #eef2f6 55%); box-shadow: inset 0 0 0 1px var(--linea); }
.control button { position: absolute; width: 76px; height: 76px; border: 0; border-radius: 50%; background: none; display: grid; place-items: center;
  touch-action: none; user-select: none; -webkit-user-select: none; transition: background-color .15s ease-out; }
.control svg { width: 30px; height: 30px; fill: var(--tinta); }
.control button[data-mover=adelante] { top: 6px; left: 86px; }
.control button[data-mover=atras] { bottom: 6px; left: 86px; }
.control button[data-mover=izquierda] { left: 6px; top: 86px; }
.control button[data-mover=derecha] { right: 6px; top: 86px; }
.control button.activo { background: var(--manual); }
.control button.activo svg { fill: #fff; }
.control .parar { width: 84px; height: 84px; left: 82px; top: 82px; background: var(--tinta); color: #fff; font-size: 13px; font-weight: 800; letter-spacing: .04em; }
.control button:disabled { opacity: .3; cursor: default; }
.ayuda { font-size: 14px; color: var(--suave); text-align: center; }

/* ajustes */
.rueda { display: flex; flex-wrap: wrap; align-items: center; gap: 12px; padding: 14px 0; border-bottom: 1px solid var(--linea); }
.rueda > div { flex: 1; min-width: 0; }
.rueda small, .campo small { display: block; font-size: 13px; color: var(--suave); }
.estado-rueda { font-size: 12px; font-weight: 700; color: var(--agua); }
.estado-rueda.inv { color: var(--ambar); }
.boton { min-height: 44px; padding: 8px 14px; border-radius: 12px; border: 1px solid var(--linea); background: var(--superficie); font-weight: 700; }
.pregunta { display: none; flex-basis: 100%; gap: 8px; align-items: center; font-size: 15px; }
.rueda > .pregunta { flex: 0 0 100%; }
.pregunta span { flex: 1; }
.pregunta .boton { min-width: 64px; }
.pregunta.visible { display: flex; }
.pregunta .si { background: var(--agua-claro); border-color: transparent; color: #0b6b5d; }
.pregunta .no { background: var(--alto-claro); border-color: transparent; color: #a3242d; }
.campo { display: flex; align-items: center; gap: 12px; padding: 14px 0; border-bottom: 1px solid var(--linea); }
.campo:last-child { border-bottom: 0; }
.campo > div { flex: 1; }
.campo label { font-weight: 600; }
.campo input { font: inherit; width: 96px; padding: 10px; border-radius: 12px; border: 1px solid var(--linea); text-align: right; font-variant-numeric: tabular-nums; }
h3 { font-size: 13px; font-weight: 700; letter-spacing: .05em; text-transform: uppercase; color: var(--suave); margin: 4px 0 2px; }
h3 + p { font-size: 14px; color: var(--suave); }
.seccion + .seccion { margin-top: 22px; }
.campo input.texto { width: 100%; text-align: left; }
.formulario .campo { flex-wrap: wrap; gap: 6px; }
.formulario .campo label { flex: 0 0 100%; }
.dos { display: grid; grid-template-columns: 1fr 96px; gap: 10px; }
.dos .campo input { width: 100%; }
.conexiones { display: flex; flex-wrap: wrap; gap: 8px; margin: 12px 0 4px; }
.punto { display: inline-flex; align-items: center; gap: 7px; font-size: 13px; font-weight: 600; padding: 6px 10px; border-radius: 99px; background: #eef2f6; color: var(--suave); }
.punto::before { content: ""; width: 8px; height: 8px; border-radius: 50%; background: #a3afbd; }
.punto.ok { background: var(--agua-claro); color: #0b6b5d; }
.punto.ok::before { background: var(--agua); }
.punto.espera::before { background: var(--ambar); }
.guardar { margin-top: 14px; width: 100%; background: var(--tinta); color: #fff; border: 0; }

/* registro */
.totales { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin: 12px 0 6px; }
.totales div { background: var(--fondo); border-radius: 14px; padding: 12px 8px; text-align: center; min-width: 0; }
.totales b { display: block; font-size: 22px; font-variant-numeric: tabular-nums; }
.totales span { font-size: 12px; color: var(--suave); }
.lista { list-style: none; padding: 0; }
.lista li { display: flex; gap: 12px; padding: 11px 0; border-bottom: 1px solid var(--linea); font-size: 14px; }
.lista li:last-child { border-bottom: 0; }
.lista .cuando { flex: 0 0 82px; color: var(--suave); font-variant-numeric: tabular-nums; }
.lista .que { flex: 1; min-width: 0; overflow-wrap: anywhere; }
.lista .que small { display: block; color: var(--suave); }
.vacio { font-size: 14px; color: var(--suave); padding: 10px 0; }
.acciones { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-top: 16px; }
.boton.peligro { color: #a3242d; }
.boton.peligro.seguro { background: var(--alto); color: #fff; border-color: transparent; }

#mensaje { position: fixed; left: 50%; bottom: calc(20px + env(safe-area-inset-bottom)); transform: translateX(-50%); width: max-content; max-width: calc(100% - 32px);
  background: var(--tinta); color: #fff; padding: 12px 16px; border-radius: 12px; font-size: 15px; opacity: 0; pointer-events: none; transition: opacity .2s ease-out; }
#mensaje.visible { opacity: 1; }
@media (prefers-reduced-motion: reduce) { * { transition: none !important; } }
</style>
</head>
<body>
<div class="app">
  <div class="cielo" id="estado" data-modo="DETENIDO">
    <header><span class="marca">LimpiaBot</span><span id="conexion">Conectando…</span></header>
    <div class="estado">
      <span class="chip" id="modo">Detenido</span>
      <p id="accion" aria-live="polite">Sin datos</p>
    </div>

    <svg class="sonar" viewBox="0 0 320 190" role="img" aria-label="Distancia que mide el sensor al frente">
      <g id="sectores"></g>
      <circle cx="160" cy="176" r="38" fill="none" stroke="#24364c" stroke-dasharray="2 5"/>
      <circle cx="160" cy="176" r="88" fill="none" stroke="#24364c" stroke-dasharray="2 5"/>
      <circle cx="160" cy="176" r="138" fill="none" stroke="#24364c" stroke-dasharray="2 5"/>
      <rect x="140" y="160" width="40" height="30" rx="9" fill="#e9eef4"/>
      <rect x="148" y="155" width="24" height="8" rx="3" fill="#7d8ea3"/>
      <text id="t1" x="160" y="26" fill="#fff" font-size="15" font-weight="700" text-anchor="middle">—</text>
    </svg>
    <div class="cifras">
      <div><b id="esquivados">0</b><span>obstáculos esquivados</span></div>
      <div><b id="tiempo">0:00</b><span id="etiquetaTiempo">limpiando</span></div>
    </div>
    <div class="baterias">
      <div class="bateria" id="batMotores"><div><span>Motores</span><b>—</b></div><div class="barra"><i></i></div></div>
      <div class="bateria" id="batServo"><div><span>Barredora</span><b>—</b></div><div class="barra"><i></i></div></div>
    </div>
  </div>

  <button id="principal" data-orden="auto">Iniciar limpieza</button>

  <div class="pestanas" role="tablist">
    <button role="tab" aria-selected="true" aria-controls="p-manual" id="tab-manual">Manual</button>
    <button role="tab" aria-selected="false" aria-controls="p-registro" id="tab-registro">Registro</button>
    <button role="tab" aria-selected="false" aria-controls="p-ajustes" id="tab-ajustes">Ajustes</button>
  </div>

  <section class="panel" id="p-manual" role="tabpanel" aria-labelledby="tab-manual">
    <div class="aviso-manual" id="avisoManual"><span>Activa el modo manual para manejarlo.</span><button data-orden="manual">Activar</button></div>
    <div class="control">
      <button data-mover="adelante" aria-label="Adelante"><svg viewBox="0 0 24 24"><path d="M12 5l8 11H4z"/></svg></button>
      <button data-mover="izquierda" aria-label="Girar a la izquierda"><svg viewBox="0 0 24 24"><path d="M5 12l11-8v16z"/></svg></button>
      <button class="parar" data-orden="parar" aria-label="Detener">PARAR</button>
      <button data-mover="derecha" aria-label="Girar a la derecha"><svg viewBox="0 0 24 24"><path d="M19 12L8 20V4z"/></svg></button>
      <button data-mover="atras" aria-label="Atrás"><svg viewBox="0 0 24 24"><path d="M12 19L4 8h16z"/></svg></button>
    </div>
    <p class="ayuda">Mantén presionada una flecha. En el computador también sirven las flechas del teclado.</p>
  </section>

  <section class="panel" id="p-registro" role="tabpanel" aria-labelledby="tab-registro" hidden>
    <div class="seccion">
      <h3>Desde que se borró el registro</h3>
      <div class="totales">
        <div><b id="totLimpiezas">0</b><span>limpiezas</span></div>
        <div><b id="totTiempo">0 min</b><span>limpiando</span></div>
        <div><b id="totEsquivados">0</b><span>obstáculos</span></div>
      </div>
    </div>
    <div class="seccion">
      <h3>Últimas limpiezas</h3>
      <ul class="lista" id="limpiezas"></ul>
    </div>
    <div class="seccion">
      <h3>Bitácora</h3>
      <p>Lo que hizo el carrito desde que se encendió.</p>
      <ul class="lista" id="eventos"></ul>
    </div>
    <div class="acciones">
      <button class="boton" id="csv">Descargar CSV</button>
      <button class="boton peligro" id="borrar">Borrar registro</button>
    </div>
  </section>

  <section class="panel" id="p-ajustes" role="tabpanel" aria-labelledby="tab-ajustes" hidden>
    <div class="seccion">
      <h3>Revisar las ruedas y la barredora</h3>
      <p>Pon el carrito en el aire y prueba cada rueda. Si gira hacia atrás, responde «No» y queda corregida.</p>
      <div class="rueda" data-rueda="izquierda">
        <div><b>Rueda izquierda</b><small class="estado-rueda">Normal</small></div>
        <button class="boton probar">Probar</button>
        <div class="pregunta"><span>¿Giró hacia adelante?</span><button class="boton si">Sí</button><button class="boton no">No</button></div>
      </div>
      <div class="rueda" data-rueda="derecha">
        <div><b>Rueda derecha</b><small class="estado-rueda">Normal</small></div>
        <button class="boton probar">Probar</button>
        <div class="pregunta"><span>¿Giró hacia adelante?</span><button class="boton si">Sí</button><button class="boton no">No</button></div>
      </div>
      <div class="rueda">
        <div><b>Barredora</b><small>Se mueve 3 segundos de lado a lado</small></div>
        <button class="boton" id="probarBarredora">Probar</button>
      </div>
    </div>
    <div class="seccion">
      <h3>Modo automático</h3>
      <div class="campo"><div><label for="umbral">Distancia para esquivar</label><small>En cm. Más cerca que esto, busca otro camino.</small></div><input type="number" id="umbral" min="10" max="80" inputmode="numeric"></div>
      <div class="campo"><div><label for="giro">Tiempo de giro</label><small>En ms. Ajústalo hasta que gire un cuarto de vuelta.</small></div><input type="number" id="giro" min="150" max="2000" step="50" inputmode="numeric"></div>
    </div>
    <form class="seccion formulario" id="formRed">
      <h3>Internet y MQTT</h3>
      <p>Opcional. Con una red con internet (sirve el hotspot de un celular) el carrito publica su estado en el broker. Tu celular sigue conectado a LimpiaBot.</p>
      <div class="conexiones"><span class="punto" id="estRed">Red: sin configurar</span><span class="punto" id="estMqtt">Broker: desconectado</span><span class="punto" id="estApi">Servidor: sin configurar</span></div>
      <div class="campo"><label for="redNombre">Nombre de la red</label><input class="texto" id="redNombre" maxlength="32" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="Vacío para no usar internet"></div>
      <div class="campo"><label for="redClave">Clave de la red</label><input class="texto" id="redClave" type="password" maxlength="63" autocomplete="off" placeholder="Vacía: mantiene la guardada"></div>
      <div class="dos">
        <div class="campo"><label for="broker">Broker</label><input class="texto" id="broker" maxlength="64" autocapitalize="off" spellcheck="false"></div>
        <div class="campo"><label for="puerto">Puerto</label><input class="texto" id="puerto" type="number" min="1" max="65535" inputmode="numeric"></div>
      </div>
      <div class="campo"><div><label for="topico">Tópico base</label><small>Publica en …estado, …evento y …limpieza. Escucha órdenes en …cmd (auto o parar).</small></div><input class="texto" id="topico" maxlength="64" autocapitalize="off" spellcheck="false"></div>
      <div class="campo"><div><label for="servidor">Servidor (API REST)</label><small>Recibe cada limpieza al terminar. Ej.: http://192.168.1.50:5000</small></div><input class="texto" id="servidor" maxlength="80" autocapitalize="off" spellcheck="false" inputmode="url" placeholder="Vacío para no enviar"></div>
      <button class="boton guardar" type="submit">Guardar y conectar</button>
    </form>
  </section>
</div>
<div id="mensaje" role="status"></div>

<script>
const $ = id => document.getElementById(id);
const MODOS = { DETENIDO: 'Detenido', AUTOMATICO: 'Limpieza automática', MANUAL: 'Manual' };
let datos = null, ultimo = 0;

function avisar(texto) {
  $('mensaje').textContent = texto;
  $('mensaje').classList.add('visible');
  clearTimeout(avisar.t);
  avisar.t = setTimeout(() => $('mensaje').classList.remove('visible'), 3000);
}

async function pedir(ruta, opciones) {
  const control = new AbortController();
  const espera = setTimeout(() => control.abort(), 2000);
  try {
    return await (await fetch(ruta, { ...opciones, cache: 'no-store', signal: control.signal })).json();
  } finally {
    clearTimeout(espera);
  }
}

async function ordenar(orden, callado) {
  try {
    const r = await pedir('/cmd', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: 'c=' + encodeURIComponent(orden) });
    if (!r.ok && !callado) avisar(r.mensaje);
    if (!callado) consultar();
  } catch (e) {
    if (!callado) avisar('El carrito no respondió. Revisa que sigas en la red LimpiaBot.');
  }
}

async function consultar() {
  clearTimeout(consultar.t);
  try {
    mostrar(await pedir('/estado'));
    ultimo = Date.now();
  } catch (e) {
    // sin respuesta: lo muestra el indicador de conexión
  }
  consultar.t = setTimeout(consultar, document.hidden ? 3000 : 400);
}

setInterval(() => {
  const vivo = Date.now() - ultimo < 2500;
  $('conexion').className = vivo ? 'ok' : '';
  $('conexion').textContent = vivo ? 'Conectado' : 'Sin conexión';
}, 1000);

// Sonar: el largo y el color del sector dicen qué tan lejos está lo que ve el sensor al frente
function sector(a1, a2, r) {
  const p = (a, rr) => [160 + rr * Math.cos(a * Math.PI / 180), 176 - rr * Math.sin(a * Math.PI / 180)];
  const [x1, y1] = p(a1, 26), [x2, y2] = p(a1, r), [x3, y3] = p(a2, r), [x4, y4] = p(a2, 26);
  return `M${x1},${y1} L${x2},${y2} A${r},${r} 0 0 0 ${x3},${y3} L${x4},${y4} A26,26 0 0 1 ${x1},${y1}Z`;
}
function colorDe(d, umbral) {
  if (d < umbral) return '#e0444e';
  if (d < umbral * 2) return '#e79a00';
  return '#13a58f';
}
function dibujarSonar(d, umbral) {
  const r = 26 + Math.min(d, 150) / 150 * 112;
  $('sectores').innerHTML = `<path class="sector" d="${sector(62, 118, r)}" fill="${colorDe(d, umbral)}" fill-opacity=".85"/>`;
  $('t1').textContent = d >= 400 ? 'libre' : d + ' cm';
}

function bateria(caja, volt, pct) {
  const conectada = volt >= 1;   // menos de 1 V: el divisor no está conectado
  caja.querySelector('b').textContent = conectada ? volt.toLocaleString('es-CL', { minimumFractionDigits: 1 }) + ' V · ' + pct + ' %' : 'sin medir';
  caja.querySelector('i').style.width = (conectada ? pct : 0) + '%';
  caja.className = 'bateria' + (!conectada ? '' : pct < 20 ? ' baja' : pct < 40 ? ' media' : '');
}

function mostrar(e) {
  const primera = !datos;
  datos = e;
  $('estado').dataset.modo = e.modo;
  $('modo').textContent = MODOS[e.modo];
  $('accion').textContent = e.accion;
  dibujarSonar(e.distancia, e.umbral);
  bateria($('batMotores'), e.volt_motores, e.pct_motores);
  bateria($('batServo'), e.volt_servo, e.pct_servo);
  $('esquivados').textContent = e.esquivados;
  $('tiempo').textContent = Math.floor(e.segundos / 60) + ':' + String(e.segundos % 60).padStart(2, '0');

  const auto = e.modo === 'AUTOMATICO', manual = e.modo === 'MANUAL';
  $('etiquetaTiempo').textContent = auto ? 'limpiando' : 'última limpieza';
  $('principal').textContent = auto ? 'Detener' : 'Iniciar limpieza';
  $('principal').dataset.orden = auto ? 'parar' : 'auto';
  $('principal').classList.toggle('detener', auto);
  $('avisoManual').style.display = manual ? 'none' : 'flex';
  document.querySelectorAll('[data-mover]').forEach(b => b.disabled = !manual);

  document.querySelectorAll('[data-rueda]').forEach(r => {
    const inv = r.dataset.rueda === 'izquierda' ? e.inv_izq : e.inv_der;
    const etiqueta = r.querySelector('.estado-rueda');
    etiqueta.textContent = inv ? 'Invertida' : 'Normal';
    etiqueta.classList.toggle('inv', inv);
  });
  if (primera) {
    $('umbral').value = e.umbral;
    $('giro').value = e.giro;
    $('redNombre').value = e.red_nombre;
    $('broker').value = e.broker;
    $('puerto').value = e.puerto;
    $('topico').value = e.topico;
    $('servidor').value = e.servidor;
  }
  // Sin internet el carrito no sabe la hora: se la pasa el celular para que el registro quede con fecha
  if (!e.hora && !horaEnviada) {
    horaEnviada = true;
    ordenar('hora=' + Math.floor(Date.now() / 1000), true);
  }
  const red = $('estRed'), mqtt = $('estMqtt');
  red.textContent = 'Red: ' + e.red;
  red.className = 'punto ' + (e.red === 'conectada' ? 'ok' : e.red === 'conectando' ? 'espera' : '');
  mqtt.textContent = 'Broker: ' + (e.mqtt ? 'conectado' : 'desconectado');
  mqtt.className = 'punto ' + (e.mqtt ? 'ok' : '');
  $('estApi').textContent = 'Servidor: ' + e.api;
  $('estApi').className = 'punto ' + (e.api === 'ok' ? 'ok' : e.api.startsWith('error') ? 'espera' : '');
  if (e.ev !== eventosVistos && !$('p-registro').hidden) cargarRegistro();
}

// ---------- Registro ----------
let registro = null, eventosVistos = -1, horaEnviada = false;
const duracion = s => s < 60 ? s + ' s' : Math.round(s / 60) + ' min';

function fila(cuando, titulo, detalle) {
  const li = document.createElement('li');
  const a = document.createElement('span'), b = document.createElement('span');
  a.className = 'cuando';
  a.textContent = cuando;
  b.className = 'que';
  b.textContent = titulo;
  if (detalle) {
    const s = document.createElement('small');
    s.textContent = detalle;
    b.append(s);
  }
  li.append(a, b);
  return li;
}
function llenar(lista, filas, vacio) {
  lista.replaceChildren(...filas);
  if (!filas.length) {
    const li = document.createElement('li');
    li.className = 'vacio';
    li.textContent = vacio;
    lista.append(li);
  }
}

async function cargarRegistro() {
  try {
    const r = await pedir('/registro');
    registro = r;
    eventosVistos = datos ? datos.ev : -1;
    $('totLimpiezas').textContent = r.total_limpiezas;
    $('totTiempo').textContent = Math.round(r.total_segundos / 60) + ' min';
    $('totEsquivados').textContent = r.total_esquivados;
    llenar($('limpiezas'), r.limpiezas.map(l =>
      fila(l.inicio, duracion(l.segundos) + ' · ' + l.esquivados + (l.esquivados === 1 ? ' obstáculo' : ' obstáculos'), 'Terminó: ' + l.fin)),
      'Todavía no hay limpiezas. Presiona «Iniciar limpieza».');
    llenar($('eventos'), r.eventos.map(e => fila(e.hora, e.texto)), 'Sin eventos.');
  } catch (e) {
    avisar('No se pudo leer el registro.');
  }
}

$('csv').onclick = () => {
  if (!registro) return;
  const lineas = ['inicio;duracion_segundos;obstaculos;fin', ...registro.limpiezas.map(l => [l.inicio, l.segundos, l.esquivados, l.fin].join(';'))];
  const enlace = document.createElement('a');
  enlace.href = URL.createObjectURL(new Blob(['\ufeff' + lineas.join('\r\n')], { type: 'text/csv' }));
  enlace.download = 'limpiabot-registro.csv';
  enlace.click();
  URL.revokeObjectURL(enlace.href);
};

// Borrar pide un segundo toque para no hacerlo sin querer
$('borrar').onclick = async () => {
  const b = $('borrar');
  if (!b.classList.contains('seguro')) {
    b.classList.add('seguro');
    b.textContent = 'Toca otra vez para borrar';
    setTimeout(() => { b.classList.remove('seguro'); b.textContent = 'Borrar registro'; }, 3000);
    return;
  }
  b.classList.remove('seguro');
  b.textContent = 'Borrar registro';
  await ordenar('borrar');
  cargarRegistro();
};

$('formRed').onsubmit = async ev => {
  ev.preventDefault();
  if ($('redNombre').value.includes('|')) return avisar('El nombre de la red no puede tener «|».');
  await ordenar('servidor=' + $('servidor').value.trim(), true);
  await ordenar('broker=' + $('broker').value.trim() + ':' + ($('puerto').value || 1883) + '|' + $('topico').value.trim(), true);
  const clave = $('redClave').value;
  await ordenar('red=' + $('redNombre').value.trim() + (clave ? '|' + clave : ''));
  $('redClave').value = '';
  avisar($('redNombre').value.trim() ? 'Guardado. Conectando a ' + $('redNombre').value.trim() + '…' : 'Guardado. Internet desactivado.');
};

// Manual: la orden se repite mientras se mantiene la flecha; el carrito se detiene si deja de llegar
let repetir = null, activo = null;
function empezar(direccion, boton) {
  if (!datos || datos.modo !== 'MANUAL') return avisar('Primero activa el modo manual');
  soltar();
  activo = boton;
  boton.classList.add('activo');
  ordenar('mover=' + direccion, true);
  repetir = setInterval(() => ordenar('mover=' + direccion, true), 200);
}
function soltar() {
  if (!repetir) return;
  clearInterval(repetir);
  repetir = null;
  activo.classList.remove('activo');
  ordenar('mover=parado', true);
}
document.querySelectorAll('[data-mover]').forEach(b => {
  b.addEventListener('pointerdown', ev => { ev.preventDefault(); b.setPointerCapture(ev.pointerId); empezar(b.dataset.mover, b); });
  ['pointerup', 'pointercancel', 'lostpointercapture'].forEach(n => b.addEventListener(n, soltar));
});
const TECLAS = { ArrowUp: 'adelante', ArrowDown: 'atras', ArrowLeft: 'izquierda', ArrowRight: 'derecha' };
addEventListener('keydown', ev => {
  const dir = TECLAS[ev.key];
  if (!dir || ev.repeat || ev.target.tagName === 'INPUT') return;
  ev.preventDefault();
  empezar(dir, document.querySelector(`[data-mover=${dir}]`));
});
addEventListener('keyup', ev => TECLAS[ev.key] && soltar());
addEventListener('blur', soltar);

document.querySelectorAll('[data-orden]').forEach(b => b.onclick = () => { soltar(); ordenar(b.dataset.orden); });

// Revisar ruedas: probar, preguntar si giró hacia adelante y corregir si no
$('probarBarredora').onclick = () => ordenar('probar=barredora');
document.querySelectorAll('[data-rueda]').forEach(r => {
  const lado = r.dataset.rueda, pregunta = r.querySelector('.pregunta');
  r.querySelector('.probar').onclick = async () => {
    await ordenar('probar=' + lado);
    setTimeout(() => pregunta.classList.add('visible'), 1100);
  };
  r.querySelector('.si').onclick = () => pregunta.classList.remove('visible');
  r.querySelector('.no').onclick = () => {
    const inv = lado === 'izquierda' ? datos.inv_izq : datos.inv_der;
    ordenar(`invertir=${lado}:${inv ? 0 : 1}`);
    pregunta.classList.remove('visible');
    avisar('Rueda ' + lado + ' corregida. Pruébala de nuevo.');
  };
});

document.querySelectorAll('[role=tab]').forEach(t => t.onclick = () => {
  document.querySelectorAll('[role=tab]').forEach(o => o.setAttribute('aria-selected', o === t));
  document.querySelectorAll('[role=tabpanel]').forEach(p => p.hidden = p.id !== t.getAttribute('aria-controls'));
  if (t.id === 'tab-registro') cargarRegistro();
});
$('umbral').onchange = () => ordenar('umbral=' + $('umbral').value);
$('giro').onchange = () => ordenar('giro=' + $('giro').value);

consultar();
</script>
</body>
</html>
)HTML";
