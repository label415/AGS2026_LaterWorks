#include "pch.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Manager/Game/WeaponManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossAttackState.h"

BossAttackState::BossAttackState(int animNo, float coolTime)
	: animNos_{ animNo }
	, coolTime_(coolTime)
{
}

BossAttackState::BossAttackState(std::vector<int> animNos, float coolTime)
	: animNos_(std::move(animNos))
	, coolTime_(coolTime)
{
}

void BossAttackState::StartState(EnemyBoss& boss)
{
	boss.movePow_ = Utility3D::VECTOR_ZERO;
	comboIndex_ = 0;

	if (animNos_.empty())
	{
		boss.GetBlackboard().isActionFinished = true;
		return;
	}

	PlayCurrentCombo(boss);
}

void BossAttackState::Update(EnemyBoss& boss)
{
	if (comboIndex_ >= animNos_.size())
	{
		return;
	}

	const int currentAnimNo = animNos_[comboIndex_];
	auto it = boss.atkComboData_.find(static_cast<EnemyBoss::ANIM_TYPE>(currentAnimNo));
	bool isInterruptEnabled = false;

	if (it != boss.atkComboData_.end())
	{
		const auto& comboData = it->second;
		const float currentStep = boss.animationController_->GetPlayAnim().step;
		isInterruptEnabled = comboData.isInterrupt;

		if (comboData.speed > 0.0f && currentStep < comboData.collisionStart)
		{
			if (boss.targetPos_ != nullptr)
			{
				boss.SetTargetDir();
			}
			VECTOR forward = boss.transform_.GetForward();
			VECTOR targetPos = VAdd(boss.transform_.pos, VScale(forward, comboData.speed));
			boss.transform_.pos = Utility3D::Lerp(
				boss.transform_.pos, targetPos, boss.data_.GetMovement().attackStepLerpRate);
		}

		if (!isPlayedAttackSe_ && currentStep >= comboData.collisionStart)
		{
			boss.sngMng_.PlaySoundId(SoundManager::SOUND_ID::BOSS_WEAPON_SE);
			isPlayedAttackSe_ = true;
		}

		if (boss.weapons_)
		{
			if (currentStep > comboData.collisionStart && currentStep < comboData.collisionEnd)
			{
				boss.weapons_->SetCollider(WeaponBase::WEAPON_TYPE::SWORD);
			}
			else
			{
				boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
			}
		}
	}

	if (!boss.animationController_->IsEnd())
	{
		return;
	}

	const bool hasNextCombo = (comboIndex_ + 1 < animNos_.size());
	if (hasNextCombo)
	{
		const auto& bb = boss.GetBlackboard();
		const bool isOutOfSightAndRange =
			(bb.angleToPlayer > EnemyBoss::FOV_HALF_ANGLE) ||
			(bb.distance > EnemyBoss::DIST_ATTACK_RANGE);

		// 割り込みフラグが立っている場合、視界外かつ攻撃距離外ならコンボを終了
		if (isInterruptEnabled && isOutOfSightAndRange)
		{
			FinishAttack(boss);
			return;
		}

		++comboIndex_;
		PlayCurrentCombo(boss);
		return;
	}

	// 最終段のアニメーションが終了したら行動完了
	FinishAttack(boss);
}

void BossAttackState::EndState(EnemyBoss& boss)
{
	if (boss.weapons_)
	{
		boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
	}
}

void BossAttackState::PlayCurrentCombo(EnemyBoss& boss)
{
	isPlayedAttackSe_ = false;
	if (boss.weapons_)
	{
		boss.weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SWORD);
	}

	const int animNo = animNos_[comboIndex_];
	boss.animationController_->Play(animNo, false);
}

void BossAttackState::FinishAttack(EnemyBoss& boss)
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
