#include <algorithm>
#include "../../Manager/Common/EffectManager.h"
#include "../../Manager/Common/ResourceManager.h"
#include "../../Manager/Common/SceneManager.h"
#include "../../Manager/Common/SoundManager.h"
#include "../Common/Collider/ColliderBase.h"
#include "ActorBase.h"

ActorBase::ActorBase(void)
	: resMng_(ResourceManager::GetInstance())
	, scnMng_(SceneManager::GetInstance())
	, effMng_(EffectManager::GetInstance())
	, sngMng_(SoundManager::GetInstance())
	, transform_(Transform())
	, isAlive_(true)
{}

void ActorBase::Load(void)
{
	// リソースロード
	InitLoad();
}

void ActorBase::LoadEnd(void)
{
	// Transform初期化
	InitTransform();

	// 衝突判定の初期化
	InitCollider();

	// アニメーションの初期化
	InitAnimation();

	// 初期化後の個別処理
	InitPost();
}

void ActorBase::Draw(void)
{
	// モデルハンドルがあるとき描画
	if (transform_.modelId != -1)
	{
		MV1DrawModel(transform_.modelId);
	}
}

void ActorBase::Release(void)
{
	// 自身のTransformを解放
	transform_.Release();
}

const std::vector<std::shared_ptr<ColliderBase>> ActorBase::GetOwnCollider(int key) const
{
	// 自身のコライダーが存在しているとき、
	// コライダーを取得
	if (ownColliders_.count(key) == 0)
	{
		return std::vector<std::shared_ptr<ColliderBase>>();
	}
	return ownColliders_.at(key);
}

void ActorBase::Collision(void)
{
	// 衝突している自身のコライダーを更新
	UpdateHitCollider();
}
