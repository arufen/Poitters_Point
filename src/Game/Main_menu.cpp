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

// 色・イージング・キーの形などはキャラセレクトと共通（UiCommon.h）
using namespace Ui;

namespace {

//---------------------------------------------------------------------------
// 項目の文字
//---------------------------------------------------------------------------
struct ItemText
{
    const char* label;    //!< 英語名（大きく出す）
    const char* sub;      //!< 日本語名（小さく出す）
    const char* desc;     //!< 下のバーに出す説明文
};

// Item と同じ順番にすること
const ItemText ITEM_TEXTS[] = {
    {   "GAME START",   u8"ゲームスタート", u8"キャラクターを選んで試合を始めます。物を拾って投げ、最後まで生き残れ！"},
    {  "HOW TO PLAY",       u8"あそびかた",                                   u8"操作方法と試合のルールを確認します。"},
    {      "OPTIONS",         u8"せってい",                           u8"音量や画面などの設定を変更します。（準備中）"},
    {"BACK TO TITLE", u8"タイトルへもどる",                                               u8"タイトル画面に戻ります。"},
};

//---------------------------------------------------------------------------
// レイアウト（1280x720 基準。画面サイズに合わせて拡大縮小する）
//---------------------------------------------------------------------------
constexpr float ITEM_X       = 78.0f;     //!< 項目の左端
constexpr float ITEM_Y       = 282.0f;    //!< 1つ目の項目の上端
constexpr float ITEM_W       = 440.0f;    //!< 項目の幅
constexpr float ITEM_H       = 64.0f;     //!< 項目の高さ
constexpr float ITEM_SPACING = 80.0f;     //!< 項目の縦の間隔
constexpr float ITEM_SKEW    = 18.0f;     //!< 平行四辺形の傾き（上辺を右へずらす量）
constexpr float ITEM_SLIDE   = 30.0f;     //!< 選んだ項目が右へ出る量
constexpr float BAR_H        = 68.0f;     //!< 下のバーの高さ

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

}    // namespace

//===========================================================================
// 初期化・終了
//===========================================================================

