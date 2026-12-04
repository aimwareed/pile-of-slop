#include "pngloader.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#endif

namespace {
// The Up filter at RVA 0x177ed0 adds filtered bytes to the preceding row modulo 256.
void unfilterUp(unsigned char* row, const unsigned char* filtered,
                const unsigned char* previous, unsigned int length) {
    unsigned int i = 0;
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    const auto destination = reinterpret_cast<std::uintptr_t>(row);
    auto disjoint = [&](const unsigned char* input) {
        const auto source = reinterpret_cast<std::uintptr_t>(input);
        const auto distance = source < destination ? destination - source : source - destination;
        return distance >= length;
    };
    if (length >= 8 && disjoint(filtered) && disjoint(previous)) {
        for (; i < (length & ~63u); i += 64) {
            for (unsigned int lane = 0; lane < 64; lane += 16) {
                const auto a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(filtered + i + lane));
                const auto b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(previous + i + lane));
                _mm_storeu_si128(reinterpret_cast<__m128i*>(row + i + lane), _mm_add_epi8(a, b));
            }
        }
        for (; i < (length & ~7u); i += 8) {
            const auto a = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(filtered + i));
            const auto b = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(previous + i));
            _mm_storel_epi64(reinterpret_cast<__m128i*>(row + i), _mm_add_epi8(a, b));
        }
    }
#endif
    for (; i < length; ++i) row[i] = static_cast<unsigned char>(filtered[i] + previous[i]);
}
}

int picoDecodePNG(
    std::vector<unsigned char>& outImage,
    unsigned long& outWidth,
    unsigned long& outHeight,
    const unsigned char* inPng,
    unsigned int inSize,
    bool convertToRgba) {
    static const std::vector<unsigned long> LENBASE = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static const std::vector<unsigned long> LENEXTRA = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
    };
    static const std::vector<unsigned long> DISTBASE = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
    };
    static const std::vector<unsigned long> DISTEXTRA = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
    };
    static const std::vector<unsigned long> CLCL = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
    };

    struct Zlib {
        struct HuffmanTree {
            std::vector<unsigned long> tree2d;

            int makeFromLengths(const std::vector<unsigned long>& bitlen, unsigned long maxbitlen) {
                const size_t numcodes = bitlen.size();
                std::vector<unsigned long> tree1d(numcodes, 0);
                std::vector<unsigned long> blcount(maxbitlen + 1, 0);
                std::vector<unsigned long> nextcode(maxbitlen + 1, 0);

                for (size_t i = 0; i < numcodes; ++i) {
                    ++blcount[bitlen[i]];
                }
                for (unsigned long bits = 1; bits <= maxbitlen; ++bits) {
                    nextcode[bits] = (nextcode[bits - 1] + blcount[bits - 1]) << 1;
                }
                for (size_t n = 0; n < numcodes; ++n) {
                    if (bitlen[n] != 0) {
                        tree1d[n] = nextcode[bitlen[n]]++;
                    }
                }

                tree2d.assign(numcodes * 2, 0x7FFFu);
                unsigned long nodefilled = 0;
                unsigned long treepos = 0;

                for (size_t n = 0; n < numcodes; ++n) {
                    for (unsigned long i = 0; i < bitlen[n]; ++i) {
                        const unsigned long bit = (tree1d[n] >> (bitlen[n] - i - 1)) & 1u;
                        if (treepos > numcodes - 2) {
                            return 55;
                        }
                        const unsigned long idx = 2 * treepos + bit;
                        if (tree2d[idx] == 0x7FFFu) {
                            if (i + 1 == bitlen[n]) {
                                tree2d[idx] = static_cast<unsigned long>(n);
                                treepos = 0;
                            } else {
                                tree2d[idx] = static_cast<unsigned long>(++nodefilled + numcodes);
                                treepos = nodefilled;
                            }
                        } else {
                            treepos = tree2d[idx] - static_cast<unsigned long>(numcodes);
                        }
                    }
                }
                return 0;
            }
        };

        static unsigned long readBitsFromStream(unsigned int& bp, const unsigned char* in, unsigned int nbits) {
            unsigned long result = 0;
            for (unsigned int i = 0; i < nbits; ++i) {
                const unsigned long bit = (in[bp >> 3] >> (bp & 7u)) & 1u;
                ++bp;
                result |= bit << i;
            }
            return result;
        }

        struct Inflator {
            int error = 0;
            HuffmanTree codetree;
            HuffmanTree codetreeD;
            HuffmanTree codelengthcodetree;

            unsigned long huffmanDecodeSymbol(
                const unsigned char* in,
                unsigned int& bp,
                const HuffmanTree& codetreeRef,
                unsigned int inlength) {
                unsigned int treepos = 0;
                const unsigned int numcodes = static_cast<unsigned int>(codetreeRef.tree2d.size()) >> 1;
                for (;;) {
                    if ((bp & 7u) == 0 && (bp >> 3) > inlength) {
                        error = 10;
                        return 0;
                    }
                    const unsigned int bit = (in[bp >> 3] >> (bp & 7u)) & 1u;
                    ++bp;
                    if (treepos >= numcodes) {
                        error = 11;
                        return 0;
                    }
                    const unsigned long ct = codetreeRef.tree2d[2 * treepos + bit];
                    if (ct < numcodes) {
                        error = 0;
                        return ct;
                    }
                    treepos = ct - numcodes;
                }
            }

            void generateFixedTrees(HuffmanTree& tree, HuffmanTree& treeD) {
                std::vector<unsigned long> bitlen(288, 8);
                for (size_t i = 144; i <= 255; ++i) {
                    bitlen[i] = 9;
                }
                for (size_t i = 256; i <= 279; ++i) {
                    bitlen[i] = 7;
                }
                std::vector<unsigned long> bitlenD(32, 5);
                tree.makeFromLengths(bitlen, 15);
                treeD.makeFromLengths(bitlenD, 15);
            }

            void getTreeInflateDynamic(
                HuffmanTree& tree,
                HuffmanTree& treeD,
                const unsigned char* in,
                unsigned int& bp,
                unsigned int inlength) {
                std::vector<unsigned long> bitlen(288, 0);
                std::vector<unsigned long> bitlenD(32, 0);
                if ((bp >> 3) >= inlength - 2) {
                    error = 49;
                    return;
                }

                const unsigned int hlit = readBitsFromStream(bp, in, 5) + 257;
                const unsigned int hdist = readBitsFromStream(bp, in, 5) + 1;
                const unsigned int hclen = readBitsFromStream(bp, in, 4) + 4;

                std::vector<unsigned long> codelengthcode(19, 0);
                for (unsigned int i = 0; i < 19; ++i) {
                    codelengthcode[CLCL[i]] = (i < hclen) ? readBitsFromStream(bp, in, 3) : 0;
                }
                error = codelengthcodetree.makeFromLengths(codelengthcode, 7);
                if (error) {
                    return;
                }

                const unsigned int total = hlit + hdist;
                unsigned int i = 0;
                while (i < total) {
                    const unsigned long code = huffmanDecodeSymbol(in, bp, codelengthcodetree, inlength);
                    if (error) {
                        return;
                    }
                    if (code <= 15) {
                        if (i < hlit) {
                            bitlen[i] = code;
                        } else {
                            bitlenD[i - hlit] = code;
                        }
                        ++i;
                    } else if (code == 16) {
                        if ((bp >> 3) >= inlength) {
                            error = 50;
                            return;
                        }
                        const unsigned int replength = 3 + readBitsFromStream(bp, in, 2);
                        const unsigned long value = (i - 1 < hlit) ? bitlen[i - 1] : bitlenD[i - hlit - 1];
                        for (unsigned int n = 0; n < replength; ++n) {
                            if (i >= total) {
                                error = 13;
                                return;
                            }
                            if (i < hlit) {
                                bitlen[i] = value;
                            } else {
                                bitlenD[i - hlit] = value;
                            }
                            ++i;
                        }
                    } else if (code == 17) {
                        if ((bp >> 3) >= inlength) {
                            error = 50;
                            return;
                        }
                        const unsigned int replength = 3 + readBitsFromStream(bp, in, 3);
                        for (unsigned int n = 0; n < replength; ++n) {
                            if (i >= total) {
                                error = 14;
                                return;
                            }
                            if (i < hlit) {
                                bitlen[i] = 0;
                            } else {
                                bitlenD[i - hlit] = 0;
                            }
                            ++i;
                        }
                    } else if (code == 18) {
                        if ((bp >> 3) >= inlength) {
                            error = 50;
                            return;
                        }
                        const unsigned int replength = 11 + readBitsFromStream(bp, in, 7);
                        for (unsigned int n = 0; n < replength; ++n) {
                            if (i >= total) {
                                error = 15;
                                return;
                            }
                            if (i < hlit) {
                                bitlen[i] = 0;
                            } else {
                                bitlenD[i - hlit] = 0;
                            }
                            ++i;
                        }
                    } else {
                        error = 16;
                        return;
                    }
                }

                if (bitlen[256] == 0) {
                    error = 64;
                    return;
                }
                error = tree.makeFromLengths(bitlen, 15);
                if (error) {
                    return;
                }
                error = treeD.makeFromLengths(bitlenD, 15);
            }

            void inflateHuffmanBlock(
                std::vector<unsigned char>& out,
                const unsigned char* in,
                unsigned int& bp,
                unsigned int& pos,
                unsigned int inlength,
                unsigned long btype) {
                if (btype == 1) {
                    generateFixedTrees(codetree, codetreeD);
                } else if (btype == 2) {
                    getTreeInflateDynamic(codetree, codetreeD, in, bp, inlength);
                    if (error) {
                        return;
                    }
                }

                for (;;) {
                    const unsigned long code = huffmanDecodeSymbol(in, bp, codetree, inlength);
                    if (error) {
                        return;
                    }
                    if (code == 256) {
                        return;
                    }
                    if (code <= 255) {
                        if (pos >= out.size()) {
                            out.resize((pos + 1) * 2);
                        }
                        out[pos++] = static_cast<unsigned char>(code);
                    } else if (code >= 257 && code <= 285) {
                        unsigned int length = LENBASE[code - 257];
                        if ((bp >> 3) >= inlength) {
                            error = 51;
                            return;
                        }
                        length += readBitsFromStream(bp, in, LENEXTRA[code - 257]);
                        const unsigned long codeD = huffmanDecodeSymbol(in, bp, codetreeD, inlength);
                        if (error) {
                            return;
                        }
                        if (codeD > 29) {
                            error = 18;
                            return;
                        }
                        unsigned int distance = DISTBASE[codeD];
                        if ((bp >> 3) >= inlength) {
                            error = 51;
                            return;
                        }
                        distance += readBitsFromStream(bp, in, DISTEXTRA[codeD]);
                        const unsigned int start = pos;
                        if (pos + length >= out.size()) {
                            out.resize((pos + length) * 2);
                        }
                        unsigned int back = start - distance;
                        for (unsigned int num = 0; num < length; ++num) {
                            out[pos++] = out[back++];
                            if (back >= start) {
                                back = start - distance;
                            }
                        }
                    }
                }
            }

            void inflate(std::vector<unsigned char>& out, const std::vector<unsigned char>& in, unsigned int inpos) {
                unsigned int bp = 0;
                unsigned int pos = 0;
                error = 0;
                const unsigned int inlength = static_cast<unsigned int>(in.size() - inpos);
                const unsigned char* data = in.data() + inpos;

                unsigned long bfinal = 0;
                while (!bfinal && !error) {
                    if ((bp >> 3) >= inlength) {
                        error = 52;
                        return;
                    }
                    bfinal = readBitsFromStream(bp, data, 1);
                    const unsigned long btype = readBitsFromStream(bp, data, 2);
                    if (btype == 3) {
                        error = 20;
                        return;
                    }
                    if (btype == 0) {
                        while ((bp & 7u) != 0) {
                            ++bp;
                        }
                        const unsigned int p = bp >> 3;
                        if (p + 4 >= inlength) {
                            error = 52;
                            return;
                        }
                        const unsigned int len = data[p] | (data[p + 1] << 8);
                        const unsigned int nlen = data[p + 2] | (data[p + 3] << 8);
                        if (len + nlen != 0xFFFFu) {
                            error = 21;
                            return;
                        }
                        const unsigned int bytePos = p + 4;
                        if (pos + len >= out.size()) {
                            out.resize(pos + len);
                        }
                        if (bytePos + len > inlength) {
                            error = 23;
                            return;
                        }
                        std::memcpy(out.data() + pos, data + bytePos, len);
                        pos += len;
                        bp = (bytePos + len) * 8;
                    } else {
                        inflateHuffmanBlock(out, data, bp, pos, inlength, btype);
                    }
                }
                if (!error) {
                    out.resize(pos);
                }
            }
        };

        int decompress(std::vector<unsigned char>& out, const std::vector<unsigned char>& in) {
            if (in.size() < 2) {
                return 53;
            }
            const unsigned int cmf = in[0];
            const unsigned int flg = in[1];
            if (((cmf << 8) + flg) % 31u != 0) {
                return 24;
            }
            if ((cmf & 0x0Fu) != 8u || (cmf & 0xF0u) > 0x70u) {
                return 25;
            }
            if ((flg & 0x20u) != 0) {
                return 26;
            }
            Inflator inflator;
            inflator.inflate(out, in, 2);
            return inflator.error;
        }
    };

    struct PNG {
        struct Info {
            unsigned long width = 0;
            unsigned long height = 0;
            unsigned long colorType = 0;
            unsigned long bitDepth = 0;
            unsigned long compressionMethod = 0;
            unsigned long filterMethod = 0;
            unsigned long interlaceMethod = 0;
            unsigned long key_r = 0;
            unsigned long key_g = 0;
            unsigned long key_b = 0;
            bool key_defined = false;
            std::vector<unsigned char> palette;
            int error = 0;
        } info;

        unsigned long read32bitInt(const unsigned char* buffer) const {
            return (static_cast<unsigned long>(buffer[0]) << 24) |
                   (static_cast<unsigned long>(buffer[1]) << 16) |
                   (static_cast<unsigned long>(buffer[2]) << 8) |
                   static_cast<unsigned long>(buffer[3]);
        }

        static unsigned long readBitsFromReversedStream(unsigned int& bitp, const unsigned char* bits, unsigned long nbits) {
            unsigned long result = 0;
            for (unsigned long i = 0; i < nbits; ++i) {
                const unsigned long shift = nbits - 1u - i;
                const unsigned long bit = (bits[bitp >> 3] >> (7u - (bitp & 7u))) & 1u;
                ++bitp;
                result += bit << shift;
            }
            return result;
        }

        static void setBitOfReversedStream(unsigned int& bitp, unsigned char* bits, unsigned long bit) {
            if (bit) {
                bits[bitp >> 3] |= static_cast<unsigned char>(1u << (7u - (bitp & 7u)));
            }
            ++bitp;
        }

        unsigned char paethPredictor(short a, short b, short c) const {
            const short p = static_cast<short>(a + b - c);
            const short pa = p > a ? static_cast<short>(p - a) : static_cast<short>(a - p);
            const short pb = p > b ? static_cast<short>(p - b) : static_cast<short>(b - p);
            const short pc = p > c ? static_cast<short>(p - c) : static_cast<short>(c - p);
            if (pa <= pb && pa <= pc) {
                return static_cast<unsigned char>(a);
            }
            if (pb <= pc) {
                return static_cast<unsigned char>(b);
            }
            return static_cast<unsigned char>(c);
        }

        void unFilterScanline(
            unsigned char* recon,
            const unsigned char* scanline,
            const unsigned char* precon,
            unsigned int bytewidth,
            unsigned long filterType,
            unsigned int length) {
            switch (filterType) {
            case 0:
                for (unsigned int i = 0; i < length; ++i) {
                    recon[i] = scanline[i];
                }
                break;
            case 1:
                for (unsigned int i = 0; i < bytewidth; ++i) {
                    recon[i] = scanline[i];
                }
                for (unsigned int i = bytewidth; i < length; ++i) {
                    recon[i] = static_cast<unsigned char>(scanline[i] + recon[i - bytewidth]);
                }
                break;
            case 2:
                if (precon) {
                    unfilterUp(recon, scanline, precon, length);
                } else {
                    for (unsigned int i = 0; i < length; ++i) {
                        recon[i] = scanline[i];
                    }
                }
                break;
            case 3:
                if (precon) {
                    for (unsigned int i = 0; i < bytewidth; ++i) {
                        recon[i] = static_cast<unsigned char>(scanline[i] + (precon[i] >> 1));
                    }
                    for (unsigned int i = bytewidth; i < length; ++i) {
                        recon[i] = static_cast<unsigned char>(
                            scanline[i] + ((recon[i - bytewidth] + precon[i]) >> 1));
                    }
                } else {
                    for (unsigned int i = 0; i < bytewidth; ++i) {
                        recon[i] = scanline[i];
                    }
                    for (unsigned int i = bytewidth; i < length; ++i) {
                        recon[i] = static_cast<unsigned char>(scanline[i] + (recon[i - bytewidth] >> 1));
                    }
                }
                break;
            case 4:
                if (precon) {
                    for (unsigned int i = 0; i < bytewidth; ++i) {
                        recon[i] = static_cast<unsigned char>(
                            scanline[i] + paethPredictor(0, precon[i], 0));
                    }
                    for (unsigned int i = bytewidth; i < length; ++i) {
                        recon[i] = static_cast<unsigned char>(
                            scanline[i] + paethPredictor(recon[i - bytewidth], precon[i], precon[i - bytewidth]));
                    }
                } else {
                    for (unsigned int i = 0; i < bytewidth; ++i) {
                        recon[i] = scanline[i];
                    }
                    for (unsigned int i = bytewidth; i < length; ++i) {
                        recon[i] = static_cast<unsigned char>(
                            scanline[i] + paethPredictor(recon[i - bytewidth], 0, 0));
                    }
                }
                break;
            default:
                info.error = 36;
                break;
            }
        }

        void adam7Pass(
            unsigned char* out,
            unsigned char* linen,
            unsigned char* lineo,
            const unsigned char* in,
            unsigned long w,
            unsigned int passleft,
            unsigned int passtop,
            unsigned int spacex,
            unsigned int spacey,
            unsigned int passw,
            unsigned int passh,
            unsigned long bpp) {
            if (passw == 0 || passh == 0) {
                return;
            }
            const unsigned int bytewidth = (bpp + 7u) >> 3;
            const unsigned int linelength = 1u + ((bpp * passw + 7u) >> 3);

            for (unsigned int y = 0; y < passh; ++y) {
                const unsigned char filterType = in[y * linelength];
                const unsigned char* prevline = (y == 0) ? nullptr : lineo;
                unFilterScanline(linen, &in[y * linelength + 1], prevline, bytewidth, filterType, (bpp * passw + 7u) >> 3);
                if (info.error) {
                    return;
                }
                if (bpp >= 8) {
                    for (unsigned int i = 0; i < passw; ++i) {
                        for (unsigned int b = 0; b < bytewidth; ++b) {
                            out[bytewidth * w * (passtop + spacey * y) + bytewidth * (passleft + spacex * i) + b] =
                                linen[bytewidth * i + b];
                        }
                    }
                } else {
                    for (unsigned int i = 0; i < passw; ++i) {
                        unsigned int obp = static_cast<unsigned int>(bpp * w * (passtop + spacey * y) + bpp * (passleft + spacex * i));
                        unsigned int bp = static_cast<unsigned int>(i * bpp);
                        for (unsigned long b = 0; b < bpp; ++b) {
                            const unsigned long bit = (linen[bp >> 3] >> (7u - (bp & 7u))) & 1u;
                            setBitOfReversedStream(obp, out, bit);
                            ++bp;
                        }
                    }
                }
                std::swap(linen, lineo);
            }
        }

        void readPngHeader(const unsigned char* in, unsigned int inlength) {
            if (inlength < 29) {
                info.error = 27;
                return;
            }
            static constexpr unsigned char kSig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
            if (std::memcmp(in, kSig, sizeof(kSig)) != 0) {
                info.error = 28;
                return;
            }
            if (in[12] != 'I' || in[13] != 'H' || in[14] != 'D' || in[15] != 'R') {
                info.error = 29;
                return;
            }
            info.width = read32bitInt(in + 16);
            info.height = read32bitInt(in + 20);
            info.bitDepth = in[24];
            info.colorType = in[25];
            info.compressionMethod = in[26];
            if (info.compressionMethod != 0) {
                info.error = 32;
                return;
            }
            info.filterMethod = in[27];
            if (info.filterMethod != 0) {
                info.error = 33;
                return;
            }
            info.interlaceMethod = in[28];
            if (info.interlaceMethod > 1) {
                info.error = 34;
                return;
            }

            const unsigned long ct = info.colorType;
            const unsigned long bd = info.bitDepth;
            const bool valid =
                (ct == 0 && (bd == 1 || bd == 2 || bd == 4 || bd == 8 || bd == 16)) ||
                ((ct == 2 || ct == 4 || ct == 6) && (bd == 8 || bd == 16)) ||
                (ct == 3 && (bd == 1 || bd == 2 || bd == 4 || bd == 8));
            if (!valid) {
                info.error = (ct == 0 || ct == 2 || ct == 3 || ct == 4 || ct == 6) ? 37 : 31;
                return;
            }
            info.error = 0;
        }

        int convert(
            std::vector<unsigned char>& out,
            const unsigned char* in,
            const Info& infoIn,
            unsigned long w,
            unsigned long h) {
            const size_t numpixels = static_cast<size_t>(w) * static_cast<size_t>(h);
            out.assign(numpixels * 4u, 0);

            if (infoIn.bitDepth == 8) {
                switch (infoIn.colorType) {
                case 0:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = out[4 * i + 1] = out[4 * i + 2] = in[i];
                        out[4 * i + 3] = (infoIn.key_defined && in[i] == infoIn.key_r) ? 0 : 255;
                    }
                    return 0;
                case 2:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = in[3 * i + 0];
                        out[4 * i + 1] = in[3 * i + 1];
                        out[4 * i + 2] = in[3 * i + 2];
                        out[4 * i + 3] = (infoIn.key_defined && in[3 * i + 0] == infoIn.key_r &&
                                          in[3 * i + 1] == infoIn.key_g && in[3 * i + 2] == infoIn.key_b)
                            ? 0
                            : 255;
                    }
                    return 0;
                case 3:
                    for (size_t i = 0; i < numpixels; ++i) {
                        if (4u * in[i] >= infoIn.palette.size()) {
                            return 46;
                        }
                        out[4 * i + 0] = infoIn.palette[4u * in[i] + 0];
                        out[4 * i + 1] = infoIn.palette[4u * in[i] + 1];
                        out[4 * i + 2] = infoIn.palette[4u * in[i] + 2];
                        out[4 * i + 3] = infoIn.palette[4u * in[i] + 3];
                    }
                    return 0;
                case 4:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = out[4 * i + 1] = out[4 * i + 2] = in[2 * i + 0];
                        out[4 * i + 3] = in[2 * i + 1];
                    }
                    return 0;
                case 6:
                    for (size_t i = 0; i < numpixels * 4u; ++i) {
                        out[i] = in[i];
                    }
                    return 0;
                default:
                    break;
                }
            } else if (infoIn.bitDepth == 16) {
                switch (infoIn.colorType) {
                case 0:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = out[4 * i + 1] = out[4 * i + 2] = in[2 * i];
                        const unsigned int sample = (static_cast<unsigned int>(in[2 * i]) << 8) + in[2 * i + 1];
                        out[4 * i + 3] = (infoIn.key_defined && sample == infoIn.key_r) ? 0 : 255;
                    }
                    return 0;
                case 2:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = in[6 * i + 0];
                        out[4 * i + 1] = in[6 * i + 2];
                        out[4 * i + 2] = in[6 * i + 4];
                        const unsigned int r = (static_cast<unsigned int>(in[6 * i + 0]) << 8) + in[6 * i + 1];
                        const unsigned int g = (static_cast<unsigned int>(in[6 * i + 2]) << 8) + in[6 * i + 3];
                        const unsigned int b = (static_cast<unsigned int>(in[6 * i + 4]) << 8) + in[6 * i + 5];
                        const bool match = infoIn.key_defined && r == infoIn.key_r && g == infoIn.key_g && b == infoIn.key_b;
                        out[4 * i + 3] = match ? 0 : 255;
                    }
                    return 0;
                case 4:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = out[4 * i + 1] = out[4 * i + 2] = in[4 * i + 0];
                        out[4 * i + 3] = in[4 * i + 2];
                    }
                    return 0;
                case 6:
                    for (size_t i = 0; i < numpixels; ++i) {
                        out[4 * i + 0] = in[8 * i + 0];
                        out[4 * i + 1] = in[8 * i + 2];
                        out[4 * i + 2] = in[8 * i + 4];
                        out[4 * i + 3] = in[8 * i + 6];
                    }
                    return 0;
                default:
                    break;
                }
            } else if (infoIn.bitDepth < 8) {
                if (infoIn.colorType == 3) {
                    unsigned int bp = 0;
                    for (size_t i = 0; i < numpixels; ++i) {
                        const unsigned long value = readBitsFromReversedStream(bp, in, infoIn.bitDepth);
                        if (4u * value >= infoIn.palette.size()) {
                            return 47;
                        }
                        out[4 * i + 0] = infoIn.palette[4u * value + 0];
                        out[4 * i + 1] = infoIn.palette[4u * value + 1];
                        out[4 * i + 2] = infoIn.palette[4u * value + 2];
                        out[4 * i + 3] = infoIn.palette[4u * value + 3];
                    }
                } else if (infoIn.colorType == 0) {
                    unsigned int bp = 0;
                    for (size_t i = 0; i < numpixels; ++i) {
                        const unsigned long value =
                            (255u * readBitsFromReversedStream(bp, in, infoIn.bitDepth)) /
                            ((1u << infoIn.bitDepth) - 1u);
                        out[4 * i + 0] = out[4 * i + 1] = out[4 * i + 2] = static_cast<unsigned char>(value);
                        out[4 * i + 3] = (infoIn.key_defined && value != 0 &&
                                          ((1u << infoIn.bitDepth) - 1u) == infoIn.key_r)
                            ? 0
                            : 255;
                    }
                }
            }
            return 0;
        }

        void decode(std::vector<unsigned char>& out, const unsigned char* in, unsigned int size, bool convertToRgba) {
            info.error = 0;
            if (size == 0 || !in) {
                info.error = 48;
                return;
            }
            readPngHeader(in, size);
            if (info.error) {
                return;
            }

            unsigned int pos = 33;
            std::vector<unsigned char> idat;
            bool iend = false;
            info.key_defined = false;

            while (!iend) {
                if (pos + 8 >= size) {
                    info.error = 30;
                    return;
                }
                const unsigned int chunkLength = static_cast<unsigned int>(read32bitInt(&in[pos]));
                pos += 4;
                if (chunkLength > 0x7FFFFFFFu) {
                    info.error = 63;
                    return;
                }
                if (pos + chunkLength >= size) {
                    info.error = 35;
                    return;
                }

                if (in[pos] == 'I' && in[pos + 1] == 'D' && in[pos + 2] == 'A' && in[pos + 3] == 'T') {
                    idat.insert(idat.end(), &in[pos + 4], &in[pos + 4 + chunkLength]);
                    pos += 4 + chunkLength + 4;
                } else if (in[pos] == 'I' && in[pos + 1] == 'E' && in[pos + 2] == 'N' && in[pos + 3] == 'D') {
                    iend = true;
                } else if (in[pos] == 'P' && in[pos + 1] == 'L' && in[pos + 2] == 'T' && in[pos + 3] == 'E') {
                    pos += 4;
                    info.palette.resize(4 * (chunkLength / 3));
                    if (info.palette.size() > 4 * 256) {
                        info.error = 38;
                        return;
                    }
                    for (size_t i = 0; i < info.palette.size(); i += 4) {
                        info.palette[i + 0] = in[pos++];
                        info.palette[i + 1] = in[pos++];
                        info.palette[i + 2] = in[pos++];
                        info.palette[i + 3] = 255;
                    }
                    pos += 4;
                } else if (in[pos] == 't' && in[pos + 1] == 'R' && in[pos + 2] == 'N' && in[pos + 3] == 'S') {
                    pos += 4;
                    if (info.colorType == 3) {
                        if (4 * chunkLength > info.palette.size()) {
                            info.error = 39;
                            return;
                        }
                        for (unsigned int i = 0; i < chunkLength; ++i) {
                            info.palette[4 * i + 3] = in[pos++];
                        }
                    } else if (info.colorType == 0) {
                        if (chunkLength != 2) {
                            info.error = 40;
                            return;
                        }
                        info.key_defined = true;
                        info.key_r = info.key_g = info.key_b = (256u * in[pos]) + in[pos + 1];
                        pos += 2;
                    } else if (info.colorType == 2) {
                        if (chunkLength != 6) {
                            info.error = 41;
                            return;
                        }
                        info.key_defined = true;
                        info.key_r = (256u * in[pos]) + in[pos + 1];
                        info.key_g = (256u * in[pos + 2]) + in[pos + 3];
                        info.key_b = (256u * in[pos + 4]) + in[pos + 5];
                        pos += 6;
                    } else {
                        info.error = 42;
                        return;
                    }
                    pos += 4;
                } else {
                    if ((in[pos] & 0x20u) == 0) {
                        info.error = 69;
                        return;
                    }
                    pos += chunkLength + 8;
                }
            }

            const unsigned long channels =
                (info.colorType == 2) ? 3u :
                (info.colorType >= 4) ? (info.colorType - 2u) : 1u;
            const unsigned long bpp = info.bitDepth * channels;

            std::vector<unsigned char> scanlines(((info.width * (info.height * bpp + 7u)) >> 3) + info.height, 0);
            Zlib zlib;
            info.error = zlib.decompress(scanlines, idat);
            if (info.error) {
                return;
            }

            const size_t bytewidth = (bpp + 7u) >> 3;
            const size_t outlength = (info.height * info.width * bpp + 7u) >> 3;
            out.assign(outlength, 0);
            unsigned char* outPtr = outlength ? out.data() : nullptr;

            if (info.interlaceMethod == 0) {
                const size_t linestartBase = (info.width * bpp + 7u) >> 3;
                size_t linestart = 0;
                if (bpp < 8 && (info.width * bpp) != linestartBase * 8) {
                    std::vector<unsigned char> templine(linestartBase);
                    size_t obp = 0;
                    for (unsigned long y = 0; y < info.height; ++y) {
                        const unsigned char filterType = scanlines[linestart];
                        const unsigned char* prev = y ? &outPtr[(y - 1) * info.width * bytewidth] : nullptr;
                        unFilterScanline(templine.data(), &scanlines[linestart + 1], prev, static_cast<unsigned int>(bytewidth), filterType, static_cast<unsigned int>(linestartBase));
                        if (info.error) {
                            return;
                        }
                        for (size_t bp = 0; bp < info.width * bpp; ++bp) {
                            unsigned int outbp = static_cast<unsigned int>(obp++);
                            const unsigned long bit = (templine[bp >> 3] >> (7u - (bp & 7u))) & 1u;
                            setBitOfReversedStream(outbp, outPtr, bit);
                        }
                        linestart += linestartBase + 1;
                    }
                } else {
                    for (unsigned long y = 0; y < info.height; ++y) {
                        const unsigned char filterType = scanlines[linestart];
                        const unsigned char* prev = y ? &outPtr[(y - 1) * info.width * bytewidth] : nullptr;
                        unFilterScanline(&outPtr[linestart - y], &scanlines[linestart + 1], prev, static_cast<unsigned int>(bytewidth), filterType, static_cast<unsigned int>(linestartBase));
                        if (info.error) {
                            return;
                        }
                        linestart += linestartBase + 1;
                    }
                }
            } else {
                const unsigned int passw[7] = {
                    static_cast<unsigned int>((info.width + 7) >> 3),
                    static_cast<unsigned int>((info.width + 3) >> 3),
                    static_cast<unsigned int>((info.width + 3) >> 2),
                    static_cast<unsigned int>((info.width + 1) >> 2),
                    static_cast<unsigned int>((info.width + 1) >> 1),
                    static_cast<unsigned int>(info.width >> 1),
                    static_cast<unsigned int>(info.width)
                };
                const unsigned int passh[7] = {
                    static_cast<unsigned int>((info.height + 7) >> 3),
                    static_cast<unsigned int>((info.height + 7) >> 3),
                    static_cast<unsigned int>((info.height + 3) >> 3),
                    static_cast<unsigned int>((info.height + 3) >> 2),
                    static_cast<unsigned int>((info.height + 1) >> 2),
                    static_cast<unsigned int>((info.height + 1) >> 1),
                    static_cast<unsigned int>(info.height >> 1)
                };
                constexpr unsigned int passstartBaseLeft[7] = {0, 4, 0, 2, 0, 1, 0};
                constexpr unsigned int passstartBaseTop[7] = {0, 0, 4, 0, 2, 0, 1};
                constexpr unsigned int spacex[7] = {8, 8, 4, 4, 2, 2, 1};
                constexpr unsigned int spacey[7] = {8, 8, 8, 4, 4, 2, 2};

                size_t passstart[7]{};
                for (int i = 0; i < 6; ++i) {
                    passstart[i + 1] = passstart[i] +
                        passh[i] * ((passw[i] ? 1u : 0u) + ((bpp * passw[i] + 7u) >> 3));
                }
                const size_t patternLen = (info.width * bpp + 7u) >> 3;
                std::vector<unsigned char> scanlineo(patternLen, 0);
                std::vector<unsigned char> scanlinen(patternLen, 0);
                for (int i = 0; i < 7; ++i) {
                    adam7Pass(
                        outPtr,
                        scanlinen.data(),
                        scanlineo.data(),
                        &scanlines[passstart[i]],
                        info.width,
                        passstartBaseLeft[i],
                        passstartBaseTop[i],
                        spacex[i],
                        spacey[i],
                        passw[i],
                        passh[i],
                        bpp);
                }
            }

            if (convertToRgba && (info.colorType != 6 || info.bitDepth != 8)) {
                std::vector<unsigned char> copy = out;
                info.error = convert(out, copy.data(), info, info.width, info.height);
            }
        }
    };

    PNG png;
    png.decode(outImage, inPng, inSize, convertToRgba);
    outWidth = png.info.width;
    outHeight = png.info.height;
    return png.info.error;
}

namespace aw::gfx {

bool PNGLoader::LoadFromBuffer(const unsigned char* buffer, unsigned int size) {
    return picoDecodePNG(pixels, width, height, buffer, size, true) == 0;
}

} // namespace aw::gfx
