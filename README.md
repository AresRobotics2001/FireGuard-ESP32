# FireGuard-ESP32

Sistema embebido de detección temprana y alarma contra incendios basado en **ESP32-S**, orientado a áreas de riesgo en plantas de procesamiento de derivados porcinos, con control local no bloqueante y supervisión/control remoto mediante **MQTT**.

> **Estado del proyecto:** Versión funcional validada en banco de pruebas con hardware ESP32-S. El proyecto nació como una base técnica y continúa evolucionando mediante una arquitectura más modular, configuración desacoplada y prácticas orientadas a un entorno profesional.

---

## Arquitectura y funcionamiento

El sistema sigue un enfoque de control local en el borde (*edge*) para reaccionar sin depender de la red, complementado con telemetría y comandos remotos sobre Wi-Fi + MQTT[cite: 2]:

* **Percepción:** Lectura de temperatura (**LM35DZ**), gas/humo (**MQ-2**), detección de llama (**IR LM393**) y botones de activación manual y paro de emergencia.
* **Control local:** Lógica no bloqueante basada en `millis()`, interrupciones por hardware y bandas de histéresis para evitar conmutaciones rápidas de los actuadores.
* **Actuación y alertas:** Buzzer, LED rojo de emergencia y un módulo de relé de 2 canales (5 V, 10 A) que representa la extracción de humo (LED verde) y el sistema de aspersores (LED azul).
* **Comunicación IoT (MQTT):** Publicación periódica de telemetría en formato JSON y recepción de comandos remotos (`ACTIVAR`, `PARO`, `RESET`)[cite: 2].

---

## Asignación de pines (ESP32-S)

| Componente / Señal | Pin ESP32-S | Tipo | Función |
| :--- | :--- | :--- | :--- |
| Sensor MQ-2 | GPIO 34 | Entrada analógica | Detección de humo / gases combustibles |
| Sensor LM35DZ | GPIO 35 | Entrada analógica | Medición de temperatura |
| Sensor IR LM393 | GPIO 18 | Entrada digital | Detección de llama |
| Botón de activación | GPIO 13 | Entrada (interrupción) | Activación manual del sistema |
| Botón de paro de emergencia | GPIO 19 | Entrada (interrupción) | Desactivación / paro de emergencia |
| Relé Canal 1 (LED Verde) | GPIO 26 | Salida digital | Simulación de extractor de humo |
| Relé Canal 2 (LED Azul) | GPIO 27 | Salida digital | Simulación de aspersores |
| Buzzer | GPIO 14 | Salida digital | Alarma sonora |
| LED Rojo | GPIO 32 | Salida digital | Alarma visual de emergencia |[cite: 2]

---

## Tópicos MQTT

| Tópico | Dirección | Ejemplo / Comandos | Función |
| :--- | :--- | :--- | :--- |
| `esp32/sistema/datos` | ESP32-S → Broker | `{"temperatura":30.5,"humo":500}` | Telemetría y estado del sistema |
| `esp32/sistema/control` | Broker → ESP32-S | `ACTIVAR`, `PARO`, `RESET` | Control remoto desde cliente MQTT (p. ej., MQTT Explorer) |[cite: 2]

---

## Estructura del repositorio

```text
FireGuard-ESP32/
├── firmware/
│   ├── firmware.ino
│   ├── pines_funciones.h
│   ├── config.h
│   ├── secrets_example.h
│   └── secrets.h          # Ignorado en Git (credenciales locales)
├── docs/                  # Documentación técnica y diagramas del proyecto
├── .gitignore
└── README.md

## Alcance actual y proyección industrial
* **Escalabilidad prevista:** Expansión multizona mediante multiplexación analógica (`CD74HC4067`) y expansores I2C (`PCF8574`), aislamiento galvánico (optoacopladores / relés de estado sólido) hacia contactores de potencia, almacenamiento histórico y dashboard web[cite: 2].
