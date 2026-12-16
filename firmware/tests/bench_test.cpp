#include "bench_model.h"
#include <cassert>
#include <limits>
int main() {
    using namespace bench;
    for(int v=0;v<=255;++v) {
        assert(rgbDuty(uint8_t(v),false)+rgbDuty(uint8_t(v),true)==4095);
        if(v) assert(rgbDuty(uint8_t(v),false)>rgbDuty(uint8_t(v-1),false));
    }
    assert(rgbDuty(0,false)==0 && rgbDuty(255,false)==4095);
    uint64_t value=123;
    assert(parseHex("0x20DF10EF",value,32)&&value==0x20DF10EF);
    for(auto text:{"","0x","-1","0xGG","100000000","123\n"}) assert(!parseHex(text,value,32));
    assert(parseHex("FFFFFFFFFFFFFFFF",value)&&value==std::numeric_limits<uint64_t>::max());
    uint8_t bytes[]={0xbe,0xef};assert(crc8(bytes,2)==0x92);
    uint8_t sht[]={0x66,0x66,0,0x80,0x00,0};sht[2]=crc8(sht,2);sht[5]=crc8(sht+3,2);
    auto climate=sht3x(sht);assert(climate.valid&&std::abs(climate.temperature-25)<0.01&&std::abs(climate.humidity-50)<0.01);
    sht[2]^=1;assert(!sht3x(sht).valid);
    uint8_t aht[]={0x08,0x80,0x00,0x06,0x00,0x00,0};aht[6]=crc8(aht,6);
    climate=aht20(aht);assert(climate.valid&&climate.temperature==25&&climate.humidity==50);
    aht[0]|=0x80;aht[6]=crc8(aht,6);assert(!aht20(aht).valid);
    aht[0]=0;aht[6]=crc8(aht,6);assert(!aht20(aht).valid);
    aht[0]=8;assert(!aht20(aht).valid);
    auto half=resistance(1650,3300,1000);assert(half.state==MeterState::Valid&&half.ohms==1000);
    assert(resistance(0,3300,1000).state==MeterState::NearGround);
    assert(resistance(3100,3300,1000).state==MeterState::NearSupply);
    assert(resistance(4000,3300,1000).state==MeterState::Invalid);
    assert(resistance(1000,5000,1000).state==MeterState::Invalid);
    assert(resistance(1000,3300,0).state==MeterState::Invalid);
    assert(resistance(std::numeric_limits<double>::quiet_NaN(),3300,1000).state==MeterState::Invalid);
}
