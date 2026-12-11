// Google Apps Script de la planilla de LimpiaBot.
// Recibe las filas que manda Node-RED y las agrega en la hoja «Limpiezas» o «Eventos».
// Instalación: ver etl/README.md.

const CLAVE = "cambia-esta-clave";   // la misma CLAVE_SHEETS de Node-RED

const COLUMNAS = {
  Limpiezas: ["Fecha", "Colegio", "Robot", "Inicio", "Minutos", "Obstáculos", "Obst. por min", "Fin",
              "Tipo de fin", "Resultado", "Batería motores (V)", "Batería barredora (V)"],
  Eventos: ["Fecha", "Colegio", "Robot", "Hora", "Tipo", "Distancia (cm)", "Detalle"]
};

function doPost(e) {
  let datos;
  try {
    datos = JSON.parse(e.postData.contents);
  } catch (error) {
    return responder({ ok: false, error: "JSON inválido" });
  }
  if (datos.clave !== CLAVE) return responder({ ok: false, error: "clave incorrecta" });

  const columnas = COLUMNAS[datos.hoja];
  if (!columnas || typeof datos.fila !== "object") return responder({ ok: false, error: "hoja o fila inválida" });

  const candado = LockService.getScriptLock();
  candado.waitLock(10000);   // dos filas al mismo tiempo no se pisan
  try {
    const libro = SpreadsheetApp.getActiveSpreadsheet();
    const hoja = libro.getSheetByName(datos.hoja) || libro.insertSheet(datos.hoja);
    if (hoja.getLastRow() === 0) hoja.appendRow(columnas);
    hoja.appendRow(columnas.map(c => datos.fila[c] === undefined ? "" : datos.fila[c]));
  } finally {
    candado.releaseLock();
  }
  return responder({ ok: true, hoja: datos.hoja });
}

// Para revisar en el navegador que la aplicación web está publicada
function doGet() {
  return responder({ ok: true, servicio: "LimpiaBot ETL" });
}

function responder(objeto) {
  return ContentService.createTextOutput(JSON.stringify(objeto)).setMimeType(ContentService.MimeType.JSON);
}
