#include "chihiros_curve.h"
#include <cassert>
#include <cstdio>
using namespace iwagumi_chihiros;
static void test(int m,int r,int g,int b){
 RGBState s=evaluateChihiros((uint32_t)m*60U);
 assert(s.r==r && s.g==g && s.b==b);
}
int main(){
 test(0,0,0,0);test(870,0,0,0);test(900,18,14,5);
 test(940,70,65,60);test(1000,70,65,60);test(1310,70,65,60);
 test(1320,65,60,55);test(1330,61,50,29);test(1350,48,27,8);
 test(1380,1,1,2);test(1440,0,0,0);
 for(uint32_t sec=870U*60;sec<86400U;sec+=4){
   const RGBState s=evaluateChihiros(sec);
   assert(s.r<=100&&s.g<=100&&s.b<=100);
 }
 puts("OK: 17 momentos, interpolacion en segundos, brillo maximo y apagado a medianoche");
 puts("SIN ACCESO BLUETOOTH: sin cambios reales a luces");
 return 0;
}
