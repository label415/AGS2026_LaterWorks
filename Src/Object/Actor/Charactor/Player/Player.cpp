#include "pch.h"
#include "../../../../Application.h"
#include "../../../../Common/Quaternion.h"
#include "../../../../Libs/ImGui/imgui.h"
#include "../../../../Manager/Common/EditorManager.h"
#include "../../../../Manager/Common/InputManager.h"
#include "../../../../Manager/Common/ResourceManager.h"
#include "../../../../Manager/Common/SceneManager.h"
#include "../../../../Manager/Common/SoundManager.h"
#include "../../../../Manager/Game/WeaponManager.h"
#include "../../../../Utility/CollisionUtility.h"
#include "../../../../Utility/CommonUtility.h"
#include "../../../../Utility/Utility3D.h"
#include "../../../Camera.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderLine.h"
#include "../../Weapon/WeaponBase.h"
#include "State/PlayerAttackState.h"
#include "State/PlayerDamageState.h"
#include "State/PlayerDieState.h"
#include "State/PlayerEvasionState.h"
#include "State/PlayerIdleState.h"
#include "State/PlayerMoveState.h"
#include "State/PlayerRecoveryState.h"
#include "Player.h"

namespace
{
	constexpr const wchar_t* MODEL_PLAYER_NAME = L"ModelPlayer";
	constexpr const wchar_t* ANIM_PLAYER_IDLE_NAME = L"AnimationPlayerIdle";
	constexpr const wchar_t* ANIM_PLAYER_MOVE_NAME = L"AnimationPlayerMove";
	constexpr const wchar_t* ANIM_PLAYER_ATTACK_1_NAME = L"AnimationPlayerAttack1";
	constexpr const wchar_t* ANIM_PLAYER_ATTACK_2_NAME = L"AnimationPlayerAttack2";
	constexpr const wchar_t* ANIM_PLAYER_ATTACK_3_NAME = L"AnimationPlayerAttack3";
	constexpr const wchar_t* ANIM_PLAYER_EVASION_NAME = L"AnimationPlayerEvasion";
	constexpr const wchar_t* ANIM_PLAYER_FLINCHING_NAME = L"AnimationPlayerFlinching";
	constexpr const wchar_t* ANIM_PLAYER_DOWN_NAME = L"AnimationPlayerDown";
	constexpr const wchar_t* ANIM_PLAYER_UP_NAME = L"AnimationPlayerUp";
	constexpr const wchar_t* ANIM_PLAYER_RECOVERY_NAME = L"AnimationPlayerRecovery";
	constexpr const wchar_t* ANIM_PLAYER_DEATH_NAME = L"AnimationPlayerDeath";
	constexpr const wchar_t* JSON_PLAYER_DATA_NAME = L"PlayerData";

	struct AnimResEntry
	{
		Player::ANIM_TYPE type;
		const wchar_t* resName;
	};

	constexpr  AnimResEntry ANIM_RES_TABLE[] =
	{
		{ Player::ANIM_TYPE::IDLE,     ANIM_PLAYER_IDLE_NAME },
		{ Player::ANIM_TYPE::RUN,      ANIM_PLAYER_MOVE_NAME },
		{ Player::ANIM_TYPE::FAST_RUN, ANIM_PLAYER_MOVE_NAME },
		{ Player::ANIM_TYPE::ATTACK_1, ANIM_PLAYER_ATTACK_1_NAME },
		{ Player::ANIM_TYPE::ATTACK_2, ANIM_PLAYER_ATTACK_2_NAME },
		{ Player::ANIM_TYPE::ATTACK_3, ANIM_PLAYER_ATTACK_3_NAME },
		{ Player::ANIM_TYPE::EVASION,   ANIM_PLAYER_EVASION_NAME },
		{ Player::ANIM_TYPE::FLINCHING, ANIM_PLAYER_FLINCHING_NAME },
		{ Player::ANIM_TYPE::DOWN,      ANIM_PLAYER_DOWN_NAME },
		{ Player::ANIM_TYPE::UP,       ANIM_PLAYER_UP_NAME },
		{ Player::ANIM_TYPE::RECOVERY, ANIM_PLAYER_RECOVERY_NAME },
		{ Player::ANIM_TYPE::DEATH,    ANIM_PLAYER_DEATH_NAME },
	};
}

