#pragma once
#include "../../../../Manager/Game/EnemyStateManager.h"
#include "../../../../Utility/JsonUtility.h"
#include "AI/BossAl.h"
#include "AI/EnemyBlackboard.h"
#include "EnemyBase.h"

class EnemyBoss : public EnemyBase
{

	friend class BossMoveState;
	friend class BossChaseState;
	friend class BossAttackState;
	friend class BossActionState;
	friend class BossWaitAndSeeState;
	friend class BossIdleState;

public:

	static constexpr float FOV_HALF_ANGLE = 20.0f;

	// アニメーション種別
	using ANIM_TYPE = EnemyData::ANIM_TYPE;

	// エネミー状態
	enum class STATE
	{
		IDLE,
		WALK,
		RUN,
		CHSDR,
		WAIT_AND_SEE,
		ONE_HAND_ATTACK,
		ONE_HAND_CONMO,
		TWO_HAND_ATTACK,
		TWO_HAND_CONMO,
		FLINCHING,
		GUARD,
		DAMAGE,
		DIE
	};

	// 攻撃コンボ制御
	struct ATTACK_COMBO
	{
		ANIM_TYPE animType = ANIM_TYPE::IDLE;
		float stepCollisionStart = 0.0f;
		float stepCollisionEnd = 0.0f;
		float stepInterrupt = 0.0f;
		float moveSpeed = 0.0f;
		float coolTime = 0.0f;
		bool isNextCombo = false;
		float step = 0.0f;

		bool IsValidCollsion(float s) const { return s > stepCollisionStart && s < stepCollisionEnd; }
		bool IsValidInterrupt(float s) const { return s > stepInterrupt; }
	};

	// コンストラクタ
	EnemyBoss(void);

	// デストラクタ
	~EnemyBoss(void) override = default;

	// リソース解放
	void Release(void) override;

	// ランタイム用GUI描画
	void UpdateGui(void) override;

	// EnemyData.jsonへの直接参照を取得
	Json& GetJsonData(void) const;

	// ブラックボードを取得
	EnemyBlackboard& GetBlackboard(void) { return blackBoard_; }
	const EnemyBlackboard& GetBlackboard(void) const { return blackBoard_; }

	// 追尾対象(プレイヤー)の状態参照を設定
	void SetTargetState(const int* targetState) { targetState_ = targetState; }

protected:

	// リソースロード
	void InitLoad(void) override;

	// 大きさ、回転、座標のトランスフォーム初期化
	void InitTransform(void) override;

	// コライダー（線分・カプセル）の初期化
	void InitCollider(void) override;

	// アニメーションコントローラーの構築とアニメーション登録
	void InitAnimation(void) override;

	// ロード後の初期化
	void InitPost(void) override;

	// 主更新処理
	void UpdateProcess(void) override;

	// 更新後の後処理
	void UpdateProcessPost(void) override;

	// 当たり判定衝突時の更新処理
	void UpdateHitCollider(void) override;

private:

	// 過去のプレイヤー状態履歴の最大保持数
	static constexpr size_t MAX_PLAYER_STATE_HISTORY = 10;

	// プレイヤー武器ヒット時のダメージ割合(最大HPの2割)
	static constexpr float PLAYER_WEAPON_DAMAGE_RATE = 0.2f;

	// 各攻撃ステートのデフォルトクールタイム(秒)
	static constexpr float DEFAULT_COOL_TIME_ONE_HAND_ATTACK = 3.0f;
	static constexpr float DEFAULT_COOL_TIME_ONE_HAND_COMBO  = 4.0f;
	static constexpr float DEFAULT_COOL_TIME_TWO_HAND_ATTACK = 4.5f;
	static constexpr float DEFAULT_COOL_TIME_TWO_HAND_COMBO  = 5.5f;

	// ステート管理
	std::unique_ptr<EnemyStateManager> states_;

	// AI判断材料
	EnemyBlackboard blackBoard_;

	// 意思決定処理
	BossAl bossAi_;

	// 追尾対象(プレイヤー)の状態ポインタ
	const int* targetState_;

	// 攻撃コンボデータ
	std::map<ANIM_TYPE, ATTACK_COMBO> atkComboData_;

	// 直前フレームで接触済みのプレイヤー武器コライダー一覧(多段ヒット防止)
	std::vector<const ColliderBase*> hitWeapons_;

	// 状態遷移とブラックボード・盾コライダー同期
	void ChangeState(STATE nextState, bool isForce = false);

	// 現在ステートに応じて盾コライダーの有効状態を更新
	void UpdateShieldCollider(int state);

	// コンボデータの読み込み
	void LoadComboData(void);

	// JSONの変更をTransform・コライダー・アニメ速度に即時反映する
	void ApplyJson(void);

	// ステート初期化
	void InitState(void);

	// ブラックボード更新
	void SetBlackboard(void);

	// 追尾方向取得
	void SetTargetDir(void);
};
