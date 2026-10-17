#pragma once
#include <stdint.h>
#include <stddef.h>
struct LightPoint { uint16_t minute; uint8_t r,g,b,brightness; };
struct LightState { uint8_t r,g,b,brightness; bool on; };
static const LightPoint DEFAULT_POINTS[] = {
  {870,255,180,156,0},
  {875,255,175,155,2},
  {885,255,180,150,4},
  {895,255,188,160,7},
  {905,255,198,175,10},
  {915,250,218,202,14},
  {925,246,230,218,18},
  {935,240,238,230,20},
  {945,240,238,230,20},
  {1270,240,238,230,20},
  {1290,246,232,214,21},
  {1305,252,220,182,23},
  {1310,255,209,155,24},
  {1320,255,190,115,26},
  {1330,255,160,40,30},
  {1340,255,160,40,27},
  {1350,255,148,38,23},
  {1360,255,130,38,17},
  {1365,255,115,36,13},
  {1370,255,94,36,9},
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
