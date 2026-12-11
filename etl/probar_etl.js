// Prueba el flujo ETL sin Node-RED ni Google: corre las funciones del flows.json y el Apps Script
// con mensajes de ejemplo.   node etl/probar_etl.js
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const flujo = JSON.parse(fs.readFileSync(path.join(__dirname, "flows.json"), "utf8"));
let fallas = 0;

function revisar(nombre, condicion) {
  console.log((condicion ? "OK    " : "FALLA ") + nombre);
  if (!condicion) fallas++;
}

// ---------- estructura del flujo ----------
const ids = new Set(flujo.map(n => n.id));
const pestana = flujo.find(n => n.type === "tab");
revisar("el flujo tiene una pestaña", !!pestana);
revisar("todas las conexiones apuntan a nodos que existen",
  flujo.every(n => (n.wires || []).every(salida => salida.every(id => ids.has(id)))));
revisar("todos los nodos están en la pestaña", flujo.filter(n => n.z).every(n => n.z === pestana.id));
revisar("el nodo MQTT usa un broker definido", flujo.filter(n => n.type === "mqtt in").every(n => ids.has(n.broker)));
revisar("solo usa nodos que trae Node-RED",
  flujo.every(n => ["tab", "mqtt-broker", "mqtt in", "switch", "function", "http request", "debug", "comment"].includes(n.type)));

// ---------- funciones ----------
const variables = { URL_SHEETS: "https://script.google.com/macros/s/prueba/exec", CLAVE_SHEETS: "clave-prueba", COLEGIO: "Colegio de prueba" };
const avisos = [];
function correr(nombre, msg) {
  const nodo = flujo.find(n => n.type === "function" && n.name === nombre);
  const funcion = new Function("msg", "node", "env", nodo.func);
  return funcion(msg, { warn: t => avisos.push(t) }, { get: k => variables[k] });
}

const ejemplo = { robot: "lb01", inicio: "28/11 11:40", segundos: 300, esquivados: 21,
                  fin: "detenida desde el panel", volt_motores: 8.6, volt_servo: 5.4 };
let r = correr("Transformar limpieza", { topic: "duocuc/siy6122/limpiabot/limpieza", payload: ejemplo });
revisar("limpieza: va a la hoja Limpiezas con la clave y la URL", r.payload.hoja === "Limpiezas" && r.payload.clave === "clave-prueba" && r.url === variables.URL_SHEETS);
revisar("limpieza: 300 s son 5 minutos", r.payload.fila["Minutos"] === 5);
revisar("limpieza: 21 obstáculos en 5 min son 4,2 por minuto", r.payload.fila["Obst. por min"] === 4.2);
revisar("limpieza: detenida desde el panel es Normal · operación", r.payload.fila["Resultado"] === "Normal · operación");
revisar("limpieza: agrega fecha (dd-mm-aaaa) y colegio", /^\d{2}-\d{2}-\d{4}$/.test(r.payload.fila["Fecha"]) && r.payload.fila["Colegio"] === "Colegio de prueba");
revisar("limpieza: guarda las baterías", r.payload.fila["Batería motores (V)"] === 8.6 && r.payload.fila["Batería barredora (V)"] === 5.4);

r = correr("Transformar limpieza", { payload: { ...ejemplo, segundos: 95, esquivados: 3, fin: "batería baja" } });
revisar("limpieza: batería baja es fin por seguridad", r.payload.fila["Tipo de fin"] === "seguridad" && r.payload.fila["Resultado"] === "Alerta · seguridad");
revisar("limpieza: 95 s son 1,6 min y 1,9 obstáculos por minuto", r.payload.fila["Minutos"] === 1.6 && r.payload.fila["Obst. por min"] === 1.9);

r = correr("Transformar limpieza", { payload: { ...ejemplo, segundos: 0, esquivados: 0, fin: "" } });
revisar("limpieza: con 0 s no divide por cero", r.payload.fila["Obst. por min"] === 0 && r.payload.fila["Fin"] === "sin motivo");

