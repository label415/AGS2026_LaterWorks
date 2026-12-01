#include <DxLib.h>
#include "ResourceManager.h"
#include "SoundManager.h"

void SoundManager::Add(SOUND_ID soundId, int handle, int volume, bool isBgm)
{
	// 既存エントリの複製ハンドルがあれば先に解放
	auto existing = sounds_.find(soundId);
	if (existing != sounds_.end())
	{
		ReleaseDuplicates(existing->second);
	}

	// サウンド情報を格納
	SoundInfo info;
	info.handle = handle;
	info.volume = volume;
	info.baseFreq = (handle != -1) ? GetFrequencySoundMem(handle) : 0;
	info.speed = 1.0f;
	info.isBgm = isBgm;
	sounds_[soundId] = std::move(info);
}

void SoundManager::Init(void)
{
	// リソース管理から各BGM・SEをロードして登録
	auto& res = ResourceManager::GetInstance();

	// BGM
	Add(SOUND_ID::BGM_TITLE, res.Load(L"BgmTitle").handleId_, BGM_VOLUME, true);
	Add(SOUND_ID::BGM_GAME, res.Load(L"BgmGame").handleId_, BGM_VOLUME, true);

	// プレイヤーSE
	Add(SOUND_ID::PLAYER_WEAPON_SE1, res.Load(L"SePlayerWeapon1").handleId_, SE_VOLUME);
	Add(SOUND_ID::PLAYER_WALK, res.Load(L"SePlayerWake").handleId_, SE_VOLUME);
	Add(SOUND_ID::PLAYER_RUN, res.Load(L"SePlayerRun").handleId_, SE_VOLUME);
	Add(SOUND_ID::PLAYER_HEAL, res.Load(L"SePlayerRecovery").handleId_, SE_VOLUME);
	Add(SOUND_ID::PLAYER_EVASION, res.Load(L"SePlayerEvasion").handleId_, SE_VOLUME);
	Add(SOUND_ID::PLAYER_DAMAGE, res.Load(L"SePlayerDamage").handleId_, SE_VOLUME);

	// エネミーSE
	Add(SOUND_ID::ENEMY_ROAR, res.Load(L"SeEnemyRoar").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_WALK, res.Load(L"SeEnemyWalk").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_BREATH1, res.Load(L"SeEnemyBreath1").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_BREATH2, res.Load(L"SeEnemyBreath2").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_ATTACK, res.Load(L"SeEnemyAttack").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_AIR, res.Load(L"SeEnemyAir").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_AIR_BREATH1, res.Load(L"SeEnemyAirBreath1").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_AIR_BREATH2, res.Load(L"SeEnemyAirBreath2").handleId_, SE_VOLUME);
	Add(SOUND_ID::ENEMY_FALL, res.Load(L"SeEnemyFall").handleId_, SE_VOLUME);
}

void SoundManager::Release(void)
{
	// 全サウンド停止・複製ハンドル解放後に管理マップをクリア
	AllStopSound();
	for (auto& sound : sounds_)
	{
		ReleaseDuplicates(sound.second);
	}
	sounds_.clear();
}

void SoundManager::PlaySoundId(SOUND_ID soundId, bool isLoop)
{
	// 対象サウンドが未登録・無効なら再生しない
	auto it = sounds_.find(soundId);
	if (it == sounds_.end() || it->second.handle == -1)
	{
		return;
	}

	SoundInfo& info = it->second;
	int playHandle = -1;

	// BGMまたはループ再生は多重再生せず、未再生時のみ元ハンドルで再生する
	if (info.isBgm || isLoop)
	{
		bool isPlaying = false;
		ForEachHandle(info, [&isPlaying](int h)
		{
			if (CheckSoundMem(h) == 1) isPlaying = true;
		});
		if (isPlaying)
		{
			return;
		}
		playHandle = info.handle;
	}
	else
	{
		playHandle = AcquireSeHandle(info);
	}

	if (playHandle == -1)
	{
		return;
	}

	ChangeVolumeSoundMem(CalcVolume(info.volume), playHandle);
	if (info.baseFreq > 0)
	{
		SetFrequencySoundMem(static_cast<int>(info.baseFreq * info.speed), playHandle);
	}
	PlaySoundMem(playHandle, isLoop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK);
}

void SoundManager::StopSound(SOUND_ID soundId)
{
	// 対象サウンドが未登録なら処理しない
	auto it = sounds_.find(soundId);
	if (it == sounds_.end())
	{
		return;
	}

	// 再生中のハンドルをすべて停止
	ForEachHandle(it->second, [](int h)
	{
		if (CheckSoundMem(h) == 1)
		{
			StopSoundMem(h);
		}
	});
}

void SoundManager::AllStopSound(void)
{
	// すべてのサウンド（元・複製とも）を停止
	for (const auto& sound : sounds_)
	{
		ForEachHandle(sound.second, [](int h)
		{
			StopSoundMem(h);
		});
	}
}

void SoundManager::AllStopSE(void)
{
	// BGM以外のすべてのSEを停止
	for (const auto& sound : sounds_)
	{
		if (sound.second.isBgm)
		{
			continue;
		}
		ForEachHandle(sound.second, [](int h)
		{
			if (CheckSoundMem(h) == 1)
			{
				StopSoundMem(h);
			}
		});
	}
}

void SoundManager::SetVolume(SOUND_ID id, int volume)
{
	// 対象サウンドが見つかれば全ハンドルの音量を変更
	auto it = sounds_.find(id);
	if (it == sounds_.end() || it->second.handle == -1)
	{
		return;
	}

	it->second.volume = volume;
	int dxVolume = CalcVolume(volume);
	ForEachHandle(it->second, [dxVolume](int h)
	{
		ChangeVolumeSoundMem(dxVolume, h);
	});
}

void SoundManager::SetSpeed(SOUND_ID id, float speed)
{
	// 有効なサウンドハンドルと基準周波数があれば再生速度を変更
	auto it = sounds_.find(id);
	if (it == sounds_.end()
		|| it->second.handle == -1
		|| it->second.baseFreq <= 0)
	{
		return;
	}

	it->second.speed = speed;
	int freq = static_cast<int>(it->second.baseFreq * speed);
	ForEachHandle(it->second, [freq](int h)
	{
		SetFrequencySoundMem(freq, h);
	});
}

void SoundManager::ReleaseDuplicates(SoundInfo& info)
{
	for (int h : info.duplicateHandles)
	{
		if (h != -1)
		{
			DeleteSoundMem(h);
		}
	}
	info.duplicateHandles.clear();
}

int SoundManager::AcquireSeHandle(SoundInfo& info)
{
	if (CheckSoundMem(info.handle) != 1)
	{
		return info.handle;
	}

	for (int h : info.duplicateHandles)
	{
		if (h != -1 && CheckSoundMem(h) != 1)
		{
			return h;
		}
	}

	if ((1 + info.duplicateHandles.size()) < MAX_SE_DUPLICATE)
	{
		int dup = DuplicateSoundMem(info.handle);
		if (dup != -1)
		{
			info.duplicateHandles.push_back(dup);
			return dup;
		}
	}

	// 上限到達時は元ハンドルを止めて最新のSEを鳴らす
	StopSoundMem(info.handle);
	return info.handle;
}
