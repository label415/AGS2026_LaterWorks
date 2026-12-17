#include "pch.h"
#include "../../../../Libs/ImGui/imgui.h"
#include "../../../../Manager/Common/EditorManager.h"
#include "../../../../Manager/Common/EffectManager.h"
#include "../../../../Manager/Common/ResourceManager.h"
#include "../../../../Manager/Common/SceneManager.h"
#include "../../../../Manager/Common/SoundManager.h"
#include "../../../../Manager/Game/EnemyStateManager.h"
#include "../../../../Manager/Game/WeaponManager.h"
#include "../../../../Utility/CommonUtility.h"
#include "../../../../Utility/ModelFrameUtility.h"
#include "../../../../Utility/Utility3D.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderLine.h"
#include "../../Weapon/WeaponBase.h"
#include "State/BossActionState.h"
#include "State/BossAttackState.h"
#include "State/BossChaseState.h"
#include "State/BossIdleState.h"
#include "State/BossKickState.h"
#include "State/BossMoveState.h"
#include "State/BossWaitAndSeeState.h"
#include "EnemyBoss.h"

namespace
{
	constexpr const wchar_t* MODEL_ENEMY_BOSS_NAME = L"ModelEnemyBoss";
	constexpr const wchar_t* JSON_ENEMY_DATA_NAME = L"EnemyData";
	constexpr const wchar_t* ANIM_BOSS_IDLE = L"AnimationBossIdle";
	constexpr const wchar_t* ANIM_BOSS_MOVE = L"AnimationBossMove";
	constexpr const wchar_t* ANIM_BOSS_LEFT_ROT = L"AnimationBossLeftRot";
	constexpr const wchar_t* ANIM_BOSS_RIGHT_ROT = L"AnimationBossRightRot";
	constexpr const wchar_t* ANIM_BOSS_CLEARING = L"AnimationBossClearing";
	constexpr const wchar_t* ANIM_BOSS_DIAGONAL_CUT = L"AnimationBossDiagonalCut";
	constexpr const wchar_t* ANIM_BOSS_SPINNING_SLASH = L"AnimationBossSpinningSlash";
	constexpr const wchar_t* ANIM_BOSS_TWO_HAND_ATTACK = L"AnimationBossTwoHandAttack";
	constexpr const wchar_t* ANIM_BOSS_TWO_HAND_COMBO = L"AnimationBossTwoHandCombo";
	constexpr const wchar_t* ANIM_BOSS_KICK = L"AnimationBossKick";
	constexpr const wchar_t* ANIM_BOSS_FLINCHING = L"AnimationBossFlinching";
	constexpr const wchar_t* ANIM_BOSS_GUARD = L"AnimationBossGuard";
	constexpr const wchar_t* ANIM_BOSS_DAMAGE = L"AnimationBossDamage";
	constexpr const wchar_t* ANIM_BOSS_DEATH = L"AnimationBossDeath";
	constexpr const wchar_t* ANIM_BOSS_WAIT_AND_SEE = L"AnimationBossWaitAndSee";

	struct AnimResEntry
	{
		EnemyBoss::ANIM_TYPE type;
		const wchar_t* resName;
	};
	constexpr AnimResEntry ANIM_RES_TABLE[] =
	{
		{ EnemyBoss::ANIM_TYPE::IDLE,            ANIM_BOSS_IDLE },
		{ EnemyBoss::ANIM_TYPE::WALK,            ANIM_BOSS_MOVE },
		{ EnemyBoss::ANIM_TYPE::RUN,             ANIM_BOSS_MOVE },
		{ EnemyBoss::ANIM_TYPE::LEFT_ROT,        ANIM_BOSS_LEFT_ROT },
		{ EnemyBoss::ANIM_TYPE::RIGHT_ROT,       ANIM_BOSS_RIGHT_ROT },
		{ EnemyBoss::ANIM_TYPE::CLEARING,        ANIM_BOSS_CLEARING },
		{ EnemyBoss::ANIM_TYPE::DIAGONAL_CUT,    ANIM_BOSS_DIAGONAL_CUT },
		{ EnemyBoss::ANIM_TYPE::SPINNING_SLASH,  ANIM_BOSS_SPINNING_SLASH },
		{ EnemyBoss::ANIM_TYPE::TWO_HAND_ATTACK, ANIM_BOSS_TWO_HAND_ATTACK },
		{ EnemyBoss::ANIM_TYPE::TWO_HAND_CONMO,  ANIM_BOSS_TWO_HAND_COMBO },
		{ EnemyBoss::ANIM_TYPE::KICK,            ANIM_BOSS_KICK },
		{ EnemyBoss::ANIM_TYPE::FLINCHING,       ANIM_BOSS_FLINCHING },
		{ EnemyBoss::ANIM_TYPE::GUARD,           ANIM_BOSS_GUARD },
		{ EnemyBoss::ANIM_TYPE::DAMAGE,          ANIM_BOSS_DAMAGE },
		{ EnemyBoss::ANIM_TYPE::DIE,             ANIM_BOSS_DEATH },
		{ EnemyBoss::ANIM_TYPE::WAIT_AND_SEE,    ANIM_BOSS_WAIT_AND_SEE },
	};
}

