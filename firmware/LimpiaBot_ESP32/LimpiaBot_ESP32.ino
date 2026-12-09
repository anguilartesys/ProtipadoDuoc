// Codigo por Antulio Guilarte. Clase de Prototipado.
//
// Carrito aspiradora autónomo con ESP32. La aspiradora va amarrada atrás y se enciende con su
// propio botón; este programa mueve el carrito, esquiva obstáculos y registra cada limpieza.
//
// Cómo funciona:
// - El ESP32 crea la red Wi-Fi "LimpiaBot" (clave limpiabot2026). Al conectarse, el celular abre
//   el panel; si no, se entra a http://192.168.4.1
// - Automático: avanza con el sensor mirando al frente. Si algo queda cerca, frena, retrocede un
//   poco y gira sobre su eje hasta que el sensor ve camino libre. Cada cierto tiempo gira un poco
//   al azar para no repetir siempre el mismo camino.
// - Barredora: el servo mueve la escobilla de un lado a otro mientras limpia o se maneja en manual.
// - Manual: flechas del panel. Se mueve mientras se mantiene la flecha y no avanza contra algo
//   que esté a menos de 15 cm.
// - Al encender queda detenido: parte solo cuando se presiona "Iniciar" en el panel.
// - Registro: cada limpieza (inicio, duración, obstáculos esquivados y por qué terminó) queda
//   guardada aunque se apague. La bitácora de eventos se guarda solo mientras está encendido.
// - MQTT (opcional): con una red con internet configurada en Ajustes, publica estado, eventos y
//   limpiezas en el broker, y acepta las órdenes "auto" y "parar". Sin internet funciona igual.
// - Servidor (opcional): al terminar cada limpieza la envía con un POST a la API REST del
//   servidor de LimpiaBot (Flask), que la guarda en su base de datos.
// - Si una rueda gira al revés, se corrige en Ajustes sin cambiar cables.
// - Baterías: mide la de 9 V (motores) y las 4 AA (barredora) con un divisor de resistencias y
//   muestra el voltaje y el porcentaje en el panel. Avisa en la bitácora cuando quedan bajas.
//
// Conexiones (ver la guía "Conexiones carrito ESP32"):
//   L298N IN1 D27, IN2 D26 (motor izquierdo) · IN3 D25, IN4 D33 (motor derecho)
//   Servo de la barredora D4 · Sensor Trig D19 · Echo D18 (con divisor de resistencias)
//   Batería 9 V: + → 2k → 1k → D34 → 1k → GND · Pilas AA: + → 2k → D35 → 1k → GND
//
// Bibliotecas: ESP32Servo (Kevin Harrington) y PubSubClient (Nick O'Leary).
// Placa: ESP32 Dev Module. El panel (HTML, CSS y JavaScript) está en pagina.h.

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ESP32Servo.h>
#include <PubSubClient.h>
#include <HTTPClient.h>
#include <time.h>
#include <sys/time.h>
#include "pagina.h"

const int PIN_IN1 = 27, PIN_IN2 = 26;   // motor izquierdo
const int PIN_IN3 = 25, PIN_IN4 = 33;   // motor derecho
const int PIN_SERVO = 4;
const int PIN_TRIG = 19;
const int PIN_ECHO = 18;
const int PIN_LED = 2;
const int PIN_BAT_MOTORES = 34, PIN_BAT_SERVO = 35;   // solo lectura; sirven con el Wi-Fi encendido

// Divisor = (resistencia de arriba + resistencia de abajo) / resistencia de abajo.
// 9 V: 3k arriba (2k + 1k) y 1k abajo = 4. AA: 2k arriba y 1k abajo = 3. Si usan otras, se cambia aquí.
const float DIVISOR_MOTORES = 4.0, DIVISOR_SERVO = 3.0;
// Voltaje con la batería vacía y llena. Bajo el vacío los motores o el servo ya no tienen fuerza.
const float VACIA_MOTORES = 7.0, LLENA_MOTORES = 9.0;
const float VACIA_SERVO = 4.6, LLENA_SERVO = 6.0;

