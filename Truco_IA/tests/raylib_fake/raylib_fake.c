/* Dublê determinístico de entrada/desenho; não cria janela nem GPU. */
#include "raylib.h"
#include "controle.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static bool pronta,pressionado,solto,baixo,sem_texturas,desenhando;
static int largura,altura,fps,quadros,limite=1000,carregadas,liberadas;
static Vector2 mouse;
static uint64_t hash;
static char textos[16384];
static FILE *captura;
static void comando(const char *fmt,...)
{
    assert(desenhando);
    char buf[512];
    va_list args;
    va_start(args,fmt);
    int n=vsnprintf(buf,sizeof buf,fmt,args);
    va_end(args);
    assert(n>=0 && (size_t)n<sizeof buf);
    for(int i=0;i<n;i++) {
        hash^=(unsigned char)buf[i];
        hash*=UINT64_C(1099511628211);
    }
    if(captura) fprintf(captura,"%s\n",buf);
}
#define COR "%u\t%u\t%u\t%u"
#define RGBA(c) (unsigned)(c).r,(unsigned)(c).g,(unsigned)(c).b,(unsigned)(c).a
void fake_mouse(float x,float y,bool p,bool s,bool d){mouse=(Vector2){x,y};pressionado=p;solto=s;baixo=d;}
void fake_limite_quadros(int n){limite=n;}
void fake_sem_texturas(bool falhar){sem_texturas=falhar;}
int fake_largura(void){return largura;}
int fake_altura(void){return altura;}
int fake_fps(void){return fps;}
int fake_quadros(void){return quadros;}
int fake_texturas_carregadas(void){return carregadas;}
int fake_texturas_liberadas(void){return liberadas;}
uint64_t fake_hash_desenho(void){return hash;}
bool fake_texto(const char *s){return strstr(textos,s)!=NULL;}
void fake_capturar(const char *a){assert(!captura);captura=fopen(a,"w");assert(captura);}
void fake_encerrar_captura(void){if(captura)fclose(captura);captura=NULL;}
void InitWindow(int w,int h,const char *t){assert(strcmp(t,"Truco IA")==0);pronta=true;largura=w;altura=h;quadros=carregadas=liberadas=0;desenhando=false;}
bool IsWindowReady(void){return pronta;}
bool WindowShouldClose(void){return quadros>=limite;}
void SetTargetFPS(int f){fps=f;}
double GetTime(void){return (double)quadros/60.0;}
void CloseWindow(void){assert(!desenhando);pronta=false;}
Texture2D LoadTexture(const char *f)
{
    if(sem_texturas) return (Texture2D){0};
    FILE *p=fopen(f,"rb");
    if(!p) return (Texture2D){0};
    fclose(p);
    carregadas++;
    return strstr(f,"mesa.png")?(Texture2D){1,1280,720,1,7}:(Texture2D){2,2172,724,1,7};
}
void SetTextureFilter(Texture2D t,int f){assert(t.id && f==TEXTURE_FILTER_BILINEAR);}
void UnloadTexture(Texture2D t){assert(t.id);liberadas++;}
void BeginDrawing(void){assert(pronta&&!desenhando);desenhando=true;hash=UINT64_C(14695981039346656037);textos[0]='\0';}
void EndDrawing(void){assert(desenhando);desenhando=false;quadros++;}
void ClearBackground(Color c){comando("clear\t" COR,RGBA(c));}
void DrawTexturePro(Texture2D t,Rectangle s,Rectangle d,Vector2 o,float rot,Color tint)
{ (void)s;(void)o;(void)rot;(void)tint;comando("texture\t%u\t%.2f\t%.2f\t%.2f\t%.2f",t.id,d.x,d.y,d.width,d.height);}
void DrawRectangle(int x,int y,int w,int h,Color c){DrawRectangleRec((Rectangle){x,y,w,h},c);}
void DrawRectangleRec(Rectangle a,Color c){comando("rect\t%.2f\t%.2f\t%.2f\t%.2f\t0\t" COR,a.x,a.y,a.width,a.height,RGBA(c));}
void DrawRectangleRounded(Rectangle a,float r,int n,Color c)
{(void)n;comando("rect\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t" COR,a.x,a.y,a.width,a.height,r,RGBA(c));}
void DrawRectangleLinesEx(Rectangle a,float t,Color c){comando("outline\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t" COR,a.x,a.y,a.width,a.height,t,RGBA(c));}
void DrawLine(int x,int y,int xx,int yy,Color c){DrawLineEx((Vector2){x,y},(Vector2){xx,yy},1,c);}
void DrawLineEx(Vector2 a,Vector2 b,float t,Color c){comando("line\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t" COR,a.x,a.y,b.x,b.y,t,RGBA(c));}
void DrawCircle(int x,int y,float r,Color c){DrawCircleV((Vector2){x,y},r,c);}
void DrawCircleV(Vector2 v,float r,Color c){comando("circle\t%.2f\t%.2f\t%.2f\t" COR,v.x,v.y,r,RGBA(c));}
void DrawCircleLines(int x,int y,float r,Color c){comando("ring\t%d\t%d\t%.2f\t" COR,x,y,r,RGBA(c));}
void DrawTriangle(Vector2 a,Vector2 b,Vector2 c,Color cor){comando("triangle\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t" COR,a.x,a.y,b.x,b.y,c.x,c.y,RGBA(cor));}
void DrawText(const char *t,int x,int y,int s,Color c)
{
    comando("text\t%d\t%d\t%d\t" COR "\t%s",x,y,s,RGBA(c),t);
    size_t n=strlen(textos);
    snprintf(textos+n,sizeof textos-n,"%s\n",t);
}
int MeasureText(const char *t,int s){return (int)(strlen(t)*(double)s*.56);}
Vector2 GetMousePosition(void){return mouse;}
bool CheckCollisionPointRec(Vector2 p,Rectangle r){return p.x>=r.x&&p.x<r.x+r.width&&p.y>=r.y&&p.y<r.y+r.height;}
bool IsMouseButtonPressed(int b){assert(b==MOUSE_BUTTON_LEFT);return pressionado;}
bool IsMouseButtonReleased(int b){assert(b==MOUSE_BUTTON_LEFT);return solto;}
bool IsMouseButtonDown(int b){assert(b==MOUSE_BUTTON_LEFT);return baixo;}
