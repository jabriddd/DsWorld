// main.c - Prueba del kart: suelo infinito a cuadros + kart de cubo
// Controles: A acelerar, cruceta girar, R (o B) derrape / salto cargado
#include <nds.h>
#include "kart.h"

#define TILE 10

static int floordiv(int a, int b) {
    int q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
    return q;
}

static void draw_ground(const Kart *k) {
    int cx = floordiv(k->x >> 12, TILE);
    int cz = floordiv(k->z >> 12, TILE);

    for (int i = cx - 7; i <= cx + 7; i++) {
        for (int j = cz - 7; j <= cz + 7; j++) {
            glPushMatrix();
            glTranslatef32(inttof32(i * TILE + TILE / 2), 0,
                           inttof32(j * TILE + TILE / 2));
            glScalef32(inttof32(TILE / 2), inttof32(1), inttof32(TILE / 2));
            glColor(((i + j) & 1) ? RGB15(8, 20, 8) : RGB15(5, 14, 5));
            glBegin(GL_QUAD);
            glVertex3v16(-4096, 0, -4096);
            glVertex3v16(4096, 0, -4096);
            glVertex3v16(4096, 0, 4096);
            glVertex3v16(-4096, 0, 4096);
            glEnd();
            glPopMatrix(1);
        }
    }
}

static void draw_cube(void) {
    const short s = 4096;
    glBegin(GL_QUAD);

    glColor(RGB15(31, 28, 3));   // frente (+z): amarillo, para ver hacia dónde mira
    glVertex3v16(-s, -s, s); glVertex3v16(s, -s, s);
    glVertex3v16(s, s, s);   glVertex3v16(-s, s, s);

    glColor(RGB15(28, 4, 4));    // atrás
    glVertex3v16(s, -s, -s); glVertex3v16(-s, -s, -s);
    glVertex3v16(-s, s, -s); glVertex3v16(s, s, -s);

    glColor(RGB15(20, 2, 2));    // izquierda
    glVertex3v16(-s, -s, -s); glVertex3v16(-s, -s, s);
    glVertex3v16(-s, s, s);   glVertex3v16(-s, s, -s);

    glColor(RGB15(20, 2, 2));    // derecha
    glVertex3v16(s, -s, s);  glVertex3v16(s, -s, -s);
    glVertex3v16(s, s, -s);  glVertex3v16(s, s, s);

    glColor(RGB15(31, 10, 10));  // arriba
    glVertex3v16(-s, s, s);  glVertex3v16(s, s, s);
    glVertex3v16(s, s, -s);  glVertex3v16(-s, s, -s);

    glEnd();
}

static void draw_kart(const Kart *k) {
    glPushMatrix();
    glTranslatef32(k->x, k->y + floattof32(0.25), k->z);
    glRotateYi(k->yaw);
    glRotateZi(k->roll);    // inclinación a 2 ruedas
    glScalef32(floattof32(0.5), floattof32(0.25), floattof32(0.8));
    draw_cube();
    glPopMatrix(1);
}

static void setup_camera(const Kart *k) {
    const int dist = FX(6.0);
    const int height = FX(3.0);

    int camX = k->x - FMUL(sinLerp(k->yaw), dist);
    int camZ = k->z - FMUL(cosLerp(k->yaw), dist);
    int camY = k->y + height;

    glLoadIdentity();
    glRotateXi(DEG(20));                 // mirar un poco hacia abajo
    glRotateYi(DEG(180) - k->yaw);       // girar el mundo según la dirección del kart
    glTranslatef32(-camX, -camY, -camZ);
}

int main(void) {
    videoSetMode(MODE_0_3D);
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearColor(12, 22, 31, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70, 256.0 / 192.0, 0.5, 300);
    glMatrixMode(GL_MODELVIEW);

    Kart kart;
    kart_init(&kart);

    while (pmMainLoop()) {
        scanKeys();
        int held = keysHeld();
        int down = keysDown();

        int steer = 0;
        if (held & KEY_RIGHT) steer = 1;
        else if (held & KEY_LEFT) steer = -1;

        // R o B para derrape / salto (por si falla el gatillo R)
        bool driftHeld = held & (KEY_R | KEY_B);
        bool driftPressed = down & (KEY_R | KEY_B);

        kart_update(&kart, steer, held & KEY_A, driftHeld, driftPressed);

        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE);
        setup_camera(&kart);
        draw_ground(&kart);
        draw_kart(&kart);

        glFlush(0);
        swiWaitForVBlank();
    }

    return 0;
}
