#ifndef CONFIG_H
#define CONFIG_H

// =========================================================
// CONFIGURACIÓN GENERAL Y UMBRALES DEL SISTEMA
// =========================================================
namespace Config {
    // Umbrales de detección
    constexpr float UMBRAL_TEMP_C = 50.0f;
    constexpr int UMBRAL_HUMO = 1500;

    // Intervalos de tiempo (ms)
    constexpr unsigned long INTERVALO_MUESTREO_MS = 500;
    constexpr unsigned long INTERVALO_TELEMETRIA_MS = 2000;
    constexpr unsigned long INTERVALO_PARPADEO_MS = 200;

    // Tópicos MQTT
    constexpr const char* TOPICO_TELEMETRIA = "esp32/sistema/datos";
    constexpr const char* TOPICO_CONTROL = "esp32/sistema/control";
}

#endif
