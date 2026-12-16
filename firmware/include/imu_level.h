#pragma once
#include <cmath>
#include <cstdint>
namespace imu_level {
constexpr float gravity=9.80665f, pi=3.14159265358979323846f;
struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float s)const{return {x*s,y*s,z*s};}
    float norm()const{return std::sqrt(x*x+y*y+z*z);}
    bool finite()const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
inline float wrap(float angle){return std::atan2(std::sin(angle*pi/180),std::cos(angle*pi/180))*180/pi;}
inline float roll(Vec a){return std::atan2(a.y,a.z)*180/pi;}
inline float pitch(Vec a){return std::atan2(-a.x,std::sqrt(a.y*a.y+a.z*a.z))*180/pi;}
struct Calibration { float rollZero=0,pitchZero=0;Vec gyroBias{};bool valid=false; };
class Model {
public:
    Calibration calibration;
    Vec acceleration{},angular{},linear{};
    float rollDegrees=0,pitchDegrees=0,totalG=0;
    bool valid=false,stationary=false,calibrating=false,calibrationDone=false,calibrationFailed=false;
    unsigned samples=0;
    void startCalibration(uint32_t now){calibrating=true;calibrationDone=calibrationFailed=false;samples=0;sumA_={};sumG_={};started_=now;}
    void resetFilter(){initialized_=false;valid=false;}
    bool update(Vec a,Vec gyro,uint32_t now){
        calibrationDone=false;
        if(!a.finite()||!gyro.finite()||a.norm()>32||gyro.norm()>5000) {valid=false;initialized_=false;return false;}
        const float norm=a.norm();stationary=std::fabs(norm-1)<0.06f&&gyro.norm()<3;
        if(calibrating) {
            if(uint32_t(now-started_)>15000) {calibrating=false;calibrationFailed=true;}
            else if(stationary && (!samples||(a-lastA_).norm()<0.025f)) {
                if(!samples) lastA_=a;
                sumA_=sumA_+a;sumG_=sumG_+gyro;
                if(++samples>=64) {
                    const Vec average=sumA_*(1.0f/samples);
                    calibration={roll(average),pitch(average),sumG_*(1.0f/samples),true};
                    calibrating=false;calibrationDone=true;
                }
            } else {samples=0;sumA_={};sumG_={};}
        }
        acceleration=a*gravity;angular=gyro-calibration.gyroBias;totalG=norm;
        if(norm<0.05f) {
            // Free fall is a valid acceleration sample, but supplies no tilt reference.
            stationary=false;linear=(a-gravity_)*gravity;last_=now;valid=true;return true;
        }
        const float dt=uint32_t(now-last_)*0.001f;
        if(!initialized_||dt>0.25f||dt<=0) gravity_=a*(1/norm);
        else {
            const Vec omega=angular*(pi/180);
            Vec predicted=gravity_+Vec{gravity_.y*omega.z-gravity_.z*omega.y,gravity_.z*omega.x-gravity_.x*omega.z,gravity_.x*omega.y-gravity_.y*omega.x}*dt;
            if(norm>0.85f&&norm<1.15f) {const float alpha=std::exp(-dt/0.8f);predicted=predicted*alpha+a*((1-alpha)/norm);}
            const float length=predicted.norm();gravity_=length>0.01f?predicted*(1/length):a*(1/norm);
        }
        initialized_=true;last_=now;valid=true;
        rollDegrees=wrap(roll(gravity_)-calibration.rollZero);pitchDegrees=wrap(pitch(gravity_)-calibration.pitchZero);
        linear=(a-gravity_)*gravity;
        return true;
    }
private:
    Vec gravity_{0,0,1},sumA_{},sumG_{},lastA_{};
    uint32_t last_=0,started_=0;
    bool initialized_=false;
};
}
