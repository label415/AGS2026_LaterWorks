#include <DxLib.h>
#include "../../Common/Transform.h"
#include "ColliderModel.h"
#include "ColliderLine.h"

ColliderLine::ColliderLine(
	TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
	const VECTOR& localPosStart, const VECTOR& localPosEnd, int patrTag)
	:
	ColliderBase(SHAPE::LINE, tag, targetTags, follow, patrTag),
	data_{ localPosStart, localPosEnd }
{
}

ColliderLine::ColliderLine(
	TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
	const Data& data, int patrTag)
	:
	ColliderBase(SHAPE::LINE, tag, targetTags, follow, patrTag),
	data_(data)
{
}

ColliderLine::~ColliderLine(void) {}

void ColliderLine::SetData(const Data& data)
{
	data_ = data;
}

const ColliderLine::Data& ColliderLine::GetData(void) const
{
	return data_;
}

void ColliderLine::SetLocalPosStart(const VECTOR& pos)
{
	data_.startPos = pos;
}

void ColliderLine::SetLocalPosEnd(const VECTOR& pos)
{
	data_.endPos = pos;
}

const VECTOR& ColliderLine::GetLocalPosStart(void) const
{
	return data_.startPos;
}

const VECTOR& ColliderLine::GetLocalPosEnd(void) const
{
	return data_.endPos;
}

VECTOR ColliderLine::GetPosStart(void) const
{
	if (follow_ != nullptr)
	{
		return GetRotPos(data_.startPos);
	}
	return data_.startPos;
}

VECTOR ColliderLine::GetPosEnd(void) const
{
	if (follow_ != nullptr)
	{
		return GetRotPos(data_.endPos);
	}
	return data_.endPos;
}

float ColliderLine::GetLinelength(void) const
{
	return VSize(VSub(GetPosEnd(), GetPosStart()));
}

void ColliderLine::DrawDebug(int color)
{
	VECTOR s = GetPosStart();
	VECTOR e = GetPosEnd();
	// 線分を描画
	DrawLine3D(s, e, color);
	// 始点・終点を球体で補助表示
	DrawSphere3D(s, RADIUS, DIV_NUM, color, color, true);
	DrawSphere3D(e, RADIUS, DIV_NUM, color, color, true);
}