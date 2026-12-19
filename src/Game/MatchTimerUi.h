//---------------------------------------------------------------------------//
//!	@file	MatchTimerUi.h
//! @brief	Match timer UI at the top center of the screen(画面の上の真ん中に出す試合タイマーのUI)
//!         Navy panel with a gold frame, same look as the menus (UiCommon.h).
//!         Only draws: the match itself (ComponentMatch) owns the time.
//!         (メニューと同じ紺×金のパネル。描くだけで、時間はComponentMatchが持つ)
//---------------------------------------------------------------------------//
#pragma once
#include "UiCommon.h"
#include <cmath>
#include <cstdio>

namespace PoittersPoint::Ui {

class MatchTimer
{
public:
    //What the timer should show this frame(このフレームでタイマーに出すもの)
    struct State
    {
        float timeLeft  = 0.0f;     //Seconds left(残り秒数)
        float totalTime = 1.0f;     //Match length, for the bar(試合の長さ。バー用)
        float warnTime  = 10.0f;    //Turns red below this(この秒数より下で赤くなる)
        float appear    = 1.0f;     //0..1 slide in from the top(0～1。上からすべり込む)
        bool  running   = false;    //Timer is counting down(カウントダウン中か)
    };

    //Make the fonts. Call once(フォントを作る。1回だけ呼ぶ)
    void Init()
    {
        Exit();
        fontLabel_ = CreateFontToHandle(nullptr, 16, 6, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
        fontTime_  = CreateFontToHandle(nullptr, 44, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 3);
    }

    //Delete the fonts(フォントを消す)
    void Exit()
    {
        for(int* font : {&fontLabel_, &fontTime_}) {
            if(*font != -1) {
                DeleteFontToHandle(*font);
                *font = -1;
            }
        }
    }

    //Draw at the top center. screenW: screen width(上の真ん中に描く。screenW：画面の幅)
    void Draw(const State& s, int screenW) const
    {
        if(fontTime_ == -1 || s.appear <= 0.0f)
            return;

        const float timeLeft = std::max(s.timeLeft, 0.0f);
        const int   total    = static_cast<int>(std::ceil(timeLeft));
        const bool  warning  = s.running && timeLeft <= s.warnTime;
        const float ratio    = s.totalTime > 0.0f ? Clamp01(timeLeft / s.totalTime) : 0.0f;

        //Seconds since the number last changed, 0..1 (for the "tick" pulse)(数字が変わってからの秒数0～1。「チク」の脈動用)
        const float sinceTick = static_cast<float>(total) - timeLeft;

        //Panel: slides down from above the screen(パネル：画面の上から下りてくる)
        const int w  = 220;
        const int h  = 92;
        const int x  = (screenW - w) / 2;
        const int y0 = 14;
        const int y  = y0 - static_cast<int>((1.0f - s.appear) * (h + y0 + 10));

        const float alpha = Clamp01(s.appear * 1.5f);

        //Shadow + body(影と本体)
        SetAlpha(alpha * 0.35f);
        DrawRoundRect(x + 4, y + 5, x + w + 4, y + h + 5, 12, 12, GetColor(0, 0, 0), TRUE);
        for(int i = 0; i < 6; i++) {
            const int ya = y + h * i / 6;
            const int yb = y + h * (i + 1) / 6;
            SetAlpha(alpha * 0.85f);
            DrawBox(x + 2, ya, x + w - 2, yb, LerpColor(GetColor(26, 34, 70), GetColor(10, 14, 34), i / 5.0f), TRUE);
        }

        //Frame: gold, red and blinking in the last seconds(枠：金。残り数秒は赤く点滅)
        unsigned int frameColor = COLOR_GOLD;
        if(warning) {
            const float blink = 0.5f + 0.5f * std::cos(sinceTick * 2.0f * 3.14159265f);
            frameColor        = LerpColor(GetColor(255, 60, 60), GetColor(255, 170, 170), blink);
        }
        SetAlpha(alpha);
        DrawRoundRect(x, y, x + w, y + h, 12, 12, frameColor, FALSE);
        SetAlpha(alpha * 0.45f);
        DrawRoundRect(x + 4, y + 4, x + w - 4, y + h - 4, 9, 9, frameColor, FALSE);

        //"TIME" label with small diamonds(「TIME」と小さなひし形)
        SetAlpha(alpha);
        const char* label  = "TIME";
        const int   labelW = TextWidth(label, fontLabel_);
        const int   labelY = y + 8;
        const float cy     = static_cast<float>(labelY + GetFontSizeToHandle(fontLabel_) / 2);
        DrawStringToHandle(x + (w - labelW) / 2, labelY, label, COLOR_PALE_GOLD, fontLabel_, COLOR_EDGE);
        DrawDiamond(static_cast<float>(x + (w - labelW) / 2 - 14), cy, 4.0f, COLOR_GOLD);
        DrawDiamond(static_cast<float>(x + (w + labelW) / 2 + 14), cy, 4.0f, COLOR_GOLD);

        //mm:ss, pops a little on every second while in the warning time(mm:ss。警告時間中は1秒ごとに少し跳ねる)
        char text[16];
        std::snprintf(text, sizeof(text), "%02d:%02d", total / 60, total % 60);

        float scale = 1.0f;
        if(warning)
            scale += 0.25f * (1.0f - EaseOutCubic(sinceTick * 4.0f));

        const unsigned int timeColor = warning ? GetColor(255, 70, 70) : COLOR_WHITE;
        const int          fontH     = GetFontSizeToHandle(fontTime_);
        const int          textW     = static_cast<int>(TextWidth(text, fontTime_) * scale);
        const int          textX     = x + (w - textW) / 2;
        const int          textY     = y + 30 + static_cast<int>(fontH * (1.0f - scale) * 0.5f);
        if(scale == 1.0f)
            DrawStringToHandle(textX, textY, text, timeColor, fontTime_, COLOR_EDGE);
        else
            DrawExtendStringToHandle(textX, textY, scale, scale, text, timeColor, fontTime_, COLOR_EDGE);

        //Time bar at the bottom: gold -> red as time runs out(下の時間バー：時間が減ると金→赤)
        const int barX = x + 18;
        const int barW = w - 36;
        const int barY = y + h - 14;
        const int barH = 5;
        SetAlpha(alpha * 0.8f);
        DrawBox(barX, barY, barX + barW, barY + barH, GetColor(20, 24, 44), TRUE);
        SetAlpha(alpha);
        const unsigned int barColor = warning ? GetColor(255, 70, 70) : LerpColor(GetColor(255, 90, 60), COLOR_GOLD, ratio * 2.0f);
        DrawBox(barX, barY, barX + static_cast<int>(barW * ratio), barY + barH, barColor, TRUE);
        SetAlpha(alpha * 0.6f);
        DrawBox(barX, barY, barX + barW, barY + barH, COLOR_DARK_GOLD, FALSE);

        ResetBlend();
    }

private:
    int fontLabel_ = -1;    //"TIME"
    int fontTime_  = -1;    //mm:ss
};

}    // namespace PoittersPoint::Ui
