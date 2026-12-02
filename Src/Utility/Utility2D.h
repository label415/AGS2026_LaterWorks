#pragma once
#include <cmath>
#include "../Template/Vector2Template.h"
#include "CommonUtility.h"

class Utility2D
{
public:

	// 2Dベクトル定数
	static constexpr Vector2 VECTOR2_ZERO = { 0, 0 };
	static constexpr Vector2 VECTOR2_ONE = { 1, 1 };
	static constexpr Vector2F VECTOR2F_ZERO = { 0.0f, 0.0f };
	static constexpr Vector2F VECTOR2F_ONE = { 1.0f, 1.0f };

	// 線形補間（Vector2 / Vector2F 共通テンプレート）
	template <typename T>
	static Vector2Template<T> Lerp(const Vector2Template<T>& start, const Vector2Template<T>& end, float t)
	{
		if (t >= 1.0f)
		{
			return end;
		}
		return {
			CommonUtility::Lerp(start.x, end.x, t),
			CommonUtility::Lerp(start.y, end.y, t)
		};
	}

	// 2次ベジェ曲線（2D）
	template <typename T>
	static Vector2Template<T> Bezier(
		const Vector2Template<T>& p1,
		const Vector2Template<T>& p2,
		const Vector2Template<T>& p3,
		float t)
	{
		Vector2Template<T> a = Lerp(p1, p2, t);
		Vector2Template<T> b = Lerp(p2, p3, t);
		return Lerp(a, b, t);
	}

	// 2乗長（自身の大きさの2乗）
	template <typename T>
	static T SqrMagnitude(const Vector2Template<T>& v)
	{
		return (v.x * v.x) + (v.y * v.y);
	}

	// 2点間距離の2乗
	template <typename T>
	static double SqrMagnitude(const Vector2Template<T>& v1, const Vector2Template<T>& v2)
	{
		double dx = static_cast<double>(v2.x) - static_cast<double>(v1.x);
		double dy = static_cast<double>(v2.y) - static_cast<double>(v1.y);
		return (dx * dx) + (dy * dy);
	}

	// ベクトルの長さ
	template <typename T>
	static double Magnitude(const Vector2Template<T>& v)
	{
		return std::sqrt(static_cast<double>(SqrMagnitude(v)));
	}

	template <typename T>
	static float MagnitudeF(const Vector2Template<T>& v)
	{
		return std::sqrtf(static_cast<float>(SqrMagnitude(v)));
	}

	// 2点間距離
	template <typename T>
	static double Distance(const Vector2Template<T>& v1, const Vector2Template<T>& v2)
	{
		return std::sqrt(SqrMagnitude(v1, v2));
	}

	// 比較
	template <typename T>
	static bool Equals(const Vector2Template<T>& v1, const Vector2Template<T>& v2)
	{
		return v1.x == v2.x && v1.y == v2.y;
	}

	template <typename T>
	static bool EqualsZero(const Vector2Template<T>& v)
	{
		return v.x == static_cast<T>(0) && v.y == static_cast<T>(0);
	}

	// 正規化
	template <typename T>
	static Vector2F Normalize(const Vector2Template<T>& v)
	{
		float len = MagnitudeF(v);
		if (len < CommonUtility::EPSILON)
		{
			return VECTOR2F_ZERO;
		}
		return { static_cast<float>(v.x) / len, static_cast<float>(v.y) / len };
	}

	// 内積
	template <typename T>
	static T Dot(const Vector2Template<T>& v1, const Vector2Template<T>& v2)
	{
		return (v1.x * v2.x) + (v1.y * v2.y);
	}

	// 外積（2D擬似外積 / スカラー値）
	template <typename T>
	static T Cross(const Vector2Template<T>& v1, const Vector2Template<T>& v2)
	{
		return (v1.x * v2.y) - (v1.y * v2.x);
	}

};
