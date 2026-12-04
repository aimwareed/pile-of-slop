#include "jpegloader.hpp"
#include "../aw-core-x86/memhook.hpp"

#include <cstring>
#include <memory>

namespace Jpeg {

class Decoder {
    friend class aw::gfx::JPEGLoader;
    enum DecodeResult {
        OK = 0,
        NotAJpeg = 1,
        Unsupported = 2,
        OutOfMemory = 3,
        InternalError = 4,
        SyntaxError = 5,
        FinishedInternal = 6
    };

    struct VlcCode {
        unsigned char bits = 0;
        unsigned char code = 0;
    };

    struct Component {
        int cid = 0;
        int ssx = 0;
        int ssy = 0;
        int width = 0;
        int height = 0;
        int stride = 0;
        int qtsel = 0;
        int actabsel = 0;
        int dctabsel = 0;
        int dcpred = 0;
        unsigned char* pixels = nullptr;
    };

    DecodeResult error = OK;
    const unsigned char* pos = nullptr;
    int size = 0;
    int length = 0;
    int width = 0;
    int height = 0;
    int mbwidth = 0;
    int mbheight = 0;
    int mbsizex = 0;
    int mbsizey = 0;
    int ncomp = 0;
    Component comp[3]{};
    int qtused = 0;
    int qtavail = 0;
    unsigned char qtab[4][64]{};
    VlcCode vlctab[4][65536]{};
    unsigned int buf = 0;
    int bufbits = 0;
    int block[64]{};
    int rstinterval = 0;
    unsigned char* rgb = nullptr;
    char zz[64]{};
    decltype(&aw_malloc) allocMem = &aw_malloc;
    decltype(&aw_free) freeMem = &aw_free;

public:
    Decoder(const unsigned char* data, int byteCount) {
        static constexpr char kZigZag[64] = {
            0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
            12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
            35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
            58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
        };
        std::memcpy(zz, kZigZag, sizeof(zz));
        const DecodeResult result = _Decode(data, byteCount);
        // An early marker exit can leave error clear. A nonempty image needs a completed scan.
        if (result != OK && width != 0 && height != 0 && error == OK)
            error = result;
    }

    ~Decoder() {
        for (int i = 0; i < 3; ++i) {
            if (comp[i].pixels) {
                freeMem(comp[i].pixels);
            }
        }
        if (rgb) {
            freeMem(rgb);
        }
    }

private:
    int _ShowBits(int bits);
    int _GetVLC(VlcCode* vlc, unsigned char* code);
    void _ColIDCT(const int* blk, unsigned char* out, int stride);
    void _DecodeSOF();
    void _DecodeDHT();
    void _SkipMarker();
    void _DecodeScan();
    void _Convert();
    DecodeResult _Decode(const unsigned char* jpeg, int jpegSize);

    static unsigned char clip(int x) {
        if (x < 0) return 0;
        if (x > 255) return 255;
        return static_cast<unsigned char>(x);
    }

    static unsigned short decode16(const unsigned char* p) {
        return static_cast<unsigned short>((p[0] << 8) | p[1]);
    }

    void skip(int count) {
        pos += count;
        size -= count;
        length -= count;
        if (size < 0) {
            error = SyntaxError;
        }
    }

    void decodeLength() {
        if (size < 2) {
            error = SyntaxError;
            return;
        }
        length = decode16(pos);
        if (length > size) {
            error = SyntaxError;
            return;
        }
        skip(2);
    }

    int getBits(int bits) {
        const int res = _ShowBits(bits);
        bufbits -= bits;
        return res;
    }