EnemyBoss::EnemyBoss(void)
	: EnemyBase()
	, states_(nullptr)
	, blackBoard_()
	, targetState_(nullptr)
{
}

Json& EnemyBoss::GetJsonData(void) const
{
	return resMng_.GetJson(JSON_ENEMY_DATA_NAME);
}

void EnemyBoss::Release(void)
{
#ifdef _DEBUG
	EditorManager::GetInstance().UnregisterObject("EnemyBoss");
#endif
	if (states_)
	{
		states_->Release();
	}
	hitWeapons_.clear();
	CharactorBase::Release();
}

void EnemyBoss::InitLoad(void)
{
	// JSONデータを格納クラスへ読み込む
	data_.LoadFromJson(GetJsonData());

	const auto& status = data_.GetStatus();
	maxHp_ = status.maxHp;
	hp_ = maxHp_;
	maxPoise_ = status.maxPoise;
	poise_ = maxPoise_;
	poiseDecrease_ = status.poiseDecrease;
	poiseRecovery_ = status.poiseRecovery;
	damageInvincibleTime_ = status.invincibleTime;

	// ボスモデルとアニメーションの非同期読み込みのみ開始
	resMng_.Load(MODEL_ENEMY_BOSS_NAME);
	for (const auto& entry : ANIM_RES_TABLE)
	{
		resMng_.Load(entry.resName);
	}

	// 武器登録
	weapons_->Add(WeaponBase::WEAPON_TYPE::SWORD, transform_, 49);
	weapons_->Add(WeaponBase::WEAPON_TYPE::SHIELD, transform_, 21);
	weapons_->Load();
}

void EnemyBoss::InitTransform(void)
{
	// 非同期ロード完了後にモデルを取得・複製
	transform_.SetModel(resMng_.LoadModelDuplicate(MODEL_ENEMY_BOSS_NAME));

	const auto& trans = data_.GetTransform();
	transform_.pos = trans.position;
	transform_.scl = VScale(Utility3D::VECTOR_ONE, trans.scale);
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::AngleAxis(
		CommonUtility::Deg2Rad(trans.rotation.y), Utility3D::AXIS_Y);
	transform_.Update();
}

void EnemyBoss::InitCollider(void)
{
	const auto& colData = data_.GetCollider();

	// 線分コライダ
	std::vector<ColliderBase::TAG> lineTags = { ColliderBase::TAG::STAGE };
	auto colLine = std::make_shared<ColliderLine>(
		ColliderBase::TAG::GROUND,
		lineTags,
		&transform_,
		colData.line);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)].push_back(colLine);

	// カプセルコライダ
	std::vector<ColliderBase::TAG> capsuleTags = {
		ColliderBase::TAG::PLAYER,
		ColliderBase::TAG::PLAYER_WEPON,
		ColliderBase::TAG::STAGE
	};
	auto colCapsule = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::ENEMY,
		capsuleTags,
		&transform_,
		colData.capsule);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(colCapsule);

	// 蹴り攻撃用の足追従カプセルコライダーをボスクラス側で登録
	const auto& kickData = data_.GetKick();
	kickFrameNo_ = MV1SearchFrame(transform_.modelId, kickData.frameName.c_str());
	kickTransform_.scl = Utility3D::VECTOR_ONE;
	kickTransform_.quaRot = Quaternion::Identity();
	kickTransform_.quaRotLocal = Quaternion::Identity();
	kickTransform_.pos = transform_.pos;
	UpdateKickColliderTransform();

	std::vector<ColliderBase::TAG> kickTargetTags = { ColliderBase::TAG::PLAYER };
	kickCollider_ = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::ENEMY_KICK,
		kickTargetTags,
		&kickTransform_,
		kickData.localPosTop,
		kickData.localPosDown,
		kickData.radius);
	kickCollider_->SetIsCollier(false);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(kickCollider_);
}

