#include "Game/Component/ComponentSpecialAction.h"
#include "Game/Component/ComponentMatch.h"

void ComponentSpecialAction::Init()
{
    Super::Init();

    gauge_    = startGauge_;
    isActive_ = false;
}

void ComponentSpecialAction::Update()
{
    Super::Update();

    bool canAct = ComponentMatch::CanAct(GetOwner());

    // Check Q key input when gauge is full and character can act (行動可能かつゲージが満タンの時にQキー入力を確認)
    if(canAct && Input::IsKeyDown(KEY_INPUT_Q) && IsReady()) {
        Activate();
    }

    if(isActive_) {
        // Drain gauge while active (発動中はゲージを少しずつ削る)
        float drainSpeed  = (duration_ > 0.0f) ? (maxGauge_ / duration_) : maxGauge_;
        gauge_           -= drainSpeed * GetDeltaTime();

        // End effect when gauge reaches 0 (ゲージが0になったら効果解除)
        if(gauge_ <= 0.0f) {
            gauge_    = 0.0f;
            isActive_ = false;
        }
    }
    else if(canAct && gauge_ < maxGauge_) {
        // Charge gauge over time during match (非発動中で試合中なら時間経過でゲージを溜める)
        float chargeSpeed = (chargeTime_ > 0.0f) ? (maxGauge_ / chargeTime_) : maxGauge_;
        AddGauge(chargeSpeed * GetDeltaTime());
    }
}

ComponentSpecialActionPtr ComponentSpecialAction::SetType(SpecialActionType type)
{
    type_ = type;
    return std::dynamic_pointer_cast<ComponentSpecialAction>(shared_from_this());
}

ComponentSpecialActionPtr ComponentSpecialAction::SetDuration(float seconds)
{
    duration_ = seconds < 0.1f ? 0.1f : seconds;
    return std::dynamic_pointer_cast<ComponentSpecialAction>(shared_from_this());
}

ComponentSpecialActionPtr ComponentSpecialAction::SetChargeTime(float seconds)
{
    chargeTime_ = seconds < 0.1f ? 0.1f : seconds;
    return std::dynamic_pointer_cast<ComponentSpecialAction>(shared_from_this());
}

ComponentSpecialActionPtr ComponentSpecialAction::SetSpeedMultiplier(float multiplier)
{
    speedMultiplier_ = multiplier < 1.0f ? 1.0f : multiplier;
    return std::dynamic_pointer_cast<ComponentSpecialAction>(shared_from_this());
}

void ComponentSpecialAction::AddGauge(float amount)
{
    if(isActive_ || amount <= 0.0f)
        return;

    gauge_ += amount;
    if(gauge_ > maxGauge_)
        gauge_ = maxGauge_;
}

void ComponentSpecialAction::AddChargeSeconds(float seconds)
{
    if(seconds <= 0.0f || chargeTime_ <= 0.0f)
        return;

    float amount = (maxGauge_ / chargeTime_) * seconds;
    AddGauge(amount);
}

bool ComponentSpecialAction::Activate()
{
    if(!IsReady())
        return false;

    isActive_ = true;
    return true;
}

void ComponentSpecialAction::GUI()
{
    __super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode("SpecialAction")) {
            bool enable = GetStatus(StatusBit::Enable);
            if(ImGui::Checkbox(u8"有効", &enable))
                SetStatus(StatusBit::Enable, enable);

            const char* modeName = (type_ == SpecialActionType::Invincible) ? "Invincible (無敵)" : "SpeedLift (加速+即時持上)";
            ImGui::Text("Mode  : %s", modeName);
            ImGui::Text("State : %s", isActive_ ? "ACTIVE (発動中)" : (IsReady() ? "READY (発動可能)" : "CHARGING"));
            ImGui::ProgressBar(GetGaugeRatio(), ImVec2(0.0f, 0.0f));

            ImGui::DragFloat(u8"現在ゲージ", &gauge_, 0.01f, 0.0f, maxGauge_);
            ImGui::DragFloat(u8"初期ゲージ", &startGauge_, 0.05f, 0.0f, maxGauge_);
            ImGui::DragFloat(u8"チャージ時間(秒)", &chargeTime_, 0.5f, 0.1f, 120.0f);
            ImGui::DragFloat(u8"持続時間(秒)", &duration_, 0.1f, 0.1f, 30.0f);
            if(type_ == SpecialActionType::SpeedLift) {
                ImGui::DragFloat(u8"速度倍率", &speedMultiplier_, 0.05f, 1.0f, 5.0f);
            }

            if(ImGui::Button(u8"ゲージ満タン"))
                FillGauge();
            ImGui::SameLine();
            if(ImGui::Button(u8"発動"))
                Activate();

            if(ImGui::Button(u8"削除"))
                GetOwner()->RemoveComponent(shared_from_this());

            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentSpecialAction)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentSpecialAction)
