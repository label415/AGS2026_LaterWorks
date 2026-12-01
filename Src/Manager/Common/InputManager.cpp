#include <algorithm>
#include <string>
#include "../../Application.h"
#include "../../Utility/AsoUtility.h"
#include "InputManager.h"

void InputManager::Init(void)
{
	// ゲームで使用したいキーを、
	// 事前にここで登録しておいてください
	Add(KEY_INPUT_SPACE);
	Add(KEY_INPUT_RETURN);
	Add(KEY_INPUT_N);
	Add(KEY_INPUT_Z);

	Add(KEY_INPUT_LEFT);
	Add(KEY_INPUT_RIGHT);
	Add(KEY_INPUT_UP);
	Add(KEY_INPUT_DOWN);

	Add(KEY_INPUT_W);
	Add(KEY_INPUT_A);
	Add(KEY_INPUT_S);
	Add(KEY_INPUT_D);
	Add(KEY_INPUT_L);
	Add(KEY_INPUT_R);
	Add(KEY_INPUT_1);

	Add(KEY_INPUT_RSHIFT);
	Add(KEY_INPUT_LSHIFT);

	Add(KEY_INPUT_BACKSLASH);
	Add(KEY_INPUT_ESCAPE);

	// マウスボタン情報の初期登録用構造体
	InputManager::MouseInfo info;

	// 左クリック情報を生成して登録
	info = InputManager::MouseInfo();
	info.key = MOUSE_INPUT_LEFT;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	mouseInfos_.emplace(info.key, info);

	// 右クリック情報を生成して登録
	info = InputManager::MouseInfo();
	info.key = MOUSE_INPUT_RIGHT;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	mouseInfos_.emplace(info.key, info);

	// 中央クリック情報を生成して登録
	info = InputManager::MouseInfo();
	info.key = MOUSE_INPUT_MIDDLE;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	mouseInfos_.emplace(info.key, info);

	// マウスカーソルを画面中央に配置し、移動量と表示設定を初期化
	constexpr Vector2 center = Application::HALF_SCREEN_SIZE;
	SetMousePoint(center.x, center.y);
	mousePos_ = center;
	mouseMoveDist_ = AsoUtility::VECTOR2_ZERO;
	SetMouseDispFlag(isMouseFlag_);
}

void InputManager::Update(void)
{
	// 登録済みキーボードキーの押下状態・トリガ状態を更新
	for (auto& p : keyInfos_)
	{
		// 前フレームの状態を退避
		p.second.keyOld = p.second.keyNew;
		// 現フレームの押下状態を取得
		p.second.keyNew = CheckHitKey(p.second.key);
		// 押した瞬間・離した瞬間の判定を更新
		p.second.keyTrgDown = p.second.keyNew && !p.second.keyOld;
		p.second.keyTrgUp = !p.second.keyNew && p.second.keyOld;
	}

	// マウスのボタン入力とホイール回転量を取得
	mouseInput_ = GetMouseInput();
	mouseWheelRotVolF_ = GetMouseWheelRotVolF();

	// マウス表示中は現在座標と前フレームからの移動量を取得し、非表示固定時は中央からの差分を算出して中央へ戻す
	if (isMouseFlag_)
	{
		Vector2 prevPos = mousePos_;
		GetMousePoint(&mousePos_.x, &mousePos_.y);
		mouseMoveDist_ = { mousePos_.x - prevPos.x, mousePos_.y - prevPos.y };
	}
	else
	{
		constexpr Vector2 center = Application::HALF_SCREEN_SIZE;
		Vector2 currentPos = AsoUtility::VECTOR2_ZERO;
		GetMousePoint(&currentPos.x, &currentPos.y);
		mouseMoveDist_ = { currentPos.x - center.x, currentPos.y - center.y };
		SetMousePoint(center.x, center.y);
		mousePos_ = center;
	}

	// 登録済みマウスボタンの押下状態・トリガ状態を更新
	for (auto& p : mouseInfos_)
	{
		p.second.keyOld = p.second.keyNew;
		p.second.keyNew = (mouseInput_ & p.second.key) != 0;
		p.second.keyTrgDown = p.second.keyNew && !p.second.keyOld;
		p.second.keyTrgUp = !p.second.keyNew && p.second.keyOld;
	}

	// 各接続スロットのゲームパッド入力情報を更新
	SetJPadInState(JOYPAD_NO::KEY_PAD1);
	SetJPadInState(JOYPAD_NO::PAD1);
	SetJPadInState(JOYPAD_NO::PAD2);
	SetJPadInState(JOYPAD_NO::PAD3);
	SetJPadInState(JOYPAD_NO::PAD4);
}

