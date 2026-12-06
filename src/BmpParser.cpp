# include "BmpParser.hpp"
# include <cstdint>
# include <cstdlib>
# include <fstream>

namespace
{
	uint16_t	readU16(const unsigned char* data, size_t offset)
	{
		return static_cast<uint16_t>(data[offset])
			| (static_cast<uint16_t>(data[offset + 1]) << 8);
	}

	uint32_t	readU32(const unsigned char* data, size_t offset)
	{
		return static_cast<uint32_t>(data[offset])
			| (static_cast<uint32_t>(data[offset + 1]) << 8)
			| (static_cast<uint32_t>(data[offset + 2]) << 16)
			| (static_cast<uint32_t>(data[offset + 3]) << 24);
	}

	int32_t	readI32(const unsigned char* data, size_t offset)
	{
		return static_cast<int32_t>(readU32(data, offset));
	}
}

bool	BmpParser::load(const std::string& filePath, BmpImage& outImage)
{
	std::ifstream file(filePath, std::ios::binary);
	if (!file.is_open())
		return false;

	unsigned char header[54];
	file.read(reinterpret_cast<char*>(header), sizeof(header));
	if (file.gcount() < 54 || header[0] != 'B' || header[1] != 'M')
		return false;

	uint32_t dataOffset = readU32(header, 10);
	int32_t rawWidth = readI32(header, 18);
	int32_t rawHeight = readI32(header, 22);
	uint16_t bpp = readU16(header, 28);
	uint32_t compression = readU32(header, 30);

	if (rawWidth <= 0 || rawHeight == 0 || (bpp != 24 && bpp != 32) || compression != 0)
		return false;

	int width = rawWidth;
	int height = std::abs(rawHeight);
	bool topDown = (rawHeight < 0);
	int bytesPerPixel = bpp / 8;
	size_t rowStride = ((static_cast<size_t>(width) * bytesPerPixel + 3) / 4) * 4;

	file.seekg(dataOffset, std::ios::beg);
	if (!file)
		return false;

	std::vector<unsigned char> rowBuf(rowStride);
	std::vector<unsigned char> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 3);

	for (int y = 0; y < height; ++y)
	{
		file.read(reinterpret_cast<char*>(rowBuf.data()), static_cast<std::streamsize>(rowStride));
		if (static_cast<size_t>(file.gcount()) < static_cast<size_t>(width) * bytesPerPixel)
			return false;

		int dstY = topDown ? (height - 1 - y) : y;
		for (int x = 0; x < width; ++x)
		{
			size_t srcIdx = static_cast<size_t>(x) * bytesPerPixel;
			size_t dstIdx = (static_cast<size_t>(dstY) * width + x) * 3;
			pixels[dstIdx + 0] = rowBuf[srcIdx + 2]; // R
			pixels[dstIdx + 1] = rowBuf[srcIdx + 1]; // G
			pixels[dstIdx + 2] = rowBuf[srcIdx + 0]; // B
		}
	}

	outImage.width = width;
	outImage.height = height;
	outImage.pixels = std::move(pixels);
	return true;
}
