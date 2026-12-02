#pragma once
#include <map>
#include <vector>
#include "../../Template/Singleton.h"

class SoundManager : public Singleton<SoundManager>
{
    friend class Singleton<SoundManager>;
public:

    // サウンドの種類を定義するenum
    enum class SOUND_ID
    {
        BGM_TITLE,
        BGM_GAME,

        PLAYER_WEAPON_SE1,
        PLAYER_WEAPON_SE2,
        PLAYER_WALK,
        PLAYER_RUN,
        PLAYER_HEAL,
        PLAYER_EVASION,
        PLAYER_DAMAGE,

        ENEMY_ROAR,
        ENEMY_WALK,
        ENEMY_BREATH1,
        ENEMY_BREATH2,
        ENEMY_ATTACK,
        ENEMY_AIR,
        ENEMY_AIR_BREATH1,
        ENEMY_AIR_BREATH2,
        ENEMY_FALL,
        MAX,
    };

    // ユーザーが指定する最大音量
    static constexpr int MAX_VOLUME_VALUE = 100;
    // DxLib内部で扱われる最大音量
    static constexpr int DX_LIB_MAX_VOLUME = 255;
    // 共通BGM音量
    static constexpr int BGM_VOLUME = 40;
    // 共通SE音量
    static constexpr int SE_VOLUME = 50;
    // 同一SEの最大同時再生数（元ハンドル＋複製ハンドル）
    static constexpr size_t MAX_SE_DUPLICATE = 8;

    // 初期化
    void Init(void);

	// 解放
    void Release(void);

    // サウンド登録
    void Add(SOUND_ID soundId, int handle, int volume, bool isBgm = false);

	// サウンド再生
    void PlaySoundId(SOUND_ID soundId, bool isLoop = false);

	// サウンド停止
    void StopSound(SOUND_ID soundId);

	// 全てのサウンド停止
    void AllStopSound(void);

	// 全てのBGM停止
    void AllStopSE(void);

	// サウンドの音量を設定する
    void SetVolume(SOUND_ID id, int volume);

	// サウンドの再生速度を設定する
    void SetSpeed(SOUND_ID id, float speed);

private:

    // サウンド管理データ
    struct SoundInfo
    {
        int handle = -1;
        std::vector<int> duplicateHandles;
        int volume = 0;
        int baseFreq = 0;
        float speed = 1.0f;
        bool isBgm = false;
    };

    // コンストラクタ
    SoundManager(void) = default;

    // コピーコンストラクタ
    SoundManager(const SoundManager& instance) = delete;

    // デストラクタ
    ~SoundManager(void) override = default;

    // サウンドIDごとの管理マップ
    std::map<SOUND_ID, SoundInfo> sounds_;

    // サウンドが持つ全ハンドル（元＋複製）へ処理を実行
    template <typename Func>
    void ForEachHandle(const SoundInfo& info, Func&& func) const
    {
        if (info.handle != -1) func(info.handle);
        for (int h : info.duplicateHandles)
        {
            if (h != -1) func(h);
        }
    }

    // 複製済みサウンドハンドルのみを解放（元ハンドルはResourceManager管理）
    void ReleaseDuplicates(SoundInfo& info);

    // ワンショットSE用の再生可能ハンドルを取得（必要に応じて上限まで複製）
    int AcquireSeHandle(SoundInfo& info);

    // 0-100の値をDxLib用の0-255に変換する内部関数
    int CalcVolume(int volume) const {
        return (DX_LIB_MAX_VOLUME * volume) / MAX_VOLUME_VALUE;
    }

};