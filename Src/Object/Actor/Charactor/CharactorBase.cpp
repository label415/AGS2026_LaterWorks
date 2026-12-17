#include "pch.h"
#include "../../../Application.h"
#include "../../../Manager/Common/SceneManager.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../../Utility/Utility3D.h"
#include "../../Common/Collider/ColliderCapsule.h"
#include "../../Common/Collider/ColliderLine.h"
#include "../../Common/Collider/ColliderModel.h"
#include "../Stage/Stage.h"
#include "CharactorBase.h"

CharactorBase::CharactorBase(void)
	: ActorBase()
	, targetPos_(nullptr)
	, hp_(DEFAULT_MAX_HP)
	, maxHp_(DEFAULT_MAX_HP)
	, poise_(DEFAULT_MAX_HP)
	, maxPoise_(DEFAULT_MAX_HP)
	, poiseDecrease_(0.0f)
	, poiseRecovery_(0.0f)
	, invincibleTimer_(0.0f)
	, damageInvincibleTime_(0.0f)
	, animationController_(nullptr)
	, weapons_(std::make_unique<WeaponManager>())
	, moveDir_(Utility3D::VECTOR_ZERO)
	, movePow_(Utility3D::VECTOR_ZERO)
	, prevPos_(Utility3D::VECTOR_ZERO)
	, jumpPow_(Utility3D::VECTOR_ZERO)
	, moveSpeed_(0.0f)
	, stepJump_(0.0f)
	, isJump_(false)
{
}

void CharactorBase::Update(void)
{
	// 生存していなければ更新しない
	if (!isAlive_)return;

	// 移動前座標を更新
	prevPos_ = transform_.pos;

	// 無敵時間の更新
	UpdateInvincible();

	// 強靭値の自然回復更新
	UpdatePoise();

	// 各キャラクターごとの更新処理
	UpdateProcess();

	// 移動方向に応じた遅延回転
	DelayRotate();

	// 重力による移動量
	CalcGravityPow();

	// 衝突判定
	Collision();

	// モデル制御更新
	transform_.Update();

	// アニメーション再生
	if (animationController_)
	{
		animationController_->Update();
	}

	// 各キャラクターごとの更新後処理
	UpdateProcessPost();

	// 各武器更新
	if (weapons_)
	{
		weapons_->Update();
	}
}

void CharactorBase::Draw(void)
{
	// 基底クラスの描画処理
	ActorBase::Draw();

	// 各武器描画
	if (weapons_)
	{
		weapons_->Draw();
	}
}

void CharactorBase::Release(void)
{
	// 基底クラスの解放処理
	transform_.Release();

	// 各ポインタ変数開放
	if (animationController_)
	{
		animationController_->Release();
	}

	// 各武器解放
	if (weapons_)
	{
		weapons_->Release();
	}
}

VECTOR CharactorBase::GetTargetDir(void)
{
	if (targetPos_ == nullptr)
	{
		return Utility3D::VECTOR_ZERO;
	}

	//自分と相手のベクトルを計算
	VECTOR targetVec = VSub(*targetPos_, transform_.pos);
	//ベクトルを正規化
	VECTOR targetdir = VNorm(targetVec);
	//Y座標を無効
	targetdir.y = 0.0f;

	return targetdir;
}

void CharactorBase::DelayRotate(void)
{
	if (Utility3D::EqualsVZero(moveDir_)) return;

	// 移動方向から回転に変換する
	Quaternion goalRot = Quaternion::LookRotation(moveDir_);
	// 回転の補間
	transform_.quaRot =
		Quaternion::Slerp(transform_.quaRot, goalRot, ROT_SLERP_RATE);
}

void CharactorBase::CalcGravityPow(void)
{
	// 重力方向
	VECTOR dirGravity = Utility3D::DIR_D;
	// 重力の強さ
	float gravityPow = Application::GetInstance().GetGravityPow() *
		scnMng_.GetDeltaTime();
	// 重力
	VECTOR gravity = VScale(dirGravity, gravityPow);
	jumpPow_ = VAdd(jumpPow_, gravity);

	// 重力速度の制限
	if (jumpPow_.y < MAX_FALL_SPEED)
	{
		jumpPow_.y = MAX_FALL_SPEED;
	}
}

void CharactorBase::Collision(void)
{
	// 移動処理
	transform_.pos = VAdd(transform_.pos, movePow_);

	// 衝突(カプセル)
	CollisionCapsule();

	// ジャンプ量を加算
	transform_.pos = VAdd(transform_.pos, jumpPow_);

	// 衝突(重力)
	CollisionGravity();

	// 衝突判定後の更新処理
	UpdateHitCollider();
}