Player::Player(void)
	: CharactorBase()
	, animLockPos_(Utility3D::VECTOR_ZERO)
	, isComboNext_(false)
	, stateAtkCombo_(STATE_ATTACK_COMBO::COMBO_1)
	, state_(static_cast<int>(STATE::NONE))
	, damageType_(DAMAGE_TYPE::NONE)
	, stamina_(100.0f)
	, stCoolTime_(0.0f)
	, currentState_(nullptr)
	, recoveryBottleCount_(6)
{
}

Json& Player::GetJsonData(void) const
{
	return resMng_.GetJson(JSON_PLAYER_DATA_NAME);
}

void Player::Draw(void)
{
	CharactorBase::Draw();
}

void Player::Release(void)
{
#ifdef _DEBUG
	EditorManager::GetInstance().UnregisterObject("Player");
#endif
	CharactorBase::Release();
}

void Player::InitLoad(void)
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
	stamina_ = status.maxStamina;
	recoveryBottleCount_ = status.initialRecoveryBottleCount;

	// プレイヤーモデルとアニメーションの非同期読み込みのみ開始（Duplicate待ちは行わない）
	resMng_.Load(MODEL_PLAYER_NAME);
	for (const auto& entry : ANIM_RES_TABLE)
	{
		resMng_.Load(entry.resName);
	}

	InitWeapon();
}

void Player::InitTransform(void)
{
	// 非同期ロード完了後にモデルを取得・複製
	transform_.SetModel(resMng_.LoadModelDuplicate(MODEL_PLAYER_NAME));

	const auto& trans = data_.GetTransform();
	transform_.pos = trans.position;
	transform_.scl = VScale(Utility3D::VECTOR_ONE, trans.scale);
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::AngleAxis(
		CommonUtility::Deg2Rad(trans.angleY), Utility3D::AXIS_Y);
	transform_.Update();
}

void Player::InitCollider(void)
{
	const auto& col = data_.GetCollider();

	// 線分コライダ
	std::vector<ColliderBase::TAG> lineTags = { ColliderBase::TAG::STAGE };
	auto colLine = std::make_shared<ColliderLine>(
		ColliderBase::TAG::GROUND,
		lineTags,
		&transform_,
		col.line);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)].push_back(colLine);

	// カプセルコライダ
	std::vector<ColliderBase::TAG> capsuleTags = {
		ColliderBase::TAG::ENEMY,
		ColliderBase::TAG::ENEMY_WEPON,
		ColliderBase::TAG::ENEMY_MAGIC,
		ColliderBase::TAG::STAGE
	};
	auto colCapsule = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::PLAYER,
		capsuleTags,
		&transform_,
		col.capsule);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(colCapsule);
}

void Player::InitAnimation(void)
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

	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE));
}

void Player::InitPost(void)
{
	weapons_->LoadEnd();

	LoadComboData();
	stateAtkCombo_ = STATE_ATTACK_COMBO::COMBO_1;
	isComboNext_ = false;
	InitState();

#ifdef _DEBUG
	EditorManager::GetInstance().RegisterObject({
		"Player",
		JSON_PLAYER_DATA_NAME,
		[this]() { this->ApplyJson(); },
		[this]() { this->UpdateGui(); }
	});
#endif
}

void Player::LoadComboData(void)
{
	atkComboData_.clear();
	const auto& combos = data_.GetCombos();
	int cont = 0;
	for (const auto& combo : combos)
	{
		ATTACK_COMBO data = {
			static_cast<ANIM_TYPE>(combo.animType),
			combo.inputStart,
			combo.inputEnd,
			combo.colStart,
			combo.colEnd,
			combo.stepInterrupt,
			combo.moveSpeed,
			static_cast<STATE_ATTACK_COMBO>(combo.nextCombo),
		};
		atkComboData_.emplace(static_cast<STATE_ATTACK_COMBO>(cont++), data);
	}
}

