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
  assert(f[4]!=0x5A && f[8]!=0x5A);
  id=0x0100;
  assert(encodeManualChannel(RED,90,id,f));
  assert(f[7]==89); // Byte reservado 0x5A
  assert(!encodeManualChannel(3,50,id,f));
  assert(!encodeManualChannel(RED,101,id,f));
  std::puts("OK: 3 canales RGB, XOR, secuencia, bytes reservados");
  std::puts("SIN BLE: no se han enviado comandos a ninguna Chihiros.");
  return 0;
}
