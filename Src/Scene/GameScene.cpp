#include "pch.h"
#include "../Application.h"
#include "../Common/ShadowMap.h"
#include "../Manager/Common/EffectManager.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/CollisionManager.h"
#include "../Manager/Game/EnemyManager.h"
#include "../Manager/Game/WeaponManager.h"
#include "../Object/Actor/Charactor/CharactorBase.h"
#include "../Object/Actor/Charactor/Enemy/EnemyBase.h"
#include "../Object/Actor/Charactor/Player/Player.h"
#include "../Object/Actor/Stage/SkyDome.h"
#include "../Object/Actor/Stage/Stage.h"
#include "../Object/Camera.h"
#include "../Object/Common/Collider/ColliderCapsule.h"
#include "../UI/BarUI.h"
#include "../UI/BillboardUI.h"
#include "../UI/ImageUI.h"
#include "../UI/ItemBoxUI.h"
#include "../Utility/CommonUtility.h"
#include "../Utility/Utility3D.h"
#include "GameScene.h"

namespace
{
	constexpr const wchar_t* IMG_BAR_FRAME_NAME = L"ImgBarFrame";
	constexpr const wchar_t* IMG_HP_BAR_NAME = L"ImgHPBar";
	constexpr const wchar_t* IMG_DAMAGE_BAR_NAME = L"ImgDamageBar";
	constexpr const wchar_t* IMG_ST_BAR_NAME = L"ImgSTBar";
	constexpr const wchar_t* IMG_LOCK_ON_MARK_NAME = L"ImgLockOn";
	constexpr const wchar_t* IMG_ITEM_BOX_NAME = L"ImgItemBox";
	constexpr const wchar_t* IMG_RECOVERY_BOTTLE_NAME = L"ImgRecoveryBottle";
	constexpr const wchar_t* IMG_GAME_OVER_NAME = L"ImgGameOver";
	constexpr const wchar_t* IMG_GAME_CLEAR_NAME = L"ImgGameClear";
	constexpr const wchar_t* FONT_RESOURCE_NAME = L"KazukiReiwa";

	constexpr int UI_ID_PLAYER_HP = 0;
	constexpr int UI_ID_PLAYER_ST = 1;
	constexpr int UI_ID_BOSS_HP = 2;
	constexpr int UI_ID_LOCK_ON_MARK = 3;
	constexpr int UI_ID_ITEM_BOX = 4;
	constexpr int UI_ID_GAME_OVER = 5;
	constexpr int UI_ID_GAME_CLEAR = 6;

	constexpr float RESULT_FADE_IN_TIME = 1.0f;
	constexpr float RESULT_GAME_OVER_DURATION = 3.5f;
	constexpr float RESULT_GAME_CLEAR_DURATION = 4.0f;

	const Vector2F PLAYER_HP_BAR_POS = { 250.0f, 40.0f };
	const Vector2F PLAYER_HP_BAR_SCALE = { 0.5f, 0.3f };
	const Vector2F PLAYER_ST_BAR_POS = { 250.0f, 70.0f };
	const Vector2F PLAYER_ST_BAR_SCALE = { 0.5f, 0.3f };
	const Vector2F BOSS_HP_BAR_POS = { 800.0f, 750.0f };
	const Vector2F BOSS_HP_BAR_SCALE = { 1.0f, 0.4f };

	constexpr float LOCK_ON_MARK_SIZE = 20.0f;

	const Vector2F ITEM_BOX_POS = { 100.0f, 790.0f };
	const Vector2F ITEM_BOX_SCALE = { 0.5f, 0.5f };
	const Vector2F ITEM_BOTTLE_SCALE = { 0.32f, 0.32f };
	const Vector2F ITEM_COUNT_OFFSET = { 48.0f, 24.0f };
	constexpr int ITEM_COUNT_FONT_SIZE = 28;
	constexpr int ITEM_COUNT_FONT_THICKNESS = 4;
}

GameScene::GameScene(void)
	: SceneBase()
	, resultState_(RESULT_STATE::NONE)
	, resultTimer_(0.0f)
{
}