const int BARREDORA_A = 40, BARREDORA_B = 140, BARREDORA_CENTRO = 90;   // grados del servo
const unsigned long CADA_BARRIDA = 350;      // ms en ir de un lado al otro
const int TOPE_MANUAL = 15;                  // cm: en manual no avanza más cerca que esto
const unsigned long HOMBRE_MUERTO = 500;     // ms sin orden del panel y el manual se detiene
const unsigned long CADA_MEDICION = 70;      // el HC-SR04 necesita unos 60 ms entre mediciones
const char* ZONA_HORARIA = "<-04>4<-03>,M9.1.6/24,M4.1.6/24";   // Chile continental

enum Modo { DETENIDO, AUTOMATICO, MANUAL };
enum Paso { AVANZAR, FRENAR, RETROCEDER, BUSCAR, GIRAR };
const char* NOMBRE_MODO[] = { "DETENIDO", "AUTOMATICO", "MANUAL" };

Modo modo = DETENIDO;
Paso paso = AVANZAR;
unsigned long tPaso = 0, tMedicion = 0, tOrden = 0, tPrueba = 0, tRecto = 0, tInicio = 0, tEscape = 0, tBarredora = 0, tBaterias = 0;
String orden = "parado", probando = "", accion = "Detenido";
int giro = 0;                      // -1 izquierda, 1 derecha
unsigned long duracionGiro = 0, duracionRecto = 0;

int distancia = 400;               // última medición, en cm
int cercanos = 0, libres = 0, esquivados = 0;
int distanciaAntes = 0;            // para notar si avanza sin acercarse a nada: está atascado
unsigned long tSinAvance = 0;
int anguloBarredora = -1;
float voltMotores = 0, voltServo = 0;
bool avisoMotores = false, avisoServo = false;   // ya se avisó que está baja

// ajustes guardados
bool invertirIzq = false, invertirDer = false;
int umbral = 25;                   // cm: más cerca que esto, esquiva
int giro90 = 450;                  // ms que tarda en girar unos 90° sobre su eje
String redNombre = "", redClave = "", broker = "broker.hivemq.com", topico = "duocuc/siy6122/limpiabot/";
String servidor = "";              // ej. http://192.168.1.50:5000 (vacío: no envía)
String claveApi = "";              // la misma CLAVE_API del servidor, si tiene
String estadoApi = "sin configurar";
int puerto = 1883;

// registro: limpiezas guardadas en memoria permanente; bitácora solo mientras está encendido
struct Limpieza { char inicio[12]; uint32_t segundos; uint16_t esquivados; char fin[28]; };
const int MAX_LIMPIEZAS = 10, MAX_EVENTOS = 30;
Limpieza limpiezas[MAX_LIMPIEZAS];
int nLimpiezas = 0;
uint32_t totalLimpiezas = 0, totalSegundos = 0, totalEsquivados = 0;
String inicioActual = "";
int esquivadosAlInicio = 0;
uint32_t duracionUltima = 0;      // segundos de la última limpieza, para mostrarla al detenerse

struct Evento { String hora; String texto; };
Evento eventos[MAX_EVENTOS];
unsigned long nEventos = 0, publicados = 0;

WebServer web(80);
DNSServer dns;
Servo servo;
Preferences memoria;
WiFiClient clienteRed;
PubSubClient mqtt(clienteRed);
unsigned long tRed = 0, tBroker = 0, tPublicado = 0;
bool horaPedida = false;

String estadoJson();
void enviarAlServidor(String json);


bool horaValida() {
  return time(nullptr) > 1700000000;
}

String hora() {
  char texto[24];
  if (horaValida()) {
    time_t t = time(nullptr);
    strftime(texto, sizeof(texto), "%d/%m %H:%M", localtime(&t));
  } else {
    unsigned long s = millis() / 1000;
    snprintf(texto, sizeof(texto), "+%lu:%02lu", s / 60, s % 60);   // sin hora: minutos desde que se encendió
  }
  return texto;
}

void evento(String texto) {
  eventos[nEventos % MAX_EVENTOS] = { hora(), texto };
  nEventos++;
  Serial.println(texto);
}

