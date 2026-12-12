//---------------------------------------------------------------------------//
//!	@file	UiCommon.h
//! @brief	メニュー画面（メインメニュー・キャラセレクトなど）で共通に使う、描画の小さな道具と色
//!         画面ごとに見た目がそろうように、色やキーの形の描き方はここにまとめる
//---------------------------------------------------------------------------//
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

namespace PoittersPoint::Ui {

//---------------------------------------------------------------------------
// 色（タイトル・メニューと同じ金×紺）
//---------------------------------------------------------------------------
inline constexpr unsigned int COLOR_GOLD      = 0xFFD700;
inline constexpr unsigned int COLOR_PALE_GOLD = 0xFFF0AA;
inline constexpr unsigned int COLOR_DARK_GOLD = 0x967D32;
inline constexpr unsigned int COLOR_WHITE     = 0xFFFFFF;
inline constexpr unsigned int COLOR_NAVY      = 0x0C122D;
inline constexpr unsigned int COLOR_TEXT      = 0xDCE1F0;    //!< ふつうの文字
inline constexpr unsigned int COLOR_DIM       = 0x8C96B4;    //!< 補足の文字
inline constexpr unsigned int COLOR_EDGE      = 0x000000;

//---------------------------------------------------------------------------
// 数のための道具
//---------------------------------------------------------------------------
inline float Clamp01(float v)
{
    return std::clamp(v, 0.0f, 1.0f);
}

inline float EaseOutCubic(float t)
{
    t = Clamp01(t);
    return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

//! 少し行き過ぎてから戻る（パネルが開く時などに使う）
inline float EaseOutBack(float t)
{
    t              = Clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

//! 2色を t(0～1) で混ぜる
inline unsigned int LerpColor(unsigned int a, unsigned int b, float t)
{
    t           = Clamp01(t);
    const int r = static_cast<int>(((a >> 16) & 0xFF) * (1.0f - t) + ((b >> 16) & 0xFF) * t);
    const int g = static_cast<int>(((a >> 8) & 0xFF) * (1.0f - t) + ((b >> 8) & 0xFF) * t);
    const int l = static_cast<int>((a & 0xFF) * (1.0f - t) + (b & 0xFF) * t);
    return GetColor(r, g, l);
}

//---------------------------------------------------------------------------
// 描画のための道具
//---------------------------------------------------------------------------
inline int TextWidth(const char* text, int font)
{
    return GetDrawStringWidthToHandle(text, static_cast<int>(std::strlen(text)), font);
}

inline void SetAlpha(float a)
{
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::clamp(static_cast<int>(a * 255.0f), 0, 255));
}

inline void SetAdd(float a)
{
    SetDrawBlendMode(DX_BLENDMODE_ADD, std::clamp(static_cast<int>(a * 255.0f), 0, 255));
}

inline void ResetBlend()
{
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

//! 金色の小さなひし形（見出しの頭などに使う）
inline void DrawDiamond(float cx, float cy, float r, unsigned int color)
{
    DrawQuadrangleAA(cx, cy - r, cx + r, cy, cx, cy + r, cx - r, cy, color, TRUE);
}

//! キーの形の小さな枠と文字を描く。描いた幅を返す（draw=false で幅だけ測る）
inline int DrawKeyCap(int x, int y, const char* label, int font, float alpha, bool draw)
{
    const int tw = TextWidth(label, font);
    const int fh = GetFontSizeToHandle(font);
    const int kw = std::max(tw + 14, fh + 10);
    const int kh = fh + 8;

    if(draw) {
        SetAlpha(alpha * 0.75f);
        DrawRoundRect(x, y, x + kw, y + kh, 5, 5, GetColor(25, 32, 64), TRUE);
        SetAlpha(alpha);
        DrawRoundRect(x, y, x + kw, y + kh, 5, 5, GetColor(200, 205, 225), FALSE);
        DrawStringToHandle(x + (kw - tw) / 2, y + 4, label, COLOR_WHITE, font);
    }
    return kw;
}

//! 操作ヒント1つ分（キーの名前と、その説明）
struct Hint
{
    const char* key;
    const char* label;
};

//! 操作ヒントを右寄せで並べて描く。rightX が右端、y がキー枠の上端
inline void DrawHintsRight(int rightX, int y, const Hint* hints, int count, int font, float alpha)
{
    const int gap = 22;

    // 1回目で幅を測り、2回目で描く
    auto layout = [&](int startX, bool draw) {
        int x = startX;
        for(int i = 0; i < count; i++) {
            x += DrawKeyCap(x, y, hints[i].key, font, alpha, draw) + 8;
            if(draw)
                DrawStringToHandle(x, y + 4, hints[i].label, COLOR_TEXT, font);
            x += TextWidth(hints[i].label, font);
            if(i + 1 < count)
                x += gap;
        }
        return x - startX;
    };

    const int total = layout(0, false);
    layout(rightX - total, true);
}

//! 画面の下の帯（紺のグラデーションと金色の線）。帯の上端のyを返す
//! amount: 0～1。下からせり上がる
inline int DrawBottomBand(int w, int h, int barH, float amount)
{
    const int barY = h - barH + static_cast<int>((1.0f - amount) * barH);

    for(int i = 0; i < 8; i++) {
        const int y0 = barY + barH * i / 8;
        const int y1 = barY + barH * (i + 1) / 8;
        SetAlpha(amount * (0.78f + 0.02f * i));
        DrawBox(0, y0, w, y1, LerpColor(GetColor(22, 30, 64), GetColor(8, 12, 30), i / 7.0f), TRUE);
    }
    SetAlpha(amount);
    DrawLineAA(0.0f, static_cast<float>(barY), static_cast<float>(w), static_cast<float>(barY), COLOR_GOLD, 1.5f);
    SetAlpha(amount * 0.4f);
    DrawLineAA(0.0f, static_cast<float>(barY + 4), static_cast<float>(w) * 0.6f, static_cast<float>(barY + 4), COLOR_GOLD, 1.0f);

    return barY;
}

//! 下から舞い上がる金色の粒（タイトル・メニューと同じ雰囲気）
//! frame: 経過フレーム。amount: 0～1 の濃さ
inline void DrawGoldParticles(int w, int h, float frame, float amount, int count = 32)
{
    if(amount <= 0.0f)
        return;

    const float sx   = static_cast<float>(w) / 1280.0f;
    auto        frac = [](float v) { return v - std::floor(v); };

    for(int i = 0; i < count; i++) {
        const float fi    = static_cast<float>(i);
        const float seedX = frac(fi * 0.61803f);
        const float seedY = frac(fi * 0.75488f);
        const float seedS = frac(fi * 0.38197f);

        const float speed = 0.3f + seedS * 0.7f;
        const float range = static_cast<float>(h) + 40.0f;

        const float y = static_cast<float>(h) + 20.0f - std::fmod(seedY * range + frame * speed, range);
        const float x = seedX * static_cast<float>(w) + std::sin(frame * 0.02f + fi) * 14.0f * sx;
        const float r = (1.2f + seedS * 2.2f) * sx;

        const float twinkle = 0.5f + 0.5f * std::sin(frame * 0.05f + fi * 1.7f);
        const float a       = (0.2f + 0.5f * twinkle) * amount;

        SetAdd(a / 3.0f);
        DrawCircleAA(x, y, r * 2.2f, 12, GetColor(255, 200, 90), TRUE);
        SetAdd(a);
        DrawCircleAA(x, y, r, 12, GetColor(255, 245, 200), TRUE);
    }

    ResetBlend();
}

}    // namespace PoittersPoint::Ui