void EnemyBoss::InitAnimation(void)
{
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);
	const auto& animations = data_.GetAnimations();

	for (const auto& entry : ANIM_RES_TABLE)
	{
		const auto& param = animations.at(entry.type);
		animationController_->Add(
			static_cast<int>(entry.type),
			param.speed,
			resMng_.Load(entry.resName).handleId_,
			param.blendTime);
	}

	animationController_->Play(static_cast<int>(ANIM_TYPE::WALK));
}

void EnemyBoss::InitPost(void)
{
	weapons_->LoadEnd();

	LoadComboData();

	SetBlackboard();

	InitState();

#ifdef _DEBUG
	EditorManager::GetInstance().RegisterObject({
		"EnemyBoss",
		JSON_ENEMY_DATA_NAME,
		[this]() { this->ApplyJson(); },
		[this]() { this->UpdateGui(); }
		});
#endif
}

void EnemyBoss::LoadComboData(void)
{
	atkComboData_.clear();
	for (const auto& combo : data_.GetCombos())
	{
		atkComboData_.emplace(static_cast<ANIM_TYPE>(combo.type), combo);
	}
}

void EnemyBoss::ApplyJson(void)
{
	// JSONから格納データを再読み込み
	data_.LoadFromJson(GetJsonData());
	const auto& status = data_.GetStatus();
	maxHp_ = status.maxHp;
	maxPoise_ = status.maxPoise;
	poiseDecrease_ = status.poiseDecrease;
	poiseRecovery_ = status.poiseRecovery;
	if (poise_ > maxPoise_) poise_ = maxPoise_;
	damageInvincibleTime_ = status.invincibleTime;

	// Transform反映
	const auto& trans = data_.GetTransform();
	transform_.scl = VScale(Utility3D::VECTOR_ONE, trans.scale);
	transform_.quaRotLocal = Quaternion::AngleAxis(
		CommonUtility::Deg2Rad(trans.rotation.y), Utility3D::AXIS_Y);
	transform_.Update();

	// コライダー反映
	const auto& col = data_.GetCollider();
	for (auto& c : ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)])
	{
		if (auto line = std::dynamic_pointer_cast<ColliderLine>(c))
		{
			line->SetData(col.line);
		}
	}
	for (auto& c : ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)])
	{
		if (auto cap = std::dynamic_pointer_cast<ColliderCapsule>(c))
		{
			cap->SetData(col.capsule);
		}
	}

	// アニメーション速度・ブレンド時間反映
	if (animationController_)
	{
		for (const auto& [type, param] : data_.GetAnimations())
		{
			animationController_->SetSpeed(static_cast<int>(type), param.speed);
			animationController_->SetBlendTime(static_cast<int>(type), param.blendTime);
		}
	}

	// コンボ反映
	LoadComboData();

	// 蹴りコライダー反映
	const auto& kickData = data_.GetKick();
	kickFrameNo_ = MV1SearchFrame(transform_.modelId, kickData.frameName.c_str());
	if (kickCollider_)
	{
		kickCollider_->SetLocalPosTop(kickData.localPosTop);
		kickCollider_->SetLocalPosDown(kickData.localPosDown);
		kickCollider_->SetRadius(kickData.radius);
	}
}

