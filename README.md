# minimg

A minimal, self-contained image utility for working with basic formats (PNG, TGA, BMP, DDS).

## Features

* **Image inspection** (`minimg info`)

  * Width, height, channels, bit depth
  * Format (PNG, TGA, BMP, DDS)
  * DDS: reports mipmap count & compression format (DXT1, DXT3, DXT5, etc.)

* **Image conversion** (`minimg convert`)

  * Converts to PNG only (lightweight + consistent)
  * Supports optional `--flip` flag for vertical flipping (DirectX -> OpenGL convention).

* **Self-contained**

  * Uses `stb_image` / `stb_image_write` for PNG/TGA/BMP
  * Custom DDS loader
  * No external dependencies beyond the C++ standard library

* **License**: MIT

## Usage

### Show image info

```sh
./minimg info "openmw/files/data/textures/omw_steam_button_l3.dds"

```

Example output:

```json
{
  "type": "dds",
  "width": 128,
  "height": 128,
  "channels": 4,
  "bit_depth": 8,
  "mipmaps": 8,
  "format": "DXT5"
}
```

### Convert to PNG

```sh
./minimg convert openmw/files/data/textures/omw_steam_button_l3.dds temp/output.png
```

Flip vertically for OpenGL:

```sh
./minimg convert --flip openmw/files/data/textures/omw_steam_button_l3.dds temp/output_flipped.png
```

### Other formats

```sh
./minimg convert image.bmp out.png
./minimg convert sprite.tga out.png
```

## Build

Requirements:

* A C++17 compiler (GCC, Clang, MSVC)
* `make` (optional)

Build with:

```sh
make
```

## Notes

* Only **conversion to PNG** is supported.
* DDS mipmaps are detected but not extracted.