void Player::ApplyJson(void)
{
	// JSONから格納データを再読み込み
	data_.LoadFromJson(GetJsonData());
	const auto& status = data_.GetStatus();
	damageInvincibleTime_ = status.invincibleTime;
	maxPoise_ = status.maxPoise;
	poiseDecrease_ = status.poiseDecrease;
	poiseRecovery_ = status.poiseRecovery;
	if (poise_ > maxPoise_) poise_ = maxPoise_;

	// Transform反映
	const auto& trans = data_.GetTransform();
	transform_.scl = VScale(Utility3D::VECTOR_ONE, trans.scale);
	transform_.quaRotLocal = Quaternion::AngleAxis(
		CommonUtility::Deg2Rad(trans.angleY), Utility3D::AXIS_Y);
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
}

void Player::UpdateGui(void)
{
#ifdef _DEBUG
	if (ImGui::CollapsingHeader("Runtime State", ImGuiTreeNodeFlags_DefaultOpen))
	{
		float maxHp = data_.GetStatus().maxHp;
		float maxSt = data_.GetStatus().maxStamina;
		if (ImGui::DragFloat3("Current Pos", &transform_.pos.x, 1.0f)) transform_.Update();
		ImGui::SliderFloat("Current HP", &hp_, 0.0f, maxHp);
		ImGui::SliderFloat("Current Stamina", &stamina_, 0.0f, maxSt);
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
			GetJsonData()["transform"]["position"] = transform_.pos;
			data_.LoadFromJson(GetJsonData());
		}
	}
#endif
}

void Player::InitWeapon(void)
{
	int attachFrame = data_.GetEffectAndSound().weaponAttachFrameNo;
	weapons_->Add(WeaponBase::WEAPON_TYPE::SAW, transform_, attachFrame);
	weapons_->Load();
}

void Player::InitState(void)
{
	// 既存の状態をクリア
	states_.clear();

	// 状態クラスのインスタンスを生成してマップに登録
	states_.emplace(static_cast<int>(STATE::IDLE), std::make_unique<PlayerIdleState>());
	states_.emplace(static_cast<int>(STATE::MOVE), std::make_unique<PlayerMoveState>());
	states_.emplace(static_cast<int>(STATE::ATTACK), std::make_unique<PlayerAttackState>());
	states_.emplace(static_cast<int>(STATE::EVASION), std::make_unique<PlayerEvasionState>());
	states_.emplace(static_cast<int>(STATE::DAMAGE), std::make_unique<PlayerDamageState>());
	states_.emplace(static_cast<int>(STATE::RECOVERY), std::make_unique<PlayerRecoveryState>());
	states_.emplace(static_cast<int>(STATE::DIE), std::make_unique<PlayerDieState>());

	// 初期状態を設定
	ChangeState(static_cast<int>(STATE::IDLE));
}

void Player::UpdateProcess(void)
{
	if (GetIsDead() && state_ != static_cast<int>(STATE::DIE))
	{
		ChangeState(static_cast<int>(STATE::DIE));
	}

	currentState_->Update(*this);
	ProcessStaminaRecovery();

	movePow_ = Utility3D::Lerp(
		movePow_, Utility3D::VECTOR_ZERO, data_.GetMovement().movePowDecrease);

	const auto& es = data_.GetEffectAndSound();
	SetFrameUserLocalPos(es.lockPos1, es.lockFrameNo);
}

void Player::UpdateProcessPost(void)
{
	if (GetIsDead() || targetPos_ == nullptr) return;

	VECTOR targetDir = GetTargetDir();
	float targetAngleY = atan2f(targetDir.x, targetDir.z);
	Quaternion targetRot = Quaternion::AngleAxis(targetAngleY, Utility3D::AXIS_Y);
	transform_.quaRot = Quaternion::Slerp(
		transform_.quaRot, targetRot, data_.GetMovement().rotTargetSlerpRate);
}

