#pragma once
#include <map>
#include <string>

class AnimationController
{
public:

	// アニメーションデータ
	struct Animation
	{
		int model = -1;
		int attachNo = -1;
		int animIndex = 0;
		float speed = 0.0f;
		float totalTime = 0.0f;
		float step = 0.0f;
		float blendTime = 0.0f;
		bool isOwned = false;
	};

	// コンストラクタ
	explicit AnimationController(int modelId);

	// デストラクタ
	~AnimationController(void) = default;

	// 外部FBXからアニメーション追加（ファイルパス指定：自前解放対象）
	void Add(int type, float speed, const std::wstring& path, float blendTime = 0.0f);

	// 外部モデルハンドルからアニメーション追加（所有権は呼び出し側）
	void Add(int type, float speed, int handlId, float blendTime = 0.0f);

	// 同じFBX内のアニメーションを準備
	void AddInFbx(int type, float speed, int animIndex, float blendTime = 0.0f);

	// アニメーション再生（登録済みのブレンド時間を使用）
	void Play(int type, bool isLoop = true, bool isForce = false);

	// 更新
	void Update(void);

	// 解放
	void Release(void);

	// 再生中のアニメーション種別を取得
	int GetPlayType(void) const;
	int GetPlayType(int type) const;

	// 再生終了判定
	bool IsEnd(void) const;
	bool IsEnd(int type) const;

	// ブレンド中かどうか
	bool IsBlending(void) const;

	// 現在のブレンド率を取得
	float GetBlendRate(void) const;

	// 再生中のアニメーション情報を取得
	const Animation& GetPlayAnim(void) const;
	const Animation& GetPlayAnim(int type) const;

	// 特定の時間範囲を往復ループする設定を行う
	void SetSpecificTime(float state, float end, bool SpecificLoop);

	// アニメーションの再生位置を設定
	void SetStateTime(float state);

	// アニメーションを止めるフラグを設定
	void SetIsStopFlager(bool isStop);

	// 指定アニメーションの再生速度を変更
	void SetSpeed(int type, float speed);

	// 指定アニメーションのブレンド時間を変更
	void SetBlendTime(int type, float blendTime);

	// 指定アニメーションのブレンド時間を取得
	float GetBlendTime(int type) const;

private:

	// アニメーションするモデルのハンドルID
	int modelId_;

	// 種類別のアニメーションデータ
	std::map<int, Animation> animations_;

	// 再生中のアニメーション
	int playType_;
	Animation playAnim_;

	// 特定範囲往復ループ制御
	float spStart_;
	float spEnd_;
	bool specificLoop_;
	bool isReversing_;

	// ループ・停止制御
	bool isLoop_;
	bool isStop_;

	// ブレンド用：直前に再生していたアニメーション
	Animation prevAnim_;
	bool prevIsLoop_;

	// ブレンド管理
	bool isBlending_;
	float blendRate_;
	float blendTime_;

	// アニメーション登録の共通処理
	void RegisterAnimation(int type, float speed, float blendTime, Animation& animation);

	// アタッチ済みアニメーションのデタッチ共通処理
	void DetachAnim(Animation& anim);

	// 特定時間範囲の往復更新処理
	void UpdateSpecificLoop(float deltaTime);

	// ブレンド率更新と完了時のデタッチ処理
	void UpdateBlend(float deltaTime);

	// アニメーション時間更新の共通処理
	void StepAnimation(Animation& anim, bool isLoop, float deltaTime);

};
