#include "pch.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossActionState.h"

BossActionState::BossActionState(int animNo, bool stopRotate, float coolTime)
	: animNo_(animNo)
	, stopRotate_(stopRotate)
	, coolTime_(coolTime)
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
		auto& bb = boss.GetBlackboard();
		if (!bb.isActionFinished && coolTime_ > 0.0f)
		{
			bb.SetCoolTime(bb.currentState, coolTime_);
		}
		bb.isActionFinished = true;
	}
}

void BossActionState::EndState(EnemyBoss& boss)
{
}
