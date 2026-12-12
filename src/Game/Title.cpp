//---------------------------------------------------------------------------//
//!	@file	Title.cpp
//! @brief	Title
//---------------------------------------------------------------------------//
#include "Title.h"
#include "Main_menu.h"
#include "MainStage.h"
#include <System/Scene.h>
#include <WinMain.h>
#include <algorithm>    // std::clamp
#include <cmath>
#include <cstdio>    // snprintf

namespace PoittersPoint {

namespace {

//! a～b のランダムな小数
float RandRange(float a, float b)
{
    return a + (b - a) * static_cast<float>(GetRand(10000)) / 10000.0f;
}

}    // namespace

//! @brief 初期化
//! @return 初期化済み
bool Title::Init()
{
    // 画像の読み込み
    handleSky_      = LoadGraph(u8"data/Game/Title/Sky.png");
    handleBuilding_ = LoadGraph(u8"data/Game/Title/Building.png");
    handlePlayer_   = LoadGraph(u8"data/Game/Title/Player.png");
    handleLogo_     = LoadGraph(u8"data/Game/Title/Professional_Butler.png");

    // 雲（cloud_01.png ～ cloud_10.png）。幅が kLargeCloudMinWidth 以上の画像を「大きい雲」として使う
    for(int i = 0; i < kCloudImageMax; i++) {
        char path[128];
        snprintf(path, sizeof(path), "data/Game/Title/clouds/cloud_%02d.png", i + 1);
        handleCloud_[i] = LoadGraph(path);
        cloudImageW_[i] = 0;
        cloudImageH_[i] = 0;
        if(handleCloud_[i] != -1)
            GetGraphSize(handleCloud_[i], &cloudImageW_[i], &cloudImageH_[i]);
    }

    // 最初から画面に雲があるように、画面の中にばらまいておく
    cloudFrame_ = 0.0f;
    for(Cloud& cloud : clouds_) SpawnCloud(cloud, true);

    fadeAlpha_   = 0.0f;
    introTimer_  = 0.0f;
    promptTimer_ = 0.0f;
    state_       = State::Intro;

    return true;
}

void Title::Exit()
{
    for(int* handle : {&handleSky_, &handleBuilding_, &handlePlayer_, &handleLogo_}) {
        if(*handle != -1) {
            DeleteGraph(*handle);
            *handle = -1;
        }
    }
    for(int& handle : handleCloud_) {
        if(handle != -1) {
            DeleteGraph(handle);
            handle = -1;
        }
    }

    Super::Exit();
}

void Title::Update()
{
    UpdateClouds();

    // カメラ演出が終わってからの経過フレーム（「- Enter to Start -」のフェードインに使う）
    if(state_ != State::Intro)
        promptTimer_ += 1.0f;

    switch(state_) {
    case State::Intro:
        introTimer_ += 1.0f;
        // 演出が終わる、またはEnterでスキップしたら入力待ちへ
        if(introTimer_ >= kIntroFrames || Input::IsKeyDown(KEY_INPUT_RETURN)) {
            introTimer_ = kIntroFrames;
            state_      = State::WaitInput;
        }
        break;

    case State::WaitInput:
        // Enterキーが押されたら、すぐに白へフェードアウトする
        if(Input::IsKeyDown(KEY_INPUT_RETURN)) {
            state_ = State::FadeOut;
        }
        break;

    case State::FadeOut:
        // 少しずつ白くする（約0.8秒で真っ白）
        fadeAlpha_ += 5.0f;
        if(fadeAlpha_ >= 255.0f) {
            fadeAlpha_ = 255.0f;
            // 真っ白になったらメインメニューへ遷移
            // シーンはキャッシュされるので、古いものを先に解放して最初から始める（メニュー→タイトル→メニューの時のため）
            Scene::ReleaseScene(Scene::GetScene<MainMenu>());
            Scene::Change(Scene::GetScene<MainMenu>());
        }
        break;
    }
}

void Title::LateDraw()
{
    int w = WINDOW_W;
    int h = WINDOW_H;

    // --- 1. タイトル画像の描画（奥から順に重ねる） ---
    // 基準は1280x720。画面サイズに合わせて拡大縮小する
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    // カメラ演出の進行度 e: 0=アップ → 1=今のタイトル配置（ease-in-out）
    float e = 1.0f;
    if(state_ == State::Intro) {
        const float t = introTimer_ / kIntroFrames;
        e             = (t < 0.5f) ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
    }

    // ズームの中心（プレイヤーの上半身あたり）。最終的な画面上の座標
    const float fx = 665.0f * sx;
    const float fy = 470.0f * sy;

    // カメラの中心：最初は注目点が画面中央に来て、最後は元の位置に戻る
    const float cx = (w * 0.5f) * (1.0f - e) + fx * e;
    const float cy = (h * 0.5f) * (1.0f - e) + fy * e;

    // 1レイヤーを描く。startScaleは演出開始時の拡大率（終了時は1.0）
    auto drawLayer = [&](int handle, float x, float y, float dw, float dh, float startScale) {
        if(handle == -1)
            return;

        const float s  = startScale + (1.0f - startScale) * e;
        const float x0 = cx + (x - fx) * s;
        const float y0 = cy + (y - fy) * s;
        const float x1 = cx + (x + dw - fx) * s;
        const float y1 = cy + (y + dh - fy) * s;

        DrawExtendGraphF(x0, y0, x1, y1, handle, TRUE);    // Fつきで小数座標。動きが滑らかになる
    };

    // 拡大率（奥ほど小さく、手前ほど大きくすると奥行きが出る）
    // 空・ビルは全画面なので、画面外が見えないよう空は1.5以上にすること
    const float scaleSky      = 1.6f;
    const float scaleBuilding = 2.2f;
    const float scalePlayer   = 3.0f;
    const float scaleLogo     = 3.0f;

    // 拡大縮小を滑らかにする（バイリニア補間）
    SetDrawMode(DX_DRAWMODE_BILINEAR);

    // 1) 空（全画面）
    drawLayer(handleSky_, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), scaleSky);

