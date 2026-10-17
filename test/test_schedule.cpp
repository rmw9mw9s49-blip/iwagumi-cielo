#include "../src/schedule_core.h"
#include <assert.h>
#include <stdio.h>
int main(){
  assert(scheduleValid(DEFAULT_POINTS,DEFAULT_POINT_COUNT));
  assert(DEFAULT_POINT_COUNT==28);
  assert(DEFAULT_POINTS[0].minute==870);
  assert(DEFAULT_POINTS[DEFAULT_POINT_COUNT-1].minute==1440);
  assert(!evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,14*3600).on);
  auto sun=evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,14*3600+55*60);
  assert(sun.on && sun.r==255 && sun.b==160 && sun.brightness==7);
  auto day=evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,18*3600);
  assert(day.on && day.r==240 && day.g==238 && day.b==230 && day.brightness==20);
  auto gold=evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,22*3600+10*60);
  assert(gold.on && gold.r==255 && gold.g==160 && gold.b==40 && gold.brightness==30);
  auto red=evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,22*3600+55*60);
  assert(red.on && red.r==255 && red.g==72 && red.b==36 && red.brightness==5);
  auto moon=evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,23*3600);
  assert(moon.on && moon.r==130 && moon.g==156 && moon.b==187 && moon.brightness==1);
  assert(evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,23*3600+59*60+59).on);
  assert(!evaluateSchedule(DEFAULT_POINTS,DEFAULT_POINT_COUNT,0).on);
  uint8_t frame[9];fillBrightnessFrame(10,frame);
  const uint8_t ten[9]={0x7E,0x04,0x01,0x0A,0x01,0xFF,0x02,0x01,0xEF};
  for(int i=0;i<9;i++)assert(frame[i]==ten[i]);
  fillBrightnessFrame(30,frame);assert(frame[3]==0x1E);
  fillBrightnessFrame(1,frame);assert(frame[3]==0x01);
  puts("OK: 28 puntos, amanecer, dia, dorado, cobre, luna y apagado");
}