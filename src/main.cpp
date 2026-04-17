
/*
//SE USA LA API DE GEMINI

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "secrets.h"

// --- CONFIGURACIÓN DE GEMINI ---
const char* endpoint = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=";

// --- VARIABLES GLOBALES PARA CONTROL Y BUFFER ---
unsigned long ultimaPeticion = 0;          
const unsigned long intervaloPeticion = 6000; // Límite de 6 segundos (10 peticiones por minuto)
String inputBuffer = "";                      // Memoria temporal para lo que escribes en el puerto serie

void preguntarGemini(String pregunta) {
  WiFiClientSecure client;
  client.setInsecure(); // Omite validación SSL para simplificar y ahorrar memoria
  
  HTTPClient http;
  String url = String(endpoint) + SECRET_API_KEY;
  
  Serial.println("\nEnviando pregunta a Gemini: " + pregunta);
  
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(20000); // 20 segundos de espera para dar tiempo a la IA de responder

  // Construir el payload JSON
  JsonDocument doc; 
  doc["contents"][0]["parts"][0]["text"] = pregunta;

  String payload;
  serializeJson(doc, payload);

  // Enviar la petición POST
  int httpResponseCode = http.POST(payload);

  if (httpResponseCode == 200) {
    String response = http.getString();
    
    JsonDocument responseDoc;
    DeserializationError error = deserializeJson(responseDoc, response);

    if (!error) {
      String respuestaTexto = responseDoc["candidates"][0]["content"]["parts"][0]["text"].as<String>();
      
      Serial.println("\n--- Respuesta de Gemini ---");
      Serial.println(respuestaTexto);
      Serial.println("---------------------------");
    } else {
      Serial.print("Error al leer el JSON: ");
      Serial.println(error.c_str());
    }
  } else if (httpResponseCode == 429) {
    Serial.println("\n[ALERTA] Límite de cuota alcanzado (Error 429).");
    Serial.println("Espera un momento antes de volver a intentar.");
  } else {
    Serial.print("Error en la solicitud HTTP. Código: ");
    Serial.println(httpResponseCode);
    if (httpResponseCode > 0) {
      Serial.println(http.getString());
    }
  }
  
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(3000); // Tiempo para abrir el Monitor Serie
  
  // --- CONEXIÓN A INTERNET ---
  Serial.print("\nConectando al WiFi: ");
  Serial.println(SECRET_SSID);
  
  WiFi.begin(SECRET_SSID, SECRET_PASS);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nConectado al WiFi!");
  Serial.print("Dirección IP: ");
  Serial.println(WiFi.localIP());
  
  Serial.println("\nEscribe tu pregunta en el Monitor Serie y presiona Enter...");
}

void loop() {
  // --- LOOP PRINCIPAL: Leer del Monitor Serie letra por letra ---
  if (Serial.available() > 0) {
    char c = Serial.read(); 
    
    // Imprimir la letra para hacer "eco local" y poder ver lo que se escribe
    Serial.print(c); 

    // Detectar si se presionó la tecla Enter (salto de línea o retorno de carro)
    if (c == '\n' || c == '\r') {
      
      inputBuffer.trim(); 
      
      if (inputBuffer.length() > 0) {
        Serial.println(); // Salto de línea visual en la consola
        
        unsigned long tiempoActual = millis();

        // Control de límite de tasa (Rate Limiting)
        if (tiempoActual - ultimaPeticion >= intervaloPeticion || ultimaPeticion == 0) {
          
          preguntarGemini(inputBuffer);
          
          ultimaPeticion = millis(); 
          Serial.println("\nEscribe otra pregunta...");
          
        } else {
          unsigned long tiempoRestante = (intervaloPeticion - (tiempoActual - ultimaPeticion)) / 1000;
          Serial.print("\n[INFO] Por favor espera ");
          Serial.print(tiempoRestante);
          Serial.println(" segundos antes de hacer otra consulta.");
          Serial.println("\nEscribe otra pregunta...");
        }
      }
      
      // Vaciar el buffer para la siguiente frase
      inputBuffer = ""; 
      
    } else {
      // Si no es Enter, seguir acumulando las letras en el buffer
      inputBuffer += c; 
    }
  }
}
*/















