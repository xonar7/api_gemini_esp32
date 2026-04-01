/*
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "secrets.h"

// --- CONFIGURACIÓN DE GEMINI ---
const char* endpoint = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=";

void preguntarGemini(String pregunta) {
  // Configurar cliente seguro para HTTPS
  WiFiClientSecure client;
  client.setInsecure(); // Omite la validación del certificado SSL para simplificar
  
  HTTPClient http;
  String url = String(endpoint) + SECRET_API_KEY;
  
  Serial.println("\nEnviando pregunta a Gemini: " + pregunta);
  
  // Iniciar conexión HTTP
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  // >>> SOLUCIÓN AL ERROR -11 (Timeout) <<<
  // Darle a la placa 20 segundos de espera para que Gemini tenga tiempo de redactar respuestas largas
  http.setTimeout(20000); 

  // Construir el payload JSON usando ArduinoJson (Sin límite de tokens)
  JsonDocument doc; 
  doc["contents"][0]["parts"][0]["text"] = pregunta;

  String payload;
  serializeJson(doc, payload);

  // Hacer la petición POST
  int httpResponseCode = http.POST(payload);

  if (httpResponseCode == 200) {
    String response = http.getString();
    
    // Parsear la respuesta JSON de Gemini
    JsonDocument responseDoc;
    DeserializationError error = deserializeJson(responseDoc, response);

    if (!error) {
      // Extraer el texto de forma segura usando .as<String>() para evitar cortes en memoria
      String respuestaTexto = responseDoc["candidates"][0]["content"]["parts"][0]["text"].as<String>();
      
      Serial.println("\n--- Respuesta de Gemini ---");
      Serial.println(respuestaTexto);
      Serial.println("---------------------------");
    } else {
      Serial.print("Error al leer el JSON: ");
      Serial.println(error.c_str());
    }
  } else if (httpResponseCode == 429) {
    // >>> SOLUCIÓN AL ERROR 429 (Cuota excedida) <<<
    Serial.println("\n[ALERTA] Límite de cuota alcanzado (Error 429).");
    Serial.println("Has hecho demasiadas peticiones muy rapido a la capa gratuita. Espera 1 minuto y vuelve a intentar.");
  } else {
    // Cualquier otro error HTTP no contemplado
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
  
  // Retraso de 3 segundos para dar tiempo a que se abra el Monitor Serie de PlatformIO
  delay(3000); 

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
  // --- LOOP PRINCIPAL: Leer del Monitor Serie ---
  if (Serial.available() > 0) {
    String entrada = Serial.readStringUntil('\n');
    entrada.trim(); // Eliminar espacios o saltos de línea extra
    
    if (entrada.length() > 0) {
      preguntarGemini(entrada);
      Serial.println("\nEscribe otra pregunta...");
    }
  }
}
*/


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