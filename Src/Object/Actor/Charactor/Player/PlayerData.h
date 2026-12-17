#pragma once
#include "../../../../Utility/JsonUtility.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderLine.h"

// プレイヤーJSONデータ格納クラス
class PlayerData
{
public:

	// アニメーションタイプ
	enum class ANIM_TYPE
	{
		IDLE,
		RUN,
		FAST_RUN,
		ROLLING,
		ATTACK_1,
		ATTACK_2,
		ATTACK_3,
		EVASION,
		FLINCHING,
		DOWN,
		UP,
		RECOVERY,
		DEATH,
	};

	// アニメーション個別パラメータ
	struct AnimParam
	{
		float blendTime = 0.0f;
		float speed = 0.0f;
	};

	// コライダーデータ
	struct ColliderData
	{
		ColliderCapsule::Data capsule = { { 0.0f, 110.0f, 0.0f }, { 0.0f, 30.0f, 0.0f }, 20.0f };
		ColliderLine::Data line = { { 0.0f, 80.0f, 0.0f }, { 0.0f, -10.0f, 0.0f } };
	};

	// 戦闘パラメータ
	struct CombatData
	{
		float damageEnemyBody = 20.0f;
		float damageEnemyWeapon = 35.0f;
		int pushBackPower = 20;
	};

	// コンボ個別パラメータ
	struct ComboParam
	{
		int animType = 0;
		float inputStart = 0.0f;
		float inputEnd = 0.0f;
		float colStart = 0.0f;
		float colEnd = 0.0f;
		float stepInterrupt = 0.0f;
		float moveSpeed = 0.0f;
		int nextCombo = 0;
	};

	// エフェクト・サウンドパラメータ
	struct EffectAndSoundData
	{
		float attackSeTriggerStep = 10.0f;
		float dieEndThreshold = 1.8f;
		float dieFadeSpeed = 0.3f;
		VECTOR effectBloodScale = { 5.0f, 5.0f, 5.0f };
		float effectRecoveryOffsetY = 100.0f;
		float effectRecoveryScale = 10.0f;
		int hitEffectFrameNo = 2;
		int lockFrameNo = 1;
		VECTOR lockPos1 = { 0.0f, 60.0f, 0.0f };
		float recoveryTriggerStep = 10.0f;
		int seVolume = 50;
		float upLockPosYAdd = 0.7f;
		int weaponAttachFrameNo = 46;
	};

	// 移動パラメータ
	struct MovementData
	{
		float attackStepLerpRate = 0.2f;
		float avoidanceAngleAxisY = 100.0f;
		float movePowDecrease = 0.25f;
		float rotTargetSlerpRate = 0.1f;
		float speedDash = 12.0f;
		float speedEvasion = 10.0f;
		float speedMove = 8.0f;
	};

	// ステータスデータ
	struct StatusData
	{
		int consumeRecoveryBottleCount = 1;
		float consumptionStAttack = 23.0f;
		float consumptionStEvasion = 40.0f;
		float consumptionStFastRun = 20.0f;
		float healHpAmount = 40.0f;
		int initialRecoveryBottleCount = 6;
		float invincibleTime = 3.0f;
		float maxHp = 100.0f;
		float maxPoise = 100.0f;
		float maxStamina = 100.0f;
		float poiseDecrease = 35.0f;
		float poiseRecovery = 10.0f;
		float recoveryStSpeed = 20.0f;
		float staminaExhaustionTime = 1.5f;
	};

	// トランスフォームデータ
	struct TransformData
	{
		float angleY = 180.0f;
		VECTOR position = { 0.0f, 0.0f, -1000.0f };
		float scale = 1.0f;
	};

	// コンストラクタ
	PlayerData(void);

	// デストラクタ
	~PlayerData(void) = default;

	// JSONからデータを読み込んで格納する
	void LoadFromJson(const Json& json);

	// 格納データ取得
	const std::map<ANIM_TYPE, AnimParam>& GetAnimations(void) const { return animations_; }
	const ColliderData& GetCollider(void) const { return collider_; }
	const CombatData& GetCombat(void) const { return combat_; }
	const std::vector<ComboParam>& GetCombos(void) const { return combos_; }
	const EffectAndSoundData& GetEffectAndSound(void) const { return effectAndSound_; }
	const MovementData& GetMovement(void) const { return movement_; }
	const StatusData& GetStatus(void) const { return status_; }
	const TransformData& GetTransform(void) const { return transform_; }

private:

	// アニメーションデータ(ANIM_TYPEキーのマップ)
	std::map<ANIM_TYPE, AnimParam> animations_;

	// コライダーデータ
	ColliderData collider_;

	// 戦闘パラメータ
	CombatData combat_;

	// コンボパラメータ一覧
	std::vector<ComboParam> combos_;

	// エフェクト・サウンドパラメータ
	EffectAndSoundData effectAndSound_;

	// 移動パラメータ
	MovementData movement_;

	// ステータスデータ
	StatusData status_;

	// トランスフォームデータ
	TransformData transform_;
};