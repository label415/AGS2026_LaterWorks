#include "pch.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Manager/Game/WeaponManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossAttackState.h"

BossAttackState::BossAttackState(int animNo, float coolTime)
	: animNo_(animNo)
	, coolTime_(coolTime)
{
}

void BossAttackState::StartState(EnemyBoss& boss)
{
	boss.movePow_ = Utility3D::VECTOR_ZERO;
	isPlayedAttackSe_ = false;
	if (boss.weapons_)
	{
		boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
	}

	auto it = boss.atkComboData_.find(static_cast<EnemyBoss::ANIM_TYPE>(animNo_));
	if (it != boss.atkComboData_.end())
	{
		it->second.step = 0.0f;
		it->second.isNextCombo = false;
	}

	// アニメーションを再生
	boss.animationController_->Play(animNo_, false);
}

void BossAttackState::Update(EnemyBoss& boss)
{
	auto it = boss.atkComboData_.find(static_cast<EnemyBoss::ANIM_TYPE>(animNo_));
	if (it != boss.atkComboData_.end())
	{
		auto& comboData = it->second;
		const float currentStep = boss.animationController_->GetPlayAnim().step;
		comboData.step = currentStep;

		if (comboData.moveSpeed > 0.0f && currentStep < comboData.stepCollisionStart)
		{
			if (boss.targetPos_ != nullptr)
			{
				boss.SetTargetDir();
			}
			VECTOR forward = boss.transform_.GetForward();
			VECTOR targetPos = VAdd(boss.transform_.pos, VScale(forward, comboData.moveSpeed));
			boss.transform_.pos = Utility3D::Lerp(
				boss.transform_.pos, targetPos, boss.data_.GetMovement().attackStepLerpRate);
		}

		if (!isPlayedAttackSe_ && currentStep >= comboData.stepCollisionStart)
		{
			boss.sngMng_.PlaySoundId(SoundManager::SOUND_ID::BOSS_WEAPON_SE);
			isPlayedAttackSe_ = true;
		}

		if (boss.weapons_)
		{
			if (comboData.IsValidCollsion(currentStep))
			{
				boss.weapons_->SetCollider(WeaponBase::WEAPON_TYPE::SWORD);
			}
			else
			{
				boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
			}
		}
	}

	// アニメーションが終了したかを判定
	if (boss.animationController_->IsEnd())
	{
		if (boss.weapons_)
		{
			boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
		}
		auto& bb = boss.GetBlackboard();
		if (!bb.isActionFinished && coolTime_ > 0.0f)
		{
			bb.SetCoolTime(bb.currentState, coolTime_);
		}
		bb.isActionFinished = true;
	}
}

void BossAttackState::EndState(EnemyBoss& boss)
{
	if (boss.weapons_)
	{
		boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
	}
}