void Player::UpdateHitCollider(void)
{
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0) return;

	const bool isInvincible = GetIsInvincible() || GetIsDead();
	float damageRate = 0.0f;
	float poiseDamage = -1.0f;
	DAMAGE_TYPE nextDamageType = DAMAGE_TYPE::NONE;

	for (const auto& vec : ownColliders_.at(capsuleType))
	{
		auto playerCapsule = std::dynamic_pointer_cast<ColliderCapsule>(vec);
		if (!playerCapsule || !playerCapsule->GetIsCollier()) continue;

		for (const auto& hitCol : playerCapsule->GetHitColliders())
		{
			auto targetCol = hitCol.lock();
			if (!targetCol || !targetCol->GetIsCollier()) continue;

			auto shape = targetCol->GetShape();
			auto tag = targetCol->GetTag();

			if (tag == ColliderBase::TAG::ENEMY && shape == ColliderBase::SHAPE::CAPSULE)
			{
				auto enemyCapsule = std::dynamic_pointer_cast<ColliderCapsule>(targetCol);
				transform_.pos = VAdd(transform_.pos,
					CollisionUtility::CalcPushCapsuleCapsule(*playerCapsule, *enemyCapsule));
				continue;
			}

			if (isInvincible || damageRate > 0.0f) continue;

			if (shape != ColliderBase::SHAPE::CAPSULE && shape != ColliderBase::SHAPE::SPHERE) continue;

			if (tag == ColliderBase::TAG::ENEMY_WEPON)
			{
				damageRate = ENEMY_WEAPON_DAMAGE_RATE;
				nextDamageType = DAMAGE_TYPE::FLINCHING;
			}
			else if (tag == ColliderBase::TAG::ENEMY_MAGIC)
			{
				damageRate = ENEMY_MAGIC_DAMAGE_RATE;
				nextDamageType = DAMAGE_TYPE::DOWN;
			}
			else if (tag == ColliderBase::TAG::ENEMY_KICK)
			{
				damageRate = ENEMY_MAGIC_DAMAGE_RATE;
				nextDamageType = DAMAGE_TYPE::DOWN;
				poiseDamage = poiseDecrease_ * 2.0f;
			}
		}
	}

	if (damageRate > 0.0f)
	{
		ApplyDamage(damageRate, nextDamageType, poiseDamage);
	}
}

bool Player::ApplyDamage(float damageRate, DAMAGE_TYPE damageType, float poiseDamage)
{
	const float damage = maxHp_ * damageRate;
	if (damage <= 0.0f || !TakeDamage(damage, poiseDamage)) return false;

	if (GetIsDead())
	{
		ChangeState(static_cast<int>(STATE::DIE));
		return true;
	}

	if (ConsumePoiseBreak())
	{
		damageType = DAMAGE_TYPE::DOWN;
	}

	damageType_ = damageType;
	ChangeState(static_cast<int>(STATE::DAMAGE));
	return true;
}

void Player::ChangeState(int state)
{
	if (state_ == state) return;

	if(currentState_)
	{
		currentState_->EndState(*this);
	}

	state_ = state;
	currentState_ = states_.at(state_).get();
	currentState_->StartState(*this);
}

