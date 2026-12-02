#pragma once
#include <DxLib.h>
#include "ColliderBase.h"

class Transform;

class ColliderCapsule : public ColliderBase
{
public:
	// カプセルコライダーデータ
	struct Data
	{
		VECTOR topPos = { 0.0f, 0.0f, 0.0f };
		VECTOR downPos = { 0.0f, 0.0f, 0.0f };
		float radius = 0.0f;
	};

	// コンストラクタ
	ColliderCapsule(
		TAG tag,
		const std::vector<TAG>& targetTags,
		const Transform* follow,
		const VECTOR& localPosTop,
		const VECTOR& localPosDown,
		float radius, int patrTag = 0);

	// コンストラクタ(データ構造体指定)
	ColliderCapsule(
		TAG tag,
		const std::vector<TAG>& targetTags,
		const Transform* follow,
		const Data& data,
		int patrTag = 0);

	// デストラクタ
	~ColliderCapsule(void) override = default;

	// データ構造体の設定・取得
	void SetData(const Data& data);
	const Data& GetData(void) const;

	// 親Transformからの相対位置を取得
	const VECTOR& GetLocalPosTop(void) const;
	const VECTOR& GetLocalPosDown(void) const;

	// 親Transformからの相対位置をセット
	void SetLocalPosTop(const VECTOR& pos);
	void SetLocalPosDown(const VECTOR& pos);

	// ワールド座標を取得
	VECTOR GetPosTop(void) const;
	VECTOR GetPosDown(void) const;

	// 半径
	float GetRadius(void) const;
	void SetRadius(float radius);

	// 高さ
	float GetHeight(void) const;

	// カプセルの中心座標
	VECTOR& GetCenter(void);

protected:

	// デバッグ用描画
	void DrawDebug(int color) override;

private:

	// カプセルデータ
	Data data_;

	// カプセルの中心
	VECTOR center_;
};