#include "pch.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Manager/Game/WeaponManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../Player.h"
#include "PlayerAttackState.h"

PlayerAttackState::PlayerAttackState(void)
{
}

void PlayerAttackState::StartState(Player& player)
{
	player.stateAtkCombo_ = Player::STATE_ATTACK_COMBO::COMBO_1;
	isPlayedAttackSe_ = false;

	// 攻撃アニメーション再生
	auto& comboData = player.atkComboData_.at(player.stateAtkCombo_);
	player.animationController_->Play(static_cast<int>(comboData.animType), false);
	player.stamina_ -= player.GetData().GetStatus().consumptionStAttack;
}

void PlayerAttackState::Update(Player& player)
{
	auto& comboData = player.atkComboData_.at(player.stateAtkCombo_);
	float currentStep = player.animationController_->GetPlayAnim().step;
	const auto& data = player.GetData();

	if (comboData.moveSpeed > 0.0f && currentStep < comboData.stepCollisionStart)
	{
		VECTOR inputDir = player.GetInputMoveDir();
		if (Utility3D::EqualsVZero(inputDir)) return;

		float targetAngleY = atan2f(inputDir.x, inputDir.z);
		player.transform_.quaRot = Quaternion::AngleAxis(targetAngleY, Utility3D::AXIS_Y);

		VECTOR forward = player.transform_.GetForward();
		VECTOR targetPos = VAdd(player.transform_.pos, VScale(forward, comboData.moveSpeed));
		player.transform_.pos = Utility3D::Lerp(
			player.transform_.pos, targetPos, data.GetMovement().attackStepLerpRate);
	}

	if (comboData.IsValidCombo(currentStep) && player.GetInputAttack())
	{
		comboData.isNextCombo = true;
	}

	if (comboData.IsValidCollsion(currentStep))
	{
		player.weapons_->SetCollider();
	}
	else
	{
		player.weapons_->ClearCollider();
	}

	if (!isPlayedAttackSe_ && currentStep >= data.GetEffectAndSound().attackSeTriggerStep)
	{
		player.sngMng_.PlaySoundId(SoundManager::SOUND_ID::PLAYER_WEAPON_SE1);
		isPlayedAttackSe_ = true;
	}

	bool canInterrupt = comboData.IsValidInterrupt(currentStep);
	bool isAnimEnd = player.animationController_->IsEnd();

	if ((canInterrupt && comboData.isNextCombo) || isAnimEnd)
	{
		if (comboData.isNextCombo && comboData.nextCombo != Player::STATE_ATTACK_COMBO::MAX)
		{
			player.stateAtkCombo_ = comboData.nextCombo;
			isPlayedAttackSe_ = false;
			player.weapons_->ClearCollider();

			auto& nextData = player.atkComboData_.at(player.stateAtkCombo_);
			nextData.isNextCombo = false;

			player.animationController_->Play(static_cast<int>(nextData.animType), false);
			player.stamina_ -= data.GetStatus().consumptionStAttack;
		}
		else if (isAnimEnd)
		{
			player.ChangeState(static_cast<int>(Player::STATE::IDLE));
			player.stateAtkCombo_ = Player::STATE_ATTACK_COMBO::COMBO_1;
	isPlayedAttackSe_ = false;
			comboData.isNextCombo = false;
			player.weapons_->ClearCollider();
		}
	}
}

void PlayerAttackState::EndState(Player& player)
{
}