revisar("limpieza: sin datos se descarta", correr("Transformar limpieza", { payload: { robot: "lb01" } }) === null);
revisar("limpieza: texto que no es JSON se descarta", correr("Transformar limpieza", { payload: "hola" }) === null);

const eventos = [
  ["Obstáculo a 18 cm", "obstáculo", 18],
  ["Atascado: retrocede", "atasco", ""],
  ["Batería de motores baja", "batería baja", ""],
  ["Pilas de la barredora bajas", "batería baja", ""],
  ["Inicio de limpieza", "limpieza", ""],
  ["Fin de limpieza: 1 min 35 s, 3 obstáculos (batería baja)", "limpieza", ""],
  ["Conectado al broker broker.hivemq.com", "conexión", ""],
  ["Robot encendido", "otro", ""]
];
for (const [texto, tipo, cm] of eventos) {
  r = correr("Transformar evento", { payload: { hora: "11/12 10:15", texto } });
  revisar(`evento «${texto}» es ${tipo}`, r.payload.hoja === "Eventos" && r.payload.fila["Tipo"] === tipo && r.payload.fila["Distancia (cm)"] === cm);
}
revisar("evento: sin texto se descarta", correr("Transformar evento", { payload: { hora: "10:00" } }) === null);

r = correr("Seguir la redirección de Google", { statusCode: 302, headers: { location: "https://script.googleusercontent.com/echo?x=1" }, payload: "<html>" });
revisar("respuesta: con 302 va a buscar la respuesta con GET", r[0] && r[0].url === "https://script.googleusercontent.com/echo?x=1" && r[1] === null);
r = correr("Seguir la redirección de Google", { statusCode: 200, payload: "{}" });
revisar("respuesta: con 200 pasa directo", r[0] === null && r[1]);

// ---------- Apps Script ----------
const hojas = {};
const contexto = {
  SpreadsheetApp: { getActiveSpreadsheet: () => ({
    getSheetByName: n => hojas[n],
    insertSheet: n => (hojas[n] = { filas: [], getLastRow() { return this.filas.length; }, appendRow(f) { this.filas.push(f); } })
  }) },
  LockService: { getScriptLock: () => ({ waitLock() {}, releaseLock() {} }) },
  ContentService: { MimeType: { JSON: "json" }, createTextOutput: t => ({ setMimeType: () => JSON.parse(t) }) }
};
vm.createContext(contexto);
vm.runInContext(fs.readFileSync(path.join(__dirname, "sheets.gs"), "utf8").replace('"cambia-esta-clave"', '"clave-prueba"'), contexto);
const enviar = cuerpo => contexto.doPost({ postData: { contents: typeof cuerpo === "string" ? cuerpo : JSON.stringify(cuerpo) } });

const fila = correr("Transformar limpieza", { payload: ejemplo }).payload;
revisar("Apps Script: guarda la limpieza", enviar(fila).ok === true);
revisar("Apps Script: crea la hoja con encabezados", hojas.Limpiezas.filas[0][0] === "Fecha" && hojas.Limpiezas.filas.length === 2);
revisar("Apps Script: la fila queda en el orden de las columnas", hojas.Limpiezas.filas[1][4] === 5 && hojas.Limpiezas.filas[1][9] === "Normal · operación");
enviar(correr("Transformar evento", { payload: { hora: "11/12 10:15", texto: "Obstáculo a 18 cm" } }).payload);
revisar("Apps Script: guarda el evento en su hoja", hojas.Eventos.filas.length === 2 && hojas.Eventos.filas[1][5] === 18);
revisar("Apps Script: rechaza otra clave", enviar({ ...fila, clave: "otra" }).ok === false && hojas.Limpiezas.filas.length === 2);
revisar("Apps Script: rechaza una hoja que no existe", enviar({ ...fila, hoja: "Otra" }).ok === false);
revisar("Apps Script: rechaza JSON inválido", enviar("no es json").ok === false);

console.log(fallas ? `\n${fallas} prueba(s) fallaron` : "\nTodas las pruebas pasaron");
process.exit(fallas ? 1 : 0);
