#include <iostream>
#include <string>
#include "image_loader.h"
#include "dds.h"
#include "third_party/stb_image.h"
#include "third_party/stb_image_write.h"

static void print_help() {
    std::cout <<
R"(minimg - minimal image to PNG tool (MIT)

Usage:
  minimg info <file>
  minimg conv <infile> <outfile.png>
  minimg help

Notes:
  - Input: PNG, TGA, BMP, DDS (DXT1/3/5 + uncompressed)
  - Output: PNG only
)";
}

int main(int argc, char** argv) {
    if (argc < 2) { print_help(); return 0; }
    std::string cmd = argv[1];

    if (cmd == "help" || cmd == "-h") {
        print_help();
        return 0;
    }
    else if (cmd == "info") {
        if (argc < 3) { std::cerr << "Missing input\n"; return 1; }
        ImageInfo info;
        if (!load_image_info(argv[2], info)) {
            std::cerr << "Failed to read info\n"; return 1;
        }
        std::cout << info.to_json() << "\n";
        return 0;
    }
	else if (cmd == "convert") {
	    bool flip = false;
	    int argi = 2;
	    if (std::string(argv[2]) == "--flip") {
	        flip = true;
	        argi++;
	    }
	    if (argc < argi + 2) {
	        std::cerr << "Usage: " << argv[0] << " convert [--flip] <input> <output>\n";
	        return 1;
	    }
	    std::string input = argv[argi];
	    std::string output = argv[argi+1];
	    Image img;
	    if (!load_image(input, img, flip)) {
	        std::cerr << "Failed to load " << input << "\n";
	        return 1;
	    }
	    if (!stbi_write_png(output.c_str(), img.width, img.height, img.channels, img.pixels.data(), img.width*img.channels)) {
	        std::cerr << "Failed to write " << output << "\n";
	        return 1;
	    }
	    return 0;
	}

    print_help();
    return 0;
}
