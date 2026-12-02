#include <algorithm>
#include "../../Object/Common/Collider/ColliderCapsule.h"
#include "../../Object/Common/Collider/ColliderLine.h"
#include "../../Object/Common/Collider/ColliderModel.h"
#include "../../Object/Common/Collider/ColliderSphere.h"
#include "../../Object/Common/Transform.h"
#include "../../Utility/CollisionUtility.h"
#include "CollisionManager.h"

CollisionManager::CollisionManager(void)
{
}

void CollisionManager::Update(void)
{
	// 有効期限切れコライダーを配列から除外する
	colliders_.erase(
		std::remove_if(colliders_.begin(), colliders_.end(),
			[](const std::weak_ptr<ColliderBase>& wp) {
				return wp.expired();
			}),
		colliders_.end()
	);

	// コライダーが存在しない場合は処理しない
	if (colliders_.empty())return;

	// 前回の衝突結果を全コライダークリア
	for (auto& col : colliders_)
	{
		if (auto locked = col.lock())
		{
			locked->ClearHitCollider();
		}
	}

	// 総当たり判定
	for (size_t i = 0; i < colliders_.size(); ++i)
	{
		for (size_t j = i + 1; j < colliders_.size(); ++j)
		{
			auto colA = colliders_[i].lock();
			auto colB = colliders_[j].lock();

			// コライダーが無効化されている場合はスキップ
			if (!colA || !colB
				|| !colA->GetIsCollier()
				|| !colB->GetIsCollier()) continue;

			// お互いが対象タグに含まれているか確認
			if (!CanCollide(*colA, *colB))continue;

			// 判定および結果の格納
			ResolveCollision(colA, colB);
		}
	}
}

void CollisionManager::DrawDebug(void)
{
#ifdef _DEBUG
	// デバッグ時は有効な全コライダーの形状を描画
	for (auto& collider : colliders_)
	{
		auto locked = collider.lock();
		if (locked && locked->GetIsCollier())
		{
			locked->Draw();
		}
	}
#endif
}

bool CollisionManager::CanCollide(
	const ColliderBase& a,
	const ColliderBase& b) const
{
	// どちらかの衝突対象となっているとき実行
	return a.IsTargetTag(b.GetTag())
		|| b.IsTargetTag(a.GetTag());
}

void CollisionManager::ResolveCollision(
	const std::shared_ptr<ColliderBase>& argA,
	const std::shared_ptr<ColliderBase>& argB)
{
	auto colA = argA;
	auto colB = argB;

	// 形状によるソート（スワップ）
	if (colA->GetShape() > colB->GetShape())
	{
		std::swap(colA, colB);
	}

	auto shape1 = colA->GetShape();
	auto shape2 = colB->GetShape();
	bool isHit = false;

	// カプセル vs カプセル
	if (shape1 == ColliderBase::SHAPE::CAPSULE
		&& shape2 == ColliderBase::SHAPE::CAPSULE)
	{
		auto cap1 = std::dynamic_pointer_cast<ColliderCapsule>(colA);
		auto cap2 = std::dynamic_pointer_cast<ColliderCapsule>(colB);
		if (cap1 && cap2)
		{
			isHit = CollisionUtility::IsHit(*cap1, *cap2);
		}
	}
	// スフィア vs カプセル
	else if (shape1 == ColliderBase::SHAPE::SPHERE
		&& shape2 == ColliderBase::SHAPE::CAPSULE)
	{
		auto sphere = std::dynamic_pointer_cast<ColliderSphere>(colA);
		auto cap = std::dynamic_pointer_cast<ColliderCapsule>(colB);
		if (sphere && cap)
		{
			isHit = CollisionUtility::IsHit(*cap, *sphere);
		}
	}
	// カプセル vs モデル
	else if (shape1 == ColliderBase::SHAPE::CAPSULE
		&& shape2 == ColliderBase::SHAPE::MODEL)
	{
		auto cap = std::dynamic_pointer_cast<ColliderCapsule>(colA);
		auto model = std::dynamic_pointer_cast<ColliderModel>(colB);
		if (cap && model)
		{
			isHit = CollisionUtility::IsHit(*cap, *model);
		}
	}
	// スフィア vs モデル
	else if (shape1 == ColliderBase::SHAPE::SPHERE
		&& shape2 == ColliderBase::SHAPE::MODEL)
	{
		auto sphere = std::dynamic_pointer_cast<ColliderSphere>(colA);
		auto model = std::dynamic_pointer_cast<ColliderModel>(colB);
		if (sphere && model)
		{
			isHit = CollisionUtility::IsHit(*sphere, *model);
		}
	}
	// ライン vs モデル
	else if (shape1 == ColliderBase::SHAPE::LINE
		&& shape2 == ColliderBase::SHAPE::MODEL)
	{
		auto line = std::dynamic_pointer_cast<ColliderLine>(colA);
		auto model = std::dynamic_pointer_cast<ColliderModel>(colB);
		if (line && model)
		{
			isHit = CollisionUtility::IsHit(*line, *model);
		}
	}

	if (isHit)
	{
		// プレイヤーと敵武器の接触時は壁による遮蔽チェックを行う
		bool isPlayerVsEnemyWeapon =
			(colA->GetTag() == ColliderBase::TAG::PLAYER
				&& colB->GetTag() == ColliderBase::TAG::ENEMY_WEPON)
			|| (colB->GetTag() == ColliderBase::TAG::PLAYER
				&& colA->GetTag() == ColliderBase::TAG::ENEMY_WEPON);

		if (isPlayerVsEnemyWeapon
			&& colA->GetFollow() != nullptr
			&& colB->GetFollow() != nullptr
			&& CheckWallOcclusion(colA->GetFollow()->pos, colB->GetFollow()->pos))
		{
			return;
		}

		// 対象タグに含まれていたら格納
		if (colA->IsTargetTag(colB->GetTag())) {
			colA->SetHitCollider(colB);
		}

		// 対象タグに含まれていたら格納
		if (colB->IsTargetTag(colA->GetTag())) {
			colB->SetHitCollider(colA);
		}
	}
}

bool CollisionManager::CheckWallOcclusion(const VECTOR& start, const VECTOR& end)
{
	// プレイヤーと敵の間の直線を結ぶ一時的な線コライダーを生成
	std::vector<ColliderBase::TAG> targetTags = { ColliderBase::TAG::STAGE };

	ColliderLine tempLine(
		ColliderBase::TAG::NONE,
		targetTags, nullptr, start,end);

	// ステージコライダーを探して線コライダーとの交差を判定
	for (const auto& col : colliders_)
	{
		auto locked = col.lock();
		if (!locked
			|| locked->GetShape() != ColliderBase::SHAPE::MODEL
			|| locked->GetTag() != ColliderBase::TAG::STAGE)continue;

		auto modelCol = std::dynamic_pointer_cast<ColliderModel>(locked);
		if (!modelCol || !modelCol->GetIsCollier())continue;

		// CollisionUtility の線分 vs モデル交差判定
		if (CollisionUtility::IsHit(
			tempLine, *modelCol))return true;
	}
	return false;
}

void CollisionManager::Release(void)
{
	// 登録されているコライダー参照配列を解放
	colliders_.clear();
}