#include <DxLib.h>
#include "../../Manager/Common/SceneManager.h"
#include "AnimationController.h"

namespace
{
	const AnimationController::Animation EMPTY_ANIMATION{};
}

AnimationController::AnimationController(int modelId)
	: modelId_(modelId)
	, playType_(-1)
	, playAnim_()
	, spStart_(0.0f)
	, spEnd_(0.0f)
	, specificLoop_(false)
	, isReversing_(false)
	, isLoop_(true)
	, isStop_(false)
	, prevAnim_()
	, prevIsLoop_(true)
	, isBlending_(false)
	, blendRate_(1.0f)
	, blendTime_(0.0f)
{
}

void AnimationController::Add(int type, float speed, const std::wstring& path, float blendTime)
{
	Animation animation;
	animation.model = MV1LoadModel(path.c_str());
	animation.animIndex = -1;
	animation.isOwned = true;

	RegisterAnimation(type, speed, blendTime, animation);
}

void AnimationController::Add(int type, float speed, int handlId, float blendTime)
{
	Animation animation;
	animation.model = handlId;
	animation.animIndex = -1;
	animation.isOwned = false;

	RegisterAnimation(type, speed, blendTime, animation);
}

void AnimationController::AddInFbx(int type, float speed, int animIndex, float blendTime)
{
	Animation animation;
	animation.model = -1;
	animation.animIndex = animIndex;
	animation.isOwned = false;

	RegisterAnimation(type, speed, blendTime, animation);
}

void AnimationController::Play(int type, bool isLoop, bool isForce)
{
	const auto it = animations_.find(type);
	if (it == animations_.end())
	{
		return;
	}

	if (!isForce && playType_ == type)
	{
		return;
	}

	// すでにブレンド中なら、一番古いアニメーションを先に外す
	DetachAnim(prevAnim_);

	const Animation& nextAnim = it->second;
	if (nextAnim.blendTime > 0.0f && playType_ != -1 && playAnim_.attachNo != -1)
	{
		// 再生中だったアニメーションを前アニメとして保持し、クロスフェード開始
		prevAnim_ = playAnim_;
		prevIsLoop_ = isLoop_;
		isBlending_ = true;
		blendRate_ = 0.0f;
		blendTime_ = nextAnim.blendTime;
	}
	else
	{
		DetachAnim(playAnim_);
		isBlending_ = false;
		blendRate_ = 1.0f;
		blendTime_ = 0.0f;
	}

	playType_ = type;
	playAnim_ = nextAnim;
	playAnim_.step = 0.0f;
	isReversing_ = false;
	isLoop_ = isLoop;

	if (modelId_ == -1)
	{
		playAnim_.attachNo = -1;
		return;
	}

	// 同一FBX内か別モデルファイルかでアタッチ方法を切り替える
	if (playAnim_.model == -1)
	{
		playAnim_.attachNo = MV1AttachAnim(modelId_, playAnim_.animIndex);
	}
	else
	{
		constexpr int EXTERNAL_ANIM_INDEX = 0;
		playAnim_.attachNo = MV1AttachAnim(modelId_, EXTERNAL_ANIM_INDEX, playAnim_.model);
	}

	if (playAnim_.attachNo == -1)
	{
		return;
	}

	playAnim_.totalTime = MV1GetAttachAnimTotalTime(modelId_, playAnim_.attachNo);
	MV1SetAttachAnimTime(modelId_, playAnim_.attachNo, playAnim_.step);

	// 初期ブレンド率を設定
	if (isBlending_ && prevAnim_.attachNo != -1)
	{
		MV1SetAttachAnimBlendRate(modelId_, prevAnim_.attachNo, 1.0f);
		MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, 0.0f);
	}
	else
	{
		isBlending_ = false;
		blendRate_ = 1.0f;
		MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, 1.0f);
	}
}

void AnimationController::Update(void)
{
	if (isStop_ || modelId_ == -1 || playAnim_.attachNo == -1)
	{
		return;
	}

	const float deltaTime = SceneManager::GetInstance().GetDeltaTime();

	if (specificLoop_)
	{
		UpdateSpecificLoop(deltaTime);
	}
	else
	{
		StepAnimation(playAnim_, isLoop_, deltaTime);
	}

	if (isBlending_)
	{
		UpdateBlend(deltaTime);
	}
}

void AnimationController::Release(void)
{
	DetachAnim(prevAnim_);
	DetachAnim(playAnim_);

	// 自前で読み込んだ外部FBXモデルのみ解放（ResourceManager管理ハンドルは触らない）
	for (const auto& [type, anim] : animations_)
	{
		if (anim.isOwned && anim.model != -1)
		{
			MV1DeleteModel(anim.model);
		}
	}

	animations_.clear();
	playType_ = -1;
	playAnim_ = Animation();
	prevAnim_ = Animation();
	spStart_ = 0.0f;
	spEnd_ = 0.0f;
	specificLoop_ = false;
	isReversing_ = false;
	isLoop_ = true;
	isStop_ = false;
	prevIsLoop_ = true;
	isBlending_ = false;
	blendRate_ = 1.0f;
	blendTime_ = 0.0f;
}

