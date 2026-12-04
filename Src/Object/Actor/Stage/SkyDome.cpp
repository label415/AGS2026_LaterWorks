#include "pch.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Utility/CommonUtility.h"
#include "../../../Utility/Utility3D.h"
#include "SkyDome.h"

// リソース名
namespace
{
	// スカイドームモデル
	constexpr const wchar_t* MODEL_SKYDOME_NAME = L"ModelSkydome";
}

void SkyDome::Update(void)
{
	// スカイドームをゆっくり回転させる
	transform_.quaRot = Quaternion::Mult(transform_.quaRot,
		Quaternion::AngleAxis(CommonUtility::Deg2Rad(-0.01f), Utility3D::AXIS_Y));

	// モデル制御更新
	transform_.Update();
}

void SkyDome::Draw(void)
{
	// ライティングを無効化して描画
	SetUseLighting(FALSE);
	MV1DrawModel(transform_.modelId);
	SetUseLighting(TRUE);
}

void SkyDome::InitLoad(void)
{
	// スカイドームモデルの非同期読み込みのみ開始
	resMng_.Load(MODEL_SKYDOME_NAME);
}

void SkyDome::InitTransform(void)
{
	// 非同期ロード完了後にモデルを取得・複製
	transform_.SetModel(resMng_.LoadModelDuplicate(
		MODEL_SKYDOME_NAME));

	// スカイドームの大きさ、回転、座標の初期化
	transform_.scl = { 100.0f, 100.0f, 100.0f };
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Identity();
	transform_.quaRotLocal =
		Quaternion::Mult(transform_.quaRotLocal,
			Quaternion::AngleAxis(CommonUtility::Deg2Rad(180.0f), Utility3D::AXIS_Y));
	transform_.pos = { 0.0f, 0.0f, 0.0f };
	transform_.Update();
}

void SkyDome::InitPost(void)
{
	// Zバッファ無効(突き抜け対策)
	MV1SetUseZBuffer(transform_.modelId, false);
	MV1SetWriteZBuffer(transform_.modelId, false);
}
