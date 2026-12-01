#include "../../../../../Manager/Common/InputManager.h"
#include "../../../../../Manager/Common/ResourceManager.h"
#include "../../../../../Manager/Common/SceneManager.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Utility/AsoUtility.h"
#include "../Player.h"
#include "PlayerEvasionState.h"

PlayerEvasionState::PlayerEvasionState(void)
{
}

void PlayerEvasionState::StartState(Player& player)
{
	const auto& data = player.GetData();

	player.stamina_ -= data.GetStatus().consumptionStEvasion;

	// 回避開始時の回転を保存
	lastQrot_ = player.transform_.quaRotLocal;
	player.transform_.quaRotLocal =
		Quaternion::Mult(player.transform_.quaRotLocal, Quaternion::AngleAxis(
			AsoUtility::Deg2RadF(data.GetMovement().avoidanceAngleAxisY), AsoUtility::AXIS_Y));

	// 無敵状態にする
	player.invincibleTimer_ = data.GetStatus().invincibleTime;

	// 回避速度を設定
	player.moveSpeed_ = data.GetMovement().speedEvasion;

	// 回避アニメーション再生
	player.animationController_->Play(static_cast<int>(Player::ANIM_TYPE::EVASION), false);

	// 回避SE再生
	player.sngMng_.PlaySoundId(SoundManager::SOUND_ID::PLAYER_EVASION);
}

void PlayerEvasionState::Update(Player& player)
{
	// 移動処理
	player.movePow_ = VScale(player.moveDir_, player.moveSpeed_);

	// アニメーションが終了したら待機状態に遷移
	if (player.animationController_->IsEnd())
	{
		// 回避終了時の回転を復元
		player.transform_.quaRotLocal = lastQrot_;

		// 待機状態に遷移
		player.ChangeState(static_cast<int>(Player::STATE::IDLE));
	}
}

void PlayerEvasionState::EndState(Player& player)
{
}