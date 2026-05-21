#  Arduino Phone — Simulador de llamadas con protocolo serie síncrono propio

> Dos Arduino Uno que simulan un sistema telefónico completo: gestión de estados de llamada, marcación por potenciómetro, display LED y comunicación entre dispositivos mediante un protocolo serie síncrono de 4 líneas.

---

##  Descripción general

Este proyecto implementa un **sistema de comunicación telefónica simulada** entre dos Arduino Uno. Cada Arduino actúa como un terminal telefónico independiente, y la comunicación entre ambos se realiza a través de un **protocolo serie síncrono**.

El proyecto se divide en dos partes complementarias:


**Práctica 1 — Simulador telefónico** | Máquina de estados de llamada, entrada de dígitos por potenciómetro, display LED, lógica de rellamada |
**Práctica 2 — Protocolo de comunicación** | Protocolo serie síncrono de 4 líneas (CS/CLK/TX/RX) con Timer1 e interrupciones externas (INT1) |

Juntas forman un sistema donde marcar en un teléfono provoca una llamada real en el otro.


## Práctica 1 — Simulador telefónico

### Máquina de estados

```
  ┌─────────┐    descuelga    ┌─────────┐    marca nº    ┌──────────┐
  │  REPOSO │ ─────────────→  │  TONO   │ ────────────→  │ MARCANDO │
  └─────────┘                 └─────────┘                └──────────┘
       ↑                                                       │
       │                   ┌──────────┐    establece    ┌──────────┐
       └───────────────────│ COLGANDO │ ←────────────── │ LLAMANDO │
                           └──────────┘                 └──────────┘
```

### Funcionalidades
- **Entrada de dígitos** mediante potenciómetro (0–9)
- **Display LED** que muestra el número marcado
- **Rellamada** al último número marcado
- **Temporización no bloqueante** con `millis()`
- **Gestión de estados** mediante FSM (Finite State Machine)

### Hardware utilizado
- Arduino Uno
- Potenciómetro
- Display de 7 segmentos / LEDs
- Pulsadores (guardar numero)
- interruptores (llamar)

---

## 📡 Práctica 2 — Protocolo de comunicación serie síncrono

### Las 4 líneas del protocolo


 `CS`   Chip Select — activa la transmisión 
 `CLK`  Reloj síncrono generado por Timer1 
 `TX`   Datos enviados bit a bit 
 `RX`   Respuesta del esclavo 

### Diagrama de tiempos

`
### Características técnicas
- Registros AVR directos (`PORTD`, `DDRD`, `PORTB`, `PINB`...)
- Reloj generado con **Timer1** en modo CTC
- Sincronización mediante **ISR de INT1**
- Sin uso de `delay()`, `String`, `attachInterrupt()` ni funciones prohibidas
- Transmisión y recepción de bytes completos sincronizados con el reloj


## Conexiones hardware

```
Arduino A (Master)        Arduino B (Slave)
──────────────────         ─────────────────
  Pin 2  (CS)  ─────────→   Pin 4  (CS)
  Pin 3  (CLK) ─────────→   Pin 2  (CLK/INT1)
  Pin 4  (TX)  ─────────→   Pin 5  (RX)
  Pin 5  (RX)  ←─────────   Pin 6  (TX)
  GND          ───────────  GND
```


## Estructura del repositorio

```
├── practica1/
│   └── telefono.ino          
├── practica2/
│   ├── master/
│   │   └── protocolo.ino        
└── README.md
```

---

## Cómo usar

### Requisitos
- 2× Arduino Uno
- Potenciómetro, pulsadores, LEDs / display 7 segmentos
- 4 cables dupont para la comunicación entre Arduinos
- Arduino IDE 1.8+ o Arduino IDE 2.x

### Pasos
1. Clona el repositorio:
   ```bash
   git clone https://github.com/tu-usuario/arduino-phone.git
   ```
2. Carga `practica1/telefono.ino` en ambos Arduinos para probar el simulador individual
3. Carga `practica2/master/protocolo.ino` en el Arduino
4. Para simular con un solo arduino, utiliza las lineas de codigo del modo eco, Si usas dos arduinos, elimínalas.
5. Conecta los pines según el esquema de conexiones
6. Descuelga en el Arduino A, marca un número y observa la respuesta en el Arduino B

---

## Conceptos aplicados

- **Temporización no bloqueante** con `millis()`
- **Diseño de protocolos de comunicación** síncronos desde cero
- **Programación de timers AVR** (`TCCR1A`, `TCCR1B`, `OCR1A`)
- **Interrupciones externas** (`ISR(INT1_vect)`)
- **Manipulación directa de registros** de I/O (`DDRx`, `PORTx`, `PINx`)

---

##  Contexto académico

Proyecto desarrollado en la asignatura de **Sistemas Electronicos programables** del grado en *Ingeniería de Datos en Procesos Industriales* — EUPLA (La Almunia de Doña Godina).

El objetivo era demostrar comprensión profunda de la arquitectura AVR, diseño de protocolos de comunicación y programación de sistemas reactivos mediante máquinas de estados.

---

## Autor

**Alex** — [@alexserranoo2](https://github.com/alexserranoo2)  
Estudiante de Ingeniería de Datos en Procesos Industriales · EUPLA

---

## Licencia

MIT License — libre para usar, modificar y distribuir con atribución.
