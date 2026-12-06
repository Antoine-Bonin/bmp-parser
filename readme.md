# bmp-parser

A lightweight, zero-dependency C++17 BMP image parser designed for graphics programming (OpenGL / Vulkan / software renderers).

## Features

- **Zero external dependencies** — pure C++17 standard library (`<fstream>`, `<vector>`, `<cstdint>`).
- **24-bit & 32-bit uncompressed BMP support** (`BI_RGB`, compression = `0`).
- **Endian-safe binary parsing** — reads little-endian header fields explicitly without relying on struct packing.
- **Automatic row-padding handling** — computes 4-byte aligned BMP row strides (`((width * bpp/8 + 3) / 4) * 4`).
- **BGR(A) → RGB conversion** — outputs tightly packed 24-bit RGB pixel data (`3` bytes per pixel).
- **Orientation normalization** — supports both bottom-up (`height > 0`) and top-down (`height < 0`) BMPs, outputting bottom-up rows ready for `glTexImage2D`.

## Technical Overview

The parser reads the standard 54-byte BMP header (`14`-byte `BITMAPFILEHEADER` + `40`-byte `BITMAPINFOHEADER`):

| Offset | Size | Field | Validation |
| :--- | :--- | :--- | :--- |
| `0x00` | 2 B | Signature | Must be `'B'`, `'M'` |
| `0x0A` | 4 B | Pixel data offset | Seek target for pixel array |
| `0x12` | 4 B | Width (`int32`) | Must be `> 0` |
| `0x16` | 4 B | Height (`int32`) | Non-zero (`< 0` flips rows) |
| `0x1C` | 2 B | Bits per pixel | `24` or `32` |
| `0x1E` | 4 B | Compression | Must be `0` (`BI_RGB`) |

Each scanline is read with its 4-byte padding stride, stripped to the active pixel width, converted from `BGR(A)` to `RGB`, and written into `BmpImage::pixels` in bottom-up order.

## API

```cpp
struct BmpImage
{
    int                         width;
    int                         height;
    std::vector<unsigned char>  pixels; // Packed RGB, bottom-up (size = width * height * 3)
};

class BmpParser
{
public:
    static bool load(const std::string& filePath, BmpImage& outImage);
};
```

## Usage

```cpp
#include "BmpParser.hpp"
#include <iostream>

int main()
{
    BmpImage img;
    if (!BmpParser::load("texture.bmp", img))
    {
        std::cerr << "Failed to load BMP file.\n";
        return 1;
    }

    std::cout << "Loaded " << img.width << "x" << img.height
              << " (" << img.pixels.size() << " bytes)\n";

    // Ready for OpenGL:
    // glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img.width, img.height, 0,
    //              GL_RGB, GL_UNSIGNED_BYTE, img.pixels.data());
    return 0;
}
```

### Build

```bash
c++ -Wall -Wextra -Werror -std=c++17 -Iinclude main.cpp src/BmpParser.cpp -o bmp_example
```

## Limitations

- Compressed BMPs (RLE4, RLE8, bitfields) and indexed/palette formats (< 24 bpp) are not supported.
- Alpha channel in 32-bit BMPs is discarded (output is always 3-channel RGB).