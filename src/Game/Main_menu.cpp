//---------------------------------------------------------------------------//
//!	@file	Main_menu.cpp
//! @brief	メインメニュー
//!         GAME START / HOW TO PLAY / OPTIONS / BACK TO TITLE を選ぶ画面
//---------------------------------------------------------------------------//
#include "Main_menu.h"
#include "CharacterSelect.h"
#include "StageConfig.h"
#include "Title.h"
#include "UiCommon.h"
#include <System/Scene.h>
#include <WinMain.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace PoittersPoint {

// 色・キーの形などはキャラセレクトと共通（UiCommon.h）
using namespace Ui;

namespace {

// 項目の文字。Item と同じ順番にすること
const char* const ITEM_LABELS[] = {
    "GAME START",
    "HOW TO PLAY",
    "OPTIONS",
    "BACK TO TITLE",
};

//---------------------------------------------------------------------------
// レイアウト（1280x720 基準。画面サイズに合わせて拡大縮小する）
// ボタンは画面の真ん中に縦に並べる
//---------------------------------------------------------------------------
constexpr float ITEM_W       = 360.0f;    //!< ボタンの幅
constexpr float ITEM_H       = 56.0f;     //!< ボタンの高さ
constexpr float ITEM_SPACING = 72.0f;     //!< ボタンの縦の間隔
constexpr float BAR_H        = 68.0f;     //!< パネルの位置合わせに使う（画面下の余白）

//---------------------------------------------------------------------------
// 色
//---------------------------------------------------------------------------
constexpr unsigned int MENU_BLACK = 0x202020;    //!< 選んだボタンの塗り・文字・枠
constexpr unsigned int MENU_WHITE = 0xFFFFFF;    //!< 背景・選んでいないボタンの塗り

//---------------------------------------------------------------------------
// 入力（キーボード・パッド）
//---------------------------------------------------------------------------
bool PressUp()
{
    return Input::IsKeyDown(KEY_INPUT_UP) || Input::IsKeyDown(KEY_INPUT_W) || IsPadOn(PAD_ID::PAD_D_UP) || IsPadOn(PAD_ID::PAD_UP);
}

bool PressDown()
{
    return Input::IsKeyDown(KEY_INPUT_DOWN) || Input::IsKeyDown(KEY_INPUT_S) || IsPadOn(PAD_ID::PAD_D_DOWN) || IsPadOn(PAD_ID::PAD_DOWN);
}

bool PressDecide()
{
    return Input::IsKeyDown(KEY_INPUT_RETURN) || Input::IsKeyDown(KEY_INPUT_SPACE) || IsPadOn(PAD_ID::PAD_A);
}

//! 戻る（Escはゲーム終了に使われているので、BackSpaceにする）
bool PressBack()
{
    return Input::IsKeyDown(KEY_INPUT_BACK) || IsPadOn(PAD_ID::PAD_B);
}

//! 画面全体を1色で塗る
//! DrawBox(int版)で画面全体を不透明に塗ると、DxLibが内部で「画面クリア」に置き換えてしまい、
//! このプロジェクトの描画先(HDRテクスチャ)に描かれず真っ黒になる。float版のDrawBoxAAならふつうに描かれる
void FillScreen(int w, int h, unsigned int color)
{
    DrawBoxAA(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), color, TRUE);
}

}    // namespace

//===========================================================================
// 初期化・終了
//===========================================================================

