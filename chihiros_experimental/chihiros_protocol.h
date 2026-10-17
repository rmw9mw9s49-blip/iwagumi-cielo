#pragma once
// IWAGUMI CIELO: Chihiros WRGB II Slim - EN ESTUDIO, NO INSTALABLE.
// Codificador de tramas, SIN transmisor BLE ni control de horarios.
// Inspirado en documentacion abierta:
// https://github.com/TheMicDiet/chihiros-led-control/blob/main/docs/protocol.md
#include <stdint.h>
#include <stddef.h>

namespace iwagumi_chihiros {
constexpr uint8_t HEADER=0x5A, TRANSMIT=0x01, MANUAL=0x07;
constexpr uint8_t RED=0, GREEN=1, BLUE=2;
constexpr size_t FRAME_SIZE=9;
constexpr char SERVICE_UUID[]="6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char WRITE_UUID[]="6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char NOTIFY_UUID[]="6e400003-b5a3-f393-e0a9-e50e24dcca9e";

inline bool reservedSequence(uint16_t id){
  return ((id>>8)&0xff)==HEADER || (id&0xff)==HEADER;
}
inline uint8_t checksum(const uint8_t frame[FRAME_SIZE]){
  uint8_t result=frame[1];
  for(size_t i=2;i<FRAME_SIZE-1;i++)result^=frame[i];
  return result;
}
inline bool encodeManualChannel(uint8_t channel,uint8_t percent,uint16_t &nextId,uint8_t out[FRAME_SIZE]){
  if(channel>BLUE || percent>100 || !out)return false;
  for(uint32_t tries=0;tries<65536;tries++){
    const uint16_t id=nextId++;
    if(reservedSequence(id))continue;
    out[0]=HEADER;out[1]=TRANSMIT;out[2]=0x07;
    out[3]=(uint8_t)(id>>8);out[4]=(uint8_t)id;
    out[5]=MANUAL;out[6]=channel;
    // Algunas variantes historicas evitan 0x5A como byte de parametro.
    out[7]=(percent==0x5A)?0x59:percent;
    out[8]=checksum(out);
    if(out[8]!=HEADER)return true;
  }
  return false;
}
}