    void rowIdct(int* blk) {
        int x0, x1, x2, x3, x4, x5, x6, x7, x8;
        if (!((x1 = blk[4] << 11) | (x2 = blk[6]) | (x3 = blk[2]) |
              (x4 = blk[1]) | (x5 = blk[7]) | (x6 = blk[5]) | (x7 = blk[3]))) {
            blk[0] = blk[1] = blk[2] = blk[3] = blk[4] = blk[5] = blk[6] = blk[7] = blk[0] << 3;
            return;
        }
        x0 = (blk[0] << 11) + 128;
        x8 = 565 * (x4 + x5);
        x4 = x8 + (2841 - 565) * x4;
        x5 = x8 - (2841 + 565) * x5;
        x8 = 2408 * (x6 + x7);
        x6 = x8 - (2408 - 1609) * x6;
        x7 = x8 - (2408 + 1609) * x7;
        x8 = x0 + x1;
        x0 -= x1;
        x1 = 1108 * (x3 + x2);
        x2 = x1 - (2676 + 1108) * x2;
        x3 = x1 + (2676 - 1108) * x3;
        x1 = x4 + x6;
        x4 -= x6;
        x6 = x5 + x7;
        x5 -= x7;
        x7 = x8 + x3;
        x8 -= x3;
        x3 = x0 + x2;
        x0 -= x2;
        x2 = (181 * (x4 + x5) + 128) >> 8;
        x4 = (181 * (x4 - x5) + 128) >> 8;
        blk[0] = (x7 + x1) >> 8;
        blk[1] = (x3 + x2) >> 8;
        blk[2] = (x0 + x4) >> 8;
        blk[3] = (x8 + x6) >> 8;
        blk[4] = (x8 - x6) >> 8;
        blk[5] = (x0 - x4) >> 8;
        blk[6] = (x3 - x2) >> 8;
        blk[7] = (x7 - x1) >> 8;
    }

    void decodeDQT() {
        decodeLength();
        while (length >= 65) {
            const int i = pos[0];
            if (i & 0xFC) {
                error = SyntaxError;
                return;
            }
            qtavail |= 1 << i;
            unsigned char* t = &qtab[i][0];
            for (int j = 0; j < 64; ++j) {
                t[j] = pos[j + 1];
            }
            skip(65);
        }
        if (length) {
            error = SyntaxError;
        }
    }

    void decodeDRI() {
        decodeLength();
        if (length < 2) {
            error = SyntaxError;
            return;
        }
        rstinterval = decode16(pos);
        skip(length);
    }

    static unsigned char cf(int x) {
        return clip((x + 64) >> 7);
    }

    void upsampleH(Component& c) {
        const int xmax = c.width - 3;
        auto* out = static_cast<unsigned char*>(allocMem(static_cast<unsigned int>((c.width * c.height) << 1)));
        if (!out) {
            error = OutOfMemory;
            return;
        }
        const unsigned char* lin = c.pixels;
        unsigned char* lout = out;
        for (int y = c.height; y; --y) {
            lout[0] = cf(139 * lin[0] - 11 * lin[1]);
            lout[1] = cf(104 * lin[0] + 27 * lin[1] - 3 * lin[2]);
            lout[2] = cf(28 * lin[0] + 109 * lin[1] - 9 * lin[2]);
            for (int x = 0; x < xmax; ++x) {
                lout[(x << 1) + 3] = cf(111 * lin[x + 1] + 29 * lin[x + 2] - 9 * lin[x] - 3 * lin[x + 3]);
                lout[(x << 1) + 4] = cf(111 * lin[x + 2] + 29 * lin[x + 1] - 9 * lin[x + 3] - 3 * lin[x]);
            }
            lin += c.stride;
            lout += c.width << 1;
            lout[-3] = cf(28 * lin[-1] + 109 * lin[-2] - 9 * lin[-3]);
            lout[-2] = cf(104 * lin[-1] + 27 * lin[-2] - 3 * lin[-3]);
            lout[-1] = cf(139 * lin[-1] - 11 * lin[-2]);
        }
        c.width <<= 1;
        c.stride = c.width;
        freeMem(c.pixels);
        c.pixels = out;
    }