//! @brief 初期化
//! @return 初期化済み
bool MainMenu::Init()
{
    fontItem_       = CreateFontToHandle(nullptr, 26, 6, DX_FONTTYPE_ANTIALIASING_8X8);
    fontItemSub_    = CreateFontToHandle(nullptr, 15, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontHeader_     = CreateFontToHandle(nullptr, 20, 7, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontHint_       = CreateFontToHandle(nullptr, 16, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontPanelTitle_ = CreateFontToHandle(nullptr, 40, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontPanelText_  = CreateFontToHandle(nullptr, 20, 5, DX_FONTTYPE_ANTIALIASING_8X8);

    state_          = State::FadeIn;
    cursor_         = 0;
    frame_          = 0.0f;
    stateFrame_     = 0.0f;
    fadeAlpha_      = 255.0f;    // 真っ白な状態から始める（タイトルが白くフェードアウトするのでつながる）
    panelOpen_      = 0.0f;
    sceneRequested_ = false;

    // 最初のフレームでマウスの位置だけで項目が変わらないようにする
    lastMouseX_ = GetMouseX();
    lastMouseY_ = GetMouseY();

    return true;
}

void MainMenu::Exit()
{
    for(int* font : {&fontItem_, &fontItemSub_, &fontHeader_, &fontHint_, &fontPanelTitle_, &fontPanelText_}) {
        if(*font != -1) {
            DeleteFontToHandle(*font);
            *font = -1;
        }
    }

    Super::Exit();
}

//===========================================================================
// 更新
//===========================================================================

void MainMenu::Update()
{
    frame_      += 1.0f;
    stateFrame_ += 1.0f;

    // マウス：動いた時だけ、乗っている項目を選ぶ（キーボード操作をじゃましない）
    const int  mx         = GetMouseX();
    const int  my         = GetMouseY();
    const bool mouseMoved = (mx != lastMouseX_ || my != lastMouseY_);
    lastMouseX_           = mx;
    lastMouseY_           = my;
    const int  hover      = HitTestItem(mx, my);
    const bool click      = IsMouseDown(MOUSE_INPUT_LEFT);

    switch(state_) {
    case State::FadeIn:
        // 白から明るくしている間は入力を受け付けない
        fadeAlpha_ -= kFadeSpeed;
        if(fadeAlpha_ <= 0.0f) {
            fadeAlpha_  = 0.0f;
            state_      = State::Select;
            stateFrame_ = 0.0f;
        }
        break;

    case State::Select:
        if(PressUp())
            cursor_ = (cursor_ + kItemCount - 1) % kItemCount;
        if(PressDown())
            cursor_ = (cursor_ + 1) % kItemCount;
        if(mouseMoved && hover >= 0)
            cursor_ = hover;

        if(PressDecide() || (click && hover >= 0)) {
            if(click && hover >= 0)
                cursor_ = hover;
            Decide();
        }
        else if(PressBack()) {
            // 戻る：まず「BACK TO TITLE」にカーソルを合わせ、もう一度押したら決定
            if(cursor_ == static_cast<int>(Item::BackToTitle))
                Decide();
            else
                cursor_ = static_cast<int>(Item::BackToTitle);
        }
        break;

    case State::Panel:
        // パネルを開いて少し経ってから閉じられるようにする（開いた時の入力で閉じないため）
        if(stateFrame_ > 8.0f && (PressDecide() || PressBack() || click)) {
            state_      = State::Select;
            stateFrame_ = 0.0f;
        }
        break;

    case State::FadeOut:
        fadeAlpha_ += kFadeSpeed;
        if(fadeAlpha_ >= 255.0f) {
            fadeAlpha_ = 255.0f;
            GoToNextScene();
        }
        break;
    }

    // パネルの開き具合をなめらかに変える
    const float panelTarget = (state_ == State::Panel) ? 1.0f : 0.0f;
    const float panelStep   = 1.0f / 14.0f;
    panelOpen_              = (panelOpen_ < panelTarget) ? std::min(panelOpen_ + panelStep, panelTarget) : std::max(panelOpen_ - panelStep * 1.5f, panelTarget);
}

//! 決定した項目の処理
void MainMenu::Decide()
{
    switch(static_cast<Item>(cursor_)) {
    case Item::HowToPlay:
    case Item::Options:
        state_      = State::Panel;
        stateFrame_ = 0.0f;
        break;

    case Item::GameStart:
    case Item::BackToTitle:
    default:
        // すぐに暗転してシーンを切り替える
        state_      = State::FadeOut;
        stateFrame_ = 0.0f;
        break;
    }
}

//! 暗転し終わったあと、選んだシーンへ切り替える
void MainMenu::GoToNextScene()
{
    if(sceneRequested_)
        return;
    sceneRequested_ = true;

    // シーンはキャッシュされるので、古いものを先に解放して最初からやり直す（Resultと同じやり方）
    if(static_cast<Item>(cursor_) == Item::GameStart) {
        // GAME START はキャラセレクトへ（試合はキャラを選んでから始まる）
        Scene::ReleaseScene(Scene::GetScene<CharacterSelect>());
        Scene::Change(Scene::GetScene<CharacterSelect>());
    }
    else {
        Scene::ReleaseScene(Scene::GetScene<Title>());
        Scene::Change(Scene::GetScene<Title>());
    }
}

//! 項目のボタンの位置を計算する（画面の真ん中に縦に並べる）
void MainMenu::GetItemRect(int index, float& x, float& y, float& w, float& h) const
{
    const float sx = static_cast<float>(WINDOW_W) / 1280.0f;
    const float sy = static_cast<float>(WINDOW_H) / 720.0f;

    const float totalH = ITEM_SPACING * (kItemCount - 1) + ITEM_H;    // 並べたボタン全体の高さ

    w = ITEM_W * sx;
    h = ITEM_H * sy;
    x = (static_cast<float>(WINDOW_W) - w) * 0.5f;
    y = ((720.0f - totalH) * 0.5f + ITEM_SPACING * index) * sy;
}

//! マウスが乗っている項目の番号を返す
int MainMenu::HitTestItem(int mx, int my) const
{
    for(int i = 0; i < kItemCount; i++) {
        float x, y, w, h;
        GetItemRect(i, x, y, w, h);
        if(mx >= x && mx <= x + w && my >= y && my <= y + h)
            return i;
    }
    return -1;
}

//===========================================================================
// 描画
//===========================================================================

void MainMenu::LateDraw()
{
    const int w = WINDOW_W;
    const int h = WINDOW_H;

    SetDrawMode(DX_DRAWMODE_BILINEAR);    // 拡大縮小を滑らかにする

    // 背景は白一色
    FillScreen(w, h, MENU_WHITE);

    DrawItems();
    DrawPanel(w, h);

    SetDrawMode(DX_DRAWMODE_NEAREST);    // DxLibの初期値に戻す

    // フェード用のマスク。最初は白から明ける（タイトルからつながる）。出ていく時は黒へ暗転する
    if(fadeAlpha_ > 0.0f) {
        const unsigned int fadeCol = (state_ == State::FadeIn) ? GetColor(255, 255, 255) : GetColor(0, 0, 0);
        SetAlpha(fadeAlpha_ / 255.0f);
        FillScreen(w, h, fadeCol);
    }
    ResetBlend();
}

//! メニューの項目。選んでいるボタンは黒く塗り、ほかは白地に黒い枠
void MainMenu::DrawItems()
{
    for(int i = 0; i < kItemCount; i++) {
        float x, y, iw, ih;
        GetItemRect(i, x, y, iw, ih);

        const bool         selected = (i == cursor_);
        const unsigned int fillCol  = selected ? MENU_BLACK : MENU_WHITE;
        const unsigned int textCol  = selected ? MENU_WHITE : MENU_BLACK;

        const int x0 = static_cast<int>(x);
        const int y0 = static_cast<int>(y);
        const int x1 = static_cast<int>(x + iw);
        const int y1 = static_cast<int>(y + ih);

        DrawBox(x0, y0, x1, y1, fillCol, TRUE);
        DrawBox(x0, y0, x1, y1, MENU_BLACK, FALSE);
        DrawBox(x0 + 1, y0 + 1, x1 - 1, y1 - 1, MENU_BLACK, FALSE);    // 枠は2pxにする

        // 文字はボタンの真ん中に
        const char* label = ITEM_LABELS[i];
        const int   tx    = x0 + (x1 - x0 - TextWidth(label, fontItem_)) / 2;
        const int   ty    = y0 + (y1 - y0 - GetFontSizeToHandle(fontItem_)) / 2;
        DrawStringToHandle(tx, ty, label, textCol, fontItem_);
    }
}

//! HOW TO PLAY / OPTIONS のパネル
void MainMenu::DrawPanel(int w, int h)
{
    if(panelOpen_ <= 0.0f)
        return;

    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    // 後ろを暗くする
    SetAlpha(0.6f * panelOpen_);
    DrawBox(0, 0, w, h, GetColor(4, 6, 16), TRUE);

    // パネルは縦に開く（少し行き過ぎてから戻る）
    const float open   = (state_ == State::Panel) ? EaseOutBack(panelOpen_) : EaseOutCubic(panelOpen_);
    const float pw     = 880.0f * sx;
    const float phFull = 470.0f * sy;
    const float ph     = std::max(4.0f, phFull * open);
    const float px     = (w - pw) * 0.5f;
    const float py     = (h - BAR_H * sy - ph) * 0.5f;

    const int ix0 = static_cast<int>(px), iy0 = static_cast<int>(py);
    const int ix1 = static_cast<int>(px + pw), iy1 = static_cast<int>(py + ph);

    // 外側の光
    for(int g = 4; g >= 1; g--) {
        SetAdd(0.035f * panelOpen_);
        DrawRoundRect(ix0 - g * 4, iy0 - g * 4, ix1 + g * 4, iy1 + g * 4, 14 + g * 4, 14 + g * 4, GetColor(255, 190, 60), TRUE);
    }

    // 本体と枠
    SetAlpha(0.95f * panelOpen_);
    DrawRoundRect(ix0, iy0, ix1, iy1, 12, 12, GetColor(12, 18, 45), TRUE);
    SetAlpha(panelOpen_);
    DrawRoundRect(ix0, iy0, ix1, iy1, 12, 12, COLOR_GOLD, FALSE);
    DrawRoundRect(ix0 + 1, iy0 + 1, ix1 - 1, iy1 - 1, 12, 12, COLOR_GOLD, FALSE);
    DrawRoundRect(ix0 + 6, iy0 + 6, ix1 - 6, iy1 - 6, 8, 8, GetColor(120, 100, 40), FALSE);

    // 中身は開き切る少し前から出す
    const float ca = Clamp01((panelOpen_ - 0.6f) / 0.4f);
    if(ca <= 0.0f) {
        ResetBlend();
        return;
    }

    SetDrawArea(ix0, iy0, ix1, iy1);

    const bool  howTo = (static_cast<Item>(cursor_) == Item::HowToPlay);
    const char* title = howTo ? "HOW TO PLAY" : "OPTIONS";
    const char* sub   = howTo ? u8"あそびかた" : u8"せってい";

    // 見出し
    const int titleY = iy0 + static_cast<int>(26.0f * sy);
    const int titleW = TextWidth(title, fontPanelTitle_);
    SetAlpha(ca);
    DrawStringToHandle((w - titleW) / 2, titleY, title, COLOR_GOLD, fontPanelTitle_, COLOR_EDGE);
    const int subW = TextWidth(sub, fontItemSub_);
    DrawStringToHandle((w - subW) / 2, titleY + 48, sub, COLOR_DIM, fontItemSub_);

    const int lineY = titleY + 74;
    DrawLineAA(px + 60.0f * sx, static_cast<float>(lineY), px + pw - 60.0f * sx, static_cast<float>(lineY), GetColor(150, 125, 50), 1.0f);

    const int textFh = GetFontSizeToHandle(fontPanelText_);

    // 小見出し（金色のひし形 + 文字）
    auto drawSection = [&](int x, int y, const char* label) {
        const float cx = static_cast<float>(x) + 5.0f;
        const float cy = static_cast<float>(y) + 10.0f;
        DrawQuadrangleAA(cx, cy - 6.0f, cx + 6.0f, cy, cx, cy + 6.0f, cx - 6.0f, cy, COLOR_GOLD, TRUE);
        DrawStringToHandle(x + 18, y, label, COLOR_PALE_GOLD, fontHeader_, COLOR_EDGE);
    };

    if(howTo) {
        // --- 左の列：操作 ---
        const int lx = ix0 + static_cast<int>(56.0f * sx);
        int       ly = lineY + 26;
        drawSection(lx, ly, u8"操作");
        ly += 42;

        int kx = lx + 4;
        for(const char* key : {"W", "A", "S", "D"}) kx += DrawKeyCap(kx, ly, key, fontPanelText_, ca, true) + 4;
        DrawStringToHandle(kx + 10, ly + 4, u8"移動", COLOR_WHITE, fontPanelText_);
        ly += textFh + 22;

        kx  = lx + 4;
        kx += DrawKeyCap(kx, ly, "E", fontPanelText_, ca, true);
        DrawStringToHandle(kx + 14, ly + 4, u8"拾う / 投げる", COLOR_WHITE, fontPanelText_);

        // --- 右の列：ルール ---
        const int rx = ix0 + static_cast<int>(330.0f * sx);
        int       ry = lineY + 26;
        drawSection(rx, ry, u8"ルール");
        ry += 42;

        char      timeLine[128];
        const int matchSec = static_cast<int>(StageConfig::MATCH_TIME);
        snprintf(timeLine, sizeof(timeLine), u8"制限時間は %d:%02d", matchSec / 60, matchSec % 60);

        const char* rules[] = {
            timeLine,
            u8"物を拾って投げ、相手に当ててHPを減らそう",
            u8"重い物ほどダメージが大きく、遠くまで吹っ飛ぶ",
            u8"HPが0になるとK.O.！最後まで残れば勝ち",
            u8"時間切れなら、HPが一番多い人の勝ち",
        };
        for(const char* rule : rules) {
            DrawStringToHandle(rx + 4, ry, u8"・", COLOR_GOLD, fontPanelText_);
            DrawStringToHandle(rx + 4 + TextWidth(u8"・", fontPanelText_), ry, rule, COLOR_WHITE, fontPanelText_);
            ry += textFh + 16;
        }

        // 列の間の縦線
        SetAlpha(ca * 0.5f);
        DrawLineAA(static_cast<float>(rx - 24),
                   static_cast<float>(lineY + 24),
                   static_cast<float>(rx - 24),
                   static_cast<float>(lineY + 240),
                   GetColor(150, 125, 50),
                   1.0f);
        SetAlpha(ca);
    }
    else {
        // 準備中の表示
        const char* soon  = "COMING SOON";
        const int   soonW = TextWidth(soon, fontPanelTitle_);
        const int   soonY = lineY + static_cast<int>(90.0f * sy);
        const float pulse = 0.75f + 0.25f * std::sin(frame_ * 0.08f);
        SetAlpha(ca * pulse);
        DrawStringToHandle((w - soonW) / 2, soonY, soon, COLOR_WHITE, fontPanelTitle_, COLOR_EDGE);

        SetAlpha(ca);
        const char* msg  = u8"音量・画面などの設定は準備中です。";
        const int   msgW = TextWidth(msg, fontPanelText_);
        DrawStringToHandle((w - msgW) / 2, soonY + 64, msg, COLOR_TEXT, fontPanelText_);
    }

    // 下の「閉じる」の案内
    {
        const char* msg  = u8"クリック / Enter / BackSpace で閉じる";
        const int   msgW = TextWidth(msg, fontHint_);
        const float a    = 0.55f + 0.45f * std::sin(frame_ * 0.08f);
        SetAlpha(ca * a);
        DrawStringToHandle((w - msgW) / 2, iy1 - static_cast<int>(40.0f * sy), msg, COLOR_DIM, fontHint_);
    }

    SetDrawArea(0, 0, w, h);
    ResetBlend();
}

}    // namespace PoittersPoint
