#pragma once
#include "../third_party/miniaudio.h"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <cmath>
#include <cstdlib>

namespace crown {

class AudioEngine {
public:
    bool init(const std::string& baseDir) {
        base_ = baseDir;
        if (ma_engine_init(nullptr, &engine_) != MA_SUCCESS) {
            ready_ = false;
            return false;
        }
        ready_ = true;
        return true;
    }

    void shutdown() {
        if (!ready_) return;
        stopVoice();
        for (auto& track : tracks_) {
            if (track) ma_sound_uninit(track.get());
            track.reset();
        }
        for (auto& kv : sfxBank_) {
            for (auto& s : kv.second) ma_sound_uninit(s.get());
        }
        sfxBank_.clear();
        ma_engine_uninit(&engine_);
        currentBgm_.clear();
        ready_ = false;
    }

    void stopVoice() {
        if (activeVoice_) ma_sound_stop(activeVoice_);
        activeVoice_ = nullptr;
    }

    void setVolumes(float master, float bgm, float sfx, bool muted) {
        masterVol_ = master;
        bgmVol_ = bgm;
        sfxVol_ = sfx;
        muted_ = muted;
        if (!ready_) return;
        if (muted_ || sfxVol_ <= 0.001f) stopVoice();
        ma_engine_set_volume(&engine_, muted_ ? 0.0f : masterVol_);
        for (auto& track : tracks_) {
            if (track) ma_sound_set_volume(track.get(), bgmVol_ * 0.72f);
        }
    }

    void playBgm(const std::string& trackName) {
        if (!ready_ || trackName == currentBgm_) return;
        const std::string base = base_ + "/bgm/" + trackName;
        auto next = std::make_unique<ma_sound>();
        if (ma_sound_init_from_file(&engine_, (base + ".mp3").c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, next.get()) != MA_SUCCESS &&
            ma_sound_init_from_file(&engine_, (base + ".wav").c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, next.get()) != MA_SUCCESS)
            return;
        ma_sound_set_looping(next.get(), MA_TRUE);
        ma_sound_set_volume(next.get(), bgmVol_ * 0.72f);
        ma_sound_set_fade_in_milliseconds(next.get(), 0, 1, 800);
        if (ma_sound_start(next.get()) != MA_SUCCESS) {
            ma_sound_uninit(next.get());
            return;
        }
        if (tracks_[1]) ma_sound_uninit(tracks_[1].get());
        tracks_[1] = std::move(tracks_[0]);
        if (tracks_[1]) ma_sound_stop_with_fade_in_milliseconds(tracks_[1].get(), 600);
        tracks_[0] = std::move(next);
        currentBgm_ = trackName;
    }

    void playSfx(const std::string& name, float volScale = 1.0f, float pitchJitter = 0.05f) {
        playSfxAt(name, 0.0f, volScale, pitchJitter);
    }

    void playSfxAt(const std::string& name, float pan, float volScale = 1.0f, float pitchJitter = 0.07f) {
        if (!ready_ || muted_ || sfxVol_ <= 0.001f || name.empty() || volScale <= 0.02f) return;
        const bool isVoice = name.starts_with("moe_");
        const bool battleCall = name.starts_with("moe_hit_") || name.starts_with("moe_wild_");
        // Commands interrupt earlier speech. A combat cry must never interrupt a command.
        if (battleCall && activeVoice_ && ma_sound_is_playing(activeVoice_)) return;
        auto& pool = sfxBank_[name];
        if (pool.empty()) {
            int voices = isVoice ? 1 : 6;
            std::string path = base_ + "/sfx/" + name + ".wav";
            for (int i = 0; i < voices; ++i) {
                auto snd = std::make_unique<ma_sound>();
                if (ma_sound_init_from_file(&engine_, path.c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, snd.get()) == MA_SUCCESS) {
                    pool.push_back(std::move(snd));
                } else {
                    break;
                }
            }
        }
        if (pool.empty()) return;
        if (isVoice) stopVoice();
        ma_sound* chosen = pool[0].get();
        for (auto& s : pool) {
            if (!ma_sound_is_playing(s.get())) { chosen = s.get(); break; }
        }
        ma_sound_seek_to_pcm_frame(chosen, 0);
        float jit = isVoice ? 1.0f : 1.0f + (((float)(std::rand() % 200) / 100.0f) - 1.0f) * pitchJitter;
        ma_sound_set_pitch(chosen, jit);
        ma_sound_set_pan(chosen, std::max(-0.85f, std::min(0.85f, pan)));
        ma_sound_set_volume(chosen, sfxVol_ * volScale * (isVoice ? 1.18f : 1.0f));
        if (ma_sound_start(chosen) == MA_SUCCESS && isVoice) activeVoice_ = chosen;
    }

private:
    bool ready_ = false;
    bool muted_ = false;
    float masterVol_ = 0.85f;
    float bgmVol_ = 0.55f;
    float sfxVol_ = 0.85f;
    std::string base_;
    std::string currentBgm_;
    ma_engine engine_{};
    std::unique_ptr<ma_sound> tracks_[2];
    ma_sound* activeVoice_ = nullptr; // owned by sfxBank_, reset before the bank is cleared
    std::unordered_map<std::string, std::vector<std::unique_ptr<ma_sound>>> sfxBank_;
};

} // namespace crown