void EnemyBoss::UpdateGui(void)
{
#ifdef _DEBUG
	if (ImGui::CollapsingHeader("Runtime State", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::DragFloat3("Current Pos", &transform_.pos.x, 1.0f)) transform_.Update();
		ImGui::Text("HP: %.1f / %.1f", hp_, maxHp_);
		ImGui::Text("Poise: %.1f / %.1f", poise_, maxPoise_);
		ImGui::Text("Invincible: %s (%.2f)",
			GetIsInvincible() ? "ON" : "OFF", invincibleTimer_);
		if (animationController_)
		{
			ImGui::Text("Anim Type: %d  Blending: %s (%.2f)",
				animationController_->GetPlayType(),
				animationController_->IsBlending() ? "ON" : "OFF",
				animationController_->GetBlendRate());
		}
		if (ImGui::Button("Warp to Init Pos"))
		{
			transform_.pos = data_.GetTransform().position;
			transform_.Update();
		}
		ImGui::SameLine();
		if (ImGui::Button("Set Current Pos -> JSON"))
		{
			GetJsonData()["Transform"]["Position"] = transform_.pos;
			data_.LoadFromJson(GetJsonData());
		}
	}
#endif
}

void EnemyBoss::UpdateProcess(void)
{
	SetBlackboard();

	// 意思決定
	int nextState = bossAi_.DecideNextState(blackBoard_);
	if (nextState != BossAl::INVALID_STATE)
	{
		ChangeState(static_cast<STATE>(nextState));
	}

	// 状態更新
	states_->Update();

	// 移動量減少
	movePow_ = Utility3D::Lerp(
		movePow_, Utility3D::VECTOR_ZERO
		, data_.GetMovement().movePowDecrease);
}

void EnemyBoss::UpdateProcessPost(void)
{
	UpdateKickColliderTransform();
	if (states_ != nullptr)
	{
		states_->UpdatePost();
	}
}

void EnemyBoss::SetKickCollider(bool isActive)
{
	if (kickCollider_)
	{
		kickCollider_->SetIsCollier(isActive);
	}
}

void EnemyBoss::UpdateKickColliderTransform(void)
{
	if (transform_.modelId == -1 || kickFrameNo_ < 0) return;

	ModelFrameUtility::SetFrameWorldMatrix(
		transform_, kickFrameNo_, kickTransform_,
		Utility3D::VECTOR_ZERO, Utility3D::VECTOR_ZERO);
	kickTransform_.quaRot = Quaternion::GetRotation(kickTransform_.matRot);
	kickTransform_.Update();
}

void EnemyBoss::UpdateHitCollider(void)
{
	if (GetIsDead()) return;

	std::vector<const ColliderBase*> currentHitWeapons;
	bool isNewShieldHit = false;
	bool isNewBodyHit = false;

	auto collectWeaponHits = [&](const std::shared_ptr<ColliderBase>& ownCol, bool& outNewHit)
	{
		if (!ownCol || !ownCol->GetIsCollier()) return;
		for (const auto& hitCol : ownCol->GetHitColliders())
		{
			auto targetCol = hitCol.lock();
			if (!targetCol || !targetCol->GetIsCollier()) continue;
			if (targetCol->GetTag() != ColliderBase::TAG::PLAYER_WEPON) continue;

			const ColliderBase* rawPtr = targetCol.get();
			if (std::find(currentHitWeapons.begin(), currentHitWeapons.end(), rawPtr) == currentHitWeapons.end())
			{
				currentHitWeapons.push_back(rawPtr);
			}
			if (std::find(hitWeapons_.begin(), hitWeapons_.end(), rawPtr) == hitWeapons_.end())
			{
				outNewHit = true;
			}
		}
	};

	const int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);

	// 盾コライダーへのプレイヤー武器ヒットを優先判定
	if (weapons_)
	{
		for (const auto& weapon : weapons_->GetWeapons())
		{
			if (!weapon || weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::SHIELD) continue;
			for (const auto& col : weapon->GetOwnCollider(capsuleType))
			{
				collectWeaponHits(col, isNewShieldHit);
			}
		}
	}

	// 本体カプセルへのプレイヤー武器ヒットを判定
	if (ownColliders_.count(capsuleType) > 0)
	{
		for (const auto& col : ownColliders_.at(capsuleType))
		{
			collectWeaponHits(col, isNewBodyHit);
		}
	}

	hitWeapons_ = std::move(currentHitWeapons);

	// 盾に当たっている場合はダメージを受けずガード状態へ遷移
	if (isNewShieldHit)
	{
		ChangeState(STATE::GUARD, true);
		return;
	}

	// 本体へのヒット時は最大HPの2割ダメージ
	if (isNewBodyHit && !GetIsInvincible())
	{
		// 出血エフェクト再生
		VECTOR bloodPos = VAdd(transform_.pos, VGet(0.0f, 110.0f, 0.0f));
		VECTOR bloodScale = { 3.0f, 3.0f, 3.0f };
		effMng_.PlayEffect(
			EffectManager::EFFECT_ID::BLOOD,
			bloodPos,
			EffectManager::DEFAULT_ROT,
			bloodScale);

		// ダメージSE再生
		sngMng_.PlaySoundId(SoundManager::SOUND_ID::BOSS_DAMAGE);

		TakeDamage(maxHp_ * PLAYER_WEAPON_DAMAGE_RATE);
		if (GetIsDead())
		{
			ChangeState(STATE::DIE);
		}
		else if (ConsumePoiseBreak())
		{
			ChangeState(STATE::FLINCHING, true);
		}
	}
}

