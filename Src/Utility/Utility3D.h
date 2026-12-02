#pragma once
#include <cmath>
#include <DxLib.h>
#include "../Common/Quaternion.h"

class Utility3D
{
public:

	// 3Dベクトル定数
	static constexpr VECTOR VECTOR_ZERO = { 0.0f, 0.0f, 0.0f };
	static constexpr VECTOR VECTOR_ONE = { 1.0f, 1.0f, 1.0f };

	// 回転軸
	static constexpr VECTOR AXIS_X = { 1.0f, 0.0f, 0.0f };
	static constexpr VECTOR AXIS_Y = { 0.0f, 1.0f, 0.0f };
	static constexpr VECTOR AXIS_Z = { 0.0f, 0.0f, 1.0f };

	// 方向
	static constexpr VECTOR DIR_F = { 0.0f, 0.0f, 1.0f };
	static constexpr VECTOR DIR_B = { 0.0f, 0.0f, -1.0f };
	static constexpr VECTOR DIR_R = { 1.0f, 0.0f, 0.0f };
	static constexpr VECTOR DIR_L = { -1.0f, 0.0f, 0.0f };
	static constexpr VECTOR DIR_U = { 0.0f, 1.0f, 0.0f };
	static constexpr VECTOR DIR_D = { 0.0f, -1.0f, 0.0f };

	// デバッグ線分デフォルト長
	static constexpr float DEFAULT_LINE_LEN = 50.0f;

	// 線形補間
	static VECTOR Lerp(const VECTOR& start, const VECTOR& end, float t);

	// 2次ベジェ曲線
	static VECTOR Bezier(const VECTOR& p1, const VECTOR& p2, const VECTOR& p3, float t);

	// Y軸回転
	static VECTOR RotXZPos(const VECTOR& centerPos, const VECTOR& radiusPos, float rad);

	// ベクトルの長さ
	static double Magnitude(const VECTOR& v) { return std::sqrt((v.x * v.x) + (v.y * v.y) + (v.z * v.z)); }
	static float MagnitudeF(const VECTOR& v) { return std::sqrtf((v.x * v.x) + (v.y * v.y) + (v.z * v.z)); }
	static float SqrMagnitudeF(const VECTOR& v) { return (v.x * v.x) + (v.y * v.y) + (v.z * v.z); }
	static double SqrMagnitude(const VECTOR& v) { return static_cast<double>(v.x * v.x) + (v.y * v.y) + (v.z * v.z); }
	static double SqrMagnitude(const VECTOR& v1, const VECTOR& v2)
	{
		double dx = static_cast<double>(v2.x) - static_cast<double>(v1.x);
		double dy = static_cast<double>(v2.y) - static_cast<double>(v1.y);
		double dz = static_cast<double>(v2.z) - static_cast<double>(v1.z);
		return (dx * dx) + (dy * dy) + (dz * dz);
	}
	static double Distance(const VECTOR& v1, const VECTOR& v2) { return std::sqrt(SqrMagnitude(v1, v2)); }

	// 比較
	static bool Equals(const VECTOR& v1, const VECTOR& v2);
	static bool EqualsVZero(const VECTOR& v1);

	// 正規化
	static VECTOR VNormalize(const VECTOR& v);

	// 内積
	static float Dot(const VECTOR& a, const VECTOR& b);
	static float Dot(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward);

	// 外積
	static VECTOR Cross(const VECTOR& a, const VECTOR& b);
	static VECTOR Cross(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward);

	// 2つのベクトルの間の角度
	static double AngleDeg(const VECTOR& from, const VECTOR& to);
	static double AngleDeg(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward);

	// 描画系
	static void DrawLineDir(const VECTOR& pos, const VECTOR& dir, int color, float len = DEFAULT_LINE_LEN);
	static void DrawLineXYZ(const VECTOR& pos, const MATRIX& rot, float len = DEFAULT_LINE_LEN);
	static void DrawLineXYZ(const VECTOR& pos, const Quaternion& rot, float len = DEFAULT_LINE_LEN);

};
