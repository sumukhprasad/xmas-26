#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>



/*
                                   *
                                  ***
                                 *****/
                                typedef 
                              struct/***/
                            {double x,y,z;} 
                          Vtx;typedef struct{ 
                         Vtx pos;Vtx vnrm;}VtxD
                      ;typedef struct{VtxD *vtcs;
                    size_t vtxC;size_t cap;} Mesh;
                  typedef struct{char ch;double dpt;} 
                 Pixel;typedef struct {Vtx pos;} Light;
                Mesh tMes ; Vtx nrm(Vtx v) {double len =
                         sqrt(v.x*v.x + v.y*v.y
                       +v.z *v.z);if (len == 0.0)
                      return (Vtx){0, 0, 0};return 
                    (Vtx){v.x/len,v.y/len,v.z/len};}
                  double dot(Vtx a, Vtx b) {return a.x
                *b.x+a.y*b.y+a.z*b.z;}Vtx sub(Vtx a, Vtx 
               b) {return (Vtx){a.x-b.x,a.y-b.y,a.z-b.z};}
             void addVtx(Vtx pos, Vtx vnrm) {if (tMes.vtxC>=
           tMes.cap){tMes.cap=tMes.cap? tMes.cap*2: 256;/****/
                 tMes.vtcs = realloc(tMes.vtcs,tMes.cap
                *sizeof(VtxD));if (!tMes.vtcs) {/******/
               exit(EXIT_FAILURE);}}tMes.vtcs[tMes.vtxC++]
             =(VtxD){pos,nrm(vnrm)};}void aFr(double startY
           ,double endY,double stRd,double eRd,int vtSt, int
          angSt) {double dy=endY-startY; if(dy==0.0||vtSt<=0||
         angSt<=0)return;double slope = (stRd - eRd)/dy;for (int
        i= 0; i <= vtSt; i++) {double t = (double)i / vtSt;double
      y=startY+ t*dy;double r=stRd+t*(eRd-stRd);for (int j=0;j/**/
           <angSt; j++) {double tht = 2.0 * M_PI * j / angSt
          ;Vtx pos = {.x = r * cos(tht),.y = y,.z=r*sin(tht)}
         ;Vtx vnrm = {.x = cos(tht),.y=slope,.z=sin(tht)};/**/
         addVtx(pos, vnrm);}}}void cT(void) {aFr(0.0, 1.0,0.25,
         0.25, 6, 32);aFr(1.5, 4.5, 1.7,0.0, 20,128);aFr(3.0,6.0,
        1.4, 0.0, 20, 128);aFr(4.8, 7.5, 1.0,0.0, 20,128);}double
       cLi(VtxD v, Light lt) {Vtx dir=sub(lt.pos,v.pos);double dSq
      = dot(dir, dir);dir = nrm(dir);double diffuse = fmax(0.0,dot(
     v.vnrm, dir));double atten = 1.0 / (1.0+0.025 *dSq);double inte
                            = 0.1 +(1.0 - 0.1)
                            * diffuse * atten;
                            return /*********/
                            fmin(1.0, fmax(0.0
                            , inte));}int prj(
                            Vtx v,int *scrX,/*
*/int *scrY, double *dpt) { double z = 12.0 - v.z; if (z <= 0.1) return 0;
double px = 25.0 * v.x / z;double py = 25.0 * (v.y - 3.5) / z;*scrX =(int)
lround(41 / 2.0 + 2.0 * px);*scrY = (int)lround(25/2.0-py);*dpt = z;return
(*scrX >= 0 && *scrX < 41 &&*scrY >= 0 && *scrY<25)? 1 : 0;}void cBf(Pixel
buf[25][41]) {for(int y=0;y<25;y++){for(int x=0;x<41;x++){buf[y][x].ch=' '
/************************************************************************/
;buf[y][x].dpt=99999999999;}}}void renTr(Pixel buf[25][41],Light lt){const
char *ramp = " .:-=+*#%@";const int rampLength = 10; for (size_t i = 0;i <
                            tMes.vtxC ; i++) {
                            VtxD v=tMes.vtcs[i]
                           ;int sx, sy; double
                            dpt;if (!prj(v.pos
                            ,&sx, &sy, &dpt ))
                            continue;Pixel/**/
     *pixel = &buf[sy][sx];if (dpt>= pixel->dpt)continue;double inte
      = cLi(v, lt);int index = (int)(inte * (rampLength - 1));pixel
       ->ch = ramp[index];pixel->dpt = dpt;}}void pBf(Pixel/*****/
        buf[25][41]) {printf("\033[H");for (int y = 0; y <25;y++) 
         {for (int x = 0; x < 41; x++) {putchar(buf[y][x].ch);}
          putchar('\n');}fflush(stdout);}void dFr(void){struct
           timespec ts = {.tv_sec = 0,.tv_nsec= 50000000};/**/
            nanosleep( &ts, NULL) ;} int main (void) { Pixel
             buf[25][41];cT();printf("\033[?1049h");printf(
      "\033[?25l");printf("\033[2J");double angl = 0.0; for (;;) {
       cBf(buf);Light lt = {.pos = {.x = 5.0 * cos(angl),.y = 5.5
        ,.z = 5.0 * sin(angl)}};renTr(buf, lt);pBf(buf); angl +=
         0.04;if (angl >= 2.0 * M_PI)angl -= 2.0 * M_PI;dFr();}
           return 0;}/**************************************/