#include "pines_funciones.h"

// Instancias de clases
SensorManager sensores;
AlertaManager alertas;
MqttManager comunicacion;

// Banderas volátiles para las interrupciones
volatile bool flag_activacion_manual = false;
volatile bool flag_paro_emergencia = false;

// ISR
void IRAM_ATTR isrActivacion() {
    flag_activacion_manual = true;
    flag_paro_emergencia = false;
}

void IRAM_ATTR isrParo() {
    flag_paro_emergencia = true;
    flag_activacion_manual = false;
}

// Función que recibe los comandos desde el broker MQTT
void callbackMQTT(char* topic, byte* payload, unsigned int length) {
    Serial.print("\n[MQTT] Mensaje recibido en tópico [");
    Serial.print(topic);
    Serial.print("]: ");

    String mensaje = "";
    for (unsigned int i = 0; i < length; i++) {
        mensaje += (char)payload[i];
    }
    Serial.println(mensaje);

    if (mensaje == "ACTIVAR") {
        flag_activacion_manual = true;
        flag_paro_emergencia = false;
        Serial.println("[CONTROL REMOTO] Activación forzada por MQTT.");
    }
    else if (mensaje == "PARO") {
        flag_paro_emergencia = true;
        flag_activacion_manual = false;
        Serial.println("[CONTROL REMOTO] Paro de emergencia activado por MQTT.");
    }
    else if (mensaje == "RESET") {
        flag_paro_emergencia = false;
        flag_activacion_manual = false;
        Serial.println("[CONTROL REMOTO] Sistema reseteado a normal por MQTT.");
    }
}

void setup() {
    Serial.begin(115200);

    // Inicializar componentes locales
    sensores.inicializar();
    alertas.inicializar();

    // Inicializar red y callback MQTT
    comunicacion.inicializar(callbackMQTT);

    // Configuración de interrupciones
    pinMode(Pins::BOTON_ACTIVACION, INPUT_PULLUP);
    pinMode(Pins::BOTON_PARO, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Pins::BOTON_ACTIVACION), isrActivacion, FALLING);
    attachInterrupt(digitalPinToInterrupt(Pins::BOTON_PARO), isrParo, FALLING);

    Serial.println("\n--- Sistema de Seguridad listo y conectado ---");
}

void loop() {
    unsigned long tiempoActual = millis();

    // Mantener conectividad y procesar MQTT entrante
    comunicacion.asegurarConexion();
    comunicacion.procesar();

    // Actualizar sensores
    sensores.actualizar(tiempoActual);

    // Evaluar peligro
    bool peligroDetectado = (sensores.temperatura > Config::UMBRAL_TEMP_C) ||
                            (sensores.nivelHumo > Config::UMBRAL_HUMO) ||
                            sensores.fuegoDetectado;

    // Lógica de control
    if (flag_paro_emergencia) {
        alertas.apagarMitigacion();
        if (!peligroDetectado) {
            flag_paro_emergencia = false;
        }
    }
    else if (peligroDetectado || flag_activacion_manual) {
        alertas.encenderMitigacion();
        alertas.parpadearAlerta(tiempoActual, Config::INTERVALO_PARPADEO_MS);
    }
    else {
        alertas.apagarMitigacion();
    }

    // Publicar telemetría periódica sin bloquear el loop
    comunicacion.enviarTelemetria(tiempoActual, sensores.temperatura, sensores.nivelHumo, sensores.fuegoDetectado, flag_activacion_manual);
}