void InputManager::Release(void)
{
	// キー管理マップの配列を解放
	keyInfos_.clear();

	// マウス管理マップの配列を解放
	mouseInfos_.clear();

	// パッド情報配列を初期状態へリセット
	for (auto& pad : padInfos_)
	{
		pad = JOYPAD_IN_STATE();
	}
}

void InputManager::Add(int key)
{
	// 指定キーの入力状態構造体を初期化してマップへ登録
	InputManager::Info info = InputManager::Info();
	info.key = key;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	keyInfos_.emplace(key, info);
}

void InputManager::Clear(void)
{
	// 登録済みキー情報マップを全消去
	keyInfos_.clear();
}

InputManager::InputManager(void)
	: keyInfos_()
	, mouseInfos_()
	, infoEmpty_()
	, mouseInfoEmpty_()
	, mousePos_()
	, mouseMoveDist_()
	, mouseWheelRotVolF_(0.0f)
	, mouseInput_(-1)
	, padInfos_()
	, joyDInState_()
	, joyXInState_()
	, isMouseFlag_(true)
	, isMouseDisp_(true)
{
	// 各メンバ変数を初期化リストで既定値に設定
}

const InputManager::Info& InputManager::Find(int key) const
{
	// 指定キーをマップから検索し、存在すればその情報を返す
	auto it = keyInfos_.find(key);
	if (it != keyInfos_.end())
	{
		return it->second;
	}

	// 未登録キーの場合は空のデフォルト情報を返す
	return infoEmpty_;
}

const InputManager::MouseInfo& InputManager::FindMouse(int key) const
{
	// 指定マウスボタンをマップから検索し、存在すればその情報を返す
	auto it = mouseInfos_.find(key);
	if (it != mouseInfos_.end())
	{
		return it->second;
	}

	// 未登録ボタンの場合は空のデフォルト情報を返す
	return mouseInfoEmpty_;
}

DINPUT_JOYSTATE InputManager::GetJPadDInputState(JOYPAD_NO no)
{
	// DirectInput 経由でコントローラ状態を取得
	joyDInState_ = {};
	GetJoypadDirectInputState(static_cast<int>(no), &joyDInState_);
	return joyDInState_;
}

XINPUT_STATE InputManager::GetJPadXInputState(JOYPAD_NO no)
{
	// XInput 経由でコントローラ状態を取得
	joyXInState_ = {};
	GetJoypadXInputState(static_cast<int>(no), &joyXInState_);
	return joyXInState_;
}

int InputManager::ToPadInfoIndex(JOYPAD_NO no) const
{
	switch (no)
	{
	case JOYPAD_NO::KEY_PAD1: return 0;
	case JOYPAD_NO::PAD1:     return 1;
	case JOYPAD_NO::PAD2:     return 2;
	case JOYPAD_NO::PAD3:     return 3;
	case JOYPAD_NO::PAD4:     return 4;
	default:                  return -1;
	}
}

bool InputManager::IsPadBtnNew(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	int idx = ToPadInfoIndex(no);
	if (idx < 0)return false;
	return padInfos_[idx].IsNew[static_cast<int>(btn)];
}

bool InputManager::IsPadBtnTrgDown(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	int idx = ToPadInfoIndex(no);
	if (idx < 0)return false;
	return padInfos_[idx].IsTrgDown[static_cast<int>(btn)];
}

bool InputManager::IsPadBtnTrgUp(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	int idx = ToPadInfoIndex(no);
	if (idx < 0)return false;
	return padInfos_[idx].IsTrgUp[static_cast<int>(btn)];
}

void InputManager::SetJPadInState(JOYPAD_NO jpNo)
{
	// 対象パッドスロット番号と最新・現在の入力状態を取得
	int no = ToPadInfoIndex(jpNo);
	if (no < 0)return;
	auto stateNew = GetJPadInputState(jpNo);
	auto& stateNow = padInfos_[no];

	// 全ボタン分の前回値・現在値・トリガ判定を更新
	int max = static_cast<int>(JOYPAD_BTN::MAX);
	for (int i = 0; i < max; i++)
	{
		stateNow.ButtonsOld[i] = stateNow.ButtonsNew[i];
		stateNow.ButtonsNew[i] = stateNew.ButtonsNew[i];

		stateNow.IsOld[i] = stateNow.IsNew[i];
		stateNow.IsNew[i] = stateNow.ButtonsNew[i] > 0;

		stateNow.IsTrgDown[i] = stateNow.IsNew[i] && !stateNow.IsOld[i];
		stateNow.IsTrgUp[i] = !stateNow.IsNew[i] && stateNow.IsOld[i];
	}

	// 左右アナログスティックの入力値を反映
	stateNow.AKeyLX = stateNew.AKeyLX;
	stateNow.AKeyLY = stateNew.AKeyLY;
	stateNow.AKeyRX = stateNew.AKeyRX;
	stateNow.AKeyRY = stateNew.AKeyRY;
}

