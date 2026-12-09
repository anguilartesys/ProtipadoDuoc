import pytest

import app as servidor

LIMPIEZA = {"robot": "lb01", "inicio": "28/11 11:40", "segundos": 300, "esquivados": 21,
            "fin": "detenida desde el panel", "volt_motores": 8.6, "volt_servo": 5.4}


@pytest.fixture
def cliente(tmp_path, monkeypatch):
    monkeypatch.setenv("BASE_DATOS", str(tmp_path / "prueba.db"))
    monkeypatch.delenv("CLAVE_API", raising=False)
    servidor.app.config["TESTING"] = True
    return servidor.app.test_client()


def test_guarda_y_lista_una_limpieza(cliente):
    r = cliente.post("/api/limpiezas", json=LIMPIEZA)
    assert r.status_code == 201
    lista = cliente.get("/api/limpiezas").get_json()
    assert len(lista) == 1
    assert lista[0]["esquivados"] == 21


def test_rechaza_campos_faltantes(cliente):
    r = cliente.post("/api/limpiezas", json={"robot": "lb01"})
    assert r.status_code == 400
    assert "segundos" in r.get_json()["mensaje"]


def test_rechaza_numeros_invalidos(cliente):
    assert cliente.post("/api/limpiezas", json={**LIMPIEZA, "segundos": "mucho"}).status_code == 400
    assert cliente.post("/api/limpiezas", json={**LIMPIEZA, "esquivados": -1}).status_code == 400


def test_rechaza_cuerpo_que_no_es_json(cliente):
    assert cliente.post("/api/limpiezas", data="hola").status_code == 400


def test_pide_clave_si_esta_configurada(cliente, monkeypatch):
    monkeypatch.setenv("CLAVE_API", "secreta")
    assert cliente.post("/api/limpiezas", json=LIMPIEZA).status_code == 401
    assert cliente.post("/api/limpiezas", json=LIMPIEZA, headers={"X-Clave": "secreta"}).status_code == 201


def test_resumen_calcula_obstaculos_por_minuto(cliente):
    cliente.post("/api/limpiezas", json=LIMPIEZA)
    cliente.post("/api/limpiezas", json={**LIMPIEZA, "segundos": 60, "esquivados": 3, "fin": "Atascado: retrocede"})
    r = cliente.get("/api/resumen").get_json()
    assert r["limpiezas"] == 2
    assert r["minutos"] == 6.0
    assert r["esquivados_por_minuto"] == 4.0
    assert r["terminadas_por_seguridad"] == 1


def test_filtra_por_robot_y_limita(cliente):
    for robot in ("lb01", "lb02", "lb01"):
        cliente.post("/api/limpiezas", json={**LIMPIEZA, "robot": robot})
    assert len(cliente.get("/api/limpiezas?robot=lb01").get_json()) == 2
    assert len(cliente.get("/api/limpiezas?limite=1").get_json()) == 1


def test_tablero_muestra_las_limpiezas(cliente):
    cliente.post("/api/limpiezas", json=LIMPIEZA)
    html = cliente.get("/").get_data(as_text=True)
    assert "detenida desde el panel" in html