/*
//SE USA LA API DE anthropic
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "secrets.h"

// --- CONFIGURACIÓN DE ANTHROPIC (Basada en Silo Inteligente v5.3) ---
const char* endpoint = "https://api.anthropic.com/v1/messages";
const char* anthropic_version = "2023-06-01"; // Versión obligatoria

unsigned long ultimaPeticion = 0;          
const unsigned long intervaloPeticion = 5000; 
String inputBuffer = "";                      

void preguntarClaude(String pregunta) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Error: Sin conexión Wi-Fi.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Omite validación SSL para ahorrar recursos
  
  HTTPClient http;
  Serial.println("\nEnviando pregunta a Claude: " + pregunta);
  
  http.begin(client, endpoint);
  
  // Headers configurados según tu implementación funcional
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", SECRET_API_KEY); 
  http.addHeader("anthropic-version", anthropic_version);
  
  http.setTimeout(25000); // Timeout extendido para IA

  // Construcción del JSON usando el modelo Haiku (más estable en ESP32)
  JsonDocument doc; 
  doc["model"] = "claude-3-haiku-20240307"; 
  doc["max_tokens"] = 1024;
  
  // Estructura de mensajes correcta para Anthropic
  JsonArray messages = doc["messages"].to<JsonArray>();
  JsonObject msg1 = messages.add<JsonObject>();
  msg1["role"] = "user";
  msg1["content"] = pregunta;

  String payload;
  serializeJson(doc, payload);

  int httpResponseCode = http.POST(payload);

  if (httpResponseCode == 200) {
    String response = http.getString();
    JsonDocument responseDoc;
    DeserializationError error = deserializeJson(responseDoc, response);

    if (error == DeserializationError::Ok) {
      // Extracción del texto de la respuesta
      String respuestaTexto = responseDoc["content"][0]["text"].as<String>();
      
      Serial.println("\n--- Respuesta de Claude ---");
      Serial.println(respuestaTexto);
      Serial.println("---------------------------");
    } else {
      Serial.println("Error al deserializar JSON de Claude.");
    }
    
  } else {
    Serial.print("Error. Código HTTP: ");
    Serial.println(httpResponseCode);
    Serial.println("Causa: " + http.getString()); // Muestra el error detallado de la API
  }
  
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(3000);
  
  Serial.print("\nConectando al WiFi: ");
  Serial.println(SECRET_SSID);
  WiFi.begin(SECRET_SSID, SECRET_PASS);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n¡Conectado!");
  Serial.println("Escribe tu pregunta para Claude en el Monitor Serie...");
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read(); 
    Serial.print(c); 

    if (c == '\n' || c == '\r') {
      inputBuffer.trim(); 
      if (inputBuffer.length() > 0) {
        unsigned long tiempoActual = millis();
        if (tiempoActual - ultimaPeticion >= intervaloPeticion) {
          preguntarClaude(inputBuffer);
          ultimaPeticion = millis(); 
        } else {
          Serial.print("\n[INFO] Espera ");
          Serial.print((intervaloPeticion - (tiempoActual - ultimaPeticion)) / 1000);
          Serial.println(" segundos...");
        }
      }
      inputBuffer = ""; 
    } else {
      inputBuffer += c; 
    }
  }
}
*/


















/*
 * ============================================================
 * PROYECTO : Silo Inteligente — Edge AI 
 * VERSIÓN  : 5.3 (Final - CLAUDE API + Canvas + ArduinoJson V7)
 * ============================================================
 */

 
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
// #include <ESPmDNS.h> // Eliminado para acceso IP-only
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <esp_task_wdt.h> 
#include <Preferences.h> 
#include "time.h"
#include "secrets.h"

#define WDT_TIMEOUT 30 

// ── ENDPOINT AI (CLAUDE / ANTHROPIC) ──────────────────────
const char* endpoint = "https://api.anthropic.com/v1/messages";

// ── SENSORES ──────────────────────────────────────────────
#define DHTPIN    4
#define DHTTYPE   DHT22
DHT dht(DHTPIN, DHTTYPE);

#define ONE_WIRE_BUS 21
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ── ACTUADORES (SSR) ──────────────────────────────────────
#define RELAY_ON  HIGH   
#define RELAY_OFF LOW    
#define PIN_EXTRACTOR  25   
#define PIN_DESHUMID   26   
#define PIN_ALARMA     27   

// ── SISTEMA Y RED ─────────────────────────────────────────
WebServer server(80);
Preferences pref; 
bool networkReady = false; 

// ── VARIABLES GLOBALES DE ESTADO ─────────────────────────
String productoActual = "";
float  lastTemp = 0.0;
float  lastHum  = -1.0;
String lastDiag = "Iniciando sistema. Esperando conexión a sensores...";
String mesActual = "Desconocido";

bool estadoExtractor = false;
bool estadoDeshum    = false;
bool estadoAlarma    = false;

float limTempMax = 0.0;   
float limTempMin = 0.0;   
float limHumMax  = 0.0;   
float limHumMin  = 0.0;   
bool  limitesRecibidos = false; 
bool  necesitaConsultaIA = false; 

// ── CONTROL DE FALLOS Y TEMPORIZADORES ───────────────────
unsigned long ultimaLecturaValida = 0;
const unsigned long timeoutSensor = 15000; 
bool failsafeActivo = false;

