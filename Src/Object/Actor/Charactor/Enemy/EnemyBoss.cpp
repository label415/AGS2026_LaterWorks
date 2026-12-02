#include "../../../../Libs/ImGui/imgui.h"
#include "../../../../Manager/Common/EditorManager.h"
#include "../../../../Manager/Common/ResourceManager.h"
#include "../../../../Manager/Common/SceneManager.h"
#include "../../../../Manager/Game/EnemyStateManager.h"
#include "../../../../Manager/Game/WeaponManager.h"
#include "../../../../Utility/CommonUtility.h"
#include "../../../../Utility/Utility3D.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderLine.h"
#include "../../Weapon/WeaponBase.h"
#include "State/BossAttackState.h"
#include "State/BossChaseState.h"
#include "State/BossIdleState.h"
#include "State/BossMoveState.h"
#include "EnemyBoss.h"

namespace
{
	constexpr const wchar_t* MODEL_ENEMY_BOSS_NAME = L"ModelEnemyBoss";
	constexpr const wchar_t* JSON_ENEMY_DATA_NAME = L"EnemyData";
	constexpr const wchar_t* ANIM_BOSS_IDLE = L"AnimationBossIdle";
	constexpr const wchar_t* ANIM_BOSS_MOVE = L"AnimationBossMove";
	constexpr const wchar_t* ANIM_BOSS_LEFT_ROT = L"AnimationBossLeftRot";
	constexpr const wchar_t* ANIM_BOSS_RIGHT_ROT = L"AnimationBossRightRot";
	constexpr const wchar_t* ANIM_BOSS_ATTACK = L"AnimationBossAttack";
	constexpr const wchar_t* ANIM_BOSS_COMBO = L"AnimationBossCombo";
	constexpr const wchar_t* ANIM_BOSS_DAMAGE = L"AnimationBossDamage";

	struct AnimResEntry
	{
		EnemyBoss::ANIM_TYPE type;
		const wchar_t* resName;
	};
	constexpr AnimResEntry ANIM_RES_TABLE[] =
	{
		{ EnemyBoss::ANIM_TYPE::IDLE,      ANIM_BOSS_IDLE },
		{ EnemyBoss::ANIM_TYPE::WALK,      ANIM_BOSS_MOVE },
		{ EnemyBoss::ANIM_TYPE::RUN,       ANIM_BOSS_MOVE },
		{ EnemyBoss::ANIM_TYPE::LEFT_ROT,  ANIM_BOSS_LEFT_ROT },
		{ EnemyBoss::ANIM_TYPE::RIGHT_ROT, ANIM_BOSS_RIGHT_ROT },
		{ EnemyBoss::ANIM_TYPE::ATTACK,    ANIM_BOSS_ATTACK },
		{ EnemyBoss::ANIM_TYPE::COMBO,     ANIM_BOSS_COMBO },
		{ EnemyBoss::ANIM_TYPE::DAMAGE,    ANIM_BOSS_DAMAGE },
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
	CharactorBase::Release();
}

void EnemyBoss::InitLoad(void)
{
	// JSONデータを格納クラスへ読み込む
	data_.LoadFromJson(GetJsonData());

	// ボスモデルとアニメーションの非同期読み込みのみ開始（Duplicate待ちは行わない）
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

void EnemyBoss::ApplyJson(void)
{
	// JSONから格納データを再読み込み
	data_.LoadFromJson(GetJsonData());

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
}

void EnemyBoss::UpdateGui(void)
{
#ifdef _DEBUG
	if (ImGui::CollapsingHeader("Runtime State", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::DragFloat3("Current Pos", &transform_.pos.x, 1.0f)) transform_.Update();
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
		states_->ChangerState(nextState);
		blackBoard_.currentState = states_->GetState();
		blackBoard_.stateElapsedTime = 0.0f;
		blackBoard_.isActionFinished = false;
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
	if (states_ != nullptr)
	{
		states_->UpdatePost();
	}
}

void EnemyBoss::UpdateHitCollider(void)
{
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
	// 攻撃
	states_->AddState(
		static_cast<int>(EnemyBoss::STATE::ATTACK)
		, std::make_unique<BossAttackState>(
			static_cast<int>(EnemyBoss::ANIM_TYPE::ATTACK)));

	states_->ChangerState(static_cast<int>(STATE::IDLE));
	blackBoard_.currentState = states_->GetState();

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