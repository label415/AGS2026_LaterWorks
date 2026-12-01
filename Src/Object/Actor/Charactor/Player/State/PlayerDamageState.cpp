#include "../../../../../Manager/Common/EffectManager.h"
#include "../../../../../Manager/Common/InputManager.h"
#include "../../../../../Manager/Common/ResourceManager.h"
#include "../../../../../Manager/Common/SceneManager.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Utility/AsoUtility.h"
#include "../Player.h"
#include "PlayerDamageState.h"

PlayerDamageState::PlayerDamageState(void)
{
}

void PlayerDamageState::StartState(Player& player)
{
	const auto& data = player.GetData();

	// 無敵状態にする
	player.invincibleTimer_ = data.GetStatus().invincibleTime;

	// ダメージエフェクト再生
	const auto& es = data.GetEffectAndSound();
	VECTOR effectPos = MV1GetFramePosition(player.transform_.modelId, es.hitEffectFrameNo);
	player.effMng_.PlayEffect(
		EffectManager::EFFECT_ID::BLOOD,
		effectPos,
		EffectManager::DEFAULT_ROT,
		es.effectBloodScale);

	// ダメージアニメーション再生
	player.animationController_->Play(static_cast<int>(Player::ANIM_TYPE::DOWN), false);

	// ダメージSE再生
	player.sngMng_.PlaySoundId(SoundManager::SOUND_ID::PLAYER_DAMAGE);
}

void PlayerDamageState::Update(Player& player)
{
	if (!player.animationController_->IsEnd())return;

	if(player.animationController_->GetPlayType() 
		== static_cast<int>(Player::ANIM_TYPE::DOWN))
	{
		player.animationController_->Play(
			static_cast<int>(Player::ANIM_TYPE::UP), false);
		player.invincibleTimer_ = player.GetData().GetStatus().invincibleTime;
	}
	else {
		player.ChangeState(static_cast<int>(Player::STATE::IDLE));
	}
}

void PlayerDamageState::EndState(Player& player)
{
}