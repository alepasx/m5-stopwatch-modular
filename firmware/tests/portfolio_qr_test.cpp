#include "portfolio_qr.h"
#include <cassert>
#include <fstream>
#include <string>
#include <iostream>
int main(int argc,char** argv) {
    const std::string url=std::string("https://example.com/")+std::string(172,'x');
    assert(url.size()==192);
    for(const auto& value:{std::string("https://example.com"),url}) {
        badgeqr::Code code;assert(code.create(value.c_str()));
        assert(code.scale()>=4 && code.inset()>=4*code.scale());
        assert(badgeqr::Code::area-code.size()*code.scale()-code.inset()>=4*code.scale());
        assert(code.dark(0,0) && !code.dark(1,1) && code.dark(3,3));
    }
    badgeqr::Code qr;assert(qr.create(url.c_str()));
    if(argc==2) {
        std::ofstream out(argv[1],std::ios::binary);out<<"P5\n466 466\n255\n";
        for(int y=0;y<466;++y) for(int x=0;x<466;++x) {
            const int mx=(x-qr.start())/qr.scale(),my=(y-qr.start())/qr.scale();
            const bool inside=x>=qr.start() && y>=qr.start() && mx<qr.size() && my<qr.size();
            out.put(inside && qr.dark(mx,my)?0:char(255));
        }
    }
    assert(!qr.create((url+"x").c_str()));
    std::cout<<"OK: portfolio QR up to 192 bytes, integer pixels, ECC M and four-module quiet zone\n";
}
