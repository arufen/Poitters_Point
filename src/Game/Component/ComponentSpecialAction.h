#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentSpecialAction);

// Special action type (スペシャルアクションの種類)
enum class SpecialActionType
{
    Invincible,    // SALARYMAN: Invincible for 5s (サラリーマン：無敵)
    SpeedLift,     // CVS: Faster move speed + instant lift (バイト：移動速度UP＋即時持ち上げ)
};

class ComponentSpecialAction : public Component
{
public:
    BP_COMPONENT_DECL(ComponentSpecialAction, u8"スペシャルアクション");

    void Init() override;
    void Update() override;
    void GUI() override;

    // Set special action type (スペシャルアクションの種類を設定)
    ComponentSpecialActionPtr SetType(SpecialActionType type);

    // Set duration in seconds (持続時間を秒で設定)
    ComponentSpecialActionPtr SetDuration(float seconds);

    // Set seconds needed to charge from 0 to full (0から満タンまでにかかる秒数を設定)
    ComponentSpecialActionPtr SetChargeTime(float seconds);

    // Set speed multiplier for SpeedLift mode (SpeedLift時の移動速度倍率を設定)
    ComponentSpecialActionPtr SetSpeedMultiplier(float multiplier);

    // Add gauge amount, 0.0 to 1.0 (ゲージを加算する。0.0〜1.0)
    void AddGauge(float amount);

    // Add gauge equivalent to given seconds of charging (指定した秒数分のゲージを加算する)
    void AddChargeSeconds(float seconds);

    // Fill gauge to 100% immediately (ゲージを即座に満タンにする)
    void FillGauge() { gauge_ = maxGauge_; }

    // Activate special action if gauge is full (ゲージが満タンなら発動する)
    bool Activate();

    // Check if currently active (現在スペシャル発動中かどうか)
    bool IsActive() const { return isActive_; }

    // Check specific active effects (各効果が有効かどうか)
    bool IsInvincible() const { return isActive_ && type_ == SpecialActionType::Invincible; }
    bool IsSpeedLiftActive() const { return isActive_ && type_ == SpecialActionType::SpeedLift; }

    // Get current speed multiplier from special action (スペシャルによる速度倍率。非発動時は1.0)
    float GetSpeedMultiplier() const { return IsSpeedLiftActive() ? speedMultiplier_ : 1.0f; }

    // Check if gauge is full and ready to use (ゲージが満タンで使用可能か)
    bool IsReady() const { return !isActive_ && gauge_ >= maxGauge_; }

    // Gauge ratio from 0.0 to 1.0, good for UI gauge bar (ゲージの割合 0.0〜1.0。UI表示用)
    float GetGaugeRatio() const { return maxGauge_ > 0.0f ? gauge_ / maxGauge_ : 0.0f; }

private:
    SpecialActionType type_            = SpecialActionType::Invincible;
    float             gauge_           = 0.5f;     // Current gauge (現在のゲージ量)
    float             maxGauge_        = 1.0f;     // Max gauge (最大ゲージ量: 1.0 = 100%)
    float             startGauge_      = 0.5f;     // Initial gauge at start (開始時のゲージ量: 0.5 = 50%)
    float             chargeTime_      = 20.0f;    // Seconds to charge from 0 to full (0から満タンになるまでの秒数)
    float             duration_        = 5.0f;     // Seconds to drain full gauge (満タンから空になるまでの秒数)
    float             speedMultiplier_ = 1.5f;     // Speed multiplier during SpeedLift (発動中の速度倍率: 1.5 = 1.5倍)

    bool isActive_ = false;    // True while special action is active (発動中フラグ)

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{
    CEREAL_SAVELOAD(arc, ver)
    {
        arc(CEREAL_NVP(maxGauge_), CEREAL_NVP(startGauge_), CEREAL_NVP(chargeTime_), CEREAL_NVP(duration_), CEREAL_NVP(speedMultiplier_));

        arc(cereal::make_nvp("Component", cereal::base_class<Component>(this)));
    }
};

CEREAL_CLASS_VERSION(ComponentSpecialAction, 3);
