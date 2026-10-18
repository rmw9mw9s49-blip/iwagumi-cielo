#pragma once
#include <stdint.h>
#include <stddef.h>
struct LightPoint { uint16_t minute; uint8_t r,g,b,brightness; };
struct LightState { uint8_t r,g,b,brightness; bool on; };
// Curva 9.4 «aurora intensa / ocaso cobrizo»: calibrada para vinilo físico azul permanente.
// Final 22:55–24:00 conservado de la curva anterior.
// 9.3.1: Amanecer magenta/lavanda -> rosa melocoton -> blanco; atardecer oro/ambar/rojo.
// Ambiente con vinilo azul permanente; la noche final 22:55-24:00 queda intacta.
// CIELO 9.4 PERFIL "IMPACTO" sobre vinilo azul permanente.
// 14:35-15:25 violeta -> magenta -> coral; 21:25-22:45 dorado -> cobre -> carmin.
// El nocturno 22:55-24:00 se conserva exactamente de 9.3.3.
static const LightPoint DEFAULT_POINTS[] = {
  {870,210,0,145,0},
  {875,210,0,145,2},
  {885,255,0,140,7},
  {895,255,12,120,13},
  {905,255,45,110,19},
  {915,255,100,78,25},
  {925,255,174,145,25},
  {935,240,238,230,20},
  {940,240,238,230,20},
  {1270,240,238,230,20},
  {1285,255,218,145,30},
  {1300,255,164,31,38},
  {1315,255,104,3,46},
  {1325,255,85,0,50},
  {1335,255,49,3,46},
  {1345,255,17,20,40},
  {1355,225,6,30,28},
  {1365,172,5,45,18},
  {1370,190,16,85,12},
  {1375,255,72,36,5},
  {1377,218,112,80,4},
  {1379,155,142,160,2},
  {1380,130,156,187,1},
  {1390,130,156,187,1},
  {1430,130,156,187,1},
  {1439,130,156,187,1},
  {1440,130,156,187,0}
};
static const size_t DEFAULT_POINT_COUNT=sizeof(DEFAULT_POINTS)/sizeof(DEFAULT_POINTS[0]);
static const size_t MAX_POINTS=40;
static inline uint8_t lerp8(uint8_t a,uint8_t b,float t){
  float v=(float)a+((float)b-(float)a)*t; if(v<=0)return 0;if(v>=255)return 255;return (uint8_t)(v+0.5f);
}
static inline LightState evaluateSchedule(const LightPoint *p,size_t count,uint32_t seconds){
  const LightState off={0,0,0,0,false};
  if(!p || count<2 || seconds < (uint32_t)p[0].minute*60UL || seconds >= (uint32_t)p[count-1].minute*60UL)return off;
  size_t k=0;while(k+1<count && seconds>(uint32_t)p[k+1].minute*60UL)++k;
  if(k+1>=count)return off;
  if(p[k+1].minute==1440 && p[k+1].brightness==0) return {p[k].r,p[k].g,p[k].b,p[k].brightness,p[k].brightness>0};
  float t=(float)(seconds-(uint32_t)p[k].minute*60UL)/(float)((p[k+1].minute-p[k].minute)*60UL);
  uint8_t r=lerp8(p[k].r,p[k+1].r,t),g=lerp8(p[k].g,p[k+1].g,t),b=lerp8(p[k].b,p[k+1].b,t),br=lerp8(p[k].brightness,p[k+1].brightness,t);
  if(!br || !(r||g||b))return off;
  return {r,g,b,br,true};
}
static inline bool scheduleValid(const LightPoint *p,size_t count){
  if(!p||count<2||count>MAX_POINTS)return false;
  for(size_t i=0;i<count;i++){if(p[i].minute>1440||p[i].brightness>100)return false;
    if(i && p[i].minute<=p[i-1].minute)return false;
    if(i+1<count && p[i].minute>=1440)return false;}
  return p[0].brightness==0 && p[count-1].brightness==0 && p[count-1].minute==1440;
}
static inline void fillBrightnessFrame(uint8_t pct,uint8_t frame[9]){
  const uint8_t v[9]={0x7E,0x04,0x01,pct,0x01,0xFF,0x02,0x01,0xEF};
  for(int i=0;i<9;i++)frame[i]=v[i];
}
