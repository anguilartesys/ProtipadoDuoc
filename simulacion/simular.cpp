// Codigo por Antulio Guilarte. Clase de Prototipado.
//
// Prueba del firmware en el PC, sin el robot: compila LimpiaBot_ESP32.ino con versiones mínimas de
// las bibliotecas del ESP32 (los .h de esta carpeta) y lo pone en una sala virtual de 4 x 3 m con
// una caja al medio. Revisa el modo automático, el manual y las órdenes, y termina con error si
// algo no se cumple. La usa el pipeline en cada cambio.
//
// Compilar y correr:  g++ -std=gnu++17 -O1 -I. -o simular simular.cpp && ./simular
// Otra semilla:       SEMILLA=7 ./simular

#include "Arduino.h"
#include "WiFi.h"
#include <cmath>
#include <set>

unsigned long ms = 0;
int pines[64];
int anguloServo = 90;
SerialT Serial;
WiFiT WiFi;
EspT ESP;

unsigned long millis() { return ms; }
void delay(unsigned long d) { ms += d; }
void delayMicroseconds(unsigned) {}
void pinMode(int, int) {}
void digitalWrite(int p, int v) { pines[p] = v; }
int digitalRead(int p) { return pines[p]; }
long random(long m) { return rand() % m; }
long random(long a, long b) { return a + rand() % (b - a); }
void randomSeed(unsigned long s) { srand(s); }
uint32_t esp_random() { return getenv("SEMILLA") ? atoi(getenv("SEMILLA")) : 42; }
uint32_t analogReadMilliVolts(int p) { return p == 34 ? 2150 : 1800; }   // 8,6 V y 5,4 V con los divisores

// Sala de 400 x 300 cm con una caja de 60 x 60 cm al medio
double rx = 60, ry = 60, rumbo = 0.3;
bool dentro(double x, double y) {
  if (x < 0 || y < 0 || x > 400 || y > 300) return false;
  return !(x > 180 && x < 240 && y > 120 && y < 180);
}
double rayo(double angulo) {
  for (double d = 0; d < 400; d++)
    if (!dentro(rx + cos(angulo) * (10 + d), ry + sin(angulo) * (10 + d))) return d;
  return 999;
}
// El HC-SR04 ve un cono de unos 25°: devuelve lo más cercano dentro del cono
unsigned long pulseIn(int, int, unsigned long) {
  double d = 999;
  for (int g = -12; g <= 12; g += 3) d = std::min(d, rayo(rumbo + g * M_PI / 180));
  return d >= 400 ? 0 : (unsigned long)(d * 58);
}

#include "../firmware/LimpiaBot_ESP32/LimpiaBot_ESP32.ino"

int fallas = 0;
void revisar(bool ok, const char* que) {
  printf("%s  %s\n", ok ? "OK   " : "FALLA", que);
  if (!ok) fallas++;
}
int sentido(int a, int b) { return pines[a] ? 1 : (pines[b] ? -1 : 0); }
void esperar(int n) { for (int i = 0; i < n; i++) loop(); }

int main() {
  setup();

  // 5 minutos en automático
  int msContacto = 0, roces = 0, cambiosBarredora = 0, ultimo = anguloServo;
  bool tocando = false;
  std::set<int> celdas;
  ejecutar("auto");
  while (ms < 300000) {
    loop();
    int iz = sentido(PIN_IN1, PIN_IN2), de = sentido(PIN_IN3, PIN_IN4);
    double v = 0.025 * (iz + de) / 2;   // 25 cm/s, en cm por ms
    rumbo += (de - iz) * 0.0035;        // gira sobre su eje
    double nx = rx + cos(rumbo) * v, ny = ry + sin(rumbo) * v;
    double s = v > 0 ? 1 : -1, ax = -sin(rumbo) * 9, ay = cos(rumbo) * 9;   // esquinas del frente, 18 cm de ancho
    double fx = nx + cos(rumbo) * 10 * s, fy = ny + sin(rumbo) * 10 * s;
    if (dentro(fx, fy) && dentro(fx + ax, fy + ay) && dentro(fx - ax, fy - ay)) {
      rx = nx;
      ry = ny;
      tocando = false;
    } else if (v != 0) {
      if (!tocando) roces++;
      tocando = true;
      msContacto++;
    }
    if (anguloServo != ultimo) cambiosBarredora++;
    ultimo = anguloServo;
    celdas.insert((int)(rx / 20) * 100 + (int)(ry / 20));
  }
  printf("Automático 5 min: %d obstáculos esquivados, %d roces (%d ms en contacto), cobertura %.1f %%\n",
         esquivados, roces, msContacto, celdas.size() * 100.0 / 291);
  revisar(esquivados > 10, "esquiva obstáculos en automático");
  revisar(msContacto < 5000, "pasa menos de 5 s en contacto con paredes o la caja");
  revisar(celdas.size() > 291 / 3, "recorre más de un tercio de la sala");
  revisar(cambiosBarredora > 100, "la barredora se mueve mientras limpia");

  ejecutar("parar");
  loop();
  revisar(sentido(PIN_IN1, PIN_IN2) == 0 && sentido(PIN_IN3, PIN_IN4) == 0, "parar detiene los motores");
  revisar(anguloServo == BARREDORA_CENTRO, "parar deja la barredora al centro");
  revisar(nLimpiezas == 1 && limpiezas[0].segundos == 300, "la limpieza queda en el registro");

  // Manual: cada flecha
  ejecutar("manual");
  rx = 100; ry = 150; rumbo = 0;
  struct { const char* orden; int izq, der; } flechas[] = {
    { "adelante", 1, 1 }, { "atras", -1, -1 }, { "izquierda", -1, 1 }, { "derecha", 1, -1 } };
  for (auto f : flechas) {
    ejecutar(String("mover=") + f.orden);
    esperar(20);
    char texto[48];
    snprintf(texto, sizeof(texto), "manual: %s mueve bien las dos ruedas", f.orden);
    revisar(sentido(PIN_IN1, PIN_IN2) == f.izq && sentido(PIN_IN3, PIN_IN4) == f.der, texto);
  }
  ejecutar("mover=adelante");
  esperar(700);
  revisar(sentido(PIN_IN1, PIN_IN2) == 0, "manual: se detiene si se suelta la flecha (500 ms)");
  rx = 385; ry = 150; rumbo = 0;
  ejecutar("mover=adelante");
  esperar(200);
  revisar(sentido(PIN_IN1, PIN_IN2) == 0, "manual: no avanza contra una pared a menos de 15 cm");

  // Órdenes y ajustes
  revisar(ejecutar("mover=adelante") == "" && ejecutar("xyz") != "", "rechaza órdenes desconocidas");
  ejecutar("parar");
  revisar(ejecutar("mover=adelante") != "", "no acepta flechas fuera del modo manual");
  invertirIzq = true;
  ejecutar("manual");
  rx = 100;
  ejecutar("mover=adelante");
  esperar(50);
  revisar(pines[PIN_IN1] == 0 && pines[PIN_IN2] == 1, "invertir la rueda izquierda cambia su sentido");
  ejecutar("umbral=500");
  revisar(umbral == 80, "el umbral se limita a 80 cm");
  ejecutar("servidor=http://192.168.1.50:5000/|clave");
  revisar(servidor == "http://192.168.1.50:5000" && claveApi == "clave", "guarda la dirección del servidor");
  revisar(estadoJson().indexOf("\"volt_motores\":8.6") >= 0, "informa el voltaje de la batería de motores");

  printf("\n%s: %d falla(s)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
