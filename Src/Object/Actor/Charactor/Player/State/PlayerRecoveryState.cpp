#include "../../../../../Manager/Common/EffectManager.h"
#include "../../../../../Manager/Common/InputManager.h"
#include "../../../../../Manager/Common/ResourceManager.h"
#include "../../../../../Manager/Common/SceneManager.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Utility/AsoUtility.h"
#include "../Player.h"
#include "PlayerRecoveryState.h"

PlayerRecoveryState::PlayerRecoveryState(void)
{
}

void PlayerRecoveryState::StartState(Player& player)
{
	// 回復アニメーション再生
	player.animationController_->Play(static_cast<int>(Player::ANIM_TYPE::RECOVERY), false);

	// 回復エフェクト再生
	const auto& es = player.GetData().GetEffectAndSound();
	VECTOR effectPos =
		MV1GetFramePosition(player.transform_.modelId, es.hitEffectFrameNo);
	VECTOR effectScale =
		VScale(AsoUtility::VECTOR_ONE, es.effectRecoveryScale);
	VECTOR effectRot = AsoUtility::VECTOR_ZERO;
	player.effMng_.PlayEffect(
		EffectManager::EFFECT_ID::HP_ABSOLUTE,
		effectPos, effectRot, effectScale);

	// 回復SE再生
	player.sngMng_.PlaySoundId(SoundManager::SOUND_ID::PLAYER_HEAL);
}

void PlayerRecoveryState::Update(Player& player)
{
	// アニメーションが終了したら待機状態に遷移
	if(player.animationController_->IsEnd())
	{
		player.ChangeState(static_cast<int>(Player::STATE::IDLE));
	}
}

void PlayerRecoveryState::EndState(Player& player){}