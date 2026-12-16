#include "imu_level.h"
#include <cassert>
#include <limits>
int main(){
 using namespace imu_level;
 Model m;
 assert(m.update({0,0,1},{0,0,0},100));
 assert(std::fabs(m.acceleration.z-gravity)<0.001&&m.linear.norm()<0.001&&m.stationary);
 assert(std::fabs(m.rollDegrees)<0.001&&std::fabs(m.pitchDegrees)<0.001);
 m.resetFilter();m.update({0,0.5f,0.8660254f},{0,0,0},200);
 assert(std::fabs(m.rollDegrees-30)<0.01);
 m.resetFilter();m.update({-0.5f,0,0.8660254f},{0,0,0},300);
 assert(std::fabs(m.pitchDegrees-30)<0.01);
 m.startCalibration(400);
 for(unsigned i=0;i<64;++i) m.update({0,0.5f,0.8660254f},{0.5f,-0.2f,0.1f},400+i*50);
 assert(m.calibrationDone&&m.calibration.valid&&!m.calibrating);
 assert(std::fabs(m.calibration.rollZero-30)<0.01&&std::fabs(m.calibration.gyroBias.x-0.5)<0.001);
 m.resetFilter();m.update({0,0.5f,0.8660254f},{0.5f,-0.2f,0.1f},4000);
 assert(std::fabs(m.rollDegrees)<0.01&&m.angular.norm()<0.001);
 m.startCalibration(5000);m.update({0,0,2},{10,0,0},5050);assert(m.samples==0);
 m.update({0,0,2},{10,0,0},21000);assert(m.calibrationFailed&&!m.calibrating);
 assert(!m.update({std::numeric_limits<float>::quiet_NaN(),0,1},{},21100));
 assert(m.update({0,0,0},{},21200)&&m.valid&&!m.stationary&&m.totalG==0);
 assert(!m.update({0,0,1},{6000,0,0},21300));
 assert(std::fabs(wrap(-359)-1)<0.001);
 Model moving;moving.update({0,0,1},{},100);
 moving.update({0.4f,0,1},{},150);assert(moving.linear.x>3);
 Model spin;spin.update({0,0,1},{},100);spin.update({0,0,2},{90,0,0},150);
 assert(spin.rollDegrees>4&&spin.rollDegrees<5);
 const uint32_t t=std::numeric_limits<uint32_t>::max()-200;
 Model wrapTest;wrapTest.startCalibration(t);
 for(unsigned i=0;i<64;++i)wrapTest.update({0,0,1},{},t+i*50);
 assert(wrapTest.calibration.valid);
}
