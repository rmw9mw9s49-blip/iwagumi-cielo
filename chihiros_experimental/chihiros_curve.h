#pragma once
// IWAGUMI CIELO: interpolador experimental OFFLINE. No controla ninguna pantalla.
// Horario proporcionado como referencia; confirmar que esta activo en My Chihiros.
#include <stdint.h>
#include <stddef.h>
namespace iwagumi_chihiros {
struct RGBPoint { uint16_t minute; uint8_t r,g,b; };
struct RGBState { uint8_t r,g,b; };
constexpr RGBPoint schedule[]={
 {870,0,0,0}, {880,4,3,1}, {890,9,7,2}, {900,18,14,5},
 {910,30,25,10}, {920,51,45,29}, {930,65,60,55}, {940,70,65,60},
 {1310,70,65,60}, {1320,65,60,55}, {1330,61,50,29}, {1340,56,41,15},
 {1350,48,27,8}, {1360,37,15,2}, {1370,22,5,0}, {1380,1,1,2}, {1440,0,0,0}
};
constexpr size_t scheduleCount=sizeof(schedule)/sizeof(schedule[0]);
inline uint8_t interp(uint8_t a,uint8_t b,uint32_t t,uint32_t duration){
 if(!duration)return a;
 return uint8_t(((uint32_t)a*(duration-t)+(uint32_t)b*t+duration/2U)/duration);
}
inline RGBState evaluateChihiros(uint32_t seconds){
 if(seconds>=86400U||seconds<(uint32_t)schedule[0].minute*60U)return {0,0,0};
 for(size_t i=1;i<scheduleCount;i++){
  const RGBPoint &a=schedule[i-1],&b=schedule[i];
  uint32_t from=(uint32_t)a.minute*60U,to=(uint32_t)b.minute*60U;
  if(seconds>to)continue;
  uint32_t span=to-from,position=seconds-from;
  return {interp(a.r,b.r,position,span),interp(a.g,b.g,position,span),interp(a.b,b.b,position,span)};
 }
 return {0,0,0};
}
inline bool sameState(const RGBState &a,const RGBState &b){return a.r==b.r&&a.g==b.g&&a.b==b.b;}
}
