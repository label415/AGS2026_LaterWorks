#include <sstream>
#include "CommonUtility.h"

COLOR_F CommonUtility::Lerp(const COLOR_F& start, const COLOR_F& end, float t)
{
	// 線形補間
	if (t >= 1.0f)
	{
		return end;
	}

	COLOR_F ret = start;
	ret.r += t * (end.r - start.r);
	ret.g += t * (end.g - start.g);
	ret.b += t * (end.b - start.b);
	ret.a += t * (end.a - start.a);
	return ret;
}

std::vector<std::string> CommonUtility::Split(const std::string& line, char delimiter)
{
	// 指定区切り文字で文字列を分割して配列へ格納
	std::istringstream stream(line);
	std::string field;
	std::vector<std::string> result;

	while (std::getline(stream, field, delimiter))
	{
		result.push_back(field);
	}

	return result;
}