VECTOR Player::GetInputMoveDir(void)
{
	VECTOR dir = Utility3D::VECTOR_ZERO;
	auto& ins = InputManager::GetInstance();

	InputManager::JOYPAD_IN_STATE padState =
		ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	VECTOR padDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

	if (!Utility3D::EqualsVZero(padDir))
	{
		dir = padDir;
	}
	else
	{
		bool isUp = ins.IsNew(KEY_INPUT_W);
		bool isDown = ins.IsNew(KEY_INPUT_S);
		bool isLeft = ins.IsNew(KEY_INPUT_A);
		bool isRight = ins.IsNew(KEY_INPUT_D);

		if (isUp) { dir = Utility3D::DIR_F; }
		if (isLeft) { dir = Utility3D::DIR_L; }
		if (isDown) { dir = Utility3D::DIR_B; }
		if (isRight) { dir = Utility3D::DIR_R; }

		if (isUp && isLeft) { dir = VAdd(Utility3D::DIR_F, Utility3D::DIR_L); }
		if (isUp && isRight) { dir = VAdd(Utility3D::DIR_F, Utility3D::DIR_R); }
		if (isDown && isLeft) { dir = VAdd(Utility3D::DIR_B, Utility3D::DIR_L); }
		if (isDown && isRight) { dir = VAdd(Utility3D::DIR_B, Utility3D::DIR_R); }

		if (!Utility3D::EqualsVZero(dir)) {
			dir = VNorm(dir);
		}
	}

	if (Utility3D::EqualsVZero(dir))
	{
		return Utility3D::VECTOR_ZERO;
	}

	if (targetPos_ != nullptr)
	{
		VECTOR targetDir = GetTargetDir();
		float targetAngleY = atan2f(targetDir.x, targetDir.z);
		Quaternion targetRot = Quaternion::AngleAxis(targetAngleY, Utility3D::AXIS_Y);
		return Quaternion::PosAxis(targetRot, dir);
	}

	Quaternion cameraRot = scnMng_.GetCamera()->GetQuaRotY();
	return Quaternion::PosAxis(cameraRot, dir);
}

bool Player::GetInputDash(void)
{
	auto& ins = InputManager::GetInstance();
	return ins.IsNew(KEY_INPUT_LSHIFT) || ins.IsPadBtnNew(
		InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);
}

bool Player::GetInputAttack(void)
{
	if (stamina_ <= 0) return false;

#ifdef _DEBUG
	if (ImGui::GetIO().WantCaptureMouse)
	{
		return InputManager::GetInstance().IsPadBtnTrgDown(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::R_TRIGGER);
	}
#endif

	auto& ins = InputManager::GetInstance();
	return ins.IsClickMouseLeft() || ins.IsPadBtnTrgDown(
		InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::R_TRIGGER);
}

bool Player::GetInputEvasion(void)
{
	if (stamina_ <= 0) return false;
	auto& ins = InputManager::GetInstance();
	return ins.IsTrgDown(KEY_INPUT_SPACE) || ins.IsPadBtnNew(
		InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::RIGHT);
}

bool Player::GetInputRecovery(void)
{
	if (recoveryBottleCount_ <= 0) return false;
	auto& ins = InputManager::GetInstance();
	return ins.IsTrgDown(KEY_INPUT_R) || ins.IsPadBtnNew(
		InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::LEFT);
}

Player::STATE Player::GetNextStateByInput(void)
{
	struct InputToState
	{
		bool (Player::* isInput)(void);
		STATE nextState;
	};
	static const InputToState INPUT_TABLE[] =
	{
		{ &Player::GetInputAttack,   STATE::ATTACK },
		{ &Player::GetInputEvasion,  STATE::EVASION },
		{ &Player::GetInputRecovery, STATE::RECOVERY },
	};

	for (const auto& entry : INPUT_TABLE)
	{
		if ((this->*entry.isInput)()) return entry.nextState;
	}

	if (!Utility3D::EqualsVZero(GetInputMoveDir())) return STATE::MOVE;
	return STATE::IDLE;
}

void Player::ProcessStaminaRecovery(void)
{
	const auto& status = data_.GetStatus();
	float maxSt = status.maxStamina;
	if (stamina_ >= maxSt)
	{
		stamina_ = maxSt;
		return;
	}

	if (state_ != static_cast<int>(STATE::IDLE) 
		&& state_ != static_cast<int>(STATE::MOVE)
		&& state_ != static_cast<int>(STATE::RECOVERY)) return;
	stamina_ += status.recoveryStSpeed * scnMng_.GetDeltaTime();
}