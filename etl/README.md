# ETL de LimpiaBot: MQTT → Node-RED → Google Sheets → Looker Studio

Node-RED escucha lo que el robot publica en HiveMQ, lo transforma y lo carga como filas en una planilla de Google. Looker Studio lee esa planilla para los gráficos.

| Paso | Qué hace |
|---|---|
| **Extraer** | Se suscribe a `duocuc/siy6122/limpiabot/+`. Solo sigue `limpieza` y `evento`; el `estado` (cada 2 s) y `conexion` se descartan |
| **Transformar** | Agrega fecha y colegio, pasa segundos a minutos, calcula obstáculos por minuto y clasifica el fin: `operación` o `seguridad` (batería baja o atasco, igual que el servidor) |
| **Cargar** | Envía la fila a un Google Apps Script que la agrega en la hoja `Limpiezas` o `Eventos` |

Usa solo nodos que trae Node-RED, sin instalar nada más.

| Archivo | Contenido |
|---|---|
| `flows.json` | Flujo para importar en Node-RED |
| `sheets.gs` | Apps Script de la planilla: recibe las filas y las agrega |
| `docker-compose.yml` y `.env.ejemplo` | Node-RED en Docker con las variables del flujo |
| `probar_etl.js` | Prueba las funciones del flujo y el Apps Script con mensajes de ejemplo |

## 1. Planilla y Apps Script

1. Crear una planilla nueva en Google Sheets (por ejemplo «LimpiaBot - datos»).
2. Extensiones → Apps Script. Borrar lo que trae, pegar `sheets.gs` y cambiar `CLAVE` por una clave propia.
3. Implementar → Nueva implementación → tipo **Aplicación web**. Ejecutar como: **Yo**. Quién tiene acceso: **Cualquier usuario**.
4. Autorizar y copiar la URL que termina en `/exec`. Al abrirla en el navegador debe mostrar `{"ok":true,"servicio":"LimpiaBot ETL"}`.

Las hojas `Limpiezas` y `Eventos` se crean solas con la primera fila que llega.

## 2. Node-RED

Con Docker:

```bash
cd etl
cp .env.ejemplo .env        # completar URL_SHEETS y CLAVE_SHEETS
docker compose up -d        # editor en http://localhost:1880
```

Sin Docker (Node.js 18 o más):

```bash
npm install -g node-red
URL_SHEETS=https://script.google.com/macros/s/XXXX/exec CLAVE_SHEETS=mi-clave node-red
```

En el editor: Menú → **Importar** → elegir `flows.json` → **Implementar**. El nodo MQTT debe quedar en «conectado».

| Variable | Para qué | Por defecto |
|---|---|---|
| `URL_SHEETS` | URL `/exec` del Apps Script | (obligatoria) |
| `CLAVE_SHEETS` | La misma `CLAVE` de `sheets.gs` | (obligatoria) |
| `COLEGIO` | Nombre que va en cada fila | Colegio piloto |
| `ROBOT` | Robot que va en la hoja de eventos | lb01 |
| `ZONA_HORARIA` | Zona para la fecha | America/Santiago |

Si el robot usa otro broker o tópico (Ajustes del panel), cambiarlo en el nodo «Extraer: tópicos del robot».

## 3. Looker Studio

Crear un informe → Agregar datos → **Hojas de cálculo de Google** → la planilla → hoja `Limpiezas`. Gráficos sugeridos: limpiezas por día, minutos limpiados, obstáculos por minuto y limpiezas terminadas por seguridad.

## Prueba

```bash
node etl/probar_etl.js
```

Revisa la estructura del flujo, las transformaciones (300 s y 21 obstáculos dan 5 min y 4,2 por minuto; batería baja es fin por seguridad), los eventos y que el Apps Script rechace otra clave. No necesita Node-RED ni conexión a Google.

## Hojas

**Limpiezas:** Fecha · Colegio · Robot · Inicio · Minutos · Obstáculos · Obst. por min · Fin · Tipo de fin · Resultado · Batería motores (V) · Batería barredora (V)

**Eventos:** Fecha · Colegio · Robot · Hora · Tipo (obstáculo, atasco, batería baja, limpieza, conexión, otro) · Distancia (cm) · Detalle
