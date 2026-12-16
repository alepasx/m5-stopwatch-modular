#include "gpio_service.h"
#if STOPWATCH_WITH_GPIO
#include "bench_model.h"
#include <M5Unified.h>
#include <DHT.h>
#define RAW_BUFFER_LENGTH 202
#include <IRremote.hpp>
#include <cstdio>

namespace gpio_hw {
namespace {
bool pinField(JsonObjectConst in,const char* key,uint8_t& pin) {
    if(!in[key].is<int>() || !gpio_lab::isSafePin(in[key].as<int>())) return false;
    pin=uint8_t(in[key].as<int>());return true;
}
bool uintField(JsonObjectConst in,const char* key,unsigned& v,unsigned lo,unsigned hi) {
    if(!in[key].is<unsigned>()) return false;
    v=in[key].as<unsigned>();return v>=lo && v<=hi;
}
bool i2cWrite(uint8_t addr,const uint8_t* data,size_t n) {
    const bool started=M5.Ex_I2C.start(addr,false,100000);
    if(!started) {M5.Ex_I2C.stop();return false;}
    const bool ok=M5.Ex_I2C.write(data,n);M5.Ex_I2C.stop();return ok;
}
bool i2cRead(uint8_t addr,uint8_t* data,size_t n) {
    if(!M5.Ex_I2C.start(addr,true,100000)) {M5.Ex_I2C.stop();return false;}
    const bool ok=M5.Ex_I2C.read(data,n,true);M5.Ex_I2C.stop();return ok;
}
}
void GpioService::stopRgb() {
    if(!rgbActive_) return;
    rgbActive_=false;
    String error;
    for(int pin:rgbPins_) if(pin>=0) setPinMode(uint8_t(pin),gpio_lab::PinMode::Input,error);
}
void GpioService::stopIr() {
    if(irPin_<0) return;
    IrReceiver.stop();
    pinMode(irPin_,INPUT);irPin_=-1;state_.irListening=false;
}
void GpioService::benchReleasePin(uint8_t pin) {
    if(rgbActive_) for(int p:rgbPins_) if(p==pin) {stopRgb();break;}
    if(irPin_==pin) stopIr();
}
void GpioService::benchStatus(JsonObject out) const {
    auto rgb=out["rgb"].to<JsonObject>();rgb["active"]=rgbActive_;rgb["common_anode"]=rgbAnode_;
    auto pins=rgb["pins"].to<JsonArray>();for(auto p:rgbPins_) pins.add(p);
    auto values=rgb["values"].to<JsonArray>();for(auto v:rgbValues_) values.add(v);
    auto ir=out["ir"].to<JsonObject>();ir["listening"]=irPin_>=0;ir["pin"]=irPin_;
    ir["protocol"]=irProtocol_;ir["hex"]=irHex_;ir["address"]=irAddress_;ir["command"]=irCommand_;
    ir["bits"]=irBits_;ir["frames"]=irFrames_;ir["overflow"]=irOverflow_;
    auto raw=ir["raw_us"].to<JsonArray>();for(size_t i=0;i<irRawCount_;++i) raw.add(irRaw_[i]);
    out["result"].set(benchResult_.as<JsonObjectConst>());
}
bool GpioService::benchTick() {
    if(irPin_<0 || !IrReceiver.decode()) return false;
    const auto& d=IrReceiver.decodedIRData;
    if(d.flags&IRDATA_FLAGS_IS_REPEAT) {++irFrames_;IrReceiver.resume();return true;}
    irProtocol_=getProtocolString(d.protocol);
    char hex[19];snprintf(hex,sizeof(hex),"0x%016llX",(unsigned long long)d.decodedRawData);
    irHex_=hex;irAddress_=d.address;irCommand_=d.command;irBits_=d.numberOfBits;++irFrames_;
    irOverflow_=(d.flags&IRDATA_FLAGS_WAS_OVERFLOW)!=0;
    irRawCount_=0;
    for(size_t i=1;i<IrReceiver.irparams.rawlen && irRawCount_<irRaw_.size();++i)
        irRaw_[irRawCount_++]=uint16_t(std::min<uint32_t>(65535,uint32_t(IrReceiver.irparams.rawbuf[i])*MICROS_PER_TICK));
    IrReceiver.resume();return true;
}
bool GpioService::benchCommand(JsonObjectConst in,JsonObject out,String& error) {
    const String action=in["action"] | "";
    uint8_t pin=0;
    if(action=="rgb_stop") stopRgb();
    else if(action=="rgb") {
        uint8_t pins[3];unsigned values[3];const char* names[]={"r_pin","g_pin","b_pin"};const char* channels[]={"r","g","b"};
        if(!in["common_anode"].is<bool>()) {error="Select common_anode true/false";return false;}
        for(int i=0;i<3;++i) if(!pinField(in,names[i],pins[i]) || !uintField(in,channels[i],values[i],0,255)) {error="Invalid RGB pins or channels";return false;}
        if(pins[0]==pins[1]||pins[0]==pins[2]||pins[1]==pins[2]) {error="RGB needs three distinct pins";return false;}
        stopRgb();rgbAnode_=in["common_anode"].as<bool>();
        for(int i=0;i<3;++i) {
            if(!setPwm(pins[i],1000,rgbAnode_?100:0,error)) {
                for(int j=0;j<i;++j) setPinMode(pins[j],gpio_lab::PinMode::Input,error);
                return false;
            }
        }
        for(int i=0;i<3;++i) {
            rgbPins_[i]=pins[i];rgbValues_[i]=uint8_t(values[i]);
            ledcWrite(pins[i],bench::rgbDuty(rgbValues_[i],rgbAnode_));
            state_.pins[size_t(gpio_lab::pinIndex(pins[i]))].pwmDuty=uint8_t((values[i]*100+127)/255);
        }
        rgbActive_=true;
    } else if(action=="meter") {
        unsigned reference,supply;
        const String mode=in["mode"] | "";
        if(!pinField(in,"pin",pin)||!gpio_lab::supportsAdc(pin)||!uintField(in,"reference_ohms",reference,100,1000000)||!uintField(in,"supply_mv",supply,1000,3300)||(mode!="resistance"&&mode!="diode")) {error="Invalid ADC1 meter settings";return false;}
        if(mode=="diode" && reference<1000) {error="Diode testing requires at least 1k reference resistor";return false;}
        if(!setPinMode(pin,gpio_lab::PinMode::Adc,error)) return false;
        delay(10);uint32_t sum=0;for(int i=0;i<16;++i) {sum+=analogReadMilliVolts(pin);delay(1);}
        const double mv=sum/16.0;
        benchResult_.clear();auto result=benchResult_.to<JsonObject>();result["kind"]=mode;result["mv"]=mv;result["pin"]=pin;result["at_ms"]=millis();
        auto measured=bench::resistance(mv,supply,reference);
        const char* status=measured.state==bench::MeterState::Valid?"valid":measured.state==bench::MeterState::NearGround?"near_ground":measured.state==bench::MeterState::NearSupply?"open_or_out_of_range":"invalid";
        result["status"]=status;
        if(mode=="resistance" && measured.state==bench::MeterState::Valid) result["ohms"]=measured.ohms;
        if(mode=="diode") {result["forward_mv"]=mv;result["current_ma"]=std::max(0.0,(supply-mv)/reference);}
    } else if(action=="sensor") {
        const String kind=in["sensor"] | "";
        if(kind!="digital"&&kind!="analog"&&kind!="dht11"&&kind!="dht22"&&kind!="sht3x"&&kind!="aht20"&&kind!="bh1750") {error="Unsupported sensor driver";return false;}
        if(uint32_t(millis()-lastSensorRead_)<2100 && lastSensorRead_) {error="Wait two seconds between sensor reads";return false;}
        unsigned addr=0;
        if(kind=="digital"||kind=="analog"||kind=="dht11"||kind=="dht22") {
            if(!pinField(in,"pin",pin)||(kind=="analog"&&!gpio_lab::supportsAdc(pin))) {error="Invalid sensor pin";return false;}
        } else if(!uintField(in,"address",addr,8,119) || (kind=="sht3x"&&addr!=0x44&&addr!=0x45)||(kind=="aht20"&&addr!=0x38)||(kind=="bh1750"&&addr!=0x23&&addr!=0x5c)) {error="Invalid driver address";return false;}
        lastSensorRead_=millis();benchResult_.clear();auto result=benchResult_.to<JsonObject>();result["kind"]=kind;result["at_ms"]=millis();result["valid"]=false;
        if(kind=="digital"||kind=="analog") {
            if(!setPinMode(pin,kind=="analog"?gpio_lab::PinMode::Adc:gpio_lab::PinMode::Input,error)) return false;
            if(kind=="analog") result["mv"]=analogReadMilliVolts(pin);else result["level"]=digitalRead(pin)!=0;
        } else if(kind=="dht11"||kind=="dht22") {
            setPinMode(pin,gpio_lab::PinMode::Input,error);DHT dht(pin,kind=="dht11"?DHT11:DHT22);dht.begin();
            float temperature=dht.readTemperature(),humidity=dht.readHumidity();
            pinMode(pin,INPUT);
            if(!std::isfinite(temperature)||!std::isfinite(humidity)) {error="DHT timeout/checksum failure";return false;}
            result["temperature_c"]=temperature;result["humidity_percent"]=humidity;
        } else {
            setPinMode(10,gpio_lab::PinMode::Input,error);setPinMode(11,gpio_lab::PinMode::Input,error);
            const auto port=M5.Ex_I2C.getPort()>=0?static_cast<i2c_port_t>(M5.Ex_I2C.getPort()):I2C_NUM_0;
            if(!M5.Ex_I2C.begin(port,10,11)) {error="External I2C unavailable";return false;}
            bool ok=false;uint8_t data[7]={};
            if(kind=="sht3x") {
                const uint8_t command[]={0x24,0x00};ok=i2cWrite(addr,command,2);delay(20);ok=ok&&i2cRead(addr,data,6);
                const auto climate=bench::sht3x(data);ok=ok&&climate.valid;
                if(ok) {result["temperature_c"]=climate.temperature;result["humidity_percent"]=climate.humidity;}
            } else if(kind=="aht20") {
                const uint8_t init[]={0xbe,0x08,0x00},command[]={0xac,0x33,0x00};
                ok=i2cWrite(addr,init,3);delay(10);ok=ok&&i2cWrite(addr,command,3);delay(85);ok=ok&&i2cRead(addr,data,7);
                const auto climate=bench::aht20(data);ok=ok&&climate.valid;
                if(ok) {result["temperature_c"]=climate.temperature;result["humidity_percent"]=climate.humidity;}
            } else {
                const uint8_t command=0x20;ok=i2cWrite(addr,&command,1);delay(180);ok=ok&&i2cRead(addr,data,2);
                if(ok) result["lux"]=((data[0]<<8)|data[1])/1.2;
            }
            M5.Ex_I2C.release();pinMode(10,INPUT);pinMode(11,INPUT);
            if(!ok) {error="Sensor NACK, busy or CRC failure";return false;}
        }
        result["valid"]=true;
    } else if(action=="ir_stop") stopIr();
    else if(action=="ir_listen") {
        if(!pinField(in,"pin",pin)) {error="Invalid IR receiver pin";return false;}
        stopIr();setPinMode(pin,gpio_lab::PinMode::Input,error);
        irFrames_=0;irHex_="";irProtocol_="";irRawCount_=0;irOverflow_=false;
        IrReceiver.begin(pin,DISABLE_LED_FEEDBACK);irPin_=pin;state_.irListening=true;
    } else if(action=="ir_send"||action=="ir_raw") {
        if(!pinField(in,"pin",pin)) {error="Invalid IR transmitter pin";return false;}
        uint64_t code=0;unsigned khz=38;
        std::array<uint16_t,200> raw{};size_t count=0;
        if(action=="ir_send") {
            const auto text=in["hex"].as<JsonString>();
            if(!in["hex"].is<const char*>()||!bench::parseHex(std::string_view(text.c_str(),text.size()),code,32)) {error="NEC raw code must be 1-8 hex digits";return false;}
        } else {
            if(!uintField(in,"khz",khz,30,56)||!in["raw_us"].is<JsonArrayConst>()) {error="Invalid raw IR format";return false;}
            uint32_t total=0;for(auto item:in["raw_us"].as<JsonArrayConst>()) {
                if(!item.is<unsigned>()||item.as<unsigned>()<10||item.as<unsigned>()>20000||count==raw.size()) {error="IR raw timings: 1-200 entries, 10-20000 us";return false;}
                total+=item.as<unsigned>();raw[count++]=uint16_t(item.as<unsigned>());
            }
            if(!count||total>250000) {error="IR frame empty or exceeds 250ms";return false;}
        }
        const int resumePin=irPin_==pin?-1:irPin_;if(irPin_>=0) IrReceiver.stop();
        setPinMode(pin,gpio_lab::PinMode::Output,error);IrSender.begin(pin,DISABLE_LED_FEEDBACK);
        if(action=="ir_send") IrSender.sendNECRaw(uint32_t(code),0);else IrSender.sendRaw(raw.data(),count,khz);
        const bool sentPwm=ledcReadFreq(pin)>0;
        ledcDetach(pin);
        setPinMode(pin,gpio_lab::PinMode::Input,error);
        if(resumePin>=0) {IrReceiver.begin(uint8_t(resumePin),DISABLE_LED_FEEDBACK);irPin_=resumePin;}
        if(!sentPwm) {error="No LEDC channel available for infrared";return false;}
    } else {error="Unknown bench action";return false;}
    statusJson(out);return true;
}
}
#endif
