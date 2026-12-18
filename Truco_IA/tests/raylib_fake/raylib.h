/* DUBLE DE TESTE. NUNCA adicione este diretorio ao build de producao.
   Subconjunto das declaracoes usadas por interface.c/main.c. */
#ifndef TEST_RAYLIB_FAKE_H
#define TEST_RAYLIB_FAKE_H
#include <stdbool.h>

typedef struct Vector2 { float x,y; } Vector2;
typedef struct Rectangle { float x,y,width,height; } Rectangle;
typedef struct Color { unsigned char r,g,b,a; } Color;
typedef struct Texture { unsigned int id; int width,height,mipmaps,format; } Texture;
typedef Texture Texture2D;
#define WHITE ((Color){255,255,255,255})
#define MOUSE_BUTTON_LEFT 0
#define TEXTURE_FILTER_BILINEAR 1

void InitWindow(int width,int height,const char *title);
bool IsWindowReady(void);
bool WindowShouldClose(void);
void SetTargetFPS(int fps);
double GetTime(void);
void CloseWindow(void);
Texture2D LoadTexture(const char *fileName);
void SetTextureFilter(Texture2D texture,int filter);
void UnloadTexture(Texture2D texture);
void BeginDrawing(void);
void EndDrawing(void);
void ClearBackground(Color color);
void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest, Vector2 origin, float rotation, Color tint);
void DrawRectangle(int x,int y,int w,int h,Color c);
void DrawRectangleRec(Rectangle r,Color c);
void DrawRectangleRounded(Rectangle r,float roundness,int segments,Color c);
void DrawRectangleLinesEx(Rectangle r,float thick,Color c);
void DrawLine(int x1,int y1,int x2,int y2,Color c);
void DrawLineEx(Vector2 a,Vector2 b,float thick,Color c);
void DrawCircle(int x,int y,float radius,Color c);
void DrawCircleV(Vector2 center,float radius,Color c);
void DrawCircleLines(int x,int y,float radius,Color c);
void DrawTriangle(Vector2 a,Vector2 b,Vector2 c,Color color);
void DrawText(const char *text,int x,int y,int size,Color color);
int MeasureText(const char *text,int size);
Vector2 GetMousePosition(void);
bool CheckCollisionPointRec(Vector2 p,Rectangle r);
bool IsMouseButtonPressed(int button);
bool IsMouseButtonReleased(int button);
bool IsMouseButtonDown(int button);
#endif
