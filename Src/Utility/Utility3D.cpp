#include "pch.h"
#include "CommonUtility.h"
#include "Utility3D.h"

VECTOR Utility3D::Lerp(const VECTOR& start, const VECTOR& end, float t)
{
	// 線形補間
	if (t >= 1.0f)
	{
		return end;
	}

	VECTOR ret = start;
	ret.x += t * (end.x - start.x);
	ret.y += t * (end.y - start.y);
	ret.z += t * (end.z - start.z);
	return ret;
}

VECTOR Utility3D::Bezier(const VECTOR& p1, const VECTOR& p2, const VECTOR& p3, float t)
{
	// 2次ベジェ曲線(3D)の補間点を算出
	VECTOR a = Lerp(p1, p2, t);
	VECTOR b = Lerp(p2, p3, t);
	return Lerp(a, b, t);
}

VECTOR Utility3D::RotXZPos(const VECTOR& centerPos, const VECTOR& radiusPos, float rad)
{
	// 中心座標を基準にXZ平面上で指定角度回転させた座標を算出
	float x = ((radiusPos.x - centerPos.x) * std::cosf(rad)) - ((radiusPos.z - centerPos.z) * std::sinf(rad));
	float z = ((radiusPos.x - centerPos.x) * std::sinf(rad)) + ((radiusPos.z - centerPos.z) * std::cosf(rad));
	return VGet(centerPos.x + x, radiusPos.y, centerPos.z + z);
}

bool Utility3D::Equals(const VECTOR& v1, const VECTOR& v2)
{
	return v1.x == v2.x && v1.y == v2.y && v1.z == v2.z;
}

bool Utility3D::EqualsVZero(const VECTOR& v1)
{
	return Equals(v1, VECTOR_ZERO);
}

VECTOR Utility3D::VNormalize(const VECTOR& v)
{
	// ゼロベクトルでなければ正規化を実行
	if (EqualsVZero(v))
	{
		return v;
	}
	return VNorm(v);
}

float Utility3D::Dot(const VECTOR& a, const VECTOR& b)
{
	return VDot(a, b);
}

float Utility3D::Dot(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward)
{
	VECTOR toTarget = VNormalize(VSub(targetPos, selfPos));
	VECTOR forward = VNormalize(selfForward);
	return Dot(forward, toTarget);
}

VECTOR Utility3D::Cross(const VECTOR& a, const VECTOR& b)
{
	return VCross(a, b);
}

VECTOR Utility3D::Cross(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward)
{
	VECTOR toTarget = VNormalize(VSub(targetPos, selfPos));
	VECTOR forward = VNormalize(selfForward);
	return Cross(forward, toTarget);
}

double Utility3D::AngleDeg(const VECTOR& from, const VECTOR& to)
{
	double fLen = SqrMagnitude(from);
	double tLen = SqrMagnitude(to);
	double denominator = std::sqrt(fLen * tLen);
	if (denominator < CommonUtility::kEpsilonNormalSqrt)
	{
		return 0.0;
	}

	double dot = CommonUtility::Clamp(static_cast<double>(Dot(from, to)) / denominator, -1.0, 1.0);
	return std::acos(dot) * (static_cast<double>(CommonUtility::DEG_180) / DX_PI);
}

double Utility3D::AngleDeg(const VECTOR& targetPos, const VECTOR& selfPos, const VECTOR& selfForward)
{
	return AngleDeg(selfForward, VSub(targetPos, selfPos));
}

void Utility3D::DrawLineDir(const VECTOR& pos, const VECTOR& dir, int color, float len)
{
	// 方向ベクトルに沿って線分と先端の球体マーカーを描画
	constexpr float radius = 5.0f;
	constexpr int divNum = 5;

	VECTOR nDir = VNormalize(dir);
	VECTOR sPos = VAdd(pos, VScale(nDir, -len));
	VECTOR ePos = VAdd(pos, VScale(nDir, len));
	DrawLine3D(sPos, ePos, color);
	DrawSphere3D(ePos, radius, divNum, color, color, true);
}

void Utility3D::DrawLineXYZ(const VECTOR& pos, const MATRIX& rot, float len)
{
	// 回転行列からXYZローカル軸方向を求めてデバッグ線分を描画
	DrawLineDir(pos, VTransform(DIR_R, rot), CommonUtility::COLOR_RED, len);
	DrawLineDir(pos, VTransform(DIR_U, rot), CommonUtility::COLOR_GREEN, len);
	DrawLineDir(pos, VTransform(DIR_F, rot), CommonUtility::COLOR_BLUE, len);
}

void Utility3D::DrawLineXYZ(const VECTOR& pos, const Quaternion& rot, float len)
{
	// クォータニオンからXYZローカル軸方向を求めてデバッグ線分を描画
	DrawLineDir(pos, rot.GetRight(), CommonUtility::COLOR_RED, len);
	DrawLineDir(pos, rot.GetUp(), CommonUtility::COLOR_GREEN, len);
	DrawLineDir(pos, rot.GetForward(), CommonUtility::COLOR_BLUE, len);
}
