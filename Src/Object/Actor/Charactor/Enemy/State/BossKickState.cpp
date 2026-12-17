#include "pch.h"
#include "../../../../../Manager/Common/SceneManager.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossKickState.h"

void BossKickState::StartState(EnemyBoss& boss)
{
	boss.movePow_ = Utility3D::VECTOR_ZERO;
	phase_ = PHASE::WINDUP;
	chargeTimer_ = 0.0f;
	isPlayedSe_ = false;

	boss.SetKickCollider(false);
	boss.animationController_->SetSpecificTime(0.0f, 0.0f, false);
	boss.animationController_->Play(static_cast<int>(EnemyBoss::ANIM_TYPE::KICK), false);
}

void BossKickState::Update(EnemyBoss& boss)
{
	const auto& kickData = boss.data_.GetKick();
	const float currentStep = boss.animationController_->GetPlayAnim().step;

	switch (phase_)
	{
	case PHASE::WINDUP:
		if (boss.targetPos_ != nullptr)
		{
			boss.SetTargetDir();
		}
		if (currentStep >= kickData.chargeFrameStart)
		{
			phase_ = PHASE::CHARGE;
			chargeTimer_ = 0.0f;
			boss.animationController_->SetSpecificTime(
				kickData.chargeFrameStart, kickData.chargeFrameEnd, true);
		}
		break;

	case PHASE::CHARGE:
		if (boss.targetPos_ != nullptr)
		{
			boss.SetTargetDir();
		}
		chargeTimer_ += boss.scnMng_.GetDeltaTime();
		if (chargeTimer_ >= kickData.chargeTime)
		{
			boss.animationController_->SetSpecificTime(0.0f, 0.0f, false);
			phase_ = PHASE::KICK;
		}
		break;

	case PHASE::KICK:
		if (currentStep >= kickData.colStart && currentStep <= kickData.colEnd)
		{
			boss.SetKickCollider(true);
			if (!isPlayedSe_)
			{
				boss.sngMng_.PlaySoundId(SoundManager::SOUND_ID::BOSS_WEAPON_SE);
				isPlayedSe_ = true;
			}
		}
		else
		{
			boss.SetKickCollider(false);
		}

		if (boss.animationController_->IsEnd())
		{
			boss.SetKickCollider(false);
			auto& bb = boss.GetBlackboard();
			if (!bb.isActionFinished && kickData.coolTime > 0.0f)
			{
				bb.SetCoolTime(bb.currentState, kickData.coolTime);
			}
			bb.isActionFinished = true;
		}
		break;
	}
}

void BossKickState::EndState(EnemyBoss& boss)
{
	boss.animationController_->SetSpecificTime(0.0f, 0.0f, false);
	boss.SetKickCollider(false);
}
