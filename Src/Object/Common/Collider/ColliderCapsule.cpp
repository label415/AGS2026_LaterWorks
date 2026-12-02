#include <DxLib.h>
#include "../../../Utility/Utility3D.h"
#include "../../Common/Transform.h"
#include "ColliderCapsule.h"

ColliderCapsule::ColliderCapsule(
	TAG tag,
	const std::vector<TAG>& targetTags,
	const Transform* follow,
	const VECTOR& localPosTop,
	const VECTOR& localPosDown,
	float radius, int patrTag)
	:
	ColliderBase(SHAPE::CAPSULE, tag, targetTags, follow, patrTag),
	data_{ localPosTop, localPosDown, radius },
	center_(Utility3D::VECTOR_ZERO)
{
}

ColliderCapsule::ColliderCapsule(
	TAG tag,
	const std::vector<TAG>& targetTags,
	const Transform* follow,
	const Data& data,
	int patrTag)
	:
	ColliderBase(SHAPE::CAPSULE, tag, targetTags, follow, patrTag),
	data_(data),
	center_(Utility3D::VECTOR_ZERO)
{
}

void ColliderCapsule::SetData(const Data& data)
{
	data_ = data;
}

const ColliderCapsule::Data& ColliderCapsule::GetData(void) const
{
	return data_;
}

const VECTOR& ColliderCapsule::GetLocalPosTop(void) const
{
	return data_.topPos;
}

const VECTOR& ColliderCapsule::GetLocalPosDown(void) const
{
	return data_.downPos;
}

void ColliderCapsule::SetLocalPosTop(const VECTOR& pos)
{
	data_.topPos = pos;
}

void ColliderCapsule::SetLocalPosDown(const VECTOR& pos)
{
	data_.downPos = pos;
}

VECTOR ColliderCapsule::GetPosTop(void) const
{
	return GetRotPos(data_.topPos);
}

VECTOR ColliderCapsule::GetPosDown(void) const
{
	return GetRotPos(data_.downPos);
}

float ColliderCapsule::GetRadius(void) const
{
	return data_.radius;
}

void ColliderCapsule::SetRadius(float radius)
{
	data_.radius = radius;
}

float ColliderCapsule::GetHeight(void) const
{
	return data_.topPos.y;
}

VECTOR& ColliderCapsule::GetCenter(void)
{
	// 上下の座標から中心座標を計算
	VECTOR top = GetPosTop();
	VECTOR down = GetPosDown();
	VECTOR diff = VSub(top, down);
	center_ = VAdd(down, VScale(diff, 0.5f));
	return center_;
}

void ColliderCapsule::DrawDebug(int color)
{
	// 上の球体
	VECTOR pos1 = GetPosTop();
	DrawSphere3D(pos1, data_.radius, 5, color, color, false);

	// 下の球体
	VECTOR pos2 = GetPosDown();
	DrawSphere3D(pos2, data_.radius, 5, color, color, false);

	// カプセルの中心
	DrawSphere3D(GetCenter(), 5.0f, 10, color, color, true);

	if (follow_ == nullptr)
	{
		return;
	}

	// 球体を繋ぐ線
	VECTOR dir;
	VECTOR s;
	VECTOR e;
	// 球体を繋ぐ線(X+)
	dir = follow_->GetRight();
	s = VAdd(pos1, VScale(dir, data_.radius));
	e = VAdd(pos2, VScale(dir, data_.radius));
	DrawLine3D(s, e, color);

	// 球体を繋ぐ線(X-)
	dir = follow_->GetLeft();
	s = VAdd(pos1, VScale(dir, data_.radius));
	e = VAdd(pos2, VScale(dir, data_.radius));
	DrawLine3D(s, e, color);

	// 球体を繋ぐ線(Z+)
	dir = follow_->GetForward();
	s = VAdd(pos1, VScale(dir, data_.radius));
	e = VAdd(pos2, VScale(dir, data_.radius));
	DrawLine3D(s, e, color);

	// 球体を繋ぐ線(Z-)
	dir = follow_->GetBack();
	s = VAdd(pos1, VScale(dir, data_.radius));
	e = VAdd(pos2, VScale(dir, data_.radius));
	DrawLine3D(s, e, color);
}