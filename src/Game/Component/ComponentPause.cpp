#include "Game/Component/ComponentPause.h"
#include "Game/MainStage.h"
#include "Game/Title.h"
#include <algorithm>

void ComponentPause::Init()
{
    Super::Init();

    isPaused_       = false;
    pauseSelection_ = 0;

    if(auto owner = GetOwner()) {
        owner->SetStatus(::Object::StatusBit::DisablePause, true);
    }
}

void ComponentPause::Exit()
{
    if(isPaused_) {
        SetPaused(false);
    }

    Super::Exit();
}

void ComponentPause::SetPaused(bool paused)
{
    if(isPaused_ == paused) {
        return;
    }

    isPaused_       = paused;
    pauseSelection_ = 0;

    if(auto scene = Scene::GetCurrentScene()) {
        for(auto& obj : scene->GetObjectPtrVec()) {
            if(!obj) {
                continue;
            }
            if(obj->GetStatus(::Object::StatusBit::DisablePause)) {
                continue;
            }
            obj->SetStatus(::Object::StatusBit::NoUpdate, paused);
        }
    }
}
void ComponentPause::Update()
{
    Super::Update();

    if(Input::IsKeyDown(KEY_INPUT_ESCAPE) || Input::IsKeyDown(KEY_INPUT_P)) {
        SetPaused(!isPaused_);
        return;
    }

    if(isPaused_) {
        UpdatePauseMenu();
    }
}

void ComponentPause::PostDraw()
{
    Super::PostDraw();

    if(isPaused_) {
        DrawPauseMenu();
    }
}
void ComponentPause::ApplyVolume()
{
    // Convert 0–100% to DxLib's 0–255 volume scale
    const int dxVolume = (volumePercent_ * 255) / 100;
}

void ComponentPause::UpdatePauseMenu()
{
    const int optionCount = static_cast<int>(PauseOption::Count);

    if(Input::IsKeyDown(KEY_INPUT_UP)) {
        pauseSelection_ = (pauseSelection_ - 1 + optionCount) % optionCount;
    }
    if(Input::IsKeyDown(KEY_INPUT_DOWN)) {
        pauseSelection_ = (pauseSelection_ + 1) % optionCount;
    }
    if(static_cast<PauseOption>(pauseSelection_) == PauseOption::Volume) {
        if(Input::IsKeyDown(KEY_INPUT_LEFT)) {
            volumePercent_ = std::clamp(volumePercent_ - 10, 0, 100);
            ApplyVolume();
        }
        if(Input::IsKeyDown(KEY_INPUT_RIGHT)) {
            volumePercent_ = std::clamp(volumePercent_ + 10, 0, 100);
            ApplyVolume();
        }
    }
    if(Input::IsKeyDown(KEY_INPUT_RETURN) || Input::IsKeyDown(KEY_INPUT_SPACE)) {
        using PoittersPoint::PoittersPoint_MainStage;
        using PoittersPoint::Title;

        switch(static_cast<PauseOption>(pauseSelection_)) {
        case PauseOption::Resume:
            SetPaused(false);
            break;
        case PauseOption::Volume:
            volumePercent_ = (volumePercent_ >= 100) ? 0 : (volumePercent_ + 10);
            ApplyVolume();
            break;
        case PauseOption::Restart:
            SetPaused(false);
            Scene::ReleaseScene(Scene::GetScene<PoittersPoint_MainStage>());
            Scene::Change(Scene::GetScene<PoittersPoint_MainStage>());
            break;

        case PauseOption::ReturnToTitle:
            SetPaused(false);
            Scene::ReleaseScene(Scene::GetScene<PoittersPoint_MainStage>());
            Scene::Change(Scene::GetScene<Title>());
            break;

        default:
            break;
        }
    }
}