// 1 adelante, -1 atrás, 0 detenido
void motores(int izq, int der) {
  if (invertirIzq) izq = -izq;
  if (invertirDer) der = -der;
  digitalWrite(PIN_IN1, izq == 1);
  digitalWrite(PIN_IN2, izq == -1);
  digitalWrite(PIN_IN3, der == 1);
  digitalWrite(PIN_IN4, der == -1);
}

int medir() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long us = pulseIn(PIN_ECHO, HIGH, 25000);   // sin eco en 25 ms: no hay nada en 4 m
  return us == 0 ? 400 : us / 58;
}

void cambiarPaso(Paso nuevo) {
  paso = nuevo;
  tPaso = millis();
}

// ---------- Limpiezas ----------
void iniciarAutomatico() {
  if (modo == AUTOMATICO) return;
  modo = AUTOMATICO;
  cercanos = 0;
  tRecto = tInicio = tSinAvance = millis();
  duracionRecto = random(6000, 12000);
  inicioActual = hora();
  esquivadosAlInicio = esquivados;
  cambiarPaso(AVANZAR);
  evento("Inicio de limpieza");
}

void terminarLimpieza(String motivo) {
  if (modo != AUTOMATICO) return;
  Limpieza& l = limpiezas[nLimpiezas % MAX_LIMPIEZAS];
  strlcpy(l.inicio, inicioActual.c_str(), sizeof(l.inicio));
  strlcpy(l.fin, motivo.c_str(), sizeof(l.fin));
  l.segundos = duracionUltima = (millis() - tInicio) / 1000;
  l.esquivados = esquivados - esquivadosAlInicio;
  nLimpiezas++;
  totalLimpiezas++;
  totalSegundos += l.segundos;
  totalEsquivados += l.esquivados;
  memoria.putBytes("limpiezas", limpiezas, sizeof(limpiezas));
  memoria.putInt("n_limpiezas", nLimpiezas);
  memoria.putUInt("t_limpiezas", totalLimpiezas);
  memoria.putUInt("t_segundos", totalSegundos);
  memoria.putUInt("t_esquivados", totalEsquivados);
  evento("Fin de limpieza: " + String(l.segundos / 60) + " min " + String(l.segundos % 60) + " s, " + String(l.esquivados) + " obstáculos (" + motivo + ")");

  String j = "{\"robot\":\"lb01\",\"inicio\":\"" + String(l.inicio) + "\",\"segundos\":" + String(l.segundos) +
             ",\"esquivados\":" + String(l.esquivados) + ",\"fin\":\"" + motivo + "\",\"volt_motores\":" + String(voltMotores, 1) +
             ",\"volt_servo\":" + String(voltServo, 1) + "}";
  if (mqtt.connected()) mqtt.publish((topico + "limpieza").c_str(), j.c_str());
  enviarAlServidor(j);
}

