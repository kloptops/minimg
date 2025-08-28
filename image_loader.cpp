#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image.h"
#include "third_party/stb_image_write.h"

#include "image_loader.h"
#include "dds.h"
#include <iostream>

bool load_image(const std::string& path, Image& out, bool flip) {
    if (is_dds(path)) {
        return load_dds(path, out, flip);
    } else {
        int w, h, c;
        stbi_uc* data = stbi_load(path.c_str(), &w, &h, &c, 4);
        if (!data) return false;

        out.width = w;
        out.height = h;
        out.channels = 4;
        out.bit_depth = 8;
        out.pixels.assign(data, data + w * h * 4);
        stbi_image_free(data);

        if (flip) { // same flip as DDS
            int stride = out.width * 4;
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
}

bool load_image_info(const std::string& path, ImageInfo& out) {
    if (is_dds(path)) {
        return dds_info(path, out);
    }

    int w,h,c;
    if (!stbi_info(path.c_str(), &w, &h, &c)) return false;
    out.type = path.substr(path.find_last_of('.')+1);
    out.width = w;
    out.height = h;
    out.channels = c;
    out.bit_depth = stbi_is_16_bit(path.c_str()) ? 16 : 8;
    out.mipmaps = 1;
    out.format = out.type;
    return true;
}

bool write_png(const std::string& path, const Image& img) {
    return stbi_write_png(path.c_str(), img.width, img.height, img.channels,
                          img.pixels.data(), img.width * img.channels);
}
