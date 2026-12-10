#pragma once

namespace Dict
{

struct Animation;

enum class AnimationRangeMode
{
    None,
    Hold,
    Loop,
};

class AnimationPlayer
{
public:
    void Play(const Animation* animation, bool isLoop = true);

    void Stop();
    void Pause();
    void Resume();

    void Update(float deltaTime);

// 外部入出力

    // セッター
    void SetPlaybackSpeed(float playbackSpeed) { playbackSpeed_ = playbackSpeed; }
    void SetCurrentTime(float time);
    void SetPlaybackRange(float startTime, float endTime, AnimationRangeMode mode);
    void ClearPlaybackRange();
    void ReleasePlaybackRange();

	// ゲッター
    const Animation* GetCurrentAnimation() const { return currentAnimation_; };
    const float GetCurrentTime() const { return currentTime_; };
    const float GetPlaybackSpeed() const { return playbackSpeed_; };

    const bool GetIsPlaying() const { return isPlaying_; };
    const bool GetIsPaused() const { return isPaused_; };
    const bool GetIsLoop() const { return isLoop_; };
    const bool GetIsFinished() const { return isFinished_; };

private:
    const Animation* currentAnimation_ = nullptr;

    float currentTime_ = 0.0f;
    float playbackSpeed_ = 1.0f;

    bool isPlaying_ = false;
    bool isPaused_ = false;
    bool isLoop_ = true;
    bool isFinished_ = false;

    float playbackRangeStart_ = 0.0f;
    float playbackRangeEnd_ = 0.0f;
    AnimationRangeMode playbackRangeMode_ = AnimationRangeMode::None;
    bool isRangeHolding_ = false;
};

} // namespace Dict