    void upsampleV(Component& c) {
        const int w = c.width;
        const int s1 = c.stride;
        const int s2 = s1 + s1;
        auto* out = static_cast<unsigned char*>(allocMem(static_cast<unsigned int>((c.width * c.height) << 1)));
        if (!out) {
            error = OutOfMemory;
            return;
        }
        for (int x = 0; x < w; ++x) {
            const unsigned char* cin = &c.pixels[x];
            unsigned char* cout = &out[x];
            *cout = cf(139 * cin[0] - 11 * cin[s1]);
            cout += w;
            *cout = cf(104 * cin[0] + 27 * cin[s1] - 3 * cin[s2]);
            cout += w;
            *cout = cf(28 * cin[0] + 109 * cin[s1] - 9 * cin[s2]);
            cout += w;
            cin += s1;
            for (int y = c.height - 3; y; --y) {
                *cout = cf(111 * cin[0] + 29 * cin[s1] - 9 * cin[-s1] - 3 * cin[s2]);
                cout += w;
                *cout = cf(111 * cin[s1] + 29 * cin[0] - 9 * cin[s2] - 3 * cin[-s1]);
                cout += w;
                cin += s1;
            }
            cin += s1;
            *cout = cf(28 * cin[0] + 109 * cin[-s1] - 9 * cin[-s2]);
            cout += w;
            *cout = cf(104 * cin[0] + 27 * cin[-s1] - 3 * cin[-s2]);
            cout += w;
            *cout = cf(139 * cin[0] - 11 * cin[-s1]);
        }
        c.height <<= 1;
        c.stride = c.width;
        freeMem(c.pixels);
        c.pixels = out;
    }

};

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(Decoder) == 0x80310);
#endif

int Decoder::_ShowBits(int bits) {
    if (bits == 0) {
        return 0;
    }
    while (bufbits < bits) {
        if (size <= 0) {
            buf = (buf << 8) | 0xFF;
            bufbits += 8;
            continue;
        }
        const unsigned char newByte = *pos++;
        --size;
        bufbits += 8;
        buf = (buf << 8) | newByte;
        if (newByte == 0xFF) {
            if (size) {
                const unsigned char marker = *pos++;
                --size;
                if (marker != 0) {
                    if ((marker & ~7) == 0xD0) {
                        buf = (buf << 8) | marker;
                        bufbits += 8;
                    } else if (marker == 0xD9) {
                        size = 0;
                    } else {
                        error = SyntaxError;
                    }
                }
            } else {
                error = SyntaxError;
            }
        }
    }
    return (buf >> (bufbits - bits)) & ((1 << bits) - 1);
}

int Decoder::_GetVLC(VlcCode* vlc, unsigned char* code) {
    const int value = _ShowBits(16);
    const int bits = vlc[value].bits;
    if (!bits) {
        error = SyntaxError;
        return 0;
    }
    if (bufbits < bits) {
        _ShowBits(bits);
    }
    bufbits -= bits;
    const unsigned char c = vlc[value].code;
    if (code) {
        *code = c;
    }
    const int extraBits = c & 15;
    if (!extraBits) {
        return 0;
    }
    int res = getBits(extraBits);
    if (res < (1 << (extraBits - 1))) {
        res -= (1 << extraBits) - 1;
    }
    return res;
}