// POST a la API REST. Se llama con los motores ya detenidos, porque espera la respuesta (hasta 3 s).
void enviarAlServidor(String json) {
  if (servidor == "" || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.setTimeout(3000);
  http.begin(servidor + "/api/limpiezas");
  http.addHeader("Content-Type", "application/json");
  if (claveApi != "") http.addHeader("X-Clave", claveApi);
  int codigo = http.POST(json);
  http.end();
  estadoApi = codigo == 201 ? "ok" : "error " + String(codigo);
  evento(codigo == 201 ? "Limpieza enviada al servidor" : "El servidor no recibió la limpieza (" + String(codigo) + ")");
}

void detener(String motivo) {
  motores(0, 0);
  terminarLimpieza(motivo);
  modo = DETENIDO;
  accion = "Detenido";
}

// Automático: una pequeña máquina de pasos que nunca usa delay(), así el panel siempre responde.
void automatico(bool medicionNueva) {
  unsigned long ahora = millis();
  unsigned long enPaso = ahora - tPaso;

  if (paso == AVANZAR) {
    motores(1, 1);
    accion = "Avanzando";
    // dos mediciones seguidas cerca: así un eco suelto no lo hace frenar
    if (medicionNueva) {
      cercanos = distancia < umbral ? cercanos + 1 : 0;
      if (abs(distancia - distanciaAntes) > 3 || distancia > 300) {
        distanciaAntes = distancia;
        tSinAvance = ahora;
      }
    }
    if (cercanos >= 2) {
      esquivados++;
      evento("Obstáculo a " + String(distancia) + " cm");
      cambiarPaso(FRENAR);
    } else if (ahora - tSinAvance > 2000) {
      // 2 s avanzando y lo de adelante sigue a la misma distancia: algo lo tiene enganchado por el costado
      esquivados++;
      evento("Atascado: retrocede");
      cambiarPaso(FRENAR);
    } else if (ahora - tRecto > duracionRecto) {
      // giro corto al azar para no recorrer siempre la misma línea
      giro = random(2) ? 1 : -1;
      duracionGiro = random(giro90 / 2, giro90);
      cambiarPaso(GIRAR);
    }
  } else if (paso == FRENAR) {
    motores(0, 0);
    accion = "Obstáculo: frenando";
    if (enPaso > 150) cambiarPaso(RETROCEDER);
  } else if (paso == RETROCEDER) {
    motores(-1, -1);
    accion = "Retrocediendo";
    if (enPaso > 350) {
      // si acaba de esquivar algo, sigue hacia el mismo lado: así sale de las esquinas en vez de ir y volver
      if (ahora - tEscape > 4000) giro = random(2) ? 1 : -1;
      libres = 0;
      cambiarPaso(BUSCAR);
    }
  } else if (paso == BUSCAR) {
    // El sensor no se mueve: el carrito gira sobre su eje hasta que deja de ver el obstáculo
    motores(giro, -giro);
    accion = "Buscando camino libre";
    if (medicionNueva) libres = distancia > 2 * umbral ? libres + 1 : 0;
    if (libres >= 2 && enPaso > (unsigned long)giro90 / 3) {
      duracionGiro = giro90 / 2;   // un poco más, para que pase el ancho del carrito
      tEscape = ahora;
      cambiarPaso(GIRAR);
    } else if (enPaso > 4UL * giro90) {
      cambiarPaso(RETROCEDER);     // dio una vuelta completa sin salida: retrocede y prueba otra vez
    }
  } else if (paso == GIRAR) {
    motores(giro, -giro);
    accion = giro < 0 ? "Girando a la izquierda" : "Girando a la derecha";
    if (enPaso > duracionGiro) {
      cercanos = 0;
      tSinAvance = ahora;
      tRecto = ahora;
      duracionRecto = random(6000, 12000);
      cambiarPaso(AVANZAR);
    }
  }
}

void manual() {
  String o = millis() - tOrden < HOMBRE_MUERTO ? orden : "parado";
  bool bloqueado = o == "adelante" && distancia < TOPE_MANUAL;
  if (o == "adelante" && !bloqueado) motores(1, 1);
  else if (o == "atras") motores(-1, -1);
  else if (o == "izquierda") motores(-1, 1);   // gira sobre su eje
  else if (o == "derecha") motores(1, -1);
  else motores(0, 0);

  if (bloqueado) accion = "Bloqueado: algo adelante";
  else if (o == "adelante") accion = "Avanzando";
  else if (o == "atras") accion = "Retrocediendo";
  else if (o == "izquierda") accion = "Girando a la izquierda";
  else if (o == "derecha") accion = "Girando a la derecha";
  else accion = "Esperando una flecha";
}

// El servo mueve la escobilla de un lado a otro; quieto queda al centro
void barredora(bool encendida) {
  if (!encendida) {
    if (anguloBarredora != BARREDORA_CENTRO) servo.write(anguloBarredora = BARREDORA_CENTRO);
    return;
  }
  if (millis() - tBarredora < CADA_BARRIDA) return;
  tBarredora = millis();
  anguloBarredora = anguloBarredora == BARREDORA_A ? BARREDORA_B : BARREDORA_A;
  servo.write(anguloBarredora);
}

// ---------- Baterías ----------
float leerVoltaje(int pin, float divisor) {
  return analogReadMilliVolts(pin) * divisor / 1000.0;
}

int porcentaje(float volt, float vacia, float llena) {
  return constrain((int)((volt - vacia) / (llena - vacia) * 100), 0, 100);
}

// Avisa una vez cuando baja del 20 % y vuelve a avisar solo si antes subió del 30 % (pilas nuevas)
void revisarBateria(String aviso, float volt, float vacia, float llena, bool& avisado) {
  if (volt < 1) return;   // menos de 1 V: el divisor no está conectado
  int p = porcentaje(volt, vacia, llena);
  if (p < 20 && !avisado) {
    avisado = true;
    evento(aviso + ": " + String(volt, 1) + " V");
  } else if (p > 30) {
    avisado = false;
  }
}

void medirBaterias() {
  if (millis() - tBaterias < 500) return;
  bool primera = tBaterias == 0;
  tBaterias = millis();
  float m = leerVoltaje(PIN_BAT_MOTORES, DIVISOR_MOTORES);
  float s = leerVoltaje(PIN_BAT_SERVO, DIVISOR_SERVO);
  // promedio suave: los motores y el servo hacen saltar el voltaje al arrancar
  voltMotores = primera ? m : voltMotores * 0.8 + m * 0.2;
  voltServo = primera ? s : voltServo * 0.8 + s * 0.2;
  revisarBateria("Batería de motores baja", voltMotores, VACIA_MOTORES, LLENA_MOTORES, avisoMotores);
  revisarBateria("Pilas de la barredora bajas", voltServo, VACIA_SERVO, LLENA_SERVO, avisoServo);
  // sin fuerza en los motores ya no puede esquivar bien: termina la limpieza
  if (modo == AUTOMATICO && voltMotores >= 1 && porcentaje(voltMotores, VACIA_MOTORES, LLENA_MOTORES) < 5) detener("batería baja");
}

// ---------- Red con internet y broker MQTT ----------
void conectarRed() {
  if (redNombre == "") {
    WiFi.mode(WIFI_AP);
    return;
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(redNombre.c_str(), redClave.c_str());
  tRed = millis();
}

void alRecibirMqtt(char* tema, byte* datos, unsigned int largo) {
  String texto;
  for (unsigned int i = 0; i < largo; i++) texto += (char)datos[i];
  // Desde internet solo se permite iniciar y detener: manejar a distancia con retardo no es seguro
  String error = "";
  if (texto == "auto") iniciarAutomatico();
  else if (texto == "parar") detener("orden MQTT");
  else error = "Orden no permitida por MQTT: " + texto;
  mqtt.publish((topico + "respuesta").c_str(), error == "" ? "{\"ok\":true}" : ("{\"ok\":false,\"mensaje\":\"" + error + "\"}").c_str());
}

void atenderRed() {
  if (redNombre == "") return;
  unsigned long ahora = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if (ahora - tRed > 30000) {   // reintenta cada 30 s
      WiFi.disconnect();
      conectarRed();
    }
    return;
  }
  if (!horaPedida) {
    configTzTime(ZONA_HORARIA, "pool.ntp.org");
    horaPedida = true;
    evento("Conectado a " + redNombre);
  }

  if (!mqtt.connected()) {
    // Conectarse al broker puede tardar unos segundos sin atender nada más: solo se intenta con el carrito detenido
    if (modo != DETENIDO || ahora - tBroker < 10000) return;
    tBroker = ahora;
    mqtt.setServer(broker.c_str(), puerto);
    String id = "limpiabot-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (!mqtt.connect(id.c_str(), (topico + "conexion").c_str(), 1, true, "{\"online\":false}")) return;
    mqtt.publish((topico + "conexion").c_str(), "{\"online\":true}", true);
    mqtt.subscribe((topico + "cmd").c_str());
    publicados = nEventos;
    evento("Conectado al broker " + broker);
  }
  mqtt.loop();

  if (ahora - tPublicado > 2000) {
    tPublicado = ahora;
    mqtt.publish((topico + "estado").c_str(), estadoJson().c_str(), true);
  }
  while (publicados < nEventos) {
    const Evento& e = eventos[publicados % MAX_EVENTOS];
    mqtt.publish((topico + "evento").c_str(), ("{\"hora\":\"" + e.hora + "\",\"texto\":\"" + e.texto + "\"}").c_str());
    publicados++;
  }
}