void InputManager::SetMouseFlage(bool isFlag)
{
	// 既に同じモードであれば表示状態だけ合わせて終了
	if (isMouseFlag_ == isFlag)
	{
		SetMouseDisp(isFlag);
		return;
	}

	// モードと移動量を更新
	isMouseFlag_ = isFlag;
	mouseMoveDist_ = AsoUtility::VECTOR2_ZERO;

	// カメラ相対移動モード時は画面中央へ基準座標をリセット、UIポインタモード時は現在座標を再取得
	if (!isMouseFlag_)
	{
		constexpr Vector2 center = Application::HALF_SCREEN_SIZE;
		SetMousePoint(center.x, center.y);
		mousePos_ = center;
	}
	else
	{
		GetMousePoint(&mousePos_.x, &mousePos_.y);
	}

	// DxLib 側へカーソル表示設定を反映
	SetMouseDisp(isMouseFlag_);
}

void InputManager::SetMouseDisp(bool isDisp)
{
	if (isMouseDisp_ == isDisp)return;
	isMouseDisp_ = isDisp;
	SetMouseDispFlag(isMouseDisp_);
}

InputManager::JOYPAD_IN_STATE InputManager::BuildXInputPadState(JOYPAD_NO no)
{
	JOYPAD_IN_STATE ret = JOYPAD_IN_STATE();
	auto x = GetJPadXInputState(no);

	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::TOP)]       = x.Buttons[XINPUT_BUTTON_Y];
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::LEFT)]      = x.Buttons[XINPUT_BUTTON_X];
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::RIGHT)]     = x.Buttons[XINPUT_BUTTON_B];
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::DOWN)]      = x.Buttons[XINPUT_BUTTON_A];
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::START)]     = x.Buttons[XINPUT_BUTTON_START];
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::R_TRIGGER)] = (x.RightTrigger >= XINPUT_TRIGGER_THRESHOLD) ? 255 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::L_TRIGGER)] = (x.LeftTrigger >= XINPUT_TRIGGER_THRESHOLD) ? 255 : 0;

	auto toAxis = [](short raw, bool invert) -> int
	{
		float norm = std::clamp(static_cast<float>(raw) / XINPUT_THUMB_MAX, -1.0f, 1.0f);
		if (invert) norm = -norm;
		return static_cast<int>(norm * AKEY_VAL_MAX);
	};

	ret.AKeyLX = toAxis(x.ThumbLX, false);
	ret.AKeyLY = toAxis(x.ThumbLY, true);
	ret.AKeyRX = toAxis(x.ThumbRX, false);
	ret.AKeyRY = toAxis(x.ThumbRY, true);
	return ret;
}

InputManager::JOYPAD_IN_STATE InputManager::BuildDirectInputPadState(JOYPAD_NO no, JOYPAD_TYPE type)
{
	DINPUT_JOYSTATE d = {};
	if (GetJoypadDirectInputState(static_cast<int>(no), &d) == -1)
	{
		return BuildStandardPadState(no);
	}

	JOYPAD_IN_STATE ret = JOYPAD_IN_STATE();

	switch (type)
	{
	case JOYPAD_TYPE::DUAL_SHOCK_3:
	case JOYPAD_TYPE::DUAL_SHOCK_4:
	case JOYPAD_TYPE::DUAL_SENSE:
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::TOP)]       = d.Buttons[DINPUT_PS_BTN_TRIANGLE];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::LEFT)]      = d.Buttons[DINPUT_PS_BTN_SQUARE];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::RIGHT)]     = d.Buttons[DINPUT_PS_BTN_CIRCLE];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::DOWN)]      = d.Buttons[DINPUT_PS_BTN_CROSS];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::START)]     = d.Buttons[DINPUT_PS_BTN_START];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::R_TRIGGER)] = d.Buttons[DINPUT_PS_BTN_R2];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::L_TRIGGER)] = d.Buttons[DINPUT_PS_BTN_L2];
		ret.AKeyLX = d.X;
		ret.AKeyLY = d.Y;
		ret.AKeyRX = d.Z;
		ret.AKeyRY = d.Rz;
		break;

	case JOYPAD_TYPE::SWITCH_PRO_CTRL:
	case JOYPAD_TYPE::SWITCH_HORI_PAD:
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::TOP)]       = d.Buttons[DINPUT_SWITCH_BTN_X];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::LEFT)]      = d.Buttons[DINPUT_SWITCH_BTN_Y];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::RIGHT)]     = d.Buttons[DINPUT_SWITCH_BTN_A];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::DOWN)]      = d.Buttons[DINPUT_SWITCH_BTN_B];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::START)]     = d.Buttons[DINPUT_SWITCH_BTN_PLUS];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::R_TRIGGER)] = d.Buttons[DINPUT_SWITCH_BTN_ZR];
		ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::L_TRIGGER)] = d.Buttons[DINPUT_SWITCH_BTN_ZL];
		ret.AKeyLX = d.X;
		ret.AKeyLY = d.Y;
		ret.AKeyRX = (d.Rx != 0 || d.Ry != 0) ? d.Rx : d.Z;
		ret.AKeyRY = (d.Rx != 0 || d.Ry != 0) ? d.Ry : d.Rz;
		break;

	default:
		return BuildStandardPadState(no);
	}

	return ret;
}