void GameScene::Load(void)
{
	resultState_ = RESULT_STATE::NONE;
	resultTimer_ = 0.0f;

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

	// UI画像読み込み
	resMng_.Load(IMG_BAR_FRAME_NAME);
	resMng_.Load(IMG_HP_BAR_NAME);
	resMng_.Load(IMG_DAMAGE_BAR_NAME);
	resMng_.Load(IMG_ST_BAR_NAME);
	resMng_.Load(IMG_LOCK_ON_MARK_NAME);
	resMng_.Load(IMG_ITEM_BOX_NAME);
	resMng_.Load(IMG_RECOVERY_BOTTLE_NAME);
	resMng_.Load(IMG_GAME_OVER_NAME);
	resMng_.Load(IMG_GAME_CLEAR_NAME);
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

	// ゲームUI登録
	RegisterGameUIs();

	// マウス入力無効化
	InputManager::GetInstance().SetMouseFlage(false);

	// BGM再生
	sonMng_.PlaySoundId(SoundManager::SOUND_ID::BGM_GAME, true);
}

void GameScene::Update(void)
{
	// 当たり判定更新
	collisionManager_->Update();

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

	// リザルト・シーン変更判定
	if (UpdateResult()) return;

	// EffectManagerにより再生中のエフェクトを更新する。
	EffectManager::GetInstance().Update();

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

	// エフェクト描画
	EffectManager::GetInstance().Draw();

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
	if (!uiManager_) return;

	uiManager_->Release();

	const int frameImg = resMng_.Load(IMG_BAR_FRAME_NAME).handleId_;
	const int hpBarImg = resMng_.Load(IMG_HP_BAR_NAME).handleId_;
	const int dmgBarImg = resMng_.Load(IMG_DAMAGE_BAR_NAME).handleId_;
	const int stBarImg = resMng_.Load(IMG_ST_BAR_NAME).handleId_;
	const int lockOnMarkImg = resMng_.Load(IMG_LOCK_ON_MARK_NAME).handleId_;
	const int itemBoxImg = resMng_.Load(IMG_ITEM_BOX_NAME).handleId_;
	const int recoveryBottleImg = resMng_.Load(IMG_RECOVERY_BOTTLE_NAME).handleId_;
	const int gameOverImg = resMng_.Load(IMG_GAME_OVER_NAME).handleId_;
	const int gameClearImg = resMng_.Load(IMG_GAME_CLEAR_NAME).handleId_;
	const int itemCountFont = resMng_.LoadFont(
		FONT_RESOURCE_NAME, ITEM_COUNT_FONT_SIZE, ITEM_COUNT_FONT_THICKNESS);

	// プレイヤーHPバー
	auto playerHpBar = std::make_unique<BarUI>(
		hpBarImg, frameImg,
		PLAYER_HP_BAR_POS, PLAYER_HP_BAR_SCALE, dmgBarImg);
	playerHpBar->BindCharacter(player_);
	uiManager_->Add(UI_ID_PLAYER_HP, std::move(playerHpBar));

	// プレイヤースタミナバー
	auto playerStBar = std::make_unique<BarUI>(
		stBarImg, frameImg,
		PLAYER_ST_BAR_POS, PLAYER_ST_BAR_SCALE, dmgBarImg);
	std::weak_ptr<Player> weakPlayer = player_;
	playerStBar->BindRate([weakPlayer](void) -> float
	{
		auto p = weakPlayer.lock();
		if (!p) return 0.0f;
		const float maxSt = p->GetData().GetStatus().maxStamina;
		return (maxSt > 0.0f) ? (p->GetStamina() / maxSt) : 0.0f;
	});
	uiManager_->Add(UI_ID_PLAYER_ST, std::move(playerStBar));

	// プレイヤーロックオンマーク
	auto playerLockOnMark = std::make_unique<BillboardUI>(
		lockOnMarkImg, Utility3D::VECTOR_ZERO, LOCK_ON_MARK_SIZE);
	playerLockOnMark->BindActive([weakPlayer](void) -> bool
	{
		auto p = weakPlayer.lock();
		return p && p->GetTargetPos() != nullptr;
	});
	playerLockOnMark->BindWorldPos([weakPlayer](void) -> VECTOR
	{
		auto p = weakPlayer.lock();
		if (!p || !p->GetTargetPos()) return Utility3D::VECTOR_ZERO;
		return *p->GetTargetPos();
	});
	uiManager_->Add(UI_ID_LOCK_ON_MARK, std::move(playerLockOnMark));

	// アイテムボックス（回復瓶・個数表示）
	auto itemBox = std::make_unique<ItemBoxUI>(
		itemBoxImg,
		recoveryBottleImg,
		itemCountFont,
		ITEM_BOX_POS,
		ITEM_BOX_SCALE,
		ITEM_BOTTLE_SCALE,
		ITEM_COUNT_OFFSET);
	itemBox->BindCount([weakPlayer](void) -> int
	{
		auto p = weakPlayer.lock();
		return p ? p->GetRecoveryBottleCount() : 0;
	});
	uiManager_->Add(UI_ID_ITEM_BOX, std::move(itemBox));

	// ボスHPバー
	if (enemys_)
	{
		for (const auto& enemy : enemys_->GetEnemys())
		{
			if (!enemy) continue;
			auto bossHpBar = std::make_unique<BarUI>(
				hpBarImg, frameImg,
				BOSS_HP_BAR_POS, BOSS_HP_BAR_SCALE, dmgBarImg);
			bossHpBar->BindCharacter(enemy);
			uiManager_->Add(UI_ID_BOSS_HP, std::move(bossHpBar));
			break;
		}
	}

	// リザルト画像（死亡・クリア）
	const Vector2F centerPos = {
		static_cast<float>(Application::HALF_SCREEN_SIZE.x),
		static_cast<float>(Application::HALF_SCREEN_SIZE.y)
	};
	const Vector2F resultScale = { RESULT_UI_SIZE, RESULT_UI_SIZE };

	auto gameOverUi = std::make_unique<ImageUI>(
		gameOverImg, centerPos, resultScale, 0.0f, 0);
	gameOverUi->SetActive(false);
	uiManager_->Add(UI_ID_GAME_OVER, std::move(gameOverUi));

	auto gameClearUi = std::make_unique<ImageUI>(
		gameClearImg, centerPos, resultScale, 0.0f, 0);
	gameClearUi->SetActive(false);
	uiManager_->Add(UI_ID_GAME_CLEAR, std::move(gameClearUi));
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

void GameScene::StartResult(RESULT_STATE state)
{
	resultState_ = state;
	resultTimer_ = 0.0f;
	if (!uiManager_) return;

	const int uiId = (state == RESULT_STATE::GAME_OVER)
		? UI_ID_GAME_OVER : UI_ID_GAME_CLEAR;
	uiManager_->SetActive(uiId, true);
	uiManager_->SetAlpha(uiId, 0);
}

bool GameScene::UpdateResult(void)
{
	// リザルト表示中はフェードイン後に一定時間表示してタイトルへ戻る
	if (resultState_ != RESULT_STATE::NONE)
	{
		resultTimer_ += sceMng_.GetDeltaTime();

		const float fadeRate = CommonUtility::Clamp(
			resultTimer_ / RESULT_FADE_IN_TIME, 0.0f, 1.0f);
		const int alpha = static_cast<int>(fadeRate * RESULT_UI_ALPHA_MAGNIFICATION);
		const int activeUiId = (resultState_ == RESULT_STATE::GAME_OVER)
			? UI_ID_GAME_OVER : UI_ID_GAME_CLEAR;
		if (uiManager_)
		{
			uiManager_->SetAlpha(activeUiId, alpha);
		}

		const float duration = (resultState_ == RESULT_STATE::GAME_OVER)
			? RESULT_GAME_OVER_DURATION : RESULT_GAME_CLEAR_DURATION;
		if (resultTimer_ >= duration)
		{
			sceMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
			return true;
		}
		return false;
	}

	// プレイヤー死亡時は死亡画像を表示開始
	if (player_ && player_->GetIsDead())
	{
		StartResult(RESULT_STATE::GAME_OVER);
		return false;
	}

	// ボス死亡時はクリア画像を表示開始
	if (enemys_)
	{
		for (const auto& enemy : enemys_->GetEnemys())
		{
			if (enemy && enemy->GetIsDead())
			{
				StartResult(RESULT_STATE::GAME_CLEAR);
				return false;
			}
		}
	}

	// ポーズメニューの表示切り替え
	bool isSelect = InputManager::GetInstance().IsTrgDown(KEY_INPUT_ESCAPE)
		|| InputManager::GetInstance().IsPadBtnTrgDown(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::START);
	if (isSelect)
	{
		sceMng_.PushScene(SceneManager::SCENE_ID::PAUSE);
	}
	return false;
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