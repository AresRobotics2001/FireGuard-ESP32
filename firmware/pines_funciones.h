#ifndef PINES_FUNCIONES_H
#define PINES_FUNCIONES_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"
#include "secrets.h"

// =========================================================
// ASIGNACIÓN DE PINES - ESP32-S (38 PINES)
// =========================================================
namespace Pins {
    // Sensores
    constexpr int FLAMA = 18;           // Entrada digital
    constexpr int GAS = 34;             // Entrada analógica (ADC1_CH6)
    constexpr int LM35 = 35;            // Entrada analógica (ADC1_CH7)

    // Botones (Interrupciones)
    constexpr int BOTON_ACTIVACION = 13;
    constexpr int BOTON_PARO = 19;

    // Actuadores
    constexpr int EXTRACTOR = 26;
    constexpr int VALVULA = 27;
    constexpr int BUZZER = 14;
    constexpr int LED_EMERGENCIA = 32;
}

// =========================================================
// CLASE: SENSORES
// =========================================================
class SensorManager {
private:
    unsigned long ultimoMuestreo;

public:
    int nivelHumo;
    float temperatura;
    bool fuegoDetectado;

    SensorManager() : ultimoMuestreo(0), nivelHumo(0), temperatura(0.0f), fuegoDetectado(false) {}

    void inicializar() {
        pinMode(Pins::FLAMA, INPUT);
        pinMode(Pins::GAS, INPUT);
        pinMode(Pins::LM35, INPUT);
    }

    void actualizar(unsigned long tiempoActual) {
        if (tiempoActual - ultimoMuestreo >= Config::INTERVALO_MUESTREO_MS) {
            ultimoMuestreo = tiempoActual;

            fuegoDetectado = (digitalRead(Pins::FLAMA) == HIGH);
            nivelHumo = analogRead(Pins::GAS);

            int rawLM35 = analogRead(Pins::LM35);
            float voltaje = (rawLM35 / 4095.0f) * 3.3f;
            temperatura = voltaje * 100.0f;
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

    void parpadearAlerta(unsigned long tiempoActual, unsigned long intervalo = Config::INTERVALO_PARPADEO_MS) {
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

public:
    MqttManager() : client(espClient), ultimoEnvio(0) {}

    void inicializar(MQTT_CALLBACK_SIGNATURE) {
        ultimoEnvio = 0;

        Serial.print("\n[WIFI] Conectando a: ");
        Serial.println(WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        while (WiFi.status() != WL_CONNECTED) {
            delay(500); // Retraso aceptable exclusivo de la configuración inicial
            Serial.print(".");
        }

        Serial.println("\n[WIFI] ¡Conectado con éxito!");
        Serial.print("[WIFI] IP Asignada: ");
        Serial.println(WiFi.localIP());

        client.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
        client.setCallback(callback);
    }

    void asegurarConexion() {
        while (!client.connected()) {
            Serial.print("[MQTT] Intentando conectar al Broker... ");
            String clientId = "ESP32S-Cliente-" + String(random(0xffff), HEX);

            if (client.connect(clientId.c_str())) {
                Serial.println("¡Conectado exitosamente!");
                client.subscribe(Config::TOPICO_CONTROL);
                Serial.printf("[MQTT] Suscrito al tópico: %s\n", Config::TOPICO_CONTROL);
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
        if (tiempoActual - ultimoEnvio >= Config::INTERVALO_TELEMETRIA_MS) {
            ultimoEnvio = tiempoActual;

            if (client.connected()) {
                char payload[150];
                snprintf(payload, sizeof(payload),
                         "{\"temperatura\":%.2f,\"humo\":%d,\"fuego\":%s,\"manual\":%s}",
                         temp, humo, fuego ? "true" : "false", manual ? "true" : "false");

                client.publish(Config::TOPICO_TELEMETRIA, payload);
                Serial.print("[MQTT Envíos] Payload publicado: ");
                Serial.println(payload);
            }
        }
    }
};

#endif
