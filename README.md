# LimpiaBot

Robot de limpieza autónomo para pasillos de colegio. Proyecto de SIY6122 Problemáticas Globales y Prototipado, Duoc UC.

Equipo: Antulio Guilarte, Manolo, Ignacio y Rodrigo.

## Qué hace

- Recorre el lugar solo, con un sensor ultrasónico al frente. Si algo queda a menos de 25 cm, frena, retrocede y gira hasta encontrar camino libre.
- Un servo mueve un escobillón de lado a lado mientras limpia. Atrás lleva una aspiradora de auto de 5 V.
- Se maneja desde el celular: el ESP32 crea la red Wi-Fi `LimpiaBot` y sirve un panel en `http://192.168.4.1` con modo automático, manual (4 flechas), registro y ajustes.
- Mide la batería de los motores (9 V) y la de la barredora (4 AA). Termina la limpieza si la de los motores se agota.
- Cada limpieza terminada se envía por API REST al servidor, que la guarda y la muestra en un tablero. El estado en vivo se publica por MQTT (HiveMQ).

![Panel del robot](docs/panel-robot.png)

## Arquitectura

```
                 Wi-Fi LimpiaBot (192.168.4.1)
  Celular  ───────────────────────────────►  ESP32 (robot)
  panel local                                 │  sensor HC-SR04, L298N, servo, baterías
                                              │
                         Wi-Fi con internet   │
                 ┌────────────────────────────┴───────────────────────┐
                 │ MQTT 1883                                          │ HTTP POST /api/limpiezas
                 ▼                                                    ▼
         broker.hivemq.com                                   Servidor Flask (Docker)
  estado · evento · limpieza · conexion                      SQLite + tablero web
  cmd (auto / parar) ◄── supervisión remota                  GET /api/limpiezas, /api/resumen
```

La seguridad (frenar, esquivar, detenerse) la decide el ESP32 aunque no haya internet. La red solo agrega historial y supervisión.

## Estructura

| Carpeta | Contenido |
|---|---|
| `firmware/LimpiaBot_ESP32` | Programa del ESP32 (Arduino). `pagina.h` es el panel web, generado desde `firmware/panel.html` |
| `servidor` | API REST en Python Flask, tablero web, pruebas y `Dockerfile` |
| `simulacion` | Prueba del firmware en el PC con una sala virtual, sin el robot |
| `etl` | Flujo ETL en Node-RED: MQTT → Google Sheets → Looker Studio. Ver `etl/README.md` |
| `.github/workflows/pipeline.yml` | Pipeline DevOps |
| `docs` | Capturas |

## Firmware

Placa **ESP32 Dev Module**. Bibliotecas: **ESP32Servo** (Kevin Harrington) y **PubSubClient** (Nick O'Leary).

| Pieza | Pin ESP32 |
|---|---|
| L298N IN1, IN2 (motor izquierdo) | D27, D26 |
| L298N IN3, IN4 (motor derecho) | D25, D33 |
| Servo del escobillón | D4 |
| HC-SR04 Trig / Echo (Echo con divisor 1k/2k) | D19 / D18 |
| Batería 9 V (divisor 3k/1k) | D34 |
| Pilas AA (divisor 2k/1k) | D35 |

Para cargar: abrir `firmware/LimpiaBot_ESP32/LimpiaBot_ESP32.ino` en el IDE de Arduino y presionar Subir. Si no conecta, mantener presionado BOOT hasta que aparezca `Connecting...`.

En el panel, **Ajustes → Internet y MQTT** se configura la red con internet, el broker y la dirección del servidor.

## Servidor (API REST)

```bash
cd servidor
pip install -r requirements.txt
python app.py                     # http://localhost:5000
```

Con Docker, usando la imagen que publica el pipeline:

```bash
docker run -d -p 5000:5000 -v limpiabot:/datos -e CLAVE_API=una-clave ghcr.io/anguilartesys/limpiabot-servidor:latest
```

| Método y ruta | Qué hace | Respuesta |
|---|---|---|
| `POST /api/limpiezas` | El robot envía una limpieza terminada | `201` guardada · `400` datos inválidos · `401` clave incorrecta |
| `GET /api/limpiezas?robot=lb01&limite=50` | Historial, la más nueva primero | `200` lista JSON |
| `GET /api/resumen` | Totales, obstáculos por minuto y limpiezas terminadas por seguridad | `200` JSON |
| `GET /api/salud` | Revisa que el servidor esté arriba | `200` |
| `GET /` | Tablero web con el historial | HTML |

Ejemplo del JSON que envía el robot:

```json
{ "robot": "lb01", "inicio": "28/11 11:40", "segundos": 300, "esquivados": 21,
  "fin": "detenida desde el panel", "volt_motores": 8.6, "volt_servo": 5.4 }
```

Si se define `CLAVE_API`, el robot debe enviarla en el encabezado `X-Clave` (se configura en el panel).

![Tablero del servidor](docs/tablero-servidor.png)

## Pipeline DevOps

Cada push corre `.github/workflows/pipeline.yml`:

1. **probar-servidor**: revisa el estilo con ruff y corre las 8 pruebas de la API con pytest.
2. **simular-firmware**: compila el firmware para PC y lo prueba en la sala virtual: automático, las 4 flechas, hombre muerto, bloqueo ante pared, órdenes y ajustes. Después corre 10 recorridos de 5 minutos y guarda `corridas.csv`.
3. **compilar-firmware**: compila para el ESP32 con arduino-cli y guarda el `.bin` listo para cargar.
4. **publicar-servidor**: si todo lo anterior pasó y el cambio está en `main`, arma la imagen Docker y la publica en `ghcr.io`.

## Pruebas

```bash
cd servidor && pytest -v                                   # API
cd simulacion && g++ -std=gnu++17 -O1 -I. -o simular simular.cpp && ./simular
cd simulacion && ./corridas.sh                             # 10 recorridos de 5 min
```

Resultado de las 10 corridas (sala de 4 x 3 m con una caja al medio):

| Corrida | Obstáculos esquivados | Roces | Cobertura |
|---|---|---|---|
| 1 | 40 | 1 | 59,8 % |
| 2 | 53 | 0 | 51,2 % |
| 3 | 52 | 2 | 50,9 % |
| 4 | 62 | 1 | 44,7 % |
| 5 | 54 | 0 | 35,4 % |
| 6 | 55 | 0 | 43,3 % |
| 7 | 38 | 0 | 57,4 % |
| 8 | 51 | 1 | 52,6 % |
| 9 | 69 | 0 | 38,5 % |
| 10 | 34 | 0 | 54,0 % |

Codigo por Antulio Guilarte. Clase de Prototipado.
