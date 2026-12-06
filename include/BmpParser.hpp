#ifndef _BMP_PARSER_H
# define _BMP_PARSER_H

# include <string>
# include <vector>

struct BmpImage
{
	int							width;
	int							height;
	std::vector<unsigned char>	pixels;
};

class BmpParser
{
public:
	static bool	load(const std::string& filePath, BmpImage& outImage);
};

#endif // _BMP_PARSER_H
