#include "pch.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossActionState.h"

BossActionState::BossActionState(int animNo, bool stopRotate)
	: animNo_(animNo)
	, stopRotate_(stopRotate)
{
}

void BossActionState::StartState(EnemyBoss& boss)
{
	boss.movePow_ = Utility3D::VECTOR_ZERO;
	if (stopRotate_)
	{
		boss.moveDir_ = Utility3D::VECTOR_ZERO;
	}
	if (boss.weapons_)
	{
		boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
	}

	// アニメーションを非ループ再生
	boss.animationController_->Play(animNo_, false);
}

void BossActionState::Update(EnemyBoss& boss)
{
	// アニメーションが終了したかを判定
	if (boss.animationController_->IsEnd())
	{
		boss.GetBlackboard().isActionFinished = true;
	}
}

void BossActionState::EndState(EnemyBoss& boss)
{
}
