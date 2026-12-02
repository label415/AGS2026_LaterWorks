#pragma once
#include <cmath>
#include <DxLib.h>
#include <string>
#include <type_traits>
#include <vector>

class CommonUtility
{
public:

	// ラジアン(rad)・度(deg)変換用定数
	static constexpr float RAD2DEG = (180.0f / DX_PI_F);
	static constexpr float DEG2RAD = (DX_PI_F / 180.0f);

	// 360度・180度・90度
	static constexpr float DEG_360 = 360.0f;
	static constexpr float DEG_180 = DEG_360 / 2.0f;
	static constexpr float DEG_90 = 90.0f;

	// 数学係数・指数
	static constexpr float HALF = 0.5f;
	static constexpr double HALF_D = 0.5;
	static constexpr float QUARTER = 0.25f;
	static constexpr float DOUBLE = 2.0f;
	static constexpr double DOUBLE_D = 2.0;
	static constexpr int SQUARE_EXPONENT = 2;

	// 許容誤差
	static constexpr float EPSILON = 1e-6f;
	static constexpr float EPSILON_SMALL = 1e-4f;
	static constexpr float kEpsilonNormalSqrt = 1e-15F;

	// デバッグ描画色
	static constexpr int COLOR_BLACK = 0x000000;
	static constexpr int COLOR_RED = 0xff0000;
	static constexpr int COLOR_GREEN = 0x00ff00;
	static constexpr int COLOR_BLUE = 0x0000ff;

	// 四捨五入
	template <typename T>
	static int Round(T v)
	{
		return static_cast<int>(std::round(static_cast<double>(v)));
	}

	// 値を指定範囲 [min, max] に収める
	template <typename T>
	static T Clamp(const T& v, const T& min, const T& max)
	{
		return (v < min) ? min : (v > max) ? max : v;
	}

	// ラジアン(rad)から度(deg)へ変換
	template <typename T>
	static T Rad2Deg(T rad)
	{
		if constexpr (std::is_integral_v<T>)
		{
			return static_cast<T>(Round(static_cast<double>(rad) * (static_cast<double>(DEG_180) / DX_PI)));
		}
		else
		{
			return static_cast<T>(rad * (static_cast<T>(DEG_180) / static_cast<T>(DX_PI)));
		}
	}

	// 度(deg)からラジアン(rad)へ変換
	template <typename T>
	static T Deg2Rad(T deg)
	{
		if constexpr (std::is_integral_v<T>)
		{
			return static_cast<T>(Round(static_cast<double>(deg) * (DX_PI / static_cast<double>(DEG_180))));
		}
		else
		{
			return static_cast<T>(deg * (static_cast<T>(DX_PI) / static_cast<T>(DEG_180)));
		}
	}

	// 角度(deg)を 0～360度の範囲に収める
	template <typename T>
	static T DegIn360(T deg)
	{
		T res = static_cast<T>(std::fmod(static_cast<double>(deg), static_cast<double>(DEG_360)));
		if (res < static_cast<T>(0))
		{
			res += static_cast<T>(DEG_360);
		}
		return res;
	}

	// 角度(rad)を 0～2π の範囲に収める
	template <typename T>
	static T RadIn2PI(T rad)
	{
		T res = static_cast<T>(std::fmod(static_cast<double>(rad), DX_TWO_PI));
		if (res < static_cast<T>(0))
		{
			res += static_cast<T>(DX_TWO_PI);
		}
		return res;
	}

	// 回転が少ない方の回転向きを取得する(時計回り:1、反時計回り:-1)
	template <typename T>
	static int DirNearAroundRad(T from, T to)
	{
		return DirNearAround(from, to, static_cast<T>(DX_PI));
	}

	// 回転が少ない方の回転向きを取得する(時計回り:1、反時計回り:-1)
	template <typename T>
	static int DirNearAroundDeg(T from, T to)
	{
		return DirNearAround(from, to, static_cast<T>(DEG_180));
	}

	// 線形補間（整数型・浮動小数点型対応）
	template <typename T, typename U = float>
	static T Lerp(const T& start, const T& end, U t)
	{
		if (t >= static_cast<U>(1.0))
		{
			return end;
		}
		if constexpr (std::is_integral_v<T>)
		{
			return static_cast<T>(start + Round(static_cast<double>(t) * static_cast<double>(end - start)));
		}
		else
		{
			return static_cast<T>(start + static_cast<T>(t) * (end - start));
		}
	}

	// 色の線形補間
	static COLOR_F Lerp(const COLOR_F& start, const COLOR_F& end, float t);

	// 角度(deg)の最短経路線形補間
	template <typename T>
	static T LerpDeg(T start, T end, T t)
	{
		const T deg180 = static_cast<T>(DEG_180);
		const T deg360 = static_cast<T>(DEG_360);
		T diff = end - start;

		if (diff < -deg180)
		{
			end += deg360;
			T ret = Lerp(start, end, t);
			if (ret >= deg360)
			{
				ret -= deg360;
			}
			return ret;
		}
		if (diff > deg180)
		{
			end -= deg360;
			T ret = Lerp(start, end, t);
			if (ret < static_cast<T>(0))
			{
				ret += deg360;
			}
			return ret;
		}
		return Lerp(start, end, t);
	}

	// 2次ベジェ曲線（スカラー・汎用型向け）
	template <typename T>
	static T Bezier(const T& p1, const T& p2, const T& p3, float t)
	{
		T a = Lerp(p1, p2, t);
		T b = Lerp(p2, p3, t);
		return Lerp(a, b, t);
	}

	// 文字列の分割
	static std::vector<std::string> Split(const std::string& line, char delimiter);

private:

	template <typename T>
	static int DirNearAround(T from, T to, T halfCircle)
	{
		T diff = to - from;
		if (diff >= static_cast<T>(0))
		{
			return (diff > halfCircle) ? -1 : 1;
		}
		return (diff < -halfCircle) ? 1 : -1;
	}

};
