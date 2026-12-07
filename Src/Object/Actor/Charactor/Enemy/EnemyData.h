#pragma once
#include "../../../../Utility/JsonUtility.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderLine.h"

// エネミーJSONデータ格納クラス
class EnemyData
{
public:

	// アニメーション種別
	enum class ANIM_TYPE
	{
		IDLE,
		WALK,
		RUN,
		LEFT_ROT,
		RIGHT_ROT,
		ONE_HAND_ATTACK,
		ONE_HAND_CONMO,
		TWO_HAND_ATTACK,
		TWO_HAND_CONMO,
		FLINCHING,
		GUARD,
		DAMAGE,
		DIE,
		WAIT_AND_SEE
	};

	// トランスフォームデータ
	struct TransformData
	{
		VECTOR position = { 0.0f, 0.0f, 0.0f };
		VECTOR rotation = { 0.0f, 180.0f, 0.0f };
		float scale = 1.0f;
	};

	// アニメーション個別パラメータ
	struct AnimParam
	{
		float blendTime = 0.0f;
		float speed = 0.0f;
	};

	// コンボ個別パラメータ
	struct ComboParam
	{
		int animType = 0;
		float colStart = 0.0f;
		float colEnd = 0.0f;
		float stepInterrupt = 0.0f;
		float moveSpeed = 0.0f;
		float coolTime = 0.0f;
	};

	// コライダーデータ
	struct ColliderData
	{
		ColliderCapsule::Data capsule = { { 0.0f, 180.0f, 0.0f }, { 0.0f, 60.0f, 0.0f }, 30.0f };
		ColliderLine::Data line = { { 0.0f, 160.0f, 0.0f }, { 0.0f, -20.0f, 0.0f } };
	};

	// 移動パラメータ
	struct MovementData
	{
		float attackStepLerpRate = 0.2f;
		float avoidanceAngleAxisY = 100.0f;
		float movePowDecrease = 0.1f;
		float rotTargetSlerpRate = 0.1f;
		float speedRun = 8.0f;
		float speedWaitAndSee = 3.5f;
		float speedWalk = 4.0f;
	};

	// ステータスデータ
	struct StatusData
	{
		float maxHp = 100.0f;
		float invincibleTime = 1.0f;
	};

	// 武器追従データ
	struct WeaponData
	{
		int shieldFollowFrameId = 49;
	};

	// コンストラクタ
	EnemyData(void);

	// デストラクタ
	~EnemyData(void) = default;

	// JSONからデータを読み込んで格納する
	void LoadFromJson(const Json& json);

	// 格納データ取得
	const TransformData& GetTransform(void) const { return transform_; }
	const std::map<ANIM_TYPE, AnimParam>& GetAnimations(void) const { return animations_; }
	const std::vector<ComboParam>& GetCombos(void) const { return combos_; }
	const ColliderData& GetCollider(void) const { return collider_; }
	const MovementData& GetMovement(void) const { return movement_; }
	const StatusData& GetStatus(void) const { return status_; }
	const WeaponData& GetWeapon(void) const { return weapon_; }

private:

	// トランスフォームデータ
	TransformData transform_;

	// アニメーションデータ(ANIM_TYPEキーのマップ)
	std::map<ANIM_TYPE, AnimParam> animations_;

	// コンボパラメータ一覧
	std::vector<ComboParam> combos_;

	// コライダーデータ
	ColliderData collider_;

	// 移動パラメータ
	MovementData movement_;

	// ステータスデータ
	StatusData status_;

	// 武器追従データ
	WeaponData weapon_;
};