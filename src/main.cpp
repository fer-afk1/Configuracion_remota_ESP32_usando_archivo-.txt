#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

const char* SSID     = "Megcable_2.4G_BF62";
const char* PASSWORD = "UkmaA64T";

WebServer server(80);

// ── Variables internas que el usuario puede modificar ──
struct Config {
  int    velocidad = 100;
  String modo      = "manual";
  bool   led       = false;
  int    intervalo = 1000;
} cfg;

// ── Parsear JSON ───────────────────────────────────────
bool parsearJSON(const String& body, String& msg) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) { msg = "Error JSON: " + String(err.c_str()); return false; }

  if (doc["velocidad"].is<int>())    cfg.velocidad = doc["velocidad"];
  if (doc["modo"].is<const char*>()) cfg.modo      = doc["modo"].as<String>();
  if (doc["led"].is<bool>())         cfg.led       = doc["led"];
  if (doc["intervalo"].is<int>())    cfg.intervalo = doc["intervalo"];

  msg = "OK JSON\nvelocidad=" + String(cfg.velocidad)
      + "\nmodo="             + cfg.modo
      + "\nled="              + (cfg.led ? "true" : "false")
      + "\nintervalo="        + String(cfg.intervalo) + "ms";
  return true;
}

// ── Parsear TXT clave=valor ────────────────────────────
bool parsearTXT(const String& body, String& msg) {
  int inicio = 0, encontrado = 0;

  while (inicio < (int)body.length()) {
    int fin = body.indexOf('\n', inicio);
    if (fin == -1) fin = body.length();

    String linea = body.substring(inicio, fin);
    linea.trim();

    int sep = linea.indexOf('=');
    if (sep > 0) {
      String clave = linea.substring(0, sep);
      String valor = linea.substring(sep + 1);
      clave.trim(); valor.trim();

      if      (clave == "velocidad") { cfg.velocidad = valor.toInt();                 encontrado++; }
      else if (clave == "modo")      { cfg.modo      = valor;                         encontrado++; }
      else if (clave == "led")       { cfg.led = (valor=="1" || valor=="true");       encontrado++; }
      else if (clave == "intervalo") { cfg.intervalo = valor.toInt();                 encontrado++; }
    }
    inicio = fin + 1;
  }

  if (!encontrado) { msg = "Sin parametros validos"; return false; }

  msg = "OK TXT\nvelocidad=" + String(cfg.velocidad)
      + "\nmodo="            + cfg.modo
      + "\nled="             + (cfg.led ? "1" : "0")
      + "\nintervalo="       + String(cfg.intervalo) + "ms";
  return true;
}

// ── Manejadores de rutas ───────────────────────────────
void handleRoot() {
  File f = SPIFFS.open("/index.html", "r");
  if (!f) { server.send(500, "text/plain", "No se encontro index.html"); return; }
  server.streamFile(f, "text/html");
  f.close();
}

void handleConfigJSON() {
  if (server.method() != HTTP_POST) { server.send(405, "text/plain", "Solo POST"); return; }
  String msg;
  bool ok = parsearJSON(server.arg("plain"), msg);
  server.send(ok ? 200 : 400, "text/plain", msg);
  Serial.println(msg);
}

void handleConfigTXT() {
  if (server.method() != HTTP_POST) { server.send(405, "text/plain", "Solo POST"); return; }
  String msg;
  bool ok = parsearTXT(server.arg("plain"), msg);
  server.send(ok ? 200 : 400, "text/plain", msg);
  Serial.println(msg);
}

void handleEstado() {
  JsonDocument doc;
  doc["velocidad"] = cfg.velocidad;
  doc["modo"]      = cfg.modo;
  doc["led"]       = cfg.led;
  doc["intervalo"] = cfg.intervalo;
  String out;
  serializeJsonPretty(doc, out);
  server.send(200, "application/json", out);
}

// ── Setup ──────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  if (!SPIFFS.begin(true)) {
    Serial.println("Error montando SPIFFS");
    return;
  }
  Serial.println("SPIFFS OK");

  WiFi.begin(SSID, PASSWORD);
  Serial.print("Conectando");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  server.on("/",            HTTP_GET,  handleRoot);
  server.on("/config/json", HTTP_POST, handleConfigJSON);
  server.on("/config/txt",  HTTP_POST, handleConfigTXT);
  server.on("/estado",      HTTP_GET,  handleEstado);
  server.begin();
  Serial.println("Servidor listo");
}

// ── Loop ───────────────────────────────────────────────
void loop() {
  server.handleClient();

  // Usa cfg aquí según tu lógica:
  // digitalWrite(LED_BUILTIN, cfg.led);
  // delay(cfg.intervalo);
}