InputManager::JOYPAD_IN_STATE InputManager::BuildStandardPadState(JOYPAD_NO no) const
{
	JOYPAD_IN_STATE ret = JOYPAD_IN_STATE();
	int inputType = static_cast<int>(no);
	int padInput = GetJoypadInputState(inputType);

	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::DOWN)]      = (padInput & PAD_INPUT_A) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::RIGHT)]     = (padInput & PAD_INPUT_B) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::LEFT)]      = (padInput & PAD_INPUT_X) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::TOP)]       = (padInput & PAD_INPUT_Y) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::L_TRIGGER)] = (padInput & PAD_INPUT_L) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::R_TRIGGER)] = (padInput & PAD_INPUT_R) ? 1 : 0;
	ret.ButtonsNew[static_cast<int>(JOYPAD_BTN::START)]     = (padInput & PAD_INPUT_START) ? 1 : 0;

	GetJoypadAnalogInput(&ret.AKeyLX, &ret.AKeyLY, inputType);
	GetJoypadAnalogInputRight(&ret.AKeyRX, &ret.AKeyRY, inputType);
	return ret;
}

InputManager::JOYPAD_IN_STATE InputManager::GetJPadInputState(JOYPAD_NO no)
{
	if (no == JOYPAD_NO::INPUT_KEY)
	{
		return JOYPAD_IN_STATE();
	}

	JOYPAD_NO padNo = (no == JOYPAD_NO::KEY_PAD1) ? JOYPAD_NO::PAD1 : no;

	// XInput 対応デバイスは XINPUT_STATE から統一的に取得
	if (CheckJoypadXInput(static_cast<int>(padNo)) == TRUE)
	{
		return BuildXInputPadState(padNo);
	}

	// DirectInput デバイスは種別ごとにマッピング（未対応種別は標準パッド入力へフォールバック）
	auto type = GetJPadType(padNo);
	return BuildDirectInputPadState(padNo, type);
}

VECTOR InputManager::GetDirectionXZAKey(int aKeyX, int aKeyY) const
{
	VECTOR ret = { 0.0f, 0.0f, 0.0f };

	// スティックの個々の入力値は、
	// -1000.0f ～ 1000.0f の範囲で返ってくるが、
	// X:1000.0f、Y:1000.0fになることは無い(1000と500くらいが最大)
	
	// スティックの入力値を -1.0 ～ 1.0 に正規化
	float dirX = static_cast<float>(aKeyX) / AKEY_VAL_MAX;
	float dirZ = static_cast<float>(aKeyY) / AKEY_VAL_MAX;

	// ピタゴラスの定理でニュートラル状態からの長さベクトルにする
	// ( 円形のデッドゾーンになる )

	// 平方根により、おおよその最大値が1.0となる
	float len = sqrtf(dirX * dirX + dirZ * dirZ);
	if (len < THRESHOLD)
	{
		// (0.0f, 0.0f, 0.0f)
		return ret;
	}

	// デッドゾーン境界からに再スケーリング(可変デッドゾーン)
	// ( しきい値 0.35 の場合は、 0.0 ～ 0.65 / 0.65 になる )
	float scale = (len - THRESHOLD) / (1.0f - THRESHOLD);
	dirX = (dirX / len) * scale;
	dirZ = (dirZ / len) * scale;

	// Zは前に倒すとマイナス値が返ってくるので反転
	ret = VNorm({ dirX, 0.0f, -dirZ });

	return ret;
}
