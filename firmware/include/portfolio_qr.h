#pragma once
#include <lgfx/utility/lgfx_qrcode.h>
#include <cstring>
#include <vector>
namespace badgeqr {
class Code {
public:
    static constexpr int area=320,origin=(466-area)/2;
    bool create(const char* url) {
        if(!url || std::strlen(url)>192) return false;
        bytes_.resize(lgfx_qrcode_getBufferSize(12));
        for(uint8_t version=1;version<=12;++version) if(lgfx_qrcode_initText(&qr_,bytes_.data(),version,ECC_MEDIUM,url)==0) return true;
        return false;
    }
    int size() const { return qr_.size; }
    int scale() const { return area/(size()+8); }
    int inset() const { return (area-size()*scale())/2; }
    int start() const { return origin+inset(); }
    bool dark(int x,int y) const {
        if(x<0 || y<0 || x>=size() || y>=size()) return false;
        // Normalize the public bitmap bit here: some C headers typedef bool as a byte,
        // so the C getModule API can return 128 instead of the C++ bool ABI's 0/1.
        const unsigned offset=unsigned(y*size()+x);
        return (qr_.modules[offset>>3] & (1u<<(7-(offset&7))))!=0;
    }
private:
    QRCode qr_{};std::vector<uint8_t> bytes_;
};
}
