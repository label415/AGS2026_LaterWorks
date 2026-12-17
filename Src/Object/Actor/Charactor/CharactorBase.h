#pragma once
#include "../../../Manager/Game/WeaponManager.h"
#include "../../Common/AnimationController.h"
#include "../ActorBase.h"

class CharactorBase : public ActorBase
{
public:

    // コンストラクタ
    CharactorBase(void);

    // デストラクタ
    ~CharactorBase(void) override = default;

    // 更新
    virtual void Update(void) override;

    // 描画
    virtual void Draw(void) override;

    // 解放
    virtual void Release(void) override;

    // 追尾対象の設定
    void SetTargetPos(const VECTOR* targetTrans) { targetPos_ = targetTrans; }

    // 追尾対象の取得
    const VECTOR* GetTargetPos(void) const { return targetPos_; }

    // 所有武器一覧取得
    const std::unique_ptr<WeaponManager>& GetWeapons(void) const { return weapons_; }

    // HPモデル情報取得・操作
    float GetHp(void) const { return hp_; }
    float GetMaxHp(void) const { return maxHp_; }
    float GetHpRate(void) const { return (maxHp_ > 0.0f && hp_ > 0.0f) ? (hp_ / maxHp_) : 0.0f; }
    bool GetIsDead(void) const { return hp_ <= 0.0f; }

    // 強靭値取得・操作
    float GetPoise(void) const { return poise_; }
    float GetMaxPoise(void) const { return maxPoise_; }
    float GetPoiseRate(void) const { return (maxPoise_ > 0.0f && poise_ > 0.0f) ? (poise_ / maxPoise_) : 0.0f; }
    bool IsPoiseBroken(void) const { return maxPoise_ > 0.0f && poise_ <= 0.0f; }
    void ResetPoise(void) { poise_ = maxPoise_; }
    bool ConsumePoiseBreak(void);

    // ダメージを受ける(無敵中・死亡時は無効)
    // ダメージが適用された場合は被ダメージ無敵を開始し、trueを返す
    // poiseDamageが0未満の場合はpoiseDecrease_を使用する
    bool TakeDamage(float amount, float poiseDamage = -1.0f);
    void HealHp(float amount);

    // 無敵状態かどうかを取得
    virtual bool GetIsInvincible(void) const { return invincibleTimer_ > 0.0f; }

    // 無敵の残り時間を取得
    float GetInvincibleTimer(void) const { return invincibleTimer_; }

    // 無敵状態を開始する(残り時間が長い方を優先)
    void StartInvincible(float time);

protected:

    // デフォルト最大HP
    static constexpr float DEFAULT_MAX_HP = 100.0f;

    // 最大落下速度
    static constexpr float MAX_FALL_SPEED = -30.0f;

    // 衝突時の押し戻し試行回数
    static constexpr int CNT_TRY_COLLISION = 20;
    // 衝突時の押し戻し量
    static constexpr float COLLISION_BACK_DIS = 1.0f;

    // 回転の球面線形補間率
    static constexpr float ROT_SLERP_RATE = 0.2f;
    // 落下判定の内積しきい値
    static constexpr float FALL_DOT_THRESHOLD = 0.9f;
    // 地面押し上げオフセット量
    static constexpr float GROUND_PUSH_UP_OFFSET = 1.0f;

    //アニメーションコントローラ
    std::unique_ptr<AnimationController> animationController_;

    // 武器
    std::unique_ptr<WeaponManager> weapons_;

    // 追尾対象のTransform
    const VECTOR* targetPos_;

    // 移動方向
    VECTOR moveDir_;

    // 移動量
    VECTOR movePow_;

    // 移動前の座標
    VECTOR prevPos_;

    // ジャンプ量
    VECTOR jumpPow_;

    // 移動スピード
    float moveSpeed_;

    // ジャンプの入力受付時間
    float stepJump_;

    // ジャンプ判定
    bool isJump_;

    // HPモデル値
    float hp_;
    float maxHp_;

    // 強靭値パラメータ
    float poise_;
    float maxPoise_;
    float poiseDecrease_;
    float poiseRecovery_;

    // 無敵の残り時間
    float invincibleTimer_;

    // 被ダメージ時の無敵時間
    float damageInvincibleTime_;

    // リソースロード
    virtual void InitLoad(void) override{}

    // 更新処理
    virtual void UpdateProcess(void) = 0;

    // 更新後処理
    virtual void UpdateProcessPost(void) = 0;

    // 無敵時間の更新
    void UpdateInvincible(void);

    // 強靭値の自然回復更新
    void UpdatePoise(void);

    // 移動方向に応じた遅延回転
    void DelayRotate(void);

    // 重力計算
    void CalcGravityPow(void);

    // ターゲット方向の取得
    VECTOR GetTargetDir(void);

    // 衝突判定
    void Collision(void)override;

    // 重力による地面衝突判定
    void CollisionGravity(void);

    // カプセル衝突判定
    virtual void CollisionCapsule(void);

    //キャラクター移動量の無効
    void SetFrameUserLocalPos(VECTOR locakPos, int frameNo);
};

