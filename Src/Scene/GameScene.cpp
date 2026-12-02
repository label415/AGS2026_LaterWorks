#include <DxLib.h>
#include "../Common/ShadowMap.h"
#include "../Manager/Common/EffectManager.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/CollisionManager.h"
#include "../Manager/Game/EnemyManager.h"
#include "../Manager/Game/WeaponManager.h"
#include "../Object/Actor/Charactor/CharactorBase.h"
#include "../Object/Actor/Charactor/Player/Player.h"
#include "../Object/Actor/Stage/SkyDome.h"
#include "../Object/Actor/Stage/Stage.h"
#include "../Object/Camera.h"
#include "../Object/Common/Collider/ColliderCapsule.h"
#include "GameScene.h"

GameScene::GameScene(void)
	: SceneBase()
{
}

void GameScene::Load(void)
{
	// 衝突管理・UI管理の生成
	collisionManager_ = std::make_unique<CollisionManager>();
	uiManager_ = std::make_unique<UIManager>();

	// カメラのインスタンス取得
	camera_ = SceneManager::GetInstance().GetCamera();
	camera_->ChangeMode(Camera::MODE::FIXED_POINT);

	// スカイドーム読み込み
	skydome_ = std::make_unique<SkyDome>();
	skydome_->Load();

	// ステージ初期化
	stage_ = std::make_unique<Stage>();
	stage_->Load();

	// プレイヤー読み込み
	player_ = std::make_shared<Player>();
	player_->Load();

	// エネミー読み込み
	enemys_ = std::make_shared<EnemyManager>();
	enemys_->Load();

}

void GameScene::LoadEnd(void)
{
	// スカイドーム初期化
	skydome_->LoadEnd();
	// ステージ初期化
	stage_->LoadEnd();
	// プレイヤー初期化
	player_->LoadEnd();
	// エネミー初期化
	enemys_->LoadEnd();

	// シャドーマップ生成・初期化（非同期フラグ解除後にGPUリソースを作成）
	shadowMap_ = std::make_unique<ShadowMap>(SHADOW_MAP_RESOLUTION, SHADOW_MAP_RESOLUTION);
	shadowMap_->AddShadowMapLight(GetLightDirection());
	VECTOR playerPos = player_->GetTransform().pos;
	shadowMap_->AddShadowMapDrawArea(
		VGet((playerPos.x - SHADOW_MAP_DIFF),
			SHADOW_MAP_MIN_DRAW,
			(playerPos.z - SHADOW_MAP_DIFF)),
		VGet((playerPos.x + SHADOW_MAP_DIFF),
			SHADOW_MAP_DIFF * SHADOW_MAP_MAX_DRAW,
			(playerPos.z + SHADOW_MAP_DIFF)));

	// コライダー登録
	collisionManager_->Release();
	RegisterActorColliders(*camera_);
	RegisterActorColliders(*stage_);
	RegisterCharacterColliders(*player_);
	for (const auto& enemy : enemys_->GetEnemys())
	{
		if (enemy)
		{
			RegisterCharacterColliders(*enemy);
		}
	}

	// カメラ追従設定
	camera_->SetFollow(player_);
	camera_->ChangeMode(Camera::MODE::FOLLOW);

	// マウス入力無効化
	InputManager::GetInstance().SetMouseFlage(false);

	// BGM再生
	sonMng_.PlaySoundId(SoundManager::SOUND_ID::BGM_GAME, true);
}

void GameScene::Update(void)
{
	// 当たり判定更新
	collisionManager_->Update();

	// シーン変更
	UpdateResult();

	// EffectManagerにより再生中のエフェクトを更新する。
	EffectManager::GetInstance().Update();

	// 追尾対象更新
	UpdateAutoLockOn();

	// スカイドーム更新
	skydome_->Update();

	//ステージ更新
	stage_->Update();

	// エネミー更新
	enemys_->Update();

	// プレイヤー更新
	player_->Update();

	// UI更新
	if (uiManager_)
	{
		uiManager_->Update();
	}

	// シャドーマップ更新
	shadowMap_->AddShadowMapLight(GetLightDirection());
	VECTOR playerPos = player_->GetTransform().pos;
	shadowMap_->AddShadowMapDrawArea(
		VGet((playerPos.x - SHADOW_MAP_DIFF),
			SHADOW_MAP_MIN_DRAW,
			(playerPos.z - SHADOW_MAP_DIFF)),
		VGet((playerPos.x + SHADOW_MAP_DIFF),
			SHADOW_MAP_DIFF * SHADOW_MAP_MAX_DRAW,
			(playerPos.z + SHADOW_MAP_DIFF))
	);
}

