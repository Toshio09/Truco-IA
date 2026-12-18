#ifndef TEST_RAYLIB_CONTROLE_H
#define TEST_RAYLIB_CONTROLE_H
#include <stdbool.h>
#include <stdint.h>
void fake_mouse(float x,float y,bool pressed,bool released,bool down);
void fake_limite_quadros(int frames);
void fake_sem_texturas(bool falhar);
int fake_largura(void);
int fake_altura(void);
int fake_fps(void);
int fake_quadros(void);
int fake_texturas_carregadas(void);
int fake_texturas_liberadas(void);
uint64_t fake_hash_desenho(void);
bool fake_texto(const char *trecho);
void fake_capturar(const char *arquivo);
void fake_encerrar_captura(void);
#endif