// ---------- Órdenes del panel ----------

// Quita comillas y barras para que un texto escrito en el panel no rompa el JSON
String limpio(String texto, unsigned int largo) {
  texto.replace("\"", "");
  texto.replace("\\", "");
  return texto.substring(0, largo);
}

// Devuelve "" si se hizo, o el motivo por el que no se pudo.
String ejecutar(String texto) {
  int igual = texto.indexOf('=');
  String clave = igual < 0 ? texto : texto.substring(0, igual);
  String valor = igual < 0 ? "" : texto.substring(igual + 1);

  if (clave == "auto") {
    iniciarAutomatico();
    return "";
  }
  if (clave == "parar") {
    detener("detenida desde el panel");
    return "";
  }
  if (clave == "manual") {
    detener("cambio a manual");
    modo = MANUAL;
    orden = "parado";
    evento("Modo manual");
    return "";
  }
  if (clave == "mover") {            // el panel la repite cada 200 ms mientras se mantiene la flecha
    if (modo != MANUAL) return "Primero activa el modo manual";
    if (valor != "adelante" && valor != "atras" && valor != "izquierda" && valor != "derecha") valor = "parado";
    orden = valor;
    tOrden = millis();
    return "";
  }
  if (clave == "probar") {           // probar=izquierda o derecha: esa rueda 1 s hacia adelante; probar=barredora: 3 s
    if (modo == AUTOMATICO) return "Detén la limpieza antes de probar";
    detener("");
    probando = valor == "derecha" || valor == "barredora" ? valor : "izquierda";
    tPrueba = millis();
    return "";
  }
  if (clave == "invertir") {         // invertir=izquierda:1
    bool activo = valor.endsWith(":1");
    if (valor.startsWith("izquierda")) invertirIzq = activo;
    else invertirDer = activo;
    memoria.putBool("inv_izq", invertirIzq);
    memoria.putBool("inv_der", invertirDer);
    evento(String("Rueda ") + (valor.startsWith("izquierda") ? "izquierda" : "derecha") + (activo ? " invertida" : " normal"));
    return "";
  }
  if (clave == "umbral") {
    umbral = constrain(valor.toInt(), 10, 80);
    memoria.putInt("umbral", umbral);
    return "";
  }
  if (clave == "giro") {
    giro90 = constrain(valor.toInt(), 150, 2000);
    memoria.putInt("giro", giro90);
    return "";
  }
  if (clave == "hora") {             // sin internet, el panel le pasa la hora del celular
    struct timeval tv = { (time_t)valor.toInt(), 0 };
    settimeofday(&tv, nullptr);
    return "";
  }
  if (clave == "red") {              // red=nombre|clave, o red= vacío para no usar internet
    int barra = valor.indexOf('|');
    String nombre = limpio(barra < 0 ? valor : valor.substring(0, barra), 32);
    // sin clave y con la misma red, se mantiene la clave guardada
    redClave = barra >= 0 ? valor.substring(barra + 1) : (nombre == redNombre ? redClave : "");
    redNombre = nombre;
    memoria.putString("red", redNombre);
    memoria.putString("clave", redClave);
    mqtt.disconnect();
    WiFi.disconnect();
    horaPedida = false;
    conectarRed();
    return "";
  }
  if (clave == "broker") {           // broker=servidor:puerto|tópico base
    int barra = valor.indexOf('|'), dosPuntos = valor.indexOf(':');
    String servidor = barra < 0 ? valor : valor.substring(0, barra);
    if (dosPuntos > 0 && (barra < 0 || dosPuntos < barra)) {
      puerto = constrain(servidor.substring(dosPuntos + 1).toInt(), 1, 65535);
      servidor = servidor.substring(0, dosPuntos);
    }
    broker = limpio(servidor, 64);
    if (barra >= 0) topico = limpio(valor.substring(barra + 1), 64);
    if (!topico.endsWith("/")) topico += "/";
    memoria.putString("broker", broker);
    memoria.putInt("puerto", puerto);
    memoria.putString("topico", topico);
    mqtt.disconnect();
    tBroker = 0;
    return "";
  }
  if (clave == "servidor") {         // servidor=http://equipo:5000|clave
    int barra = valor.indexOf('|');
    servidor = limpio(barra < 0 ? valor : valor.substring(0, barra), 80);
    if (servidor.endsWith("/")) servidor.remove(servidor.length() - 1);
    claveApi = barra < 0 ? claveApi : valor.substring(barra + 1);
    memoria.putString("servidor", servidor);
    memoria.putString("clave_api", claveApi);
    estadoApi = servidor == "" ? "sin configurar" : "sin envíos";
    return "";
  }
  if (clave == "borrar") {
    nLimpiezas = 0;
    totalLimpiezas = totalSegundos = totalEsquivados = 0;
    memoria.putInt("n_limpiezas", 0);
    memoria.putUInt("t_limpiezas", 0);
    memoria.putUInt("t_segundos", 0);
    memoria.putUInt("t_esquivados", 0);
    evento("Registro borrado");
    return "";
  }
  return "Orden desconocida: " + clave;
}

