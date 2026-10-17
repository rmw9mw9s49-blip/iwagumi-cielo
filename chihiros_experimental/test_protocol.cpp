#include "chihiros_protocol.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace iwagumi_chihiros;
int main(){
  uint8_t f[FRAME_SIZE]={};
  uint16_t id=0x0020;
  assert(encodeManualChannel(RED,100,id,f));
  const uint8_t documented[9]={0x5A,0x01,0x07,0x00,0x20,0x07,0x00,0x64,0x45};
  assert(std::memcmp(f,documented,9)==0);
  assert(id==0x0021);
  assert(encodeManualChannel(GREEN,60,id,f));
  assert(f[6]==GREEN && f[7]==60 && f[8]==checksum(f));
  assert(encodeManualChannel(BLUE,55,id,f));
  assert(f[6]==BLUE && f[7]==55 && f[8]==checksum(f));
  id=0x005A;
  assert(encodeManualChannel(RED,25,id,f));
  assert(f[4]!=0x5A && f[8]==checksum(f));
  id=0x0100;
  assert(encodeManualChannel(RED,90,id,f));
  assert(f[7]==90 && f[7]==0x5A); // Byte 0x5A legal en payload
  assert(!encodeManualChannel(3,50,id,f));
  assert(!encodeManualChannel(RED,101,id,f));
  id=1;
  assert(encodeManualChannel(RED,90,id,f));
  const uint8_t captured90[9]={0x5A,0x01,0x07,0x00,0x01,0x07,0x00,0x5A,0x5A};
  assert(std::memcmp(f,captured90,9)==0); // Ejemplo real documentado.
  // Confirmar tramas de modo: no escribir estas ordenes en la luz en este test.
  uint8_t modeFrame[MODE_FRAME_SIZE]={};
  uint16_t modeId=0x20;
  assert(encodeMode(0x0b,modeId,modeFrame));
  assert(modeFrame[0]==0x5a && modeFrame[2]==0x08 && modeFrame[5]==0x05);
  assert(modeFrame[6]==0x0b && modeFrame[7]==0xff && modeFrame[8]==0xff);
  assert(modeFrame[9]==checksumMode(modeFrame));
  assert(encodeMode(0x12,modeId,modeFrame));
  assert(modeFrame[6]==0x12 && modeFrame[9]==checksumMode(modeFrame));
  assert(encodeMode(0x03,modeId,modeFrame));
  assert(modeFrame[6]==0x03 && modeFrame[9]==checksumMode(modeFrame));
  assert(!encodeMode(0x05,modeId,modeFrame)); // reset prohibido
  assert(!encodeMode(0x28,modeId,modeFrame)); // borrar escena prohibido
  std::puts("OK: 3 canales RGB, XOR, IDs reservados, bytes 0x5A legales, modo manual y AUTO");
  std::puts("SIN BLE: no se han enviado comandos a ninguna Chihiros.");
  return 0;
}
