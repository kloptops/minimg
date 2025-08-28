#pragma once
#include <string>
#include <vector>

struct Image {
    int width = 0;
    int height = 0;
    int channels = 4; // always RGBA
    int bit_depth = 8;
    std::vector<unsigned char> pixels;
};

struct ImageInfo {
    std::string type;
    int width = 0;
    int height = 0;
    int channels = 0;
    int bit_depth = 8;
    int mipmaps = 1;
    std::string format = "";

    std::string to_json() const {
        char buf[512];
        snprintf(buf, sizeof(buf),
            "{\n"
            "  \"type\": \"%s\",\n"
            "  \"width\": %d,\n"
            "  \"height\": %d,\n"
            "  \"channels\": %d,\n"
            "  \"bit_depth\": %d,\n"
            "  \"mipmaps\": %d,\n"
            "  \"format\": \"%s\"\n"
            "}",
            type.c_str(), width, height, channels, bit_depth, mipmaps, format.c_str());
        return std::string(buf);
    }
};

bool load_image(const std::string& path, Image& out, bool flip = false);
bool load_image_info(const std::string& path, ImageInfo& out);
bool write_png(const std::string& path, const Image& img);
