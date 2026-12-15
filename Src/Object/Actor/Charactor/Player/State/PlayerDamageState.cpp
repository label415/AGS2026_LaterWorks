#include "pch.h"
#include "../../../../../Manager/Common/EffectManager.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../Player.h"
#include "PlayerDamageState.h"

PlayerDamageState::PlayerDamageState(void)
{
}

void PlayerDamageState::StartState(Player& player)
{
	const auto& data = player.GetData();

	// 被ダメージ無敵はCharactorBase::TakeDamageで開始済み

	// ダメージエフェクト再生
	const auto& es = data.GetEffectAndSound();
	VECTOR effectPos = MV1GetFramePosition(player.transform_.modelId, es.hitEffectFrameNo);
	player.effMng_.PlayEffect(
		EffectManager::EFFECT_ID::BLOOD,
		effectPos,
		EffectManager::DEFAULT_ROT,
		es.effectBloodScale);

	// ダメージアニメーション再生(大技はダウン、通常攻撃は怯み)
	const auto animType = (player.GetDamageType() == Player::DAMAGE_TYPE::DOWN)
		? Player::ANIM_TYPE::DOWN
		: Player::ANIM_TYPE::FLINCHING;
	player.animationController_->Play(static_cast<int>(animType), false);

	// ダメージSE再生
	player.sngMng_.PlaySoundId(SoundManager::SOUND_ID::PLAYER_DAMAGE);
}

void PlayerDamageState::Update(Player& player)
{
	if (player.GetIsDead()) return;
	if (!player.animationController_->IsEnd())return;

	if(player.animationController_->GetPlayType() 
		== static_cast<int>(Player::ANIM_TYPE::DOWN))
	{
		player.animationController_->Play(
			static_cast<int>(Player::ANIM_TYPE::UP), false);
		// 起き上がり中も無敵を継続させる
		player.StartInvincible(player.GetData().GetStatus().invincibleTime);
	}
	else {
		player.ChangeState(static_cast<int>(Player::STATE::IDLE));
	}
}

void PlayerDamageState::EndState(Player& player)
{
	player.damageType_ = Player::DAMAGE_TYPE::NONE;
}