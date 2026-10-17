#pragma once
// IWAGUMI CIELO: Chihiros WRGB II Slim - EN ESTUDIO, NO INSTALABLE.
// Codificador de tramas, SIN transmisor BLE ni control de horarios.
// Solo el ID de mensaje evita 0x5A; payload y checksum admiten 0x5A.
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
    // El brillo se transmite VERBATIM: 90 es 0x5A y es legal.
    out[7]=percent;
    out[8]=checksum(out);
    return true;
  }
  return false;
}

// Codifica SOLO el selector de modo, sin borrar horarios.
// 0x03: switchToAuto; 0x12: switchToScene (reaplicar programacion guardada);
// 0x0b: switchToManual. Ninguno tiene comprobacion de aplicacion fisica.
// No usar 0x05 (reset de ajustes automaticos) ni 0x28 (borra escenas).
constexpr size_t MODE_FRAME_SIZE=10;
inline uint8_t checksumMode(const uint8_t frame[MODE_FRAME_SIZE]){
 uint8_t c=frame[1];for(size_t i=2;i<MODE_FRAME_SIZE-1;i++)c^=frame[i];return c;
}
inline bool encodeMode(uint8_t mode,uint16_t &nextId,uint8_t out[MODE_FRAME_SIZE]){
 if(!out || (mode!=0x03 && mode!=0x0b && mode!=0x12))return false;
 for(uint32_t k=0;k<65536;k++){
   uint16_t id=nextId++;if(reservedSequence(id))continue;
   out[0]=HEADER;out[1]=TRANSMIT;out[2]=0x08;
   out[3]=(uint8_t)(id>>8);out[4]=(uint8_t)id;
   out[5]=0x05;out[6]=mode;out[7]=0xff;out[8]=0xff;
   out[9]=checksumMode(out);
   return true;
 }
 return false;
}
}