//! @brief 初期化
//! @return 初期化済み
bool MainMenu::Init()
{
    // 背景・キャラ・ロゴはタイトルと同じ画像を使う
    handleSky_      = LoadGraph(u8"data/Game/Title/Sky.png");
    handleBuilding_ = LoadGraph(u8"data/Game/Title/Building.png");
    handlePlayer_   = LoadGraph(u8"data/Game/Title/Player.png");
    handleLogo_     = LoadGraph(u8"data/Game/Title/Professional_Butler.png");

    // 選んだ項目を塗る金色のグラデーション（左：明るい金 → 右：オレンジで少し透ける）
    // 細切れに塗ると継ぎ目に筋が出るので、1枚の画像にして1回で描く
    {
        const int gw = 256, gh = 4;
        const int si = MakeARGB8ColorSoftImage(gw, gh);
        if(si != -1) {
            for(int x = 0; x < gw; x++) {
                const float t = static_cast<float>(x) / (gw - 1);
                const int   r = static_cast<int>(255.0f * (1.0f - t) + 240.0f * t);
                const int   g = static_cast<int>(214.0f * (1.0f - t) + 150.0f * t);
                const int   b = static_cast<int>(60.0f * (1.0f - t) + 20.0f * t);
                const int   a = static_cast<int>(255.0f * (0.95f - 0.35f * t));
                for(int y = 0; y < gh; y++) DrawPixelSoftImage(si, x, y, r, g, b, a);
            }
            handleGold_ = CreateGraphFromSoftImage(si);
            DeleteSoftImage(si);
        }
    }

    fontItem_       = CreateFontToHandle(nullptr, 30, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontItemSub_    = CreateFontToHandle(nullptr, 15, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontHeader_     = CreateFontToHandle(nullptr, 20, 7, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontDesc_       = CreateFontToHandle(nullptr, 20, 5, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 1);
    fontHint_       = CreateFontToHandle(nullptr, 16, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontPanelTitle_ = CreateFontToHandle(nullptr, 40, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontPanelText_  = CreateFontToHandle(nullptr, 20, 5, DX_FONTTYPE_ANTIALIASING_8X8);

    state_          = State::FadeIn;
    cursor_         = 0;
    frame_          = 0.0f;
    stateFrame_     = 0.0f;
    fadeAlpha_      = 255.0f;    // 真っ暗な状態から始める
    panelOpen_      = 0.0f;
    sweepFrame_     = 0.0f;
    sweepCursor_    = -1;
    sceneRequested_ = false;
    for(float& f : itemFocus_) f = 0.0f;

    // 最初のフレームでマウスの位置だけで項目が変わらないようにする
    lastMouseX_ = GetMouseX();
    lastMouseY_ = GetMouseY();

    return true;
}

void MainMenu::Exit()
{
    for(int* handle : {&handleSky_, &handleBuilding_, &handlePlayer_, &handleLogo_, &handleGold_}) {
        if(*handle != -1) {
            DeleteGraph(*handle);
            *handle = -1;
        }
    }
    for(int* font : {&fontItem_, &fontItemSub_, &fontHeader_, &fontDesc_, &fontHint_, &fontPanelTitle_, &fontPanelText_}) {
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
        // 明るくしている間も項目はスライドインしてくる。この間は入力を受け付けない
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

    case State::Decided:
        // 決定した項目を点滅させてから暗転
        if(stateFrame_ >= kDecideFrames) {
            state_      = State::FadeOut;
            stateFrame_ = 0.0f;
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

    // 光の筋のタイマー。項目が変わったら0に戻して、光を左からやり直す
    if(cursor_ != sweepCursor_) {
        sweepCursor_ = cursor_;
        sweepFrame_  = 0.0f;
    }
    sweepFrame_ += 1.0f;

    // パネルの開き具合をなめらかに変える
    const float panelTarget = (state_ == State::Panel) ? 1.0f : 0.0f;
    const float panelStep   = 1.0f / 14.0f;
    panelOpen_              = (panelOpen_ < panelTarget) ? std::min(panelOpen_ + panelStep, panelTarget) : std::max(panelOpen_ - panelStep * 1.5f, panelTarget);

    // 項目の「選ばれ具合」を目標に近づける（カーソル移動がなめらかに見える）
    for(int i = 0; i < kItemCount; i++) {
        const float target  = (i == cursor_ && state_ != State::FadeIn) ? 1.0f : 0.0f;
        itemFocus_[i]      += (target - itemFocus_[i]) * 0.25f;
    }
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
        state_      = State::Decided;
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

//! 項目のボタンの位置を計算する
void MainMenu::GetItemRect(int index, float& x, float& y, float& w, float& h) const
{
    const float sx = static_cast<float>(WINDOW_W) / 1280.0f;
    const float sy = static_cast<float>(WINDOW_H) / 720.0f;

    // スライドイン：上の項目から順番に左から入ってくる
    const float enter = EaseOutCubic((frame_ - 8.0f - kItemEnterDelay * index) / kItemEnterTime);

    x = (ITEM_X + ITEM_SLIDE * itemFocus_[index] - (1.0f - enter) * 520.0f) * sx;
    y = (ITEM_Y + ITEM_SPACING * index) * sy;
    w = ITEM_W * sx;
    h = ITEM_H * sy;
}

//! マウスが乗っている項目の番号を返す
int MainMenu::HitTestItem(int mx, int my) const
{
    for(int i = 0; i < kItemCount; i++) {
        float x, y, w, h;
        GetItemRect(i, x, y, w, h);
        // 平行四辺形だが、当たり判定は少し広めの四角でよい
        if(mx >= x && mx <= x + w + ITEM_SKEW && my >= y && my <= y + h)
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

    const float uiAmount = EaseOutCubic(frame_ / 30.0f);    // ロゴや下のバーのフェードイン

    SetDrawMode(DX_DRAWMODE_BILINEAR);    // 拡大縮小を滑らかにする

    DrawBackground(w, h);
    DrawParticles(w, h, uiAmount);
    DrawLogo(w, h, uiAmount);
    DrawItems(w, h);
    DrawBottomBar(w, h, uiAmount);
    DrawPanel(w, h);

    SetDrawMode(DX_DRAWMODE_NEAREST);    // DxLibの初期値に戻す

    // 暗転用の黒マスク
    if(fadeAlpha_ > 0.0f) {
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(fadeAlpha_));
        DrawBox(0, 0, w, h, GetColor(0, 0, 0), TRUE);
    }
    ResetBlend();
}

//! 背景：空とビル、プレイヤーの後ろ姿、左側を暗くするグラデーション
void MainMenu::DrawBackground(int w, int h)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;
    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);

    // 空とビルはゆっくり左右に揺らす（ビルを大きく動かして奥行きを出す）
    auto drawLayer = [&](int handle, float scale, float driftPx) {
        if(handle == -1)
            return;
        const float dw = fw * scale;
        const float dh = fh * scale;
        const float ox = (fw - dw) * 0.5f + std::sin(frame_ * 0.004f) * driftPx * sx;
        const float oy = (fh - dh) * 0.5f;
        DrawExtendGraphF(ox, oy, ox + dw, oy + dh, handle, TRUE);
    };
    drawLayer(handleSky_, 1.08f, 10.0f);
    drawLayer(handleBuilding_, 1.10f, 22.0f);

    // 全体を少し暗くする
    SetAlpha(0.25f);
    DrawBox(0, 0, w, h, GetColor(8, 12, 32), TRUE);

    // 左側（メニュー側）を濃い紺で暗くする。右へ行くほど透明に
    const int   step  = 4;
    const float fadeW = fw * 0.62f;
    for(int x = 0; x < static_cast<int>(fadeW); x += step) {
        const float t = (static_cast<float>(x) + step * 0.5f) / fadeW;    // 0=左端 → 1=終わり
        const float a = 0.88f * (1.0f - t * t);
        SetAlpha(a);
        DrawBox(x, 0, x + step, h, GetColor(8, 12, 32), TRUE);
    }

    // 上下も少し暗くして画面を締める
    for(int i = 0; i < 24; i++) {
        const float t  = static_cast<float>(i) / 24.0f;
        const int   y0 = static_cast<int>(t * 90.0f * sy);
        const int   y1 = static_cast<int>((t + 1.0f / 24.0f) * 90.0f * sy);
        SetAlpha(0.5f * (1.0f - t));
        DrawBox(0, y0, w, y1, GetColor(5, 8, 22), TRUE);
    }

    // 左側に斜めの金色の帯（飾り）
    {
        const float x0 = 30.0f * sx;
        SetAdd(0.06f);
        DrawQuadrangleAA(x0 + 260.0f * sx, 0.0f, x0 + 420.0f * sx, 0.0f, x0 + 160.0f * sx, fh, x0, fh, GetColor(255, 200, 80), TRUE);
        SetAdd(0.05f);
        DrawQuadrangleAA(x0 + 440.0f * sx, 0.0f, x0 + 470.0f * sx, 0.0f, x0 + 210.0f * sx, fh, x0 + 180.0f * sx, fh, GetColor(255, 200, 80), TRUE);
    }

    // プレイヤーの後ろ姿：右側に大きく。右から少しスライドして出てくる
    if(handlePlayer_ != -1) {
        int pw = 0, ph = 0;
        GetGraphSize(handlePlayer_, &pw, &ph);

        const float enter = EaseOutCubic((frame_ - 10.0f) / 40.0f);
        const float drawW = 330.0f * sx;
        const float drawH = drawW * static_cast<float>(ph) / static_cast<float>(pw);
        const float px    = 830.0f * sx + (1.0f - enter) * 120.0f * sx;
        const float py    = 330.0f * sy + std::sin(frame_ * 0.03f) * 3.0f * sy;    // ゆっくり呼吸する

        // 足元のやわらかい光
        SetAdd(0.10f * enter);
        DrawOvalAA(px + drawW * 0.5f, fh - 40.0f * sy, drawW * 0.75f, 60.0f * sy, 32, GetColor(255, 200, 100), TRUE);

        SetAlpha(enter);
        DrawExtendGraphF(px, py, px + drawW, py + drawH, handlePlayer_, TRUE);
    }

    ResetBlend();
}

//! 下から舞い上がる金色の粒（タイトルと同じ雰囲気）
void MainMenu::DrawParticles(int w, int h, float amount)
{
    DrawGoldParticles(w, h, frame_, amount);    // UiCommon.h（キャラセレクトと共通）
}

//! 左上のロゴと「MAIN MENU」の見出し
void MainMenu::DrawLogo(int w, int h, float amount)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    float logoBottom = 200.0f * sy;

    if(handleLogo_ != -1) {
        int lw = 0, lh = 0;
        GetGraphSize(handleLogo_, &lw, &lh);

        // 幅400px。縦長すぎる場合は高さ180pxに収める
        float drawW = 400.0f * sx;
        float drawH = drawW * static_cast<float>(lh) / static_cast<float>(lw);
        if(drawH > 180.0f * sy) {
            drawH = 180.0f * sy;
            drawW = drawH * static_cast<float>(lw) / static_cast<float>(lh);
        }
        const float lx = 60.0f * sx;
        const float ly = 28.0f * sy - (1.0f - amount) * 20.0f * sy;    // 少し上から降りてくる

        SetAlpha(amount);
        DrawExtendGraphF(lx, ly, lx + drawW, ly + drawH, handleLogo_, TRUE);
        logoBottom = ly + drawH;
    }

    // 見出し：金色の小さな文字と、右へ伸びる線
    {
        const char* text = "MAIN MENU";
        const int   tx   = static_cast<int>(ITEM_X * sx);
        const int   ty   = static_cast<int>(std::max(logoBottom + 18.0f * sy, 236.0f * sy));
        const int   fh   = GetFontSizeToHandle(fontHeader_);

        // 左の小さなひし形
        SetAlpha(amount);
        const float dcx = static_cast<float>(tx) + 6.0f;
        const float dcy = static_cast<float>(ty) + fh * 0.5f;
        DrawQuadrangleAA(dcx, dcy - 6.0f, dcx + 6.0f, dcy, dcx, dcy + 6.0f, dcx - 6.0f, dcy, COLOR_GOLD, TRUE);

        DrawStringToHandle(tx + 20, ty, text, COLOR_GOLD, fontHeader_, COLOR_EDGE);

        // 線は左から右へ伸びる
        const int lineX0 = tx + 20 + TextWidth(text, fontHeader_) + 14;
        const int lineX1 = lineX0 + static_cast<int>(330.0f * sx * amount);
        const int lineY  = ty + fh / 2;
        DrawLineAA(static_cast<float>(lineX0), static_cast<float>(lineY), static_cast<float>(lineX1), static_cast<float>(lineY), COLOR_GOLD, 1.5f);
        SetAlpha(amount * 0.35f);
        DrawLineAA(
            static_cast<float>(lineX0), static_cast<float>(lineY + 4), static_cast<float>(lineX1) * 0.85f, static_cast<float>(lineY + 4), COLOR_GOLD, 1.0f);
    }

    ResetBlend();
}

//! メニューの項目（平行四辺形のボタン）
void MainMenu::DrawItems(int w, int h)
{
    const float sx   = static_cast<float>(w) / 1280.0f;
    const float skew = ITEM_SKEW * sx;

    for(int i = 0; i < kItemCount; i++) {
        float x, y, iw, ih;
        GetItemRect(i, x, y, iw, ih);

        const float enter = EaseOutCubic((frame_ - 8.0f - kItemEnterDelay * i) / kItemEnterTime);
        if(enter <= 0.0f)
            continue;

        const float f        = itemFocus_[i];
        const bool  selected = (i == cursor_);

        // 全体の透明度。決定後は選んでいない項目を薄くする
        float alpha = enter;
        // 暗転(FadeOut)に入ると stateFrame_ が0に戻るので、暗転中は薄くし終わった状態のままにする
        // （そうしないと一瞬だけ元の明るさに戻ってしまう）
        if((state_ == State::Decided || state_ == State::FadeOut) && !selected) {
            const float dimT  = (state_ == State::Decided) ? std::min(1.0f, stateFrame_ / 12.0f) : 1.0f;
            alpha            *= (1.0f - dimT) * 0.6f + 0.4f;
        }

        // 決定後の高速点滅
        bool flashOff = false;
        if(state_ == State::Decided && selected)
            flashOff = (static_cast<int>(stateFrame_) / 3) % 2 == 1;

        // 平行四辺形の4つの角（左上・右上・右下・左下）
        const float x0 = x + skew, y0 = y;
        const float x1 = x + iw + skew;
        const float x2 = x + iw, y2 = y + ih;
        const float x3 = x;

        // 1) 外側のにじむ光（選んだ項目だけ。呼吸するように強弱をつける）
        if(f > 0.01f) {
            const float breathe = 0.5f + 0.5f * std::sin(frame_ * 0.1f);
            for(int g = 4; g >= 1; g--) {
                const float o = g * 3.0f;
                SetAdd((0.04f + 0.04f * breathe) * f * alpha);
                DrawQuadrangleAA(x0 - o, y0 - o, x1 + o, y0 - o, x2 + o, y2 + o, x3 - o, y2 + o, GetColor(255, 180, 50), TRUE);
            }
        }

        // 2) 土台（濃い紺）
        SetAlpha(alpha * 0.82f);
        DrawQuadrangleAA(x0, y0, x1, y0, x2, y2, x3, y2, COLOR_NAVY, TRUE);

        // 3) 選んだ項目は、左から右へ金色のグラデーションで塗る
        if(f > 0.01f && !flashOff) {
            // 選ばれ具合 f に合わせて、塗る範囲が左から伸びる
            const float fillW = iw * std::min(1.0f, f * 1.05f);
            if(handleGold_ != -1) {
                SetAlpha(alpha);
                DrawModiGraphF(x0, y0, x0 + fillW, y0, x3 + fillW, y2, x3, y2, handleGold_, TRUE);
            }

            // 上半分のツヤ
            SetAdd(0.18f * f * alpha);
            const float ym = y0 + ih * 0.45f;
            const float k  = (ym - y0) / ih;    // 上からの割合（傾きの補正に使う）
            DrawQuadrangleAA(x0 + 2.0f, y0 + 2.0f, x1 - 2.0f, y0 + 2.0f, x1 - skew * k - 2.0f, ym, x0 - skew * k + 2.0f, ym, COLOR_WHITE, TRUE);
        }

        // 4) 光のスイープ：選んだ項目の上を、ときどき斜めの光が横切る
        if(selected && f > 0.5f && state_ == State::Select) {
            // 項目が変わったら sweepFrame_ が0に戻るので、光は毎回左から出てくる
            const float sp = std::fmod(sweepFrame_, kSweepInterval) / kSweepFrames;
            if(sp < 1.0f) {
                // 光の帯もボタンと同じ傾きの平行四辺形。下辺のx座標で考えると、
                // 帯 [c, c+幅] をボタン [x3, x2] の範囲に切り詰めるだけで、斜めの端からはみ出さない
                const float bandW = 26.0f * sx;
                const float c     = x3 - bandW + (iw + bandW) * sp;    // 左の外 → 右の外へ流れる
                const float b0    = std::max(c, x3);
                const float b1    = std::min(c + bandW, x2);
                if(b1 > b0) {
                    SetAdd(0.45f * alpha);
                    DrawQuadrangleAA(b0 + skew, y0, b1 + skew, y0, b1, y2, b0, y2, COLOR_WHITE, TRUE);
                }
            }
        }

        // 5) 決定した瞬間の白い光
        if(state_ == State::Decided && selected) {
            const float flash = std::max(0.0f, 1.0f - stateFrame_ / 18.0f);
            SetAdd(0.8f * flash);
            DrawQuadrangleAA(x0, y0, x1, y0, x2, y2, x3, y2, COLOR_WHITE, TRUE);
        }

        // 6) 枠線（金色）と、左端のアクセントの帯
        const unsigned int lineCol = LerpColor(GetColor(150, 125, 50), COLOR_PALE_GOLD, f);
        SetAlpha(alpha * (0.55f + 0.45f * f));
        DrawLineAA(x0, y0, x1, y0, lineCol, 1.5f);
        DrawLineAA(x1, y0, x2, y2, lineCol, 1.5f);
        DrawLineAA(x2, y2, x3, y2, lineCol, 1.5f);
        DrawLineAA(x3, y2, x0, y0, lineCol, 1.5f);

        SetAlpha(alpha);
        const float bw = 7.0f * sx;
        DrawQuadrangleAA(x0, y0, x0 + bw, y0, x3 + bw, y2, x3, y2, COLOR_GOLD, TRUE);

        // 7) 文字：番号・英語名・日本語名
        const ItemText&    text    = ITEM_TEXTS[i];
        const unsigned int mainCol = LerpColor(COLOR_TEXT, COLOR_NAVY, f);
        const unsigned int subCol  = LerpColor(COLOR_DIM, GetColor(70, 50, 10), f);
        const unsigned int edgeCol = LerpColor(COLOR_EDGE, COLOR_PALE_GOLD, f);

        char num[8];
        snprintf(num, sizeof(num), "%02d", i + 1);

        const int tx = static_cast<int>(x + skew + 26.0f * sx);
        const int ty = static_cast<int>(y + 7.0f);

        SetAlpha(alpha * (0.7f + 0.3f * f));
        DrawStringToHandle(tx, ty + 12, num, LerpColor(COLOR_GOLD, COLOR_NAVY, f), fontItemSub_);

        SetAlpha(alpha);
        const int labelX = tx + TextWidth("00", fontItemSub_) + 14;
        DrawStringToHandle(labelX, ty, text.label, mainCol, fontItem_, edgeCol);
        DrawStringToHandle(labelX + 2, ty + 36, text.sub, subCol, fontItemSub_);

        // OPTIONS は「SOON」の札をつける
        if(static_cast<Item>(i) == Item::Options) {
            const char* tag = "SOON";
            const int   tw  = TextWidth(tag, fontItemSub_);
            const int   rx  = static_cast<int>(x2 - 20.0f * sx) - tw;
            const int   ry  = static_cast<int>(y + ih * 0.5f) - 10;
            SetAlpha(alpha * 0.9f);
            DrawRoundRect(rx - 8, ry, rx + tw + 8, ry + 20, 4, 4, LerpColor(GetColor(60, 70, 110), COLOR_NAVY, f), TRUE);
            DrawStringToHandle(rx, ry + 2, tag, LerpColor(COLOR_TEXT, COLOR_PALE_GOLD, f), fontItemSub_);
        }

        // 8) 選んだ項目の左の矢印（行ったり来たりする）
        if(f > 0.05f) {
            const float nudge = std::sin(frame_ * 0.15f) * 4.0f * sx;
            const float ax    = x - 26.0f * sx + nudge;
            const float ay    = y + ih * 0.5f;
            SetAlpha(alpha * f);
            DrawTriangleAA(ax, ay - 9.0f * sx, ax, ay + 9.0f * sx, ax + 13.0f * sx, ay, COLOR_GOLD, TRUE);
        }
    }

    ResetBlend();
}

//! 下のバー：選んだ項目の説明と、操作のヒント
void MainMenu::DrawBottomBar(int w, int h, float amount)
{
    const float sx   = static_cast<float>(w) / 1280.0f;
    const float sy   = static_cast<float>(h) / 720.0f;
    const int   barH = static_cast<int>(BAR_H * sy);
    const int   barY = DrawBottomBand(w, h, barH, amount);    // 下からせり上がる帯（UiCommon.h）

    // 説明文（カーソルが動いた時はふわっと出し直す）
    {
        const float a   = amount * (0.3f + 0.7f * itemFocus_[cursor_]);
        const int   fh  = GetFontSizeToHandle(fontDesc_);
        const int   tx  = static_cast<int>(ITEM_X * sx);
        const int   ty  = barY + (barH - fh) / 2;
        const float dcx = static_cast<float>(tx) + 5.0f;
        const float dcy = static_cast<float>(ty) + fh * 0.5f;

        SetAlpha(a);
        DrawQuadrangleAA(dcx, dcy - 5.0f, dcx + 5.0f, dcy, dcx, dcy + 5.0f, dcx - 5.0f, dcy, COLOR_GOLD, TRUE);
        DrawStringToHandle(tx + 18, ty, ITEM_TEXTS[cursor_].desc, COLOR_WHITE, fontDesc_, COLOR_EDGE);
    }

    // 操作のヒント（右寄せ）
    {
        const Hint selectHints[] = {
            {     u8"↑↓", u8"選択"},
            {"Enter / A", u8"決定"},
            {   "BS / B", u8"戻る"}
        };
        const Hint panelHints[] = {
            {"Enter / A", u8"閉じる"},
            {   "BS / B", u8"閉じる"}
        };
        const bool inPanel = (state_ == State::Panel);
        const int  kh      = GetFontSizeToHandle(fontHint_) + 8;
        DrawHintsRight(w - static_cast<int>(40.0f * sx), barY + (barH - kh) / 2, inPanel ? panelHints : selectHints, inPanel ? 2 : 3, fontHint_, amount);
    }

    ResetBlend();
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
