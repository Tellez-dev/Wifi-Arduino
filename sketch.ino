// ESTACION EMISORA: flotador del tanque (interruptor) -> MQTT -> espera confirmacion
// ESP32 en Wokwi. Libreria: PubSubClient (Nick O'Leary).
#include <WiFi.h>
#include <PubSubClient.h>
#include <esp_system.h>

// Cambie solo el texto entre comillas: codigo breve y unico (menos de 20 caracteres, sin espacios).
// Debe ser IGUAL en emisor y receptor.
#define GRUPO "g7-tanque-m7q2"

const char* WIFI_SSID  = "Wokwi-GUEST";
const char* WIFI_CLAVE = "";
const int   WIFI_CANAL = 6;
const char* BROKER     = "broker.hivemq.com";
const uint16_t PUERTO  = 1883;

const int PIN_FLOTADOR  = 27;   // terminal central del interruptor; terminal 1 a GND
const int PIN_LED_VERDE = 25;   // confirmacion recibida (resistencia 330 ohm)
const unsigned long ESPERA_CONF_MS = 5000;

// Contacto a GND (LOW) = nivel bajo; contacto libre (HIGH, pull-up) = nivel normal
const char* ESTADO_BAJO   = "NIVEL_BAJO";
const char* ESTADO_NORMAL = "NIVEL_NORMAL";

WiFiClient red;
PubSubClient mqtt(red);

String temaDatos, temaRecibos, idSesion, ultimoMensaje;
unsigned long secuencia = 0;
bool esperandoConf = false;
unsigned long tEnvio = 0;
unsigned long tReintento = 0;

int lecturaCruda, estadoEstable;
unsigned long tCambio = 0;

void alRecibir(char* tema, byte* datos, unsigned int largo) {
  String m;
  for (unsigned int i = 0; i < largo; i++) m += (char)datos[i];
  if (esperandoConf && m == ultimoMensaje) {
    digitalWrite(PIN_LED_VERDE, HIGH);
    esperandoConf = false;
    Serial.print("CONFIRMADO por receptor: ");
    Serial.println(m);
  } else {
    Serial.print("Confirmacion ignorada (no coincide con el ultimo evento): ");
    Serial.println(m);
  }
}

void intentarMqtt() {
  if (mqtt.connected() || millis() - tReintento < 3000) return;
  tReintento = millis();
  String cid = "emisor-" + String(GRUPO) + "-" + String((uint32_t)esp_random(), HEX);
  Serial.print("Conectando a MQTT... ");
  if (mqtt.connect(cid.c_str())) {
    Serial.println("OK");
    mqtt.subscribe(temaRecibos.c_str());
    Serial.print("Escuchando: ");
    Serial.println(temaRecibos);
  } else {
    Serial.print("fallo, rc=");
    Serial.print(mqtt.state());
    Serial.println(". Reintento en 3 s");
  }
}

void publicarEvento(int lectura) {
  if (!mqtt.connected()) {
    Serial.println("MQTT desconectado: evento no enviado");
    return;
  }
  secuencia++;
  const char* estado = (lectura == LOW) ? ESTADO_BAJO : ESTADO_NORMAL;
  ultimoMensaje = idSesion + "|" + String(secuencia) + "|" + estado;
  digitalWrite(PIN_LED_VERDE, LOW);           // el verde se apaga hasta recibir la confirmacion
  if (mqtt.publish(temaDatos.c_str(), ultimoMensaje.c_str())) {
    Serial.print("TX: ");
    Serial.println(ultimoMensaje);
    esperandoConf = true;
    tEnvio = millis();
  } else {
    Serial.println("Fallo al publicar");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_FLOTADOR, INPUT_PULLUP);
  pinMode(PIN_LED_VERDE, OUTPUT);
  digitalWrite(PIN_LED_VERDE, LOW);

  temaDatos   = String("poligran/s7/") + GRUPO + "/nivel";
  temaRecibos = String("poligran/s7/") + GRUPO + "/recibos";
  char buf[16];
  snprintf(buf, sizeof(buf), "TX-%08x", (uint32_t)esp_random());
  idSesion = String(buf);

  Serial.print("Conectando a Wi-Fi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_CLAVE, WIFI_CANAL);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
    if (millis() - t0 > 10000) {            // reintenta cada 10 s
      Serial.println();
      Serial.print("Reintentando, estado=");
      Serial.println(WiFi.status());
      WiFi.disconnect();
      delay(500);
      WiFi.begin(WIFI_SSID, WIFI_CLAVE, WIFI_CANAL);
      t0 = millis();
    }
  }
  Serial.println();
  Serial.print("IP local: ");
  Serial.println(WiFi.localIP());
  Serial.print("Sesion: ");
  Serial.println(idSesion);

  mqtt.setServer(BROKER, PUERTO);
  mqtt.setCallback(alRecibir);

  // Posicion inicial como referencia: el primer mensaje se produce al cambiarla
  lecturaCruda = estadoEstable = digitalRead(PIN_FLOTADOR);
}

void loop() {
  intentarMqtt();
  mqtt.loop();

  // Antirrebote de 50 ms
  int lectura = digitalRead(PIN_FLOTADOR);
  if (lectura != lecturaCruda) {
    lecturaCruda = lectura;
    tCambio = millis();
  }
  if (millis() - tCambio > 50 && lecturaCruda != estadoEstable) {
    estadoEstable = lecturaCruda;
    publicarEvento(estadoEstable);
  }

  if (esperandoConf && millis() - tEnvio > ESPERA_CONF_MS) {
    esperandoConf = false;
    Serial.println("Sin confirmacion a los 5 s");
  }
}