void GameScene::Draw(void)
{
	// シャドウ描画のセットアップ
	shadowMap_->DrawSetup();
	ObjectDraw();
	// シャドウ描画の終了
	shadowMap_->DrawEnd();

	// シャドウマップを使用して描画する
	shadowMap_->SetShadow();
	ObjectDraw();
	// シャドウマップの使用を終了する
	shadowMap_->EndShadow();

	// 各UI描画
	if (uiManager_)
	{
		uiManager_->Draw();
	}
}

void GameScene::DrawDebug(void)
{
	// 当たり判定デバッグ描画
	if (collisionManager_)
	{
		collisionManager_->DrawDebug();
	}

	// UI当たり判定デバッグ描画
	if (uiManager_)
	{
		uiManager_->DrawDebug();
	}
}

void GameScene::ObjectDraw(void)
{
	// スカイドーム描画
	skydome_->Draw();

	// プレイヤー描画
	player_->Draw();

	// エネミー描画
	enemys_->Draw();

	// ステージ描画
	stage_->Draw();
}

void GameScene::Release(void)
{
	// スカイドーム解放
	if (skydome_) skydome_->Release();

	// ステージ解放
	if (stage_) stage_->Release();

	// プレイヤー解放
	if (player_) player_->Release();

	// 各エネミー解放
	if (enemys_) enemys_->Release();

	// シャドウマップ解放
	if (shadowMap_) shadowMap_->Release();

	// 衝突管理解放
	if (collisionManager_)
	{
		collisionManager_->Release();
	}

	// UI管理解放
	if (uiManager_)
	{
		uiManager_->Release();
	}
}

void GameScene::RegisterGameUIs(void)
{
}

void GameScene::UpdateAutoLockOn(void)
{
	// カメラのインスタンス取得
	std::shared_ptr<Camera> camera = SceneManager::GetInstance().GetCamera();

	// カメラ側でロックオン対象の選別・切り替えを更新
	camera->UpdateLockOn();

	// カメラが現在ロックオンしている対象のTransformをプレイヤーに渡す
	player_->SetTargetPos(camera->GetLockOnTargetPos());

	// 追尾対象追加
	for (auto& enemy : enemys_->GetEnemys())
	{
		// 敵にプレイヤーの位置を渡す
		enemy->SetTargetPos(&player_->GetTransform().pos);
		for (const auto& collider
			: enemy->GetOwnCollider(static_cast<int>(ColliderBase::SHAPE::CAPSULE)))
		{
			// カプセルコライダーをカメラに渡す
			auto enemyCapsule = std::dynamic_pointer_cast<ColliderCapsule>(collider);
			if (enemyCapsule)
			{
				camera_->AddTargetCollider(enemyCapsule);
			}
		}
	}
}

void GameScene::UpdateResult(void)
{
	// ポーズメニューの表示切り替え
	bool isSelect = InputManager::GetInstance().IsTrgDown(KEY_INPUT_ESCAPE)
		|| InputManager::GetInstance().IsPadBtnTrgDown(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::START);
	if (isSelect)
	{
		sceMng_.PushScene(SceneManager::SCENE_ID::PAUSE);
	}
}

void GameScene::RegisterActorColliders(const ActorBase& actor)
{
	if (!collisionManager_) return;

	// アクターが所有する全形状のコライダーを衝突管理へ登録
	for (const auto& [shape, colliders] : actor.GetOwnColliders())
	{
		for (const auto& collider : colliders)
		{
			if (collider)
			{
				collisionManager_->AddCollider(collider);
			}
		}
	}
}

void GameScene::RegisterCharacterColliders(const CharactorBase& character)
{
	// キャラクター本体のコライダーを登録
	RegisterActorColliders(character);

	// 所有武器のコライダーも登録
	const auto& weaponMng = character.GetWeapons();
	if (!weaponMng) return;

	for (const auto& weapon : weaponMng->GetWeapons())
	{
		if (!weapon)return;
		RegisterActorColliders(*weapon);
	}
}