void Decoder::_ColIDCT(const int* blk, unsigned char* out, int stride) {
    int x0, x1, x2, x3, x4, x5, x6, x7, x8;
    if (!((x1 = blk[8 * 4] << 8) | (x2 = blk[8 * 6]) | (x3 = blk[8 * 2]) |
          (x4 = blk[8 * 1]) | (x5 = blk[8 * 7]) | (x6 = blk[8 * 5]) | (x7 = blk[8 * 3]))) {
        const unsigned char v = clip(((blk[0] + 32) >> 6) + 128);
        for (int i = 0; i < 8; ++i) {
            *out = v;
            out += stride;
        }
        return;
    }
    x0 = (blk[0] << 8) + 8192;
    x8 = 565 * (x4 + x5) + 4;
    x4 = (x8 + (2841 - 565) * x4) >> 3;
    x5 = (x8 - (2841 + 565) * x5) >> 3;
    x8 = 2408 * (x6 + x7) + 4;
    x6 = (x8 - (2408 - 1609) * x6) >> 3;
    x7 = (x8 - (2408 + 1609) * x7) >> 3;
    x8 = x0 + x1;
    x0 -= x1;
    x1 = 1108 * (x3 + x2) + 4;
    x2 = (x1 - (2676 + 1108) * x2) >> 3;
    x3 = (x1 + (2676 - 1108) * x3) >> 3;
    x1 = x4 + x6;
    x4 -= x6;
    x6 = x5 + x7;
    x5 -= x7;
    x7 = x8 + x3;
    x8 -= x3;
    x3 = x0 + x2;
    x0 -= x2;
    x2 = (181 * (x4 + x5) + 128) >> 8;
    x4 = (181 * (x4 - x5) + 128) >> 8;
    out[0] = clip(((x7 + x1) >> 14) + 128);
    out += stride;
    out[0] = clip(((x3 + x2) >> 14) + 128);
    out += stride;
    out[0] = clip(((x0 + x4) >> 14) + 128);
    out += stride;
    out[0] = clip(((x8 + x6) >> 14) + 128);
    out += stride;
    out[0] = clip(((x8 - x6) >> 14) + 128);
    out += stride;
    out[0] = clip(((x0 - x4) >> 14) + 128);
    out += stride;
    out[0] = clip(((x3 - x2) >> 14) + 128);
    out += stride;
    out[0] = clip(((x7 - x1) >> 14) + 128);
}

void Decoder::_DecodeSOF() {
    int ssxmax = 0;
    int ssymax = 0;
    decodeLength();
    if (length < 9) {
        error = SyntaxError;
        return;
    }
    if (pos[0] != 8) {
        error = Unsupported;
        return;
    }
    height = decode16(pos + 1);
    width = decode16(pos + 3);
    ncomp = pos[5];
    skip(6);
    if (ncomp != 1 && ncomp != 3) {
        error = Unsupported;
        return;
    }
    if (length < ncomp * 3) {
        error = SyntaxError;
        return;
    }
    for (int i = 0; i < ncomp; ++i) {
        Component& c = comp[i];
        c.cid = pos[0];
        c.ssx = pos[1] >> 4;
        c.ssy = pos[1] & 15;
        if (!c.ssx || !c.ssy) {
            error = SyntaxError;
            return;
        }
        if ((c.ssx & (c.ssx - 1)) || (c.ssy & (c.ssy - 1))) {
            error = Unsupported;
            return;
        }
        c.qtsel = pos[2];
        if (c.qtsel & 0xFC) {
            error = SyntaxError;
            return;
        }
        skip(3);
        qtused |= 1 << c.qtsel;
        if (c.ssx > ssxmax) ssxmax = c.ssx;
        if (c.ssy > ssymax) ssymax = c.ssy;
    }

    mbsizex = ssxmax << 3;
    mbsizey = ssymax << 3;
    mbwidth = (width + mbsizex - 1) / mbsizex;
    mbheight = (height + mbsizey - 1) / mbsizey;

    for (int i = 0; i < ncomp; ++i) {
        Component& c = comp[i];
        c.width = (width * c.ssx + ssxmax - 1) / ssxmax;
        c.stride = (c.width + 7) & ~7;
        c.height = (height * c.ssy + ssymax - 1) / ssymax;
        c.stride = mbwidth * mbsizex * c.ssx / ssxmax;
        if ((c.width < 3 && c.ssx != ssxmax) || (c.height < 3 && c.ssy != ssymax)) {
            error = Unsupported;
            return;
        }
        c.pixels = static_cast<unsigned char*>(allocMem(static_cast<unsigned int>(c.stride * (mbheight * mbsizey * c.ssy / ssymax))));
        if (!c.pixels) {
            error = OutOfMemory;
            return;
        }
    }
    if (ncomp == 3) {
        rgb = static_cast<unsigned char*>(allocMem(static_cast<unsigned int>(width * height * 3)));
        if (!rgb) {
            error = OutOfMemory;
            return;
        }
    }
    skip(length);
}

void Decoder::_DecodeDHT() {
    decodeLength();
    while (length >= 17) {
        int val = pos[0];
        if (val & 0xEC) {
            error = SyntaxError;
            return;
        }
        if (val & 0x02) {
            error = Unsupported;
            return;
        }
        val = (val | (val >> 3)) & 3;
        unsigned char counts[16]{};
        for (int currcnt = 0; currcnt < 16; ++currcnt) {
            counts[currcnt] = pos[currcnt + 1];
        }
        skip(17);
        VlcCode* vlc = vlctab[val];
        int remain = 65536;
        int spread = 65536;
        for (int codelen = 1; codelen <= 16; ++codelen) {
            spread >>= 1;
            const int currcnt = counts[codelen - 1];
            if (!currcnt) {
                continue;
            }
            if (length < currcnt) {
                error = SyntaxError;
                return;
            }
            remain -= currcnt << (16 - codelen);
            if (remain < 0) {
                error = SyntaxError;
                return;
            }
            for (int i = 0; i < currcnt; ++i) {
                const unsigned char code = pos[i];
                for (int j = spread; j; --j) {
                    vlc->bits = static_cast<unsigned char>(codelen);
                    vlc->code = code;
                    ++vlc;
                }
            }
            skip(currcnt);
        }
        while (remain--) {
            vlc->bits = 0;
            ++vlc;
        }
    }
    if (length) {
        error = SyntaxError;
    }
}

void Decoder::_SkipMarker() {
    decodeLength();
    skip(length);
}

void Decoder::_DecodeScan() {
    int rstcount = rstinterval;
    int nextrst = 0;
    decodeLength();
    if (length < 4 + 2 * ncomp) {
        error = SyntaxError;
        return;
    }
    if (pos[0] != ncomp) {
        error = Unsupported;
        return;
    }
    skip(1);
    for (int i = 0; i < ncomp; ++i) {
        Component& c = comp[i];
        if (pos[0] != c.cid || (pos[1] & 0xEE)) {
            error = SyntaxError;
            return;
        }
        c.dctabsel = pos[1] >> 4;
        c.actabsel = (pos[1] & 1) | 2;
        skip(2);
    }
    if (pos[0] != 0 || pos[1] != 63 || pos[2] != 0) {
        error = Unsupported;
        return;
    }
    skip(length);

    for (int mby = 0; mby < mbheight; ++mby) {
        for (int mbx = 0; mbx < mbwidth; ++mbx) {
            for (int i = 0; i < ncomp; ++i) {
                Component& c = comp[i];
                for (int sby = 0; sby < c.ssy; ++sby) {
                    for (int sbx = 0; sbx < c.ssx; ++sbx) {
                        unsigned char* out = &c.pixels[((mby * c.ssy + sby) * c.stride + mbx * c.ssx + sbx) << 3];
                        std::memset(block, 0, sizeof(block));
                        c.dcpred += _GetVLC(vlctab[c.dctabsel], nullptr);
                        block[0] = c.dcpred * qtab[c.qtsel][0];

                        int coef = 0;
                        do {
                            unsigned char code = 0;
                            const int value = _GetVLC(vlctab[c.actabsel], &code);
                            if (!code) {
                                break;
                            }
                            if (!(code & 0x0F) && code != 0xF0) {
                                error = SyntaxError;
                                return;
                            }
                            coef += (code >> 4) + 1;
                            if (coef > 63) {
                                error = SyntaxError;
                                return;
                            }
                            block[static_cast<int>(zz[coef])] = value * qtab[c.qtsel][coef];
                        } while (coef < 63);

                        for (int r = 0; r < 64; r += 8) {
                            rowIdct(&block[r]);
                        }
                        for (int r = 0; r < 8; ++r) {
                            _ColIDCT(&block[r], &out[r], c.stride);
                        }
                        if (error) {
                            return;
                        }
                    }
                }
            }
            if (rstinterval && !(--rstcount)) {
                bufbits &= ~7;
                const int marker = getBits(16);
                if ((marker & 0xFFF8) != 0xFFD0 || (marker & 7) != nextrst) {
                    error = SyntaxError;
                    return;
                }
                nextrst = (nextrst + 1) & 7;
                rstcount = rstinterval;
                for (int i = 0; i < 3; ++i) {
                    comp[i].dcpred = 0;
                }
            }
        }
    }
    error = FinishedInternal;
}

