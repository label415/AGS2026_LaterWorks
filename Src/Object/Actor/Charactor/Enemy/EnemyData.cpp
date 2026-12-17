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
		{ ANIM_TYPE::CLEARING,        "clearing" },
		{ ANIM_TYPE::DIAGONAL_CUT,    "diagonalCut" },
		{ ANIM_TYPE::SPINNING_SLASH,  "spinningSlash" },
		{ ANIM_TYPE::TWO_HAND_ATTACK, "twoHandAttack" },
		{ ANIM_TYPE::TWO_HAND_CONMO,  "twoHandCombo" },
		{ ANIM_TYPE::FLINCHING,       "flinching" },
		{ ANIM_TYPE::GUARD,           "guard" },
		{ ANIM_TYPE::DAMAGE,          "damage" },
		{ ANIM_TYPE::DIE,             "die" },
		{ ANIM_TYPE::WAIT_AND_SEE,    "waitAndSee" },
		{ ANIM_TYPE::KICK,            "kick" },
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
			ATTACK_COMBO param;
			param.type = combo.value("type", 0);
			param.nextType = combo.value("nextType", -1);
			param.collisionStart = combo.value("collisionStart", 0.0f);
			param.collisionEnd = combo.value("collisionEnd", 0.0f);
			param.speed = combo.value("speed", 0.0f);
			param.isInterrupt = combo.value("isInterrupt", false);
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
		status_.maxPoise = st.value("maxPoise", status_.maxPoise);
		status_.poiseDecrease = st.value("poiseDecrease", status_.poiseDecrease);
		status_.poiseRecovery = st.value("poiseRecovery", status_.poiseRecovery);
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

	// kick
	if (json.contains("kick") && json["kick"].is_object())
	{
		const auto& k = json["kick"];
		kick_.colStart = k.value("colStart", kick_.colStart);
		kick_.colEnd = k.value("colEnd", kick_.colEnd);
		kick_.chargeTime = k.value("chargeTime", kick_.chargeTime);
		kick_.chargeFrameStart = k.value("chargeFrameStart", kick_.chargeFrameStart);
		kick_.chargeFrameEnd = k.value("chargeFrameEnd", kick_.chargeFrameEnd);
		kick_.coolTime = k.value("coolTime", kick_.coolTime);
		kick_.radius = k.value("radius", kick_.radius);
		LoadVector(k, "localPosTop", kick_.localPosTop);
		LoadVector(k, "localPosDown", kick_.localPosDown);
		if (k.contains("frameName") && k["frameName"].is_string())
		{
			const std::string nameStr = k["frameName"].get<std::string>();
			kick_.frameName = std::wstring(nameStr.begin(), nameStr.end());
		}
	}
}