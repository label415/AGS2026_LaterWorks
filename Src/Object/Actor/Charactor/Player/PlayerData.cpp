#include "pch.h"
#include "PlayerData.h"

namespace
{
	// JSONオブジェクトからアニメーションパラメータを読み込む
	void LoadAnimParam(const Json& animObj, const char* key, PlayerData::AnimParam& out)
	{
		if (!animObj.is_object() || !animObj.contains(key)) return;
		const auto& entry = animObj[key];
		if (!entry.is_object()) return;
		out.blendTime = entry.value("blendTime", out.blendTime);
		out.speed = entry.value("speed", out.speed);
	}

	// JSONオブジェクトからVECTORを読み込む
	void LoadVector(const Json& obj, const char* key, VECTOR& out)
	{
		if (!obj.is_object() || !obj.contains(key)) return;
		const auto& entry = obj[key];
		if (!entry.is_object()) return;
		entry.get_to(out);
	}
}

PlayerData::PlayerData(void)
{
}

void PlayerData::LoadFromJson(const Json& json)
{
	if (!json.is_object()) return;

	// animation
	struct AnimEntry
	{
		ANIM_TYPE type;
		const char* key;
	};
	static constexpr AnimEntry ANIM_TABLE[] =
	{
		{ ANIM_TYPE::IDLE,     "idle" },
		{ ANIM_TYPE::RUN,      "run" },
		{ ANIM_TYPE::FAST_RUN, "fastRun" },
		{ ANIM_TYPE::ATTACK_1, "attack1" },
		{ ANIM_TYPE::ATTACK_2, "attack2" },
		{ ANIM_TYPE::ATTACK_3, "attack3" },
		{ ANIM_TYPE::EVASION,   "evasion" },
		{ ANIM_TYPE::FLINCHING, "flinching" },
		{ ANIM_TYPE::DOWN,      "down" },
		{ ANIM_TYPE::UP,        "up" },
		{ ANIM_TYPE::RECOVERY,  "recovery" },
		{ ANIM_TYPE::DEATH,     "death" },
	};
	const Json* animPtr = (json.contains("animation") && json["animation"].is_object()) ? &json["animation"] : nullptr;
	for (const auto& e : ANIM_TABLE)
	{
		auto& param = animations_[e.type];
		if (animPtr != nullptr)
		{
			LoadAnimParam(*animPtr, e.key, param);
		}
	}

	// collider
	if (json.contains("collider") && json["collider"].is_object())
	{
		const auto& col = json["collider"];
		if (col.contains("capsule") && col["capsule"].is_object())
		{
			const auto& cap = col["capsule"];
			LoadVector(cap, "topPos", collider_.capsule.topPos);
			LoadVector(cap, "downPos", collider_.capsule.downPos);
			collider_.capsule.radius = cap.value("radius", collider_.capsule.radius);
		}
		if (col.contains("line") && col["line"].is_object())
		{
			const auto& line = col["line"];
			LoadVector(line, "startPos", collider_.line.startPos);
			LoadVector(line, "endPos", collider_.line.endPos);
		}
	}

	// combat
	if (json.contains("combat") && json["combat"].is_object())
	{
		const auto& combat = json["combat"];
		combat_.damageEnemyBody = combat.value("damageEnemyBody", combat_.damageEnemyBody);
		combat_.damageEnemyWeapon = combat.value("damageEnemyWeapon", combat_.damageEnemyWeapon);
		combat_.pushBackPower = combat.value("pushBackPower", combat_.pushBackPower);
	}

	// combo
	combos_.clear();
	if (json.contains("combo") && json["combo"].is_object())
	{
		for (const auto& combo : json["combo"])
		{
			if (!combo.is_object()) continue;
			ComboParam param;
			param.animType = combo.value("animType", 0);
			param.inputStart = combo.value("inputStart", 0.0f);
			param.inputEnd = combo.value("inputEnd", 0.0f);
			param.colStart = combo.value("colStart", 0.0f);
			param.colEnd = combo.value("colEnd", 0.0f);
			param.stepInterrupt = combo.value("stepInterrupt", 0.0f);
			param.moveSpeed = combo.value("moveSpeed", 0.0f);
			param.nextCombo = combo.value("nextCombo", 0);
			combos_.push_back(param);
		}
	}

	// effectAndSound
	if (json.contains("effectAndSound") && json["effectAndSound"].is_object())
	{
		const auto& es = json["effectAndSound"];
		effectAndSound_.attackSeTriggerStep = es.value("attackSeTriggerStep", effectAndSound_.attackSeTriggerStep);
		effectAndSound_.dieEndThreshold = es.value("dieEndThreshold", effectAndSound_.dieEndThreshold);
		effectAndSound_.dieFadeSpeed = es.value("dieFadeSpeed", effectAndSound_.dieFadeSpeed);
		LoadVector(es, "effectBloodScale", effectAndSound_.effectBloodScale);
		effectAndSound_.effectRecoveryOffsetY = es.value("effectRecoveryOffsetY", effectAndSound_.effectRecoveryOffsetY);
		effectAndSound_.effectRecoveryScale = es.value("effectRecoveryScale", effectAndSound_.effectRecoveryScale);
		effectAndSound_.hitEffectFrameNo = es.value("hitEffectFrameNo", effectAndSound_.hitEffectFrameNo);
		effectAndSound_.lockFrameNo = es.value("lockFrameNo", effectAndSound_.lockFrameNo);
		LoadVector(es, "lockPos1", effectAndSound_.lockPos1);
		effectAndSound_.recoveryTriggerStep = es.value("recoveryTriggerStep", effectAndSound_.recoveryTriggerStep);
		effectAndSound_.seVolume = es.value("seVolume", effectAndSound_.seVolume);
		effectAndSound_.upLockPosYAdd = es.value("upLockPosYAdd", effectAndSound_.upLockPosYAdd);
		effectAndSound_.weaponAttachFrameNo = es.value("weaponAttachFrameNo", effectAndSound_.weaponAttachFrameNo);
	}

	// movement
	if (json.contains("movement") && json["movement"].is_object())
	{
		const auto& mov = json["movement"];
		movement_.attackStepLerpRate = mov.value("attackStepLerpRate", movement_.attackStepLerpRate);
		movement_.avoidanceAngleAxisY = mov.value("avoidanceAngleAxisY", movement_.avoidanceAngleAxisY);
		movement_.movePowDecrease = mov.value("movePowDecrease", movement_.movePowDecrease);
		movement_.rotTargetSlerpRate = mov.value("rotTargetSlerpRate", movement_.rotTargetSlerpRate);
		movement_.speedDash = mov.value("speedDash", movement_.speedDash);
		movement_.speedEvasion = mov.value("speedEvasion", movement_.speedEvasion);
		movement_.speedMove = mov.value("speedMove", movement_.speedMove);
	}

	// status
	if (json.contains("status") && json["status"].is_object())
	{
		const auto& st = json["status"];
		status_.consumeRecoveryBottleCount = st.value("consumeRecoveryBottleCount", status_.consumeRecoveryBottleCount);
		status_.consumptionStAttack = st.value("consumptionStAttack", status_.consumptionStAttack);
		status_.consumptionStEvasion = st.value("consumptionStEvasion", status_.consumptionStEvasion);
		status_.consumptionStFastRun = st.value("consumptionStFastRun", status_.consumptionStFastRun);
		status_.healHpAmount = st.value("healHpAmount", status_.healHpAmount);
		status_.initialRecoveryBottleCount = st.value("initialRecoveryBottleCount", status_.initialRecoveryBottleCount);
		status_.invincibleTime = st.value("invincibleTime", status_.invincibleTime);
		status_.maxHp = st.value("maxHp", status_.maxHp);
		status_.maxPoise = st.value("maxPoise", status_.maxPoise);
		status_.maxStamina = st.value("maxStamina", status_.maxStamina);
		status_.poiseDecrease = st.value("poiseDecrease", status_.poiseDecrease);
		status_.poiseRecovery = st.value("poiseRecovery", status_.poiseRecovery);
		status_.recoveryStSpeed = st.value("recoveryStSpeed", status_.recoveryStSpeed);
		status_.staminaExhaustionTime = st.value("staminaExhaustionTime", status_.staminaExhaustionTime);
	}

	// transform
	if (json.contains("transform") && json["transform"].is_object())
	{
		const auto& trans = json["transform"];
		transform_.angleY = trans.value("angleY", transform_.angleY);
		LoadVector(trans, "position", transform_.position);
		transform_.scale = trans.value("scale", transform_.scale);
	}
}