void CharactorBase::CollisionGravity(void)
{
	// 落下中しか判定しない
	if (!(VDot(Utility3D::DIR_D, jumpPow_) > FALL_DOT_THRESHOLD))return;

	int lineType = static_cast<int>(ColliderBase::SHAPE::LINE);
	if (ownColliders_.count(lineType) == 0) return;

	for (const auto& col : ownColliders_.at(lineType))
	{
		if (!col->GetIsCollier()) continue;

		// カプセルコライダ情報  
		std::shared_ptr<ColliderLine> colliderLine =
			std::dynamic_pointer_cast<ColliderLine>(col);
		if (colliderLine == nullptr) return;

		for (const auto& hit : col->GetHitColliders())
		{
			auto hitCol = hit.lock();
			if (!hitCol) continue;

			if (hitCol->GetIsCollier()
				&& hitCol->GetTag() == ColliderBase::TAG::STAGE)
			{
				std::shared_ptr<ColliderModel> colliderModel =
					std::dynamic_pointer_cast<ColliderModel>(hitCol);
				if (colliderModel == nullptr) continue;

				// 地面押し上げ処理
				transform_.pos =
					CollisionUtility::CalcPushUpLineModel(
						*colliderLine, *colliderModel,
						transform_.pos.y, GROUND_PUSH_UP_OFFSET,
						false, true);

				isJump_ = false;
				jumpPow_ = Utility3D::VECTOR_ZERO;
				stepJump_ = 0.0f;
			}
		}
	}
}

void CharactorBase::CollisionCapsule(void)
{
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0) return;

	for (const auto& col : ownColliders_.at(capsuleType))
	{
		if (!col->GetIsCollier()) continue;

		// カプセルコライダ情報  
		std::shared_ptr<ColliderCapsule> colliderCapsule =
			std::dynamic_pointer_cast<ColliderCapsule>(col);
		if (colliderCapsule == nullptr) return;

		for (const auto& hit : col->GetHitColliders())
		{
			auto hitCol = hit.lock();
			// モデル以外は処理を飛ばす  
			if (!hitCol || hitCol->GetShape() != ColliderBase::SHAPE::MODEL) continue;

			std::shared_ptr<ColliderModel> colliderModel =
				std::dynamic_pointer_cast<ColliderModel>(hitCol);
			if (colliderModel == nullptr) continue;

			transform_.pos =
				CollisionUtility::CalcPushCapsuleModel(
					*colliderCapsule, *colliderModel, transform_.pos,
					CNT_TRY_COLLISION, COLLISION_BACK_DIS,
					true, false);
		}
	}
}

void CharactorBase::SetFrameUserLocalPos(VECTOR locakPos, int frameNo)
{
	// 対象フレームのローカル行列を初期値にリセットする
	MV1ResetFrameUserLocalMatrix(transform_.modelId, frameNo);
	// 対象フレームのローカル行列(大きさ、回転、位置)を取得する
	auto mat = MV1GetFrameLocalMatrix(transform_.modelId, frameNo);
	auto scl = MGetSize(mat);
	// 行列から大きさを取り出す
	auto rot = MGetRotElem(mat);
	auto pos = MGetTranslateElem(mat);
	// 行列から回転を取り出す
	// 行列から移動値を取り出す
	// 大きさ、回転、位置をローカル行列に戻す
	MATRIX mix = MGetIdent();
	mix = MMult(mix, MGetScale(scl)); // 大きさ
	mix = MMult(mix, rot); // 回転
	// ここでローカル座標を行列に、そのまま戻さず、
	// 調整したローカル座標を設定する
	mix = MMult(mix, MGetTranslate(locakPos));
	// 合成した行列を対象フレームにセットし直して、
	// アニメーションの移動値を無効化
	MV1SetFrameUserLocalMatrix(transform_.modelId, frameNo, mix);
}

bool CharactorBase::TakeDamage(float amount, float poiseDamage)
{
	// 無敵中・死亡時・無効なダメージ量は受け付けない
	if (amount <= 0.0f || GetIsDead() || GetIsInvincible()) return false;

	// HPを減算し、下限0.0fでクランプする
	hp_ -= amount;
	if (hp_ < 0.0f)
	{
		hp_ = 0.0f;
	}

	// 強靭値を減算し、下限0.0fでクランプする
	const float poiseDmg = (poiseDamage >= 0.0f) ? poiseDamage : poiseDecrease_;
	if (poiseDmg > 0.0f)
	{
		poise_ -= poiseDmg;
		if (poise_ < 0.0f)
		{
			poise_ = 0.0f;
		}
	}

	// 被ダメージ無敵を開始
	StartInvincible(damageInvincibleTime_);

	return true;
}

bool CharactorBase::ConsumePoiseBreak(void)
{
	if (!IsPoiseBroken()) return false;
	ResetPoise();
	return true;
}

void CharactorBase::UpdatePoise(void)
{
	if (poiseRecovery_ <= 0.0f || poise_ >= maxPoise_) return;

	poise_ += poiseRecovery_ * scnMng_.GetDeltaTime();
	if (poise_ > maxPoise_)
	{
		poise_ = maxPoise_;
	}
}

void CharactorBase::StartInvincible(float time)
{
	if (time > invincibleTimer_)
	{
		invincibleTimer_ = time;
	}
}

void CharactorBase::UpdateInvincible(void)
{
	if (invincibleTimer_ <= 0.0f) return;

	invincibleTimer_ -= scnMng_.GetDeltaTime();
	if (invincibleTimer_ < 0.0f)
	{
		invincibleTimer_ = 0.0f;
	}
}

void CharactorBase::HealHp(float amount)
{
	// HPを加算し、最大HPでクランプする
	hp_ += amount;
	if (hp_ > maxHp_)
	{
		hp_ = maxHp_;
	}
}