int AnimationController::GetPlayType(void) const
{
	return playType_;
}

int AnimationController::GetPlayType(int type) const
{
	if (animations_.find(type) == animations_.end())
	{
		return -1;
	}
	return playType_;
}

bool AnimationController::IsEnd(void) const
{
	if (isLoop_ || playAnim_.attachNo == -1)
	{
		return false;
	}
	return playAnim_.step >= playAnim_.totalTime;
}

bool AnimationController::IsEnd(int type) const
{
	if (playType_ != type || animations_.find(type) == animations_.end())
	{
		return false;
	}
	return IsEnd();
}

bool AnimationController::IsBlending(void) const
{
	return isBlending_;
}

float AnimationController::GetBlendRate(void) const
{
	return blendRate_;
}

const AnimationController::Animation& AnimationController::GetPlayAnim(void) const
{
	return playAnim_;
}

const AnimationController::Animation& AnimationController::GetPlayAnim(int type) const
{
	const auto it = animations_.find(type);
	if (it == animations_.end())
	{
		return EMPTY_ANIMATION;
	}
	return (playType_ == type) ? playAnim_ : it->second;
}

void AnimationController::SetSpecificTime(float state, float end, bool SpecificLoop)
{
	spStart_ = state;
	spEnd_ = end;
	specificLoop_ = SpecificLoop;
}

void AnimationController::SetStateTime(float state)
{
	playAnim_.step = state;
}

void AnimationController::SetIsStopFlager(bool isStop)
{
	isStop_ = isStop;
}

void AnimationController::SetSpeed(int type, float speed)
{
	const auto it = animations_.find(type);
	if (it != animations_.end())
	{
		it->second.speed = speed;
	}
	if (playType_ == type)
	{
		playAnim_.speed = speed;
	}
}

void AnimationController::SetBlendTime(int type, float blendTime)
{
	const float clamped = (blendTime > 0.0f) ? blendTime : 0.0f;
	const auto it = animations_.find(type);
	if (it != animations_.end())
	{
		it->second.blendTime = clamped;
	}
	if (playType_ == type)
	{
		playAnim_.blendTime = clamped;
	}
}

float AnimationController::GetBlendTime(int type) const
{
	const auto it = animations_.find(type);
	if (it == animations_.end())
	{
		return 0.0f;
	}
	return it->second.blendTime;
}

void AnimationController::RegisterAnimation(int type, float speed, float blendTime, Animation& animation)
{
	animation.speed = speed;
	animation.blendTime = (blendTime > 0.0f) ? blendTime : 0.0f;
	animations_.try_emplace(type, animation);
}

void AnimationController::DetachAnim(Animation& anim)
{
	if (modelId_ != -1 && anim.attachNo != -1)
	{
		MV1DetachAnim(modelId_, anim.attachNo);
	}
	anim.attachNo = -1;
}

void AnimationController::UpdateSpecificLoop(float deltaTime)
{
	if (playAnim_.step >= spEnd_)
	{
		playAnim_.step = spEnd_;
		isReversing_ = true;
	}
	else if (playAnim_.step <= spStart_)
	{
		playAnim_.step = spStart_;
		isReversing_ = false;
	}

	const float stepDelta = deltaTime * playAnim_.speed;
	playAnim_.step += isReversing_ ? -stepDelta : stepDelta;
	MV1SetAttachAnimTime(modelId_, playAnim_.attachNo, playAnim_.step);
}

void AnimationController::UpdateBlend(float deltaTime)
{
	// 前のアニメーションも進めながらフェードアウト
	StepAnimation(prevAnim_, prevIsLoop_, deltaTime);

	blendRate_ = (blendTime_ > 0.0f) ? (blendRate_ + deltaTime / blendTime_) : 1.0f;

	if (blendRate_ >= 1.0f)
	{
		blendRate_ = 1.0f;
		isBlending_ = false;
		DetachAnim(prevAnim_);
		MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, 1.0f);
		return;
	}

	if (prevAnim_.attachNo != -1)
	{
		MV1SetAttachAnimBlendRate(modelId_, prevAnim_.attachNo, 1.0f - blendRate_);
	}
	MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, blendRate_);
}

void AnimationController::StepAnimation(Animation& anim, bool isLoop, float deltaTime)
{
	if (anim.attachNo == -1)
	{
		return;
	}

	anim.step += (deltaTime * anim.speed);
	if (anim.step > anim.totalTime)
	{
		anim.step = isLoop ? 0.0f : anim.totalTime;
	}

	MV1SetAttachAnimTime(modelId_, anim.attachNo, anim.step);
}