void EnemyBoss::ChangeState(STATE nextState, bool isForce)
{
	if (!states_) return;

	const int nextId = static_cast<int>(nextState);
	if (states_->GetState() == nextId)
	{
		if (isForce && animationController_)
		{
			ANIM_TYPE animType = ANIM_TYPE::DAMAGE;
			if (nextState == STATE::GUARD)
			{
				animType = ANIM_TYPE::GUARD;
			}
			else if (nextState == STATE::FLINCHING)
			{
				animType = ANIM_TYPE::FLINCHING;
			}
			animationController_->Play(static_cast<int>(animType), false, true);
			blackBoard_.stateElapsedTime = 0.0f;
			blackBoard_.isActionFinished = false;
		}
		return;
	}

	states_->ChangerState(nextId);
	blackBoard_.currentState = states_->GetState();
	blackBoard_.stateElapsedTime = 0.0f;
	blackBoard_.isActionFinished = false;
	UpdateShieldCollider(blackBoard_.currentState);
}

void EnemyBoss::UpdateShieldCollider(int state)
{
	if (!weapons_) return;

	const bool isGuardable =
		state != static_cast<int>(STATE::TWO_HAND_ATTACK)
		&& state != static_cast<int>(STATE::TWO_HAND_CONMO)
		&& state != static_cast<int>(STATE::ONE_HAND_ATTACK)
		&& state != static_cast<int>(STATE::ONE_HAND_CONMO)
		&& state != static_cast<int>(STATE::KICK)
		&& state != static_cast<int>(STATE::FLINCHING)
		&& state != static_cast<int>(STATE::DAMAGE)
		&& state != static_cast<int>(STATE::DIE);

	if (isGuardable)
	{
		weapons_->SetCollider(WeaponBase::WEAPON_TYPE::SHIELD);
	}
	else
	{
		weapons_->ClearCollider(WeaponBase::WEAPON_TYPE::SHIELD);
	}
}

