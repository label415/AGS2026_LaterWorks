#include "pch.h"
#include "EnemyData.h"

namespace
{
	// JSONオブジェクトからアニメーションパラメータを読み込む
	void LoadAnimParam(const Json& animObj, const char* key, EnemyData::AnimParam& out)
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

EnemyData::EnemyData(void)
{
}

void EnemyData::LoadFromJson(const Json& json)
{
	if (!json.is_object()) return;

	// Transform
	if (json.contains("Transform") && json["Transform"].is_object())
	{
		const auto& trans = json["Transform"];
		LoadVector(trans, "Position", transform_.position);
		LoadVector(trans, "Rotation", transform_.rotation);
		transform_.scale = trans.value("Scale", transform_.scale);
	}

	// animation
	struct AnimEntry
	{
		ANIM_TYPE type;
		const char* key;
	};
	static constexpr AnimEntry ANIM_TABLE[] =
	{
		{ ANIM_TYPE::IDLE,            "idle" },
		{ ANIM_TYPE::WALK,            "walk" },
		{ ANIM_TYPE::RUN,             "run" },
		{ ANIM_TYPE::LEFT_ROT,        "leftRot" },
		{ ANIM_TYPE::RIGHT_ROT,       "rightRot" },
		{ ANIM_TYPE::ONE_HAND_ATTACK, "oneHandAttack" },
		{ ANIM_TYPE::ONE_HAND_CONMO,  "oneHandCombo" },
		{ ANIM_TYPE::TWO_HAND_ATTACK, "twoHandAttack" },
		{ ANIM_TYPE::TWO_HAND_CONMO,  "twoHandCombo" },
		{ ANIM_TYPE::FLINCHING,       "flinching" },
		{ ANIM_TYPE::GUARD,           "guard" },
		{ ANIM_TYPE::DAMAGE,          "damage" },
		{ ANIM_TYPE::DIE,             "die" },
		{ ANIM_TYPE::WAIT_AND_SEE,    "waitAndSee" },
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

	// combo
	combos_.clear();
	if (json.contains("combo") && json["combo"].is_object())
	{
		for (const auto& combo : json["combo"])
		{
			if (!combo.is_object()) continue;
			ComboParam param;
			param.animType = combo.value("animType", 0);
			param.colStart = combo.value("colStart", 0.0f);
			param.colEnd = combo.value("colEnd", 0.0f);
			param.stepInterrupt = combo.value("stepInterrupt", 0.0f);
			param.moveSpeed = combo.value("moveSpeed", 0.0f);
			param.coolTime = combo.value("coolTime", 0.0f);
			combos_.push_back(param);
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

	// movement
	if (json.contains("movement") && json["movement"].is_object())
	{
		const auto& mov = json["movement"];
		movement_.attackStepLerpRate = mov.value("attackStepLerpRate", movement_.attackStepLerpRate);
		movement_.avoidanceAngleAxisY = mov.value("avoidanceAngleAxisY", movement_.avoidanceAngleAxisY);
		movement_.movePowDecrease = mov.value("movePowDecrease", movement_.movePowDecrease);
		movement_.rotTargetSlerpRate = mov.value("rotTargetSlerpRate", movement_.rotTargetSlerpRate);
		movement_.speedRun = mov.value("speedRun", movement_.speedRun);
		movement_.speedWaitAndSee = mov.value("speedWaitAndSee", movement_.speedWaitAndSee);
		movement_.speedWalk = mov.value("speedWalk", movement_.speedWalk);
	}

	// status
	if (json.contains("status") && json["status"].is_object())
	{
		const auto& st = json["status"];
		status_.maxHp = st.value("maxHp", status_.maxHp);
		status_.invincibleTime = st.value("invincibleTime", status_.invincibleTime);
	}

	// weapon
	if (json.contains("weapon") && json["weapon"].is_array())
	{
		for (const auto& item : json["weapon"])
		{
			if (item.is_object() && item.contains("shield") && item["shield"].is_object())
			{
				weapon_.shieldFollowFrameId = item["shield"].value("followFrameId", weapon_.shieldFollowFrameId);
			}
		}
	}
}