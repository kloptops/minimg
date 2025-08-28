#include "dds.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <iostream>

#pragma pack(push,1)
struct DDSPixelFormat {
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwFourCC;
    uint32_t dwRGBBitCount;
    uint32_t dwRBitMask;
    uint32_t dwGBitMask;
    uint32_t dwBBitMask;
    uint32_t dwABitMask;
};

struct DDSHeader {
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwHeight;
    uint32_t dwWidth;
    uint32_t dwPitchOrLinearSize;
    uint32_t dwDepth;
    uint32_t dwMipMapCount;
    uint32_t dwReserved1[11];
    DDSPixelFormat ddspf;
    uint32_t dwCaps;
    uint32_t dwCaps2;
    uint32_t dwCaps3;
    uint32_t dwCaps4;
    uint32_t dwReserved2;
};
#pragma pack(pop)

static uint32_t fourcc(const char* s) {
    return (uint32_t)(s[0]) | ((uint32_t)(s[1]) << 8) | ((uint32_t)(s[2]) << 16) | ((uint32_t)(s[3]) << 24);
}

bool is_dds(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    char magic[4];
    f.read(magic, 4);
    return f && std::memcmp(magic, "DDS ", 4) == 0;
}

static std::string dds_format_name(const DDSPixelFormat& pf) {
    if (pf.dwFlags & 0x4) {
        if (pf.dwFourCC == fourcc("DXT1")) return "DXT1";
        if (pf.dwFourCC == fourcc("DXT3")) return "DXT3";
        if (pf.dwFourCC == fourcc("DXT5")) return "DXT5";
        return "FOURCC";
    } else {
        return "uncompressed";
    }
}

bool dds_info(const std::string& path, ImageInfo& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    char magic[4];
    f.read(magic, 4);
    if (std::memcmp(magic, "DDS ", 4) != 0) return false;

    DDSHeader header{};
    f.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!f) return false;

    out.type = "dds";
    out.width = header.dwWidth;
    out.height = header.dwHeight;
    out.channels = 4;
    out.bit_depth = 8;
    out.mipmaps = header.dwMipMapCount ? header.dwMipMapCount : 1;
    out.format = dds_format_name(header.ddspf);
    return true;
}

// --- DXT decompression helpers ---
static void decompress_block_dxt1(const unsigned char* block, unsigned char* out, int out_stride) {
    uint16_t c0 = block[0] | (block[1] << 8);
    uint16_t c1 = block[2] | (block[3] << 8);

    auto rgb565 = [](uint16_t c, unsigned char* rgb) {
        rgb[0] = ((c >> 11) & 31) * 255 / 31;
        rgb[1] = ((c >> 5) & 63) * 255 / 63;
        rgb[2] = (c & 31) * 255 / 31;
    };

    unsigned char colors[4][4];
    rgb565(c0, colors[0]);
    colors[0][3] = 255;
    rgb565(c1, colors[1]);
    colors[1][3] = 255;

    if (c0 > c1) {
        for (int i=0;i<3;i++) colors[2][i] = (2*colors[0][i] + colors[1][i]) / 3;
        colors[2][3] = 255;
        for (int i=0;i<3;i++) colors[3][i] = (colors[0][i] + 2*colors[1][i]) / 3;
        colors[3][3] = 255;
    } else {
        for (int i=0;i<3;i++) colors[2][i] = (colors[0][i] + colors[1][i]) / 2;
        colors[2][3] = 255;
        colors[3][0] = colors[3][1] = colors[3][2] = 0;
        colors[3][3] = 0;
    }

    uint32_t indices = block[4] | (block[5]<<8) | (block[6]<<16) | (block[7]<<24);
    for (int j=0;j<4;j++) {
        for (int i=0;i<4;i++) {
            int idx = (indices >> (2*(4*j+i))) & 3;
            unsigned char* dst = out + j*out_stride + i*4;
            memcpy(dst, colors[idx], 4);
        }
    }
}

static void decompress_block_dxt3(const unsigned char* block, unsigned char* out, int out_stride) {
    unsigned char alpha[16];
    for (int i=0;i<8;i++) {
        uint8_t byte = block[i];
        alpha[2*i+0] = (byte & 0x0F) * 17;
        alpha[2*i+1] = (byte >> 4) * 17;
    }
    unsigned char color_block[64];
    decompress_block_dxt1(block+8, color_block, 16);
    for (int i=0;i<16;i++) {
        color_block[i*4+3] = alpha[i];
    }
    for (int j=0;j<4;j++) memcpy(out + j*out_stride, color_block + j*16, 16);
}