void Decoder::_Convert() {
    for (int i = 0; i < ncomp; ++i) {
        Component& c = comp[i];
        while (c.width < width || c.height < height) {
            if (c.width < width) upsampleH(c);
            if (error) return;
            if (c.height < height) upsampleV(c);
            if (error) return;
        }
    }
    if (ncomp == 3) {
        unsigned char* prgb = rgb;
        const unsigned char* py = comp[0].pixels;
        const unsigned char* pcb = comp[1].pixels;
        const unsigned char* pcr = comp[2].pixels;
        for (int yy = height; yy; --yy) {
            for (int x = 0; x < width; ++x) {
                const int y = py[x] << 8;
                const int cb = pcb[x] - 128;
                const int cr = pcr[x] - 128;
                *prgb++ = clip((y + 359 * cr + 128) >> 8);
                *prgb++ = clip((y - 88 * cb - 183 * cr + 128) >> 8);
                *prgb++ = clip((y + 454 * cb + 128) >> 8);
            }
            py += comp[0].stride;
            pcb += comp[1].stride;
            pcr += comp[2].stride;
        }
    } else if (comp[0].width != comp[0].stride) {
        unsigned char* pin = &comp[0].pixels[comp[0].stride];
        unsigned char* pout = &comp[0].pixels[comp[0].width];
        for (int y = comp[0].height - 1; y; --y) {
            std::memcpy(pout, pin, static_cast<size_t>(comp[0].width));
            pin += comp[0].stride;
            pout += comp[0].width;
        }
        comp[0].stride = comp[0].width;
    }
}

Decoder::DecodeResult Decoder::_Decode(const unsigned char* jpeg, int jpegSize) {
    pos = jpeg;
    size = jpegSize & 0x7FFFFFFF;
    if (size < 2 || !pos || pos[0] != 0xFF || pos[1] != 0xD8) {
        return NotAJpeg;
    }
    skip(2);
    while (!error) {
        if (size < 2 || pos[0] != 0xFF) {
            return SyntaxError;
        }
        skip(2);
        switch (pos[-1]) {
        case 0xC0: _DecodeSOF(); break;
        case 0xC4: _DecodeDHT(); break;
        case 0xDA: _DecodeScan(); break;
        case 0xDB: decodeDQT(); break;
        case 0xDD: decodeDRI(); break;
        case 0xFE: _SkipMarker(); break;
        default:
            if ((pos[-1] & 0xF0) == 0xE0) {
                _SkipMarker();
            } else {
                return Unsupported;
            }
        }
    }
    if (error != FinishedInternal) {
        return error;
    }
    error = OK;
    _Convert();
    return error;
}

} // namespace Jpeg

namespace aw::gfx {

bool JPEGLoader::LoadFromBuffer(const unsigned char* buffer, unsigned int size) {
    auto decoder = std::make_unique<Jpeg::Decoder>(buffer, static_cast<int>(size));
    if (decoder->error != Jpeg::Decoder::OK) {
        return false;
    }

    width = static_cast<unsigned int>(decoder->width);
    height = static_cast<unsigned int>(decoder->height);
    const unsigned int count = width * height;
    pixels.resize(static_cast<size_t>(count) * 4u, 0);

    if (decoder->ncomp == 1) {
        const unsigned char* gray = decoder->comp[0].pixels;
        for (unsigned int i = 0; i < count; ++i) {
            pixels[4u * i + 0] = gray[i];
            pixels[4u * i + 1] = gray[i];
            pixels[4u * i + 2] = gray[i];
            pixels[4u * i + 3] = 255;
        }
    } else {
        const unsigned char* rgb = decoder->rgb;
        for (unsigned int i = 0; i < count; ++i) {
            pixels[4u * i + 0] = rgb[3u * i + 0];
            pixels[4u * i + 1] = rgb[3u * i + 1];
            pixels[4u * i + 2] = rgb[3u * i + 2];
            pixels[4u * i + 3] = 255;
        }
    }
    return true;
}

} // namespace aw::gfx