void ComponentPause::DrawPauseMenu()
{
    if(!isPaused_) {
        return;
    }

    const int prevFontSize = GetFontSize();

    const int w = WINDOW_W;
    const int h = WINDOW_H;

    // 1. Darken the gameplay screen behind the menu
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
    DrawBox(0, 0, w, h, GetColor(0, 0, 0), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // 2. Center panel (slightly taller to fit 4 options)
    const int panelW = 440;
    const int panelH = 365;
    const int px0    = (w - panelW) / 2;
    const int py0    = (h - panelH) / 2;
    const int px1    = px0 + panelW;
    const int py1    = py0 + panelH;

    const unsigned int navy     = GetColor(12, 18, 45);
    const unsigned int gold     = GetColor(255, 215, 0);
    const unsigned int paleGold = GetColor(255, 240, 170);
    const unsigned int white    = GetColor(255, 255, 255);
    const unsigned int gray     = GetColor(170, 175, 190);
    const unsigned int black    = GetColor(0, 0, 0);

    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 235);
    DrawRoundRect(px0, py0, px1, py1, 12, 12, navy, TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // Double gold border
    DrawRoundRect(px0, py0, px1, py1, 12, 12, gold, FALSE);
    DrawRoundRect(px0 + 1, py0 + 1, px1 - 1, py1 - 1, 12, 12, gold, FALSE);
    DrawRoundRect(px0 + 5, py0 + 5, px1 - 5, py1 - 5, 9, 9, paleGold, FALSE);

    // 3. Header ("PAUSED") + divider line
    SetFontSize(32);
    const char* titleText = "PAUSED";
    const int   titleW    = GetDrawFormatStringWidth(titleText);
    const int   titleX    = px0 + (panelW - titleW) / 2;
    const int   titleY    = py0 + 24;
    DrawFormatString(titleX + 2, titleY + 2, black, titleText);
    DrawFormatString(titleX, titleY, gold, titleText);

    DrawLine(px0 + 36, py0 + 68, px1 - 36, py0 + 68, gold);

    // 4. Menu Options
    const char* labels[] = {"RESUME", "VOLUME", "RESTART", "RETURN TO TITLE"};

    SetFontSize(22);
    const int startY  = py0 + 96;
    const int spacing = 58;

    for(int i = 0; i < static_cast<int>(PauseOption::Count); ++i) {
        const bool selected = (i == pauseSelection_);
        const int  itemY    = startY + i * spacing;
        const auto opt      = static_cast<PauseOption>(i);

        const int barX0 = px0 + 36;
        const int barY0 = itemY - 10;
        const int barX1 = px1 - 36;
        const int barY1 = itemY + 32;

        if(selected) {
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, 90);
            DrawRoundRect(barX0, barY0, barX1, barY1, 6, 6, gold, TRUE);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            DrawRoundRect(barX0, barY0, barX1, barY1, 6, 6, paleGold, FALSE);

            const float cy = static_cast<float>(itemY + 11);
            const float lx = static_cast<float>(barX0 + 14);
            const float rx = static_cast<float>(barX1 - 14);
            DrawTriangleAA(lx, cy - 6.0f, lx, cy + 6.0f, lx + 9.0f, cy, gold, TRUE);
            DrawTriangleAA(rx, cy - 6.0f, rx, cy + 6.0f, rx - 9.0f, cy, gold, TRUE);
        }

        const unsigned int textColor = selected ? white : gray;

        if(opt == PauseOption::Volume) {
            // Left-aligned "VOLUME" label + slider bar + percentage
            const int textX = barX0 + 32;
            DrawFormatString(textX + 1, itemY + 2, black, "VOLUME");
            DrawFormatString(textX, itemY, textColor, "VOLUME");

            // Slider bar
            const int gaugeX0 = textX + 105;
            const int gaugeW  = 115;
            const int gaugeY0 = itemY + 5;
            const int gaugeY1 = itemY + 17;
            const int fillW   = (gaugeW * volumePercent_) / 100;

            DrawBox(gaugeX0, gaugeY0, gaugeX0 + gaugeW, gaugeY1, GetColor(30, 38, 70), TRUE);
            if(fillW > 0) {
                DrawBox(gaugeX0, gaugeY0, gaugeX0 + fillW, gaugeY1, selected ? gold : paleGold, TRUE);
            }
            DrawBox(gaugeX0, gaugeY0, gaugeX0 + gaugeW, gaugeY1, paleGold, FALSE);

            // Percentage text (e.g. "80%")
            const int pctX = gaugeX0 + gaugeW + 10;
            DrawFormatString(pctX + 1, itemY + 2, black, "%d%%", volumePercent_);
            DrawFormatString(pctX, itemY, textColor, "%d%%", volumePercent_);
        }
        else {
            const int labelW = GetDrawFormatStringWidth(labels[i]);
            const int labelX = px0 + (panelW - labelW) / 2;
            DrawFormatString(labelX + 1, itemY + 2, black, labels[i]);
            DrawFormatString(labelX, itemY, textColor, labels[i]);
        }
    }

    // Restore global font size so HP bars stay the right size after unpausing
    SetFontSize(prevFontSize);
}

void ComponentPause::GUI()
{
    __super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode("Pause")) {
            ImGui::Text("Paused: %s", isPaused_ ? "true" : "false");
            if(ImGui::Button(isPaused_ ? "Resume" : "Pause")) {
                SetPaused(!isPaused_);
            }
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentPause)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentPause)
