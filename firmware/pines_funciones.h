#ifndef PINES_FUNCIONES_H
#define PINES_FUNCIONES_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// =========================================================
// ASIGNACIÓN DE PINES - ESP32-S (38 PINES)
// =========================================================
namespace Pins {
    // Sensores
    const int FLAMA = 18;      // Entrada digital
    const int GAS = 34;        // Entrada analógica (ADC1_CH6)
    const int LM35 = 35;       // Entrada analógica (ADC1_CH7)

    // Botones (Interrupciones)
    const int BOTON_ACTIVACION = 13; 
    const int BOTON_PARO = 19;       

    // Actuadores
    const int EXTRACTOR = 26;   
    const int VALVULA = 27;     
    const int BUZZER = 14;      
    const int LED_EMERGENCIA = 32; 
}

// =========================================================
// CLASE: SENSORES
// =========================================================
class SensorManager {
private:
    unsigned long ultimoMuestreo;
    const unsigned long intervaloMuestreo = 500; // Leer cada 500ms

public:
    int nivelHumo;
    float temperatura;
    bool fuegoDetectado;

    SensorManager() : ultimoMuestreo(0), nivelHumo(0), temperatura(0.0), fuegoDetectado(false) {}

    void inicializar() {
        pinMode(Pins::FLAMA, INPUT);
        pinMode(Pins::GAS, INPUT);
        pinMode(Pins::LM35, INPUT);
    }

    void actualizar(unsigned long tiempoActual) {
        if (tiempoActual - ultimoMuestreo >= intervaloMuestreo) {
            ultimoMuestreo = tiempoActual;

            fuegoDetectado = (digitalRead(Pins::FLAMA) == HIGH); 
            nivelHumo = analogRead(Pins::GAS);

            int rawLM35 = analogRead(Pins::LM35);
            float voltaje = (rawLM35 / 4095.0) * 3.3;
            temperatura = voltaje * 100.0; 
        }
    }
};

// =========================================================
// CLASE: MITIGACIÓN Y ALERTAS
// =========================================================
class AlertaManager {
private:
    unsigned long ultimaAlerta;
    bool estadoBuzzerLed;

public:
    AlertaManager() : ultimaAlerta(0), estadoBuzzerLed(false) {}

    void inicializar() {
        pinMode(Pins::EXTRACTOR, OUTPUT);
        pinMode(Pins::VALVULA, OUTPUT);
        pinMode(Pins::BUZZER, OUTPUT);
        pinMode(Pins::LED_EMERGENCIA, OUTPUT);
        apagarMitigacion();
    }

    void encenderMitigacion() {
        digitalWrite(Pins::EXTRACTOR, HIGH);
        digitalWrite(Pins::VALVULA, LOW);
    }

    void apagarMitigacion() {
        digitalWrite(Pins::EXTRACTOR, LOW);
        digitalWrite(Pins::VALVULA, LOW);
        digitalWrite(Pins::BUZZER, LOW);
        digitalWrite(Pins::LED_EMERGENCIA, LOW);
    }

    void parpadearAlerta(unsigned long tiempoActual, unsigned long intervalo) {
        if (tiempoActual - ultimaAlerta >= intervalo) {
            ultimaAlerta = tiempoActual;
            estadoBuzzerLed = !estadoBuzzerLed;
            digitalWrite(Pins::BUZZER, estadoBuzzerLed);
            digitalWrite(Pins::LED_EMERGENCIA, estadoBuzzerLed);
        }
    }
};

// =========================================================
// CLASE: COMUNICACIÓN MQTT
// =========================================================
class MqttManager {
private:
    WiFiClient espClient;
    PubSubClient client;
    unsigned long ultimoEnvio;
    const unsigned long intervaloEnvio = 2000; // Publicar telemetría cada 2 segundos

    // CREDENCIALES DE RED (Edítalas con tus datos reales)
    const char* ssid = "Insertar nombre ssid";
    const char* password = "Insertar contraseña";
    
    // CONFIGURACIÓN DEL BROKER (La IP de tu PC ejecutando Mosquitto)
    const char* mqtt_server = "IP de la PC aqui"; 
    const int mqtt_port = 1883;

    // TÓPICOS
    const char* TOPICO_TELEMETRIA = "esp32/sistema/datos";
    const char* TOPICO_CONTROL = "esp32/sistema/control";

public:
    MqttManager() : client(espClient), ultimoEnvio(0) {}

    void inicializar(MQTT_CALLBACK_SIGNATURE) {
        ultimoEnvio = 0;
        
        Serial.print("\n[WIFI] Conectando a: ");
        Serial.println(ssid);
        WiFi.begin(ssid, password);
        
        while (WiFi.status() != WL_CONNECTED) {
            delay(500); // Retraso aceptable exclusivo de la configuración inicial
            Serial.print(".");
        }
        
        Serial.println("\n[WIFI] ¡Conectado con éxito!");
        Serial.print("[WIFI] IP Asignada: ");
        Serial.println(WiFi.localIP());

        client.setServer(mqtt_server, mqtt_port);
        client.setCallback(callback);
    }

    void asegurarConexion() {
        while (!client.connected()) {
            Serial.print("[MQTT] Intentando conectar al Broker... ");
            String clientId = "ESP32S-Cliente-" + String(random(0xffff), HEX);
            
            if (client.connect(clientId.c_str())) {
                Serial.println("¡Conectado exitosamente!");
                client.subscribe(TOPICO_CONTROL);
                Serial.printf("[MQTT] Suscrito al tópico: %s\n", TOPICO_CONTROL);
            } else {
                Serial.printf("Falló (Código de error: %d). Reintentando en 2 segundos...\n", client.state());
                delay(2000); 
            }
        }
    }

    void procesar() {
        client.loop();
    }

    void enviarTelemetria(unsigned long tiempoActual, float temp, int humo, bool fuego, bool manual) {
        if (tiempoActual - ultimoEnvio >= intervaloEnvio) {
            ultimoEnvio = tiempoActual;

            if (client.connected()) {
                char payload[150];
                snprintf(payload, sizeof(payload), 
                         "{\"temperatura\":%.2f,\"humo\":%d,\"fuego\":%s,\"manual\":%s}", 
                         temp, humo, fuego ? "true" : "false", manual ? "true" : "false");
                
                client.publish(TOPICO_TELEMETRIA, payload);
                Serial.print("[MQTT Envíos] Payload publicado: ");
                Serial.println(payload);
            }
        }
    }
};

#endif