String estadoJson() {
  unsigned long segundos = modo == AUTOMATICO ? (millis() - tInicio) / 1000 : duracionUltima;
  String red = redNombre == "" ? "sin configurar" : (WiFi.status() == WL_CONNECTED ? "conectada" : "conectando");
  return "{\"modo\":\"" + String(NOMBRE_MODO[modo]) + "\",\"accion\":\"" + accion +
         "\",\"distancia\":" + String(distancia) +
         ",\"esquivados\":" + String(esquivados - esquivadosAlInicio) + ",\"segundos\":" + String(segundos) +
         ",\"umbral\":" + String(umbral) + ",\"giro\":" + String(giro90) +
         ",\"inv_izq\":" + (invertirIzq ? "true" : "false") + ",\"inv_der\":" + (invertirDer ? "true" : "false") +
         ",\"volt_motores\":" + String(voltMotores, 1) + ",\"pct_motores\":" + String(porcentaje(voltMotores, VACIA_MOTORES, LLENA_MOTORES)) +
         ",\"volt_servo\":" + String(voltServo, 1) + ",\"pct_servo\":" + String(porcentaje(voltServo, VACIA_SERVO, LLENA_SERVO)) +
         ",\"hora\":\"" + (horaValida() ? hora() : "") + "\",\"ev\":" + String(nEventos) +
         ",\"red_nombre\":\"" + redNombre + "\",\"red\":\"" + red + "\",\"mqtt\":" + (mqtt.connected() ? "true" : "false") +
         ",\"broker\":\"" + broker + "\",\"puerto\":" + String(puerto) + ",\"topico\":\"" + topico + "\",\"servidor\":\"" + servidor + "\",\"api\":\"" + estadoApi + "\"}";
}

// Limpiezas y eventos, el más nuevo primero
String registroJson() {
  String j = "{\"total_limpiezas\":" + String(totalLimpiezas) + ",\"total_segundos\":" + String(totalSegundos) +
             ",\"total_esquivados\":" + String(totalEsquivados) + ",\"limpiezas\":[";
  for (int i = 0; i < min(nLimpiezas, MAX_LIMPIEZAS); i++) {
    const Limpieza& l = limpiezas[(nLimpiezas - 1 - i) % MAX_LIMPIEZAS];
    j += String(i ? "," : "") + "{\"inicio\":\"" + l.inicio + "\",\"segundos\":" + String(l.segundos) +
         ",\"esquivados\":" + String(l.esquivados) + ",\"fin\":\"" + l.fin + "\"}";
  }
  j += "],\"eventos\":[";
  for (unsigned long i = 0; i < min(nEventos, (unsigned long)MAX_EVENTOS); i++) {
    const Evento& e = eventos[(nEventos - 1 - i) % MAX_EVENTOS];
    j += String(i ? "," : "") + "{\"hora\":\"" + e.hora + "\",\"texto\":\"" + e.texto + "\"}";
  }
  return j + "]}";
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  motores(0, 0);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED, OUTPUT);
  randomSeed(esp_random());
  setenv("TZ", ZONA_HORARIA, 1);
  tzset();

  servo.setPeriodHertz(50);
  servo.attach(PIN_SERVO, 500, 2400);
  barredora(false);

  memoria.begin("limpiabot", false);
  invertirIzq = memoria.getBool("inv_izq", false);
  invertirDer = memoria.getBool("inv_der", false);
  umbral = memoria.getInt("umbral", umbral);
  giro90 = memoria.getInt("giro", giro90);
  redNombre = memoria.getString("red", "");
  redClave = memoria.getString("clave", "");
  broker = memoria.getString("broker", broker);
  puerto = memoria.getInt("puerto", puerto);
  topico = memoria.getString("topico", topico);
  servidor = memoria.getString("servidor", "");
  claveApi = memoria.getString("clave_api", "");
  if (servidor != "") estadoApi = "sin envíos";
  nLimpiezas = memoria.getInt("n_limpiezas", 0);
  if (memoria.getBytes("limpiezas", limpiezas, sizeof(limpiezas)) != sizeof(limpiezas)) nLimpiezas = 0;
  totalLimpiezas = memoria.getUInt("t_limpiezas", 0);
  totalSegundos = memoria.getUInt("t_segundos", 0);
  totalEsquivados = memoria.getUInt("t_esquivados", 0);

  conectarRed();
  WiFi.softAP("LimpiaBot", "limpiabot2026");
  dns.start(53, "*", WiFi.softAPIP());   // portal cautivo: cualquier dirección lleva al panel
  mqtt.setBufferSize(1024);
  mqtt.setCallback(alRecibirMqtt);

  web.on("/", []() { web.send_P(200, "text/html; charset=utf-8", PAGINA); });
  web.on("/estado", []() { web.send(200, "application/json", estadoJson()); });
  web.on("/registro", []() { web.send(200, "application/json", registroJson()); });
  web.on("/cmd", HTTP_POST, []() {
    String error = ejecutar(web.arg("c"));
    error.replace("\"", "'");
    web.send(200, "application/json", "{\"ok\":" + String(error == "" ? "true" : "false") + ",\"mensaje\":\"" + error + "\"}");
  });
  web.onNotFound([]() {
    web.sendHeader("Location", "http://192.168.4.1/");
    web.send(302, "text/plain", "");
  });
  web.begin();
  evento("Robot encendido");
  Serial.println("Panel en http://" + WiFi.softAPIP().toString());
}

void loop() {
  dns.processNextRequest();
  web.handleClient();

  unsigned long ahora = millis();
  bool medicionNueva = false;
  if (ahora - tMedicion >= CADA_MEDICION) {   // mide siempre, así el panel muestra la distancia aunque esté detenido
    tMedicion = ahora;
    distancia = medir();
    medicionNueva = true;
  }

  if (probando != "" && ahora - tPrueba < (probando == "barredora" ? 3000 : 1000)) {
    motores(probando == "izquierda" ? 1 : 0, probando == "derecha" ? 1 : 0);
    accion = probando == "barredora" ? "Probando barredora" : "Probando rueda " + probando;
  } else {
    if (probando != "") {
      probando = "";
      motores(0, 0);
      accion = "Detenido";
    }
    if (modo == AUTOMATICO) automatico(medicionNueva);
    else if (modo == MANUAL) manual();
  }
  barredora(modo != DETENIDO || probando == "barredora");
  medirBaterias();
  atenderRed();

  // LED azul: fijo detenido, parpadea en automático, rápido en manual
  digitalWrite(PIN_LED, modo == DETENIDO || (ahora / (modo == MANUAL ? 150 : 500)) % 2);
  delay(1);
}
