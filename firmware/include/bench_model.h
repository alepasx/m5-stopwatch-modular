#pragma once
#include <cstdint>
#include <cstddef>
#include <string_view>
#include <cmath>
namespace bench {
inline uint16_t rgbDuty(uint8_t value,bool anode) {
    const uint16_t duty=(uint32_t(value)*4095+127)/255;
    return anode?4095-duty:duty;
}
inline bool parseHex(std::string_view text,uint64_t& value,unsigned maxBits=64) {
    if(text.size()>2 && text[0]=='0' && (text[1]=='x'||text[1]=='X')) text.remove_prefix(2);
    if(text.empty() || text.size()>(maxBits+3)/4) return false;
    uint64_t result=0;
    for(char c:text) {
        unsigned digit=c>='0'&&c<='9'?unsigned(c-'0'):c>='a'&&c<='f'?unsigned(c-'a'+10):c>='A'&&c<='F'?unsigned(c-'A'+10):16;
        if(digit>15) return false;
        result=(result<<4)|digit;
    }
    if(maxBits<64 && result>=(uint64_t(1)<<maxBits)) return false;
    value=result;return true;
}
inline uint8_t crc8(const uint8_t* data,size_t n) {
    uint8_t crc=0xff;
    for(size_t i=0;i<n;++i) {crc^=data[i];for(int b=0;b<8;++b) crc=uint8_t((crc&0x80)?(crc<<1)^0x31:crc<<1);}
    return crc;
}
struct Climate { bool valid;double temperature,humidity; };
inline Climate sht3x(const uint8_t* d) {
    if(crc8(d,2)!=d[2]||crc8(d+3,2)!=d[5]) return {false,0,0};
    return {true,-45+175.0*((d[0]<<8)|d[1])/65535.0,100.0*((d[3]<<8)|d[4])/65535.0};
}
inline Climate aht20(const uint8_t* d) {
    if((d[0]&0x80)||!(d[0]&0x08)||crc8(d,6)!=d[6]) return {false,0,0};
    return {true,200.0*((uint32_t(d[3]&15)<<16)|(uint32_t(d[4])<<8)|d[5])/1048576.0-50,
        100.0*((uint32_t(d[1])<<12)|(uint32_t(d[2])<<4)|(d[3]>>4))/1048576.0};
}
enum class MeterState { Valid, NearGround, NearSupply, Invalid };
struct Resistance { MeterState state;double ohms; };
inline Resistance resistance(double mv,double supplyMv,double reference) {
    if(!std::isfinite(mv)||!std::isfinite(supplyMv)||!std::isfinite(reference)||supplyMv<1000||supplyMv>3300||reference<100||reference>1000000||mv<0||mv>supplyMv+50)
        return {MeterState::Invalid,0};
    if(mv<20) return {MeterState::NearGround,0};
    if(mv>=supplyMv-100 || mv>=3000) return {MeterState::NearSupply,0};
    return {MeterState::Valid,reference*mv/(supplyMv-mv)};
}
}