    // 2) 雲（空とビルの間）。ドット絵なので、ぼやけないように補間なしで描く
    SetDrawMode(DX_DRAWMODE_NEAREST);
    for(const Cloud& cloud : clouds_) {
        if(cloud.image < 0 || handleCloud_[cloud.image] == -1 || cloud.alpha <= 0.0f)
            continue;

        const float cw = cloudImageW_[cloud.image] * cloud.scale;
        const float ch = cloudImageH_[cloud.image] * cloud.scale;

        // カメラ演出の拡大縮小は他のレイヤーと同じ式。整数の座標にそろえてドットをくっきりさせる
        const float s  = kCloudStartScale + (1.0f - kCloudStartScale) * e;
        const float x0 = std::floor(cx + (cloud.drawX * sx - fx) * s);
        const float y0 = std::floor(cy + (cloud.y * sy - fy) * s);
        const float x1 = std::floor(cx + ((cloud.drawX + cw) * sx - fx) * s);
        const float y1 = std::floor(cy + ((cloud.y + ch) * sy - fy) * s);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(cloud.alpha * 255.0f));
        if(cloud.flip)
            DrawModiGraphF(x1, y0, x0, y0, x0, y1, x1, y1, handleCloud_[cloud.image], TRUE);    // 左右反転
        else
            DrawModiGraphF(x0, y0, x1, y0, x1, y1, x0, y1, handleCloud_[cloud.image], TRUE);
    }
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    SetDrawMode(DX_DRAWMODE_BILINEAR);

    // 3) ビル（全画面）
    drawLayer(handleBuilding_, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), scaleBuilding);

    // 4) プレイヤー（元の縦横比を保つ）。演出の後半でフェードインする
    if(handlePlayer_ != -1) {
        int pw = 0, ph = 0;
        GetGraphSize(handlePlayer_, &pw, &ph);

        const float drawW = 260.0f * sx;
        const float drawH = drawW * static_cast<float>(ph) / static_cast<float>(pw);

        // e=0.5までは透明、e=1.0で不透明（演出後は常に1.0）
        const float playerAlpha = std::clamp((e - 0.5f) * 2.0f, 0.0f, 1.0f);
        if(playerAlpha > 0.0f) {
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(playerAlpha * 255.0f));
            drawLayer(handlePlayer_, 535.0f * sx, 385.0f * sy, drawW, drawH, scalePlayer);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        }
    }

    // 5) ロゴ（一番手前。元の縦横比を保つ）。演出の後半でフェードインする
    if(handleLogo_ != -1) {
        int lw = 0, lh = 0;
        GetGraphSize(handleLogo_, &lw, &lh);

        const float logoX = 345.0f * sx;
        const float logoY = 30.0f * sy;
        const float drawW = 630.0f * sx;
        const float drawH = drawW * static_cast<float>(lh) / static_cast<float>(lw);

        // e=0.5までは透明、e=1.0で不透明（演出後は常に1.0）
        const float logoAlpha = std::clamp((e - 0.5f) * 2.0f, 0.0f, 1.0f);
        if(logoAlpha > 0.0f) {
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(logoAlpha * 255.0f));
            drawLayer(handleLogo_, logoX, logoY, drawW, drawH, scaleLogo);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        }
    }

    // 補間モードを元に戻す（DxLibの初期値）
    SetDrawMode(DX_DRAWMODE_NEAREST);

    // --- 2. 「- Enter to Start -」の文字（白）。カメラ演出が終わって少し待ってからフェードインし、そのあとは出しっぱなし ---
    const float promptAlpha = std::clamp((promptTimer_ - kPromptDelay) / kPromptFadeFrames, 0.0f, 1.0f);
    if(promptAlpha > 0.0f) {
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(promptAlpha * 255.0f));
        SetFontSize(24);
        const char* msg = "- Enter to Start -";
        const int   mw  = GetDrawFormatStringWidth(msg);
        const int   tx  = (w - mw) / 2;
        const int   ty  = h - 148;
        DrawFormatString(tx + 1, ty + 2, GetColor(0, 0, 0), msg);    // 背景が明るいので、うすく影をつけて読みやすくする
        DrawFormatString(tx, ty, GetColor(255, 255, 255), msg);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    }

    // --- 3. フェードアウト用の白マスク（画面全体が白くなっていく） ---
    if(fadeAlpha_ > 0.0f) {
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(fadeAlpha_));
        // DrawBox(int版)で画面全体を塗ると、DxLibが「画面クリア」に置き換えて真っ黒になることがあるので、float版を使う
        DrawBoxAA(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), GetColor(255, 255, 255), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    }
}