static void decompress_block_dxt5(const unsigned char* block, unsigned char* out, int out_stride) {
    unsigned char alpha[8];
    alpha[0] = block[0];
    alpha[1] = block[1];
    if (alpha[0] > alpha[1]) {
        for (int i=1;i<7;i++) alpha[i+1] = ((7-i)*alpha[0] + i*alpha[1]) / 7;
    } else {
        for (int i=1;i<5;i++) alpha[i+1] = ((5-i)*alpha[0] + i*alpha[1]) / 5;
        alpha[6] = 0;
        alpha[7] = 255;
    }
    uint64_t aidx = 0;
    for (int i=0;i<6;i++) aidx |= ((uint64_t)block[2+i]) << (8*i);
    unsigned char alphas[16];
    for (int i=0;i<16;i++) {
        alphas[i] = alpha[(aidx >> (3*i)) & 7];
    }

    unsigned char color_block[64];
    decompress_block_dxt1(block+8, color_block, 16);
    for (int i=0;i<16;i++) color_block[i*4+3] = alphas[i];
    for (int j=0;j<4;j++) memcpy(out + j*out_stride, color_block + j*16, 16);
}

bool load_dds(const std::string& path, Image& out, bool flip) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    char magic[4];
    f.read(magic, 4);
    if (std::memcmp(magic, "DDS ", 4) != 0) return false;

    DDSHeader header{};
    f.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!f) return false;

    out.width = header.dwWidth;
    out.height = header.dwHeight;
    out.channels = 4;
    out.pixels.resize(out.width * out.height * 4);

    if (header.ddspf.dwFlags & 0x4) { // compressed
        uint32_t fourCC = header.ddspf.dwFourCC;
        int blockBytes = (fourCC == fourcc("DXT1")) ? 8 : 16;
        int blocksWide = (out.width+3)/4;
        int blocksHigh = (out.height+3)/4;

        std::vector<unsigned char> block(blockBytes);
        for (int y=0;y<blocksHigh;y++) {
            for (int x=0;x<blocksWide;x++) {
                f.read((char*)block.data(), blockBytes);
                if (!f) return false;
                unsigned char decoded[64];
                if (fourCC == fourcc("DXT1")) decompress_block_dxt1(block.data(), decoded, 16);
                else if (fourCC == fourcc("DXT3")) decompress_block_dxt3(block.data(), decoded, 16);
                else if (fourCC == fourcc("DXT5")) decompress_block_dxt5(block.data(), decoded, 16);
                for (int j=0;j<4;j++) {
                    int py = y*4+j;
                    if (py>=out.height) continue;
                    for (int i=0;i<4;i++) {
                        int px = x*4+i;
                        if (px>=out.width) continue;
                        memcpy(&out.pixels[(py*out.width+px)*4], &decoded[(j*4+i)*4], 4);
                    }
                }
            }
        }
    } else {
        // uncompressed RGB(A)
        int bpp = header.ddspf.dwRGBBitCount/8;
        size_t rowSize = out.width * bpp;
        std::vector<unsigned char> row(rowSize);
        for (int y=0;y<out.height;y++) {
            f.read((char*)row.data(), rowSize);
            if (!f) return false;
            for (int x=0;x<out.width;x++) {
                unsigned char* dst = &out.pixels[(y*out.width+x)*4];
                unsigned char* src = &row[x*bpp];
                if (bpp >= 3) {
                    dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2];
                    dst[3] = (bpp==4)? src[3] : 255;
                }
            }
        }
    }

    if (flip) {
        int stride = out.width * 4; // RGBA8
        std::vector<uint8_t> tmp(stride);
        for (int y = 0; y < out.height / 2; ++y) {
            uint8_t* row_top = &out.pixels[y * stride];
            uint8_t* row_bot = &out.pixels[(out.height - 1 - y) * stride];
            memcpy(tmp.data(), row_top, stride);
            memcpy(row_top, row_bot, stride);
            memcpy(row_bot, tmp.data(), stride);
        }
    }

    return true;
}
