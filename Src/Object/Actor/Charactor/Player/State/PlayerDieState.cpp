#include "pch.h"
#include "../../../../../Manager/Game/WeaponManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../Player.h"
#include "PlayerDieState.h"

PlayerDieState::PlayerDieState(void)
{
}

void PlayerDieState::StartState(Player& player)
{
	// 移動量をリセットし、武器の当たり判定を無効化する
	player.moveDir_ = Utility3D::VECTOR_ZERO;
	player.movePow_ = Utility3D::VECTOR_ZERO;
	player.moveSpeed_ = 0.0f;
	if (player.weapons_)
	{
		player.weapons_->ClearCollider();
	}

	// 死亡アニメーションをループなしで再生
	player.animationController_->Play(static_cast<int>(Player::ANIM_TYPE::DEATH), false);
}

void PlayerDieState::Update(Player& player)
{
	// 死亡中は移動しない
	player.moveDir_ = Utility3D::VECTOR_ZERO;
	player.movePow_ = Utility3D::VECTOR_ZERO;
	player.moveSpeed_ = 0.0f;
}

void PlayerDieState::EndState(Player& player)
{
}