//===========================================================================
// 雲
//===========================================================================

//! 雲を1つ作り直す（initial=true の時は画面の中、false の時は画面の左の外から出す）
void Title::SpawnCloud(Cloud& cloud, bool initial)
{
    cloud = Cloud{};

    // 大きい雲か小さい雲か（大きい雲は出にくい）
    cloud.large = GetRand(99) < kLargeCloudChance;

    // 使う画像：大きい雲は幅の広い画像、小さい雲は幅の狭い画像から選ぶ（無ければどれでも）
    int candidates[kCloudImageMax];
    int count = 0;
    for(int i = 0; i < kCloudImageMax; i++) {
        if(handleCloud_[i] != -1 && (cloudImageW_[i] >= kLargeCloudMinWidth) == cloud.large)
            candidates[count++] = i;
    }
    if(count == 0) {
        for(int i = 0; i < kCloudImageMax; i++) {
            if(handleCloud_[i] != -1)
                candidates[count++] = i;
        }
    }
    if(count == 0)
        return;    // 雲の画像が1枚も無い
    cloud.image = candidates[GetRand(count - 1)];

    // 大きさ・向き・高さ（高さは画面の上の方）
    cloud.scale = RandRange(kCloudScaleMin, kCloudScaleMax);
    cloud.flip  = GetRand(1) == 1;
    cloud.y     = cloud.large ? RandRange(kLargeCloudTopMin, kLargeCloudTopMax) : RandRange(kSmallCloudTopMin, kSmallCloudTopMax);

    // 速さ：基本は全部同じで、雲ごとにほんの少しだけ違う（±kCloudSpeedJitter）
    cloud.speed = kCloudSpeed * (1.0f + RandRange(-kCloudSpeedJitter, kCloudSpeedJitter));

    const float width = cloudImageW_[cloud.image] * cloud.scale;
    cloud.startX      = initial ? RandRange(-width * 0.5f, 1280.0f - width * 0.5f) : -width - RandRange(0.0f, 240.0f);
    cloud.spawnFrame  = cloudFrame_;

    // 画面に見えている間（出てから何フレーム目～何フレーム目か）。左から右へ流れる
    const float visibleFrom = std::max(0.0f, (-width - cloud.startX) / cloud.speed);
    const float visibleTo   = (1280.0f - cloud.startX) / cloud.speed;

    // ときどき：小さい雲はだんだん消える。大きい雲は少しだけ透ける（見えている間に起こるようにする）
    const int   chance = cloud.large ? kLargeCloudDipChance : kSmallCloudFadeChance;
    const float length = cloud.large ? kCloudDipFrames : kCloudFadeFrames;
    const float latest = visibleTo - length;
    if(GetRand(99) < chance && latest > visibleFrom)
        cloud.eventStart = RandRange(visibleFrom, latest);

    // 大きい雲が薄くなったあと、元の濃さに戻るか（戻らない時は薄いまま流れていく）
    cloud.recover = GetRand(99) < kLargeCloudRecoverChance;

    cloud.drawX = cloud.startX;
    cloud.alpha = 1.0f;
}

