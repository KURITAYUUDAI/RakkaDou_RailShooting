#include "AnimationPlayer.h"
#include "AnimationUtility.h"

namespace Dict
{

void AnimationPlayer::Play(const Animation* animation, bool isLoop)
{
    currentAnimation_ = animation;
    currentTime_ = 0.0f;

    isLoop_ = isLoop;
    isPaused_ = false;
    isFinished_ = false;
    isPlaying_ = currentAnimation_ != nullptr;
    playbackRangeStart_ = 0.0f;
    playbackRangeEnd_ = 0.0f;
    playbackRangeMode_ = AnimationRangeMode::None;
    isRangeHolding_ = false;
}

void AnimationPlayer::Update(float deltaTime)
{
    if (!isPlaying_ || isPaused_ || currentAnimation_ == nullptr) 
    {
        return;
    }

    const float duration = currentAnimation_->duration;

    if (duration <= 0.0f) 
    {
        currentTime_ = 0.0f;
        isPlaying_ = false;
        isFinished_ = true;
        return;
    }

    currentTime_ += deltaTime * playbackSpeed_;

    if (playbackRangeMode_ != AnimationRangeMode::None &&
        currentTime_ >= playbackRangeEnd_)
    {
        if (playbackRangeMode_ == AnimationRangeMode::Loop)
        {
            const float rangeLength = playbackRangeEnd_ - playbackRangeStart_;
            if (rangeLength > 0.0f)
            {
                currentTime_ = playbackRangeStart_ +
                    std::fmod(currentTime_ - playbackRangeStart_, rangeLength);
            }
        }
        else
        {
            currentTime_ = playbackRangeEnd_;
            isPaused_ = true;
            isRangeHolding_ = true;
        }
        return;
    }

    if (isLoop_) 
    {
        currentTime_ = std::fmod(currentTime_, duration);

        if (currentTime_ < 0.0f) 
        {
            currentTime_ += duration;
        }
    } 
    else if (currentTime_ >= duration) 
    {
        currentTime_ = duration;
        isPlaying_ = false;
        isFinished_ = true;
    } 
    else if (currentTime_ < 0.0f) 
    {
        currentTime_ = 0.0f;
        isPlaying_ = false;
        isFinished_ = true;
    }
}

void AnimationPlayer::Stop()
{
    currentTime_ = 0.0f;
    isPlaying_ = false;
    isPaused_ = false;
    isFinished_ = false;
    playbackRangeMode_ = AnimationRangeMode::None;
    isRangeHolding_ = false;
}

void AnimationPlayer::Pause()
{
    if (isPlaying_) 
    {
        isPaused_ = true;
    }
}

void AnimationPlayer::Resume()
{
    if (currentAnimation_ != nullptr && !isFinished_) 
    {
        isPlaying_ = true;
        isPaused_ = false;
    }
}

void AnimationPlayer::SetCurrentTime(float time)
{
    if (currentAnimation_ == nullptr || currentAnimation_->duration <= 0.0f) 
    {
        currentTime_ = 0.0f;
        return;
    }

    const float duration = currentAnimation_->duration;

    if (isLoop_) 
    {
        currentTime_ = std::fmod(time, duration);

        if (currentTime_ < 0.0f) 
        {
            currentTime_ += duration;
        }
    } 
    else 
    {
        currentTime_ = std::clamp(time, 0.0f, duration);
    }
}

void AnimationPlayer::SetPlaybackRange(
    float startTime, float endTime, AnimationRangeMode mode)
{
    if (currentAnimation_ == nullptr || mode == AnimationRangeMode::None)
    {
        ClearPlaybackRange();
        return;
    }

    const float duration = currentAnimation_->duration;
    playbackRangeStart_ = std::clamp(startTime, 0.0f, duration);
    playbackRangeEnd_ = std::clamp(endTime, playbackRangeStart_, duration);
    playbackRangeMode_ = playbackRangeEnd_ > playbackRangeStart_
        ? mode
        : AnimationRangeMode::None;
    isRangeHolding_ = false;
}

void AnimationPlayer::ClearPlaybackRange()
{
    const bool shouldResume = isRangeHolding_;
    playbackRangeMode_ = AnimationRangeMode::None;
    isRangeHolding_ = false;
    if (shouldResume)
    {
        Resume();
    }
}

void AnimationPlayer::ReleasePlaybackRange()
{
    if (playbackRangeMode_ == AnimationRangeMode::None)
    {
        return;
    }

    currentTime_ = playbackRangeEnd_;
    playbackRangeMode_ = AnimationRangeMode::None;
    isRangeHolding_ = false;
    Resume();
}

} // namespace Dict
