#pragma once
#include <DxLib.h>
#include "ColliderBase.h"

class Transform;
class ColliderModel;

class ColliderLine : public ColliderBase
{
public:

	// 線分コライダーデータ
	struct Data
	{
		VECTOR startPos = { 0.0f, 0.0f, 0.0f };
		VECTOR endPos = { 0.0f, 0.0f, 0.0f };
	};

	// コンストラクタ
	ColliderLine(
		TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
		const VECTOR& localPosStart, const VECTOR& localPosEnd, int patrTag = 0);

	// コンストラクタ(データ構造体指定)
	ColliderLine(
		TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
		const Data& data, int patrTag = 0);

	// デストラクタ
	~ColliderLine(void) override = default;

	// データ構造体の設定・取得
	void SetData(const Data& data);
	const Data& GetData(void) const;

	// ローカル座標での設定
	void SetLocalPosStart(const VECTOR& pos);
	void SetLocalPosEnd(const VECTOR& pos);

	// ローカル座標の取得
	const VECTOR& GetLocalPosStart(void) const;
	const VECTOR& GetLocalPosEnd(void) const;

	// ワールド座標の取得
	VECTOR GetPosStart(void) const;
	VECTOR GetPosEnd(void) const;

	// ラインコライダーの長さの取得
	float GetLinelength(void)const;

protected:

	// デバッグ用描画
    void DrawDebug(int color) override;

private:

	// デバッグ表示の球体半径
	static constexpr float RADIUS = 5.0f;

	// デバッグ表示の球体ポリゴン分割数
	static constexpr int DIV_NUM = 6;

	// 線分データ
	Data data_;

};