unsigned long timerDS = 0;
unsigned long timerDHT = 0;
const unsigned long intervaloDS = 2000;  
const unsigned long intervaloDHT = 3000; 

const int HIST_CAPACITY = 60;
float histTempArr[HIST_CAPACITY] = {0};
float histHumArr[HIST_CAPACITY]  = {0};
int histCount = 0;
int histHead = 0;
unsigned long timerHist = 0;
const unsigned long intervaloHist = 60000;

// ── HTML EN PROGMEM (EDITORIAL DARK MODE + CANVAS) ───────
const char index_html[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html class="dark" lang="es">
<head>
  <meta charset="utf-8"/><meta content="width=device-width, initial-scale=1.0" name="viewport"/>
  <title>Silo Inteligente - Industrial</title>
  <script src="https://cdn.tailwindcss.com?plugins=forms,container-queries"></script>
  <link href="https://fonts.googleapis.com/css2?family=Manrope:wght@400;600;700;800&family=Inter:wght@400;500;600&family=Material+Symbols+Outlined:wght,FILL@100..700,0..1&display=swap" rel="stylesheet"/>
  <script>
    tailwind.config = {
      darkMode: "class",
      theme: {
        extend: {
          colors: {
            "surface": "#07140b", "surface-container": "#0c2415", "surface-container-low": "#091b0f",
            "primary": "#00ff88", "primary-dim": "#00cc6a", "secondary": "#ff8800", 
            "tertiary": "#afffd1", "on-surface": "#ffffff", "on-surface-variant": "#ffffff",
            "outline": "#ffffff", "outline-variant": "#ffffff", "error": "#ff716c"
          },
          fontFamily: { "headline": ["Manrope"], "body": ["Inter"], "label": ["Inter"] },
          borderRadius: { "DEFAULT": "0.125rem", "lg": "0.25rem", "xl": "0.5rem", "full": "0.75rem" }
        }
      }
    }
  </script>
  <style>
    .material-symbols-outlined { font-variation-settings: 'FILL' 0, 'wght' 400, 'GRAD' 0, 'opsz' 24; }
    .glass-card { background: rgba(12, 36, 21, 0.7); backdrop-filter: blur(12px); border-left: 2px solid #84adff; }
    body { min-height: 100dvh; background-color: #050c07; }
  </style>
</head>
<body class="text-on-background font-body selection:bg-primary/30 selection:text-primary pb-24">
<header class="fixed top-0 w-full z-50 bg-surface/90 backdrop-blur-md flex justify-between items-center px-6 py-4 border-b border-white/5">
  <div class="flex items-center gap-3">
    <span class="material-symbols-outlined text-primary" style="font-variation-settings:'FILL' 1;">sensors</span>
    <h1 class="font-headline font-bold text-xl tracking-tight text-primary">Silo Inteligente</h1>
  </div>
  <div class="flex items-center gap-2">
    <span class="material-symbols-outlined text-outline-variant text-sm">calendar_today</span>
    <span id="val-mes" class="font-label text-xs font-bold uppercase tracking-wider text-outline-variant">--</span>
  </div>
</header>

<main class="pt-24 px-5 max-w-6xl mx-auto grid grid-cols-1 md:grid-cols-12 gap-6 pb-24">
  <!-- AI Diagnosis Section -->
  <section class="surface-container rounded-xl p-5 relative overflow-hidden shadow-xl border border-white md:col-span-6">
    <div class="flex items-center gap-2 mb-3">
      <span class="material-symbols-outlined text-tertiary text-lg" style="font-variation-settings:'FILL' 1;">auto_awesome</span>
      <h2 class="font-headline font-bold text-xs uppercase tracking-widest text-white">Análisis Edge AI</h2>
    </div>
    <div id="diag-text" class="text-white text-base font-medium leading-relaxed">Iniciando sistema...</div>
    <div id="ts-sensor" class="mt-3 text-[10px] text-white font-bold uppercase tracking-wider">Sincronizando...</div>
  </section>

  <!-- Real-time Grid -->
  <div class="grid grid-cols-2 gap-4 md:col-span-6">
    <div class="bg-surface-container-high p-5 rounded-xl border border-white shadow-lg flex flex-col justify-between h-36">
      <div>
        <span class="text-white text-[10px] font-bold uppercase tracking-widest block mb-1">Temperatura</span>
        <span class="material-symbols-outlined text-primary text-xl">device_thermostat</span>
      </div>
      <div class="flex items-baseline gap-1">
        <span id="val-temp" class="font-headline font-extrabold text-4xl text-primary tracking-tighter" style="text-shadow: 0 0 10px rgba(0,255,136,0.4)">--</span>
        <span class="text-primary text-sm font-bold">°C</span>
      </div>
    </div>
    <div class="bg-surface-container-high p-5 rounded-xl border border-white shadow-lg flex flex-col justify-between h-36">
      <div>
        <span class="text-white text-[10px] font-bold uppercase tracking-widest block mb-1">Humedad</span>
        <span class="material-symbols-outlined text-secondary text-xl">humidity_percentage</span>
      </div>
      <div class="flex items-baseline gap-1">
        <span id="val-hum" class="font-headline font-extrabold text-4xl text-secondary tracking-tighter" style="text-shadow: 0 0 10px rgba(255,136,0,0.4)">--</span>
        <span class="text-secondary text-sm font-bold">%</span>
      </div>
    </div>
  </div>

  <!-- Charts Section -->
  <div class="space-y-4 md:col-span-12 md:grid md:grid-cols-2 md:space-y-0 md:gap-6">
    <div class="surface-container p-6 rounded-xl space-y-4 border border-white shadow-md">
      <h3 class="text-sm font-bold text-white uppercase tracking-wider text-center">Tendencia Temperatura</h3>
      <div class="relative h-28 w-full"><svg id="svg-temp" class="w-full h-full overflow-visible" viewbox="0 0 100 50"></svg></div>
    </div>
    <div class="surface-container p-6 rounded-xl space-y-4 border border-white shadow-md">
      <h3 class="text-sm font-bold text-white uppercase tracking-wider text-center">Tendencia Humedad</h3>
      <div class="relative h-28 w-full"><svg id="svg-hum" class="w-full h-full overflow-visible" viewbox="0 0 100 50"></svg></div>
    </div>
  </div>

  <!-- Actuators Section -->
  <section class="space-y-3 md:col-span-4">
    <h3 class="text-xs font-bold text-outline-variant uppercase tracking-[0.2em] px-1">Actuadores</h3>
    <div class="grid grid-cols-3 gap-3">
      <div id="cont-ext" class="surface-container-low rounded-xl p-4 flex flex-col items-center opacity-40 transition-all">
        <span id="icon-ext" class="material-symbols-outlined text-xl mb-1">cyclone</span>
        <span class="text-[9px] font-bold uppercase">Extractor</span>
      </div>
      <div id="cont-des" class="surface-container-low rounded-xl p-4 flex flex-col items-center opacity-40 transition-all">
        <span id="icon-des" class="material-symbols-outlined text-xl mb-1">air_purifier_gen</span>
        <span class="text-[9px] font-bold uppercase">Deshum.</span>
      </div>
      <div id="cont-ala" class="surface-container-low rounded-xl p-4 flex flex-col items-center opacity-40 transition-all">
        <span id="icon-ala" class="material-symbols-outlined text-xl mb-1">notifications_active</span>
        <span class="text-[9px] font-bold uppercase">Alarma</span>
      </div>
    </div>
  </section>

  <!-- NVS Limits Section -->
  <section class="surface-container rounded-xl p-6 md:col-span-4">
    <h3 class="text-xs font-bold text-on-surface-variant uppercase tracking-widest mb-4">Límites Seguros (NVS)</h3>
    <div class="grid grid-cols-2 gap-4">
      <div class="bg-surface p-3 rounded border border-white/5"><span class="text-[8px] text-outline block">T. MÁX</span><span id="val-tmax" class="text-primary font-bold">--</span></div>
      <div class="bg-surface p-3 rounded border border-white/5"><span class="text-[8px] text-outline block">T. MÍN</span><span id="val-tmin" class="text-primary font-bold">--</span></div>
      <div class="bg-surface p-3 rounded border border-white/5"><span class="text-[8px] text-outline block">H. MÁX</span><span id="val-hmax" class="text-secondary font-bold">--</span></div>
      <div class="bg-surface p-3 rounded border border-white/5"><span class="text-[8px] text-outline block">H. MÍN</span><span id="val-hmin" class="text-secondary font-bold">--</span></div>
    </div>
  </section>

  <!-- Config Form -->
  <section class="md:col-span-4 flex flex-col justify-end">
    <form action='/set' method='GET' class="surface-container rounded-xl p-6 border-t-2 border-tertiary">
      <h3 class="text-sm font-bold text-white mb-3">Nuevo Producto</h3>
      <div class="flex gap-2">
        <input name='prod' placeholder='Ej: Trigo seco...' class="flex-1 bg-surface border-none rounded-lg p-3 text-sm text-white placeholder-white/40 focus:ring-1 focus:ring-tertiary">
        <button type="submit" class="bg-secondary text-white rounded-lg p-3 active:scale-95 transition-all"><span class="material-symbols-outlined">send</span></button>
      </div>
    </form>
  </section>

  <!-- Recent Logs -->
  <div class="surface-container rounded-xl overflow-hidden shadow-lg md:col-span-12">
    <div class="px-6 py-4 border-b border-outline-variant/10 bg-surface-container-high/50"><h2 class="text-[10px] font-bold text-on-surface uppercase tracking-widest">Logs de Monitoreo</h2></div>
    <div class="overflow-x-auto"><table class="w-full text-left text-[10px]"><tbody id="log-tbody" class="divide-y divide-outline-variant/5">
      <tr class="h-8"><td class="px-6 py-2 text-outline">--</td><td class="px-6 py-2 font-bold text-primary">--</td><td class="px-6 py-2 font-bold text-secondary">--</td></tr>
      <tr class="h-8"><td class="px-6 py-2 text-outline">--</td><td class="px-6 py-2 font-bold text-primary">--</td><td class="px-6 py-2 font-bold text-secondary">--</td></tr>
      <tr class="h-8"><td class="px-6 py-2 text-outline">--</td><td class="px-6 py-2 font-bold text-primary">--</td><td class="px-6 py-2 font-bold text-secondary">--</td></tr>
      <tr class="h-8"><td class="px-6 py-2 text-outline">--</td><td class="px-6 py-2 font-bold text-primary">--</td><td class="px-6 py-2 font-bold text-secondary">--</td></tr>
      <tr class="h-8"><td class="px-6 py-2 text-outline">--</td><td class="px-6 py-2 font-bold text-primary">--</td><td class="px-6 py-2 font-bold text-secondary">--</td></tr>
    </tbody></table></div>
  </div>
</main>

<nav class="fixed bottom-0 left-0 w-full md:w-[400px] md:left-1/2 md:-translate-x-1/2 md:bottom-6 flex justify-around items-center pb-6 md:pb-3 pt-3 px-4 bg-surface-container/80 backdrop-blur-xl z-50 rounded-t-2xl md:rounded-full border-t md:border border-white/5 md:shadow-2xl">
    <a class="flex flex-col items-center text-primary" href="#"><span class="material-symbols-outlined" style="font-variation-settings:'FILL' 1;">dashboard</span><span class="text-[9px] font-semibold mt-1">NODO</span></a>
    <a class="flex flex-col items-center text-outline" href="#"><span class="material-symbols-outlined">history</span><span class="text-[9px] font-semibold mt-1">HISTORIA</span></a>
    <a class="flex flex-col items-center text-outline" href="#"><span class="material-symbols-outlined">analytics</span><span class="text-[9px] font-semibold mt-1">REPORTES</span></a>
</nav>

<script>
  let logHistory = [];
  function updateSVG(id, data, maxL, minL=0) {
    const el = document.getElementById(id); if(!el || !data) return;
    const count = data.length; const rY = maxL-minL;
    let grid = `
      <line x1="12" y1="0" x2="100" y2="0" stroke="#333" stroke-width="0.5" />
      <line x1="12" y1="20" x2="100" y2="20" stroke="#222" stroke-width="0.3" stroke-dasharray="1,1" />
      <line x1="12" y1="40" x2="100" y2="40" stroke="#333" stroke-width="0.5" />
      <text x="0" y="4" font-size="3.5" fill="#ffffff" font-family="Inter">${maxL}</text>
      <text x="0" y="22" font-size="3.5" fill="#ffffff" font-family="Inter">${((maxL+minL)/2).toFixed(0)}</text>
      <text x="0" y="40" font-size="3.5" fill="#ffffff" font-family="Inter">${minL}</text>
      
      <text x="12" y="48" font-size="3.0" fill="#ffffff" font-family="Inter">-60m</text>
      <text x="56" y="48" font-size="3.0" fill="#ffffff" font-family="Inter" text-anchor="middle">-30m</text>
      <text x="100" y="48" font-size="3.0" fill="#ffffff" font-family="Inter" text-anchor="end">0m</text>
    `;
    let points = '';
    data.forEach((v, i) => {
      let x = 100 - ((count - 1 - i) * (88/59));
      if(x < 12) x = 12;
      let y = 40 - ((Math.min(maxL, Math.max(minL, v)) - minL) / rY) * 40;
      points += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="0.7" class="${id === 'svg-temp' ? 'fill-primary' : 'fill-secondary'}" />`;
    });
    el.innerHTML = grid + points;
  }
  function updateUI(id, isON) {
    const c=document.getElementById('cont-'+id); if(!c) return;
    if (isON) {
      if (id === 'ala') {
        c.className = 'bg-red-500/30 border-2 border-red-400 text-white font-black rounded-xl p-4 flex flex-col items-center transition-all shadow-[0_0_25px_rgba(239,68,68,0.9)] scale-110';
      } else if (id === 'des') {
        c.className = 'bg-orange-500/30 border-2 border-orange-400 text-white font-black rounded-xl p-4 flex flex-col items-center transition-all shadow-[0_0_25px_rgba(249,115,22,0.9)] scale-110';
      } else { // ext
        c.className = 'bg-cyan-500/30 border-2 border-cyan-400 text-white font-black rounded-xl p-4 flex flex-col items-center transition-all shadow-[0_0_25px_rgba(6,182,212,0.9)] scale-110';
      }
    } else {
      c.className = 'surface-container-low border border-white/5 text-white/50 rounded-xl p-4 flex flex-col items-center opacity-50 grayscale transition-all';
    }
  }
  function fetchD() {
    fetch('/datos').then(r=>r.json()).then(d=>{
      document.getElementById('val-temp').innerText=d.temp.toFixed(1);
      document.getElementById('val-hum').innerText=(d.hum < 0 ? 'ERR' : d.hum.toFixed(1));
      document.getElementById('val-mes').innerText=d.mes;
      if(d.limitesRecibidos) {
        document.getElementById('diag-text').innerHTML = `
          <div class="mb-3 p-4 bg-surface-container-high border border-white rounded-xl shadow-lg">
            <div class="text-[10px] uppercase font-bold text-white tracking-widest mb-1">Producto Monitoreado</div>
            <div class="text-lg font-extrabold text-white tracking-tight">${d.producto}</div>
            <div class="flex items-center gap-2 mt-1 text-xs font-bold text-white">
               <span>T: ${d.temp_min}-${d.temp_max}°C</span>
               <span>|</span>
               <span>H: ${d.hum_min}-${d.hum_max}%</span>
            </div>
          </div>
          <div class="text-sm font-medium leading-relaxed pl-1 text-white">${d.diagnostico}</div>
        `;
      } else {
        document.getElementById('diag-text').innerText = d.diagnostico;
      }
      document.getElementById('ts-sensor').innerText='Actualizado: '+(new Date().toLocaleTimeString());
      
      if(d.hist_temp && d.hist_temp.length > 0) {
        updateSVG('svg-temp', d.hist_temp, 50, 0); 
        updateSVG('svg-hum', d.hist_hum, 100, 0);
      }
      updateUI('ext', d.extractor); updateUI('des', d.deshumidificador); updateUI('ala', d.alarma);
      if(d.limitesRecibidos){
        document.getElementById('val-tmax').innerText=d.temp_max+'°C'; document.getElementById('val-tmin').innerText=d.temp_min+'°C';
        document.getElementById('val-hmax').innerText=d.hum_max+'%'; document.getElementById('val-hmin').innerText=d.hum_min+'%';
      }
      
      const timeStr = new Date().toLocaleTimeString();
      const humStr = (d.hum < 0 ? 'ERR' : d.hum.toFixed(1) + '%');
      logHistory.unshift({ t: timeStr, temp: d.temp.toFixed(1)+'°C', hum: humStr });
      if(logHistory.length > 5) logHistory.pop();
      
      const rows = document.querySelectorAll('#log-tbody tr');
      logHistory.forEach((log, i) => {
        rows[i].children[0].innerText = log.t;
        rows[i].children[1].innerText = log.temp;
        rows[i].children[2].innerText = log.hum;
      });
    });
  }
  setInterval(fetchD, 2000); fetchD();
</script>
</body></html>
)rawhtml";


// ── FUNCIONES DE RED Y NVS ────────────────────────────────
void cargarMemoriaNVS() {
  pref.begin("silo", false); 
  productoActual = pref.getString("prod", "Ninguno");
  limTempMax = pref.getFloat("tMax", 0.0);
  limTempMin = pref.getFloat("tMin", 0.0);
  limHumMax  = pref.getFloat("hMax", 0.0);
  limHumMin  = pref.getFloat("hMin", 0.0);
  limitesRecibidos = pref.getBool("limOK", false);
  
  if (limitesRecibidos) {
    lastDiag = "Sistema funcionando tras recuperación de energía.";
  } else {
    lastDiag = "Esperando configuración del producto para iniciar.";
  }
}

void guardarMemoriaNVS() {
  pref.putString("prod", productoActual);
  pref.putFloat("tMax", limTempMax);
  pref.putFloat("tMin", limTempMin);
  pref.putFloat("hMax", limHumMax);
  pref.putFloat("hMin", limHumMin);
  pref.putBool("limOK", limitesRecibidos);
}

void actualizarMes() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;
  if (timeinfo.tm_year + 1900 < 2024) return; 
  char buf[50]; strftime(buf, sizeof(buf), "%B", &timeinfo);
  mesActual = String(buf);
}

// ── ENDPOINTS ────────────────────────────────────────────
void handleRoot() { server.send_P(200, "text/html", index_html); }

void handleDatos() {
  String histT = "[";
  String histH = "[";
  for(int i=0; i<histCount; i++) {
    int idx = (histHead - histCount + i + HIST_CAPACITY) % HIST_CAPACITY;
    histT += String(histTempArr[idx], 1);
    histH += String(histHumArr[idx], 1);
    if(i < histCount - 1) { histT += ","; histH += ","; }
  }
  histT += "]"; histH += "]";

  String json = "{";
  json += "\"hist_temp\":" + histT + ",\"hist_hum\":" + histH + ",";
  json += "\"temp\":" + String(lastTemp, 1) + ",\"hum\":" + String(lastHum, 1) + ",\"mes\":\"" + mesActual + "\",";
  json += "\"producto\":\"" + productoActual + "\",";
  json += "\"extractor\":" + String(estadoExtractor ? "true" : "false") + ",\"deshumidificador\":" + String(estadoDeshum ? "true" : "false") + ",";
  json += "\"alarma\":" + String(estadoAlarma ? "true" : "false") + ",\"failsafe\":" + String(failsafeActivo ? "true" : "false") + ",";
  json += "\"limitesRecibidos\":" + String(limitesRecibidos ? "true" : "false") + ",\"temp_max\":" + String(limTempMax, 1) + ",";
  json += "\"temp_min\":" + String(limTempMin, 1) + ",\"hum_max\":" + String(limHumMax, 1) + ",\"hum_min\":" + String(limHumMin, 1) + ",";
  json += "\"diagnostico\":\"" + lastDiag + "\"}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void handleSet() {
  if (server.hasArg("prod")) {
    productoActual = server.arg("prod");
    lastDiag = "Procesando " + productoActual + " con Claude 3...";
    limitesRecibidos = false; necesitaConsultaIA = true; 
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// ── CONSULTA A CLAUDE (Anthropic API) ────────────────────
void evaluarCondicionesIA() {
  if (WiFi.status() != WL_CONNECTED) { lastDiag = "Error: Sin conexión Wi-Fi."; return; }

  WiFiClientSecure client; client.setInsecure(); HTTPClient http;

  String prompt = "Respuesta técnica ESTRICTA en JSON plano para almacenamiento de: " + productoActual + 
                  ". Ubicación: Cochabamba. Mes: " + mesActual + 
                  ". Responde SOLO un objeto JSON con esta estructura exacta: "
                  "{\"diagnostico\":\"razonamiento breve\",\"temp_max\":num,\"temp_min\":num,\"hum_max\":num,\"hum_min\":num}";

  http.begin(client, endpoint);
  
  // Cabeceras exigidas por Anthropic
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", SECRET_API_KEY);
  http.addHeader("anthropic-version", "2023-06-01");
  http.setTimeout(25000); // 25s por seguridad

  // Estructura JSON para el modelo Claude 3 Haiku
  JsonDocument docReq;
  docReq["model"] = "claude-3-haiku-20240307"; 
  docReq["max_tokens"] = 300;
  docReq["messages"][0]["role"] = "user";
  docReq["messages"][0]["content"] = prompt;
  
  String payload; serializeJson(docReq, payload);

  esp_task_wdt_reset(); 
  int code = http.POST(payload);
  esp_task_wdt_reset(); 

  if (code == 200) {
    String response = http.getString();
    JsonDocument docResp;
    if (deserializeJson(docResp, response) == DeserializationError::Ok) {
        
      if (!docResp["content"].isNull()) { 
        
        String jsonIA = docResp["content"][0]["text"].as<String>();
        
        // Extracción Robusta: Busca el primer y último carácter de un objeto JSON
        int startIdx = jsonIA.indexOf('{');
        int endIdx = jsonIA.lastIndexOf('}');
        
        if (startIdx != -1 && endIdx != -1 && endIdx > startIdx) {
          jsonIA = jsonIA.substring(startIdx, endIdx + 1);
          
          JsonDocument dataIA;
          if (deserializeJson(dataIA, jsonIA) == DeserializationError::Ok) {
            float t_max = dataIA["temp_max"].as<float>(); float t_min = dataIA["temp_min"].as<float>();
            float h_max = dataIA["hum_max"].as<float>();  float h_min = dataIA["hum_min"].as<float>();

            if (t_max > 70.0 || t_min < -20.0 || h_max > 100.0 || h_min < 0.0 || t_max <= t_min) {
              lastDiag = "Error: Límites IA incoherentes.";
            } else {
              lastDiag = dataIA["diagnostico"].as<String>();
              limTempMax = t_max; limTempMin = t_min; limHumMax = h_max; limHumMin = h_min;
              limitesRecibidos = true; guardarMemoriaNVS(); 
            }
          } else { lastDiag = "Error: JSON IA mal formado."; }
        } else { lastDiag = "Error: No se encontró JSON en respuesta."; }
      }
    }
  } else { lastDiag = "Error Anthropic: " + String(code); }
  http.end();
}

// ── SETUP ────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  esp_task_wdt_init(WDT_TIMEOUT, true); esp_task_wdt_add(NULL); 

  pinMode(PIN_EXTRACTOR, OUTPUT); digitalWrite(PIN_EXTRACTOR, RELAY_OFF);
  pinMode(PIN_DESHUMID,  OUTPUT); digitalWrite(PIN_DESHUMID,  RELAY_OFF);
  pinMode(PIN_ALARMA,    OUTPUT); digitalWrite(PIN_ALARMA,    RELAY_OFF);

  cargarMemoriaNVS(); dht.begin(); sensors.begin(); sensors.setWaitForConversion(false); 

  WiFi.setTxPower(WIFI_POWER_11dBm); WiFi.begin(SECRET_SSID, SECRET_PASS);
  ultimaLecturaValida = millis(); 
}

// ── LOOP: Edge Control Real ──────────────────────────────
void loop() {
  esp_task_wdt_reset(); 
  unsigned long t = millis();

  if (WiFi.status() == WL_CONNECTED) {
    if (!networkReady) {
      configTime(-14400, 0, "pool.ntp.org"); actualizarMes();
      server.on("/", handleRoot); server.on("/set", handleSet); server.on("/datos", handleDatos);   
      server.begin(); networkReady = true; 
      Serial.println("IP: " + WiFi.localIP().toString());
      if (limitesRecibidos) {
        lastDiag = "Sistema funcionando tras recuperación de red Wi-Fi.";
      }
    }
  } else {
    if (networkReady) {
      networkReady = false;
      lastDiag = "Falla de RED detectada. El sistema opera en modo Local (Seguro).";
    }
  }
  if (networkReady) server.handleClient();
  if (mesActual == "Desconocido" && networkReady && (t % 5000 < 2000)) actualizarMes();

  if (t - timerDS >= intervaloDS) {
    timerDS = t; sensors.requestTemperatures(); float t_read = sensors.getTempCByIndex(0);
    if (t_read > -100.0 && t_read != 85.0) { lastTemp = t_read; ultimaLecturaValida = t; }
  }

  if (t - timerDHT >= intervaloDHT) {
    timerDHT = t; float h_read = dht.readHumidity();
    Serial.print("[DHT] Lectura raw: "); Serial.println(h_read);
    if (!isnan(h_read)) { 
      lastHum = h_read; ultimaLecturaValida = t; 
      Serial.println("[DHT] OK: Humedad actualizada.");
    } else {
      Serial.println("[DHT] ERROR: No se pudo leer el sensor (NaN). Verifica cableado.");
    }
  }

  if (t - timerHist >= intervaloHist && ultimaLecturaValida > 0) {
    timerHist = t;
    histTempArr[histHead] = lastTemp;
    histHumArr[histHead]  = lastHum;
    histHead = (histHead + 1) % HIST_CAPACITY;
    if (histCount < HIST_CAPACITY) histCount++;
  }

  if (t - ultimaLecturaValida > timeoutSensor) {
    if (!failsafeActivo) { failsafeActivo = true; lastDiag = "¡ERROR CRÍTICO! Sensores perdidos."; }
    estadoExtractor = false; estadoDeshum = false; estadoAlarma = true; 
    digitalWrite(PIN_EXTRACTOR, RELAY_OFF); digitalWrite(PIN_DESHUMID, RELAY_OFF); digitalWrite(PIN_ALARMA, RELAY_ON);
  } else {
    if (failsafeActivo) { failsafeActivo = false; lastDiag = limitesRecibidos ? "Operando normal." : "Esperando producto."; }
    if (limitesRecibidos) {
      if (lastTemp > limTempMax) estadoExtractor = true; else if (lastTemp < (limTempMax - 1.0)) estadoExtractor = false;
      if (lastHum > limHumMax) estadoDeshum = true; else if (lastHum < (limHumMax - 2.0)) estadoDeshum = false;
      if (lastTemp > limTempMax || lastTemp < limTempMin || lastHum > limHumMax || lastHum < limHumMin) estadoAlarma = true; else estadoAlarma = false;

      digitalWrite(PIN_EXTRACTOR, estadoExtractor ? RELAY_ON : RELAY_OFF);
      digitalWrite(PIN_DESHUMID,  estadoDeshum ? RELAY_ON : RELAY_OFF);
      digitalWrite(PIN_ALARMA,    estadoAlarma ? RELAY_ON : RELAY_OFF);
    }
  }

  if (necesitaConsultaIA && networkReady) { evaluarCondicionesIA(); necesitaConsultaIA = false; }
}