//! 雲を動かす。カクカクした動きにするため、kCloudStepFrames フレームに1回だけ位置と透明度を変える
void Title::UpdateClouds()
{
    cloudFrame_ += 1.0f;
    if(static_cast<int>(cloudFrame_) % kCloudStepFrames != 0)
        return;

    for(Cloud& cloud : clouds_) {
        if(cloud.image < 0)
            continue;

        // 左から右へ流れる
        const float age = cloudFrame_ - cloud.spawnFrame;
        cloud.drawX     = cloud.startX + cloud.speed * age;

        cloud.alpha = 1.0f;
        if(cloud.eventStart >= 0.0f && age >= cloud.eventStart) {
            if(cloud.large) {
                // 大きい雲：前半で少し透ける。後半は、元に戻る雲と、薄いままの雲がある
                const float u    = std::min(1.0f, (age - cloud.eventStart) / kCloudDipFrames);
                const float down = std::sin(std::min(u, 0.5f) * DX_PI_F);                         // 0 → 1（u=0.5で一番薄い）
                const float back = (cloud.recover && u > 0.5f) ? std::sin(u * DX_PI_F) : down;    // 戻る雲だけ 1 → 0
                cloud.alpha      = 1.0f - kLargeCloudDipAmount * back;
            }
            else {
                // 小さい雲：だんだん消えていく。消えきったら作り直す
                cloud.alpha = 1.0f - (age - cloud.eventStart) / kCloudFadeFrames;
                if(cloud.alpha <= 0.0f) {
                    SpawnCloud(cloud, false);
                    continue;
                }
            }
        }

        // 右の画面の外に出きったら、左の外から新しい雲を出す
        if(cloud.drawX > 1280.0f)
            SpawnCloud(cloud, false);
    }
}

}    // namespace PoittersPoint
