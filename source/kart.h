// kart.h - Derrape a 2 ruedas + salto cargado (BlocksDS / libnds)
#pragma once
// Lógica independiente del render: tú dibujas el kart con Nitro Engine
// usando kart.x/y/z, kart.yaw y kart.roll.
// Todo en punto fijo (la DS no tiene FPU): 1.0 = 4096 (formato 20.12).

#include <nds.h>

#define FX(n)      ((int)((n) * 4096))
#define FMUL(a, b) ((int)(((long long)(a) * (b)) >> 12))

// Ángulos de libnds: 32768 = 360 grados. sinLerp/cosLerp devuelven 4.12.
#define DEG(d)     ((d) * 32768 / 360)

enum KartState { ST_DRIVE, ST_DRIFT, ST_CHARGE, ST_AIR };

typedef struct {
    int x, y, z;          // posición (y = altura)
    int vy;               // velocidad vertical
    int speed;            // velocidad hacia delante
    int yaw;              // dirección
    int roll;             // inclinación lateral (las "2 ruedas")
    int state;
    int driftDir;         // -1 izquierda, +1 derecha
    int charge;           // frames de carga (derrape o salto)
    int boostFrames;      // frames de turbo restantes
} Kart;

// ---- Parámetros (ajústalos al gusto) ----
#define MAX_SPEED      FX(0.6)
#define BOOST_SPEED    FX(0.9)
#define ACCEL          FX(0.01)
#define FRICTION       FX(0.005)
#define TURN_NORMAL    DEG(2)
#define TURN_DRIFT_IN  DEG(3)     // girar hacia el lado del derrape
#define TURN_DRIFT_OUT DEG(1)     // girar contra el derrape
#define DRIFT_BASE     DEG(1)     // giro extra constante al derrapar
#define ROLL_MAX       DEG(22)    // inclinación a 2 ruedas
#define ROLL_SPEED     DEG(3)
#define GRAVITY        FX(0.03)
#define JUMP_MIN       FX(0.2)
#define JUMP_MAX       FX(0.5)
#define CHARGE_MAX     45         // frames para carga completa (~0.75 s)
#define DRIFT_MINI     30         // frames para minituerbo
#define DRIFT_SUPER    60         // frames para supertuerbo

void kart_init(Kart *k) {
    k->x = k->y = k->z = 0;
    k->vy = k->speed = k->yaw = k->roll = 0;
    k->state = ST_DRIVE;
    k->driftDir = 0;
    k->charge = k->boostFrames = 0;
}

static int approach(int v, int target, int step) {
    if (v < target) { v += step; if (v > target) v = target; }
    else if (v > target) { v -= step; if (v < target) v = target; }
    return v;
}

// steer: -1, 0, +1 (cruceta). accel: A pulsado. drift: R pulsado.
void kart_update(Kart *k, int steer, bool accel, bool driftHeld, bool driftPressed) {
    int maxSp = (k->boostFrames > 0) ? BOOST_SPEED : MAX_SPEED;
    if (k->boostFrames > 0) k->boostFrames--;

    // --- Velocidad ---
    if (accel) k->speed = approach(k->speed, maxSp, ACCEL);
    else       k->speed = approach(k->speed, 0, FRICTION);

    int targetRoll = 0;

    switch (k->state) {

    case ST_DRIVE:
        k->yaw += steer * TURN_NORMAL;

        if (driftPressed) {
            if (steer != 0) {
                // Derrape: R + dirección
                k->state = ST_DRIFT;
                k->driftDir = steer;
                k->charge = 0;
                k->vy = FX(0.12);      // saltito inicial
                k->y += 1;
            } else {
                // Salto cargado: R sin girar
                k->state = ST_CHARGE;
                k->charge = 0;
            }
        }
        break;

    case ST_DRIFT:
        // Giro: base hacia el lado + control fino del jugador
        k->yaw += k->driftDir * DRIFT_BASE;
        if (steer == k->driftDir)      k->yaw += k->driftDir * TURN_DRIFT_IN;
        else if (steer == -k->driftDir) k->yaw += k->driftDir * -TURN_DRIFT_OUT;

        // Inclinación a 2 ruedas: el kart se echa hacia el exterior del giro
        targetRoll = -k->driftDir * ROLL_MAX;

        if (k->charge < DRIFT_SUPER + 10) k->charge++;

        if (!driftHeld) {
            // Soltar R: turbo según carga
            if (k->charge >= DRIFT_SUPER)     k->boostFrames = 75;
            else if (k->charge >= DRIFT_MINI) k->boostFrames = 40;
            k->state = ST_DRIVE;
            k->driftDir = 0;
            k->charge = 0;
        }
        break;

    case ST_CHARGE:
        // Agachado: frenamos un poco mientras se carga
        k->speed = approach(k->speed, FX(0.4), FRICTION * 2);
        if (k->charge < CHARGE_MAX) k->charge++;
        k->yaw += steer * (TURN_NORMAL / 2);

        if (!driftHeld) {
            // Soltar R: salto proporcional a la carga
            k->vy = JUMP_MIN + (JUMP_MAX - JUMP_MIN) * k->charge / CHARGE_MAX;
            k->state = ST_AIR;
        }
        break;

    case ST_AIR:
        k->yaw += steer * (TURN_NORMAL / 2);
        break;
    }

    // --- Inclinación suave (2 ruedas) ---
    k->roll = approach(k->roll, targetRoll, ROLL_SPEED);

    // --- Física vertical (suelo en y = 0) ---
    if (k->state == ST_AIR || k->state == ST_DRIFT || k->vy > 0) {
        k->y += k->vy;
        k->vy -= GRAVITY;
        if (k->y <= 0) {
            bool wasAir = (k->state == ST_AIR);
            k->y = 0;
            k->vy = 0;
            if (wasAir) {
                // Aterrizaje de salto cargado: mini turbo si la carga fue alta
                if (k->charge >= CHARGE_MAX) k->boostFrames = 30;
                k->charge = 0;
                k->state = ST_DRIVE;
            }
        }
    }

    // --- Movimiento ---
    k->x += FMUL(k->speed, sinLerp(k->yaw));
    k->z += FMUL(k->speed, cosLerp(k->yaw));
}

// ---- Ejemplo de uso en el bucle principal ----
// Kart kart;
// kart_init(&kart);
// while (pmMainLoop()) {
//     scanKeys();
//     int held = keysHeld(), down = keysDown();
//     int steer = (held & KEY_RIGHT) ? 1 : (held & KEY_LEFT) ? -1 : 0;
//     kart_update(&kart, steer, held & KEY_A, held & KEY_R, down & KEY_R);
//     // Dibujar: translate(kart.x, kart.y, kart.z); rotateY(kart.yaw);
//     //          rotateZ(kart.roll); drawModel();
//     swiWaitForVBlank();
// }
