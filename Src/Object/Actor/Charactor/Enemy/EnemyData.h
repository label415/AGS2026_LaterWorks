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
		CLEARING,
		DIAGONAL_CUT,
		TWO_HAND_ATTACK,
		TWO_HAND_CONMO,
		FLINCHING,
		GUARD,
		DAMAGE,
		DIE,
		WAIT_AND_SEE,
		SPINNING_SLASH,
		KICK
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

	// 攻撃コンボデータ
	struct ATTACK_COMBO
	{
		// アニメーション種別
		int type = 0;
		// 次のアニメーション
		int nextType = -1;
		// 当たり判定開始時間
		float collisionStart = 0.0f;
		// 当たり判定終了時間
		float collisionEnd = 0.0f;
		// 移動量
		float speed = 0.0f;
		// 割り込みフラグ
		bool isInterrupt = false;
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
		float maxPoise = 100.0f;
		float poiseDecrease = 35.0f;
		float poiseRecovery = 5.0f;
	};

	// 武器追従データ
	struct WeaponData
	{
		int shieldFollowFrameId = 49;
	};

	// 蹴り攻撃パラメータ
	struct KickData
	{
		float colStart = 25.0f;
		float colEnd = 45.0f;
		float chargeTime = 0.8f;
		float chargeFrameStart = 12.0f;
		float chargeFrameEnd = 15.0f;
		float coolTime = 6.0f;
		float radius = 35.0f;
		VECTOR localPosTop = { 0.0f, 30.0f, 0.0f };
		VECTOR localPosDown = { 0.0f, -20.0f, 0.0f };
		std::wstring frameName = L"mixamorig:RightFoot";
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
	const std::vector<ATTACK_COMBO>& GetCombos(void) const { return combos_; }
	const ColliderData& GetCollider(void) const { return collider_; }
	const MovementData& GetMovement(void) const { return movement_; }
	const StatusData& GetStatus(void) const { return status_; }
	const WeaponData& GetWeapon(void) const { return weapon_; }
	const KickData& GetKick(void) const { return kick_; }

private:

	// トランスフォームデータ
	TransformData transform_;

	// アニメーションデータ
	std::map<ANIM_TYPE, AnimParam> animations_;

	// コンボパラメータ一覧
	std::vector<ATTACK_COMBO> combos_;

	// コライダーデータ
	ColliderData collider_;

	// 移動パラメータ
	MovementData movement_;

	// ステータスデータ
	StatusData status_;

	// 武器追従データ
	WeaponData weapon_;

	// 蹴り攻撃パラメータ
	KickData kick_;
};