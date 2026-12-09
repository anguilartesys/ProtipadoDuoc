# Codigo por Antulio Guilarte. Clase de Prototipado.
#
# Servidor de LimpiaBot: recibe por API REST cada limpieza que termina el robot (ESP32),
# la guarda en SQLite y la muestra en un tablero web. También entrega el historial y un
# resumen en JSON para otras aplicaciones (planilla, Looker Studio, otro panel).
#
# Ejecutar:  pip install -r requirements.txt  y luego  python app.py
# Variables: CLAVE_API (si se define, el robot debe enviarla en el encabezado X-Clave)
#            BASE_DATOS (ruta del archivo SQLite, por defecto limpiabot.db)

import os
import sqlite3
from datetime import datetime

from flask import Flask, g, jsonify, render_template, request

app = Flask(__name__, template_folder="plantillas")
FINES_SEGURIDAD = ("atascado", "batería", "bateria")


def base():
    if "db" not in g:
        g.db = sqlite3.connect(os.environ.get("BASE_DATOS", "limpiabot.db"))
        g.db.row_factory = sqlite3.Row
        g.db.execute("""CREATE TABLE IF NOT EXISTS limpiezas (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            robot TEXT NOT NULL,
            inicio TEXT NOT NULL,
            segundos INTEGER NOT NULL,
            esquivados INTEGER NOT NULL,
            fin TEXT NOT NULL,
            volt_motores REAL,
            volt_servo REAL,
            recibida TEXT NOT NULL)""")
    return g.db


@app.teardown_appcontext
def cerrar(_error):
    db = g.pop("db", None)
    if db is not None:
        db.close()


def clave_valida():
    clave = os.environ.get("CLAVE_API")
    return not clave or request.headers.get("X-Clave") == clave


@app.get("/api/salud")
def salud():
    return jsonify(ok=True)


@app.post("/api/limpiezas")
def recibir_limpieza():
    if not clave_valida():
        return jsonify(ok=False, mensaje="Clave incorrecta"), 401
    limpieza = request.get_json(silent=True)
    if not isinstance(limpieza, dict):
        return jsonify(ok=False, mensaje="Se esperaba un JSON"), 400

    faltan = [campo for campo in ("robot", "inicio", "segundos", "esquivados", "fin") if campo not in limpieza]
    if faltan:
        return jsonify(ok=False, mensaje="Faltan campos: " + ", ".join(faltan)), 400
    try:
        segundos = int(limpieza["segundos"])
        esquivados = int(limpieza["esquivados"])
    except (TypeError, ValueError):
        return jsonify(ok=False, mensaje="segundos y esquivados deben ser números"), 400
    if segundos < 0 or esquivados < 0:
        return jsonify(ok=False, mensaje="segundos y esquivados no pueden ser negativos"), 400

    db = base()
    cursor = db.execute(
        "INSERT INTO limpiezas (robot, inicio, segundos, esquivados, fin, volt_motores, volt_servo, recibida)"
        " VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
        (str(limpieza["robot"])[:32], str(limpieza["inicio"])[:16], segundos, esquivados, str(limpieza["fin"])[:40],
         limpieza.get("volt_motores"), limpieza.get("volt_servo"), datetime.now().isoformat(timespec="seconds")))
    db.commit()
    return jsonify(ok=True, id=cursor.lastrowid), 201


@app.get("/api/limpiezas")
def listar_limpiezas():
    limite = min(request.args.get("limite", 50, type=int), 500)
    robot = request.args.get("robot")
    sql = "SELECT * FROM limpiezas"
    parametros = []
    if robot:
        sql += " WHERE robot = ?"
        parametros.append(robot)
    filas = base().execute(sql + " ORDER BY id DESC LIMIT ?", (*parametros, limite)).fetchall()
    return jsonify([dict(f) for f in filas])


# Lo mismo que hacía el flujo ETL de Node-RED: pasa a minutos, calcula obstáculos por minuto
# y separa las limpiezas que terminaron por un motivo de seguridad.
def resumen_de(filas):
    minutos = sum(f["segundos"] for f in filas) / 60
    esquivados = sum(f["esquivados"] for f in filas)
    seguridad = sum(1 for f in filas if f["fin"].lower().startswith(FINES_SEGURIDAD))
    return {
        "limpiezas": len(filas),
        "minutos": round(minutos, 1),
        "esquivados": esquivados,
        "esquivados_por_minuto": round(esquivados / minutos, 2) if minutos else 0,
        "terminadas_por_seguridad": seguridad,
    }


@app.get("/api/resumen")
def resumen():
    return jsonify(resumen_de(base().execute("SELECT * FROM limpiezas").fetchall()))


@app.get("/")
def tablero():
    filas = base().execute("SELECT * FROM limpiezas ORDER BY id DESC LIMIT 30").fetchall()
    return render_template("tablero.html", filas=filas, resumen=resumen_de(filas))


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=int(os.environ.get("PUERTO", 5000)))