void EnemyBoss::InitState(void)
{
	const auto& movement = data_.GetMovement();
	// インスタンス生成
	states_ = std::make_unique<EnemyStateManager>(*this);

	// 待機
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::IDLE), std::make_unique<BossIdleState>());
	// 歩き
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::WALK)
		, std::make_unique<BossMoveState>(
			movement.speedWalk
			, static_cast<int>(EnemyBoss::ANIM_TYPE::WALK)));
	// 走り
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::RUN)
		, std::make_unique<BossMoveState>(
			movement.speedRun
			, static_cast<int>(EnemyBoss::ANIM_TYPE::RUN)));
	// 旋回
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::CHSDR), std::make_unique<BossChaseState>());
	// 横移動
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::WAIT_AND_SEE)
		, std::make_unique<BossWaitAndSeeState>(
			movement.speedWaitAndSee
			, static_cast<int>(EnemyBoss::ANIM_TYPE::WAIT_AND_SEE)));

	// 単発攻撃（切り払い攻撃）
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::ONE_HAND_ATTACK)
		, std::make_unique<BossAttackState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::CLEARING)
			, DEFAULT_COOL_TIME_ONE_HAND_ATTACK));
	// コンボ攻撃（切り払い攻撃 -> 斜め切り -> 回転切り）
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::ONE_HAND_CONMO)
		, std::make_unique<BossAttackState>(
			std::vector<int>{
				static_cast<int>(EnemyBoss::ANIM_TYPE::CLEARING),
				static_cast<int>(EnemyBoss::ANIM_TYPE::DIAGONAL_CUT),
				static_cast<int>(EnemyBoss::ANIM_TYPE::SPINNING_SLASH)
			}
			, DEFAULT_COOL_TIME_ONE_HAND_COMBO));
	// 両手攻撃
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::TWO_HAND_ATTACK)
		, std::make_unique<BossAttackState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::TWO_HAND_ATTACK)
			, DEFAULT_COOL_TIME_TWO_HAND_ATTACK));
	// 両手コンボ
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::TWO_HAND_CONMO)
		, std::make_unique<BossAttackState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::TWO_HAND_CONMO)
			, DEFAULT_COOL_TIME_TWO_HAND_COMBO));
	// 蹴り攻撃
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::KICK)
		, std::make_unique<BossKickState>());
	// ひるみ
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::FLINCHING)
		, std::make_unique<BossActionState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::FLINCHING)));
	// ガード
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::GUARD)
		, std::make_unique<BossActionState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::GUARD)));
	// 被ダメージ
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::DAMAGE)
		, std::make_unique<BossActionState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::DAMAGE)));
	// 死亡
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::DIE)
		, std::make_unique<BossActionState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::DIE), true));

	states_->ChangerState(static_cast<int>(STATE::IDLE));
	blackBoard_.currentState = states_->GetState();
	UpdateShieldCollider(blackBoard_.currentState);

	// 意思決定AIの条件ルールを初期化
	bossAi_.Init();
}

void EnemyBoss::SetBlackboard(void)
{
	float dt = scnMng_.GetDeltaTime();

	// プレイヤーとの距離・正面からの角度を更新
	if (targetPos_ != nullptr)
	{
		blackBoard_.distance = static_cast<float>(
			Utility3D::Distance(*targetPos_, transform_.pos));
		blackBoard_.angleToPlayer = static_cast<float>(
			Utility3D::AngleDeg(*targetPos_, transform_.pos, transform_.GetForward()));
	}

	// 残りHP割合を更新
	float maxHp = data_.GetStatus().maxHp;
	blackBoard_.hpRate = (maxHp > 0.0f) 
		? CommonUtility::Clamp(hp_ / maxHp, 0.0f, 1.0f) : 0.0f;

	// 現在の状態ID・経過時間・行動完了フラグを更新
	if (states_ != nullptr)
	{
		int currentState = states_->GetState();
		if (blackBoard_.currentState != currentState)
		{
			blackBoard_.currentState = currentState;
			blackBoard_.stateElapsedTime = 0.0f;
			blackBoard_.isActionFinished = false;
		}
		else
		{
			blackBoard_.stateElapsedTime += dt;
		}
	}

	// 相手の現在状態・過去履歴を更新
	if (targetState_ != nullptr)
	{
		int playerState = *targetState_;
		if (blackBoard_.currentStatePlayer != playerState)
		{
			blackBoard_.currentStatesPlayer.push_back(blackBoard_.currentStatePlayer);
			if (blackBoard_.currentStatesPlayer.size() > MAX_PLAYER_STATE_HISTORY)
			{
				blackBoard_.currentStatesPlayer.erase(blackBoard_.currentStatesPlayer.begin());
			}
			blackBoard_.currentStatePlayer = playerState;
		}
	}

	// クールタイムを経過時間分だけ減算
	blackBoard_.UpdateCoolTimes(dt);
}

void EnemyBoss::SetTargetDir(void)
{
	// 追尾対象の方向を設定
	VECTOR dir = VSub(*targetPos_, transform_.pos);
	dir.y = 0.0f;
	moveDir_ = Utility3D::VNormalize(dir);
}