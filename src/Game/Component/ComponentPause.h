//---------------------------------------------------------------------------
//! @file   ComponentPause.h
//! @brief  Pause menu component(ポーズメニューコンポーネント)
//---------------------------------------------------------------------------
#pragma once
#include <System/Component/Component.h>

class ComponentPause : public Component
{
public:
    BP_COMPONENT_DECL(ComponentPause, u8"Pause");

    void Init() override;
    void Update() override;
    void PostDraw() override;
    void Exit() override;
    void GUI() override;

    void SetPaused(bool paused);

    bool IsPaused() const { return isPaused_; }

private:
    enum class PauseOption
    {
        Resume = 0,
        Volume,
        Restart,
        ReturnToTitle,
        Count,
    };

    void UpdatePauseMenu();
    void DrawPauseMenu();
    void ApplyVolume();

    bool isPaused_       = false;
    int  pauseSelection_ = 0;

    static inline int volumePercent_ = 80;

    CEREAL_SAVELOAD(arc, ver) { arc(CEREAL_NVP(isPaused_), CEREAL_NVP(pauseSelection_)); }
};
