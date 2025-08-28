#pragma once
#include <string>
#include "image_loader.h"

bool is_dds(const std::string& path);
bool dds_info(const std::string& path, ImageInfo& out);
bool load_dds(const std::string& path, Image& out, bool flip = false);
