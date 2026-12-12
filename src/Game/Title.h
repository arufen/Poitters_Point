//---------------------------------------------------------------------------//
//!	@file	Title.h
//! @brief	Title
//---------------------------------------------------------------------------//
#pragma once
#include <System/Scene.h>

namespace PoittersPoint {

class Title : public Scene::Base
{
public:
    BP_CLASS_DECL(Title, u8"Title");

    //! @brief 初期化
    //! @return 初期化済み
    bool Init() override;

    void Update() override;

    void LateDraw() override;

    void Exit() override;

private:
    enum class State
    {
        Intro,        //!< カメラが引くオープニング演出
        WaitInput,    //!< 入力待ち状態
        FadeOut       //!< 画面が白くなるフェードアウト状態
    };

    State state_ = State::Intro;

    int   handleSky_      = -1;      //!< 空
    int   handleBuilding_ = -1;      //!< ビル
    int   handlePlayer_   = -1;      //!< プレイヤー（後ろ姿）
    int   handleLogo_     = -1;      //!< ロゴ（職業バトラー）
    float fadeAlpha_      = 0.0f;    //!< フェードアウト用アルファ値（0:透明 ～ 255:真っ白）

    float                  introTimer_  = 0.0f;     //!< オープニング演出のタイマー（フレーム）
    static constexpr float kIntroFrames = 90.0f;    //!< 演出の長さ（60fpsで1.5秒）

    //-----------------------------------------------------------------------
    // 雲（空とビルの間を流れる）
    //-----------------------------------------------------------------------
    struct Cloud
    {
        int   image      = -1;       //!< 使う画像の番号（-1:なし）
        bool  large      = false;    //!< 大きい雲か
        bool  flip       = false;    //!< 左右反転するか
        float scale      = 1.0f;     //!< 大きさ（画像の何倍か）
        float y          = 0.0f;     //!< 上端の高さ（1280x720基準）
        float startX     = 0.0f;     //!< 出てきた時の左端の位置（1280x720基準）
        float spawnFrame = 0.0f;     //!< 出てきた時の cloudFrame_
        float eventStart = -1.0f;    //!< 消え始める／透け始めるのは出てから何フレーム目か（-1:起こらない）
        bool  recover    = true;     //!< 大きい雲が薄くなったあと、元の濃さに戻るか
        float speed      = 0.0f;     //!< 流れる速さ（px/フレーム）
        float drawX      = 0.0f;     //!< 今の左端の位置（kCloudStepFrames ごとにだけ変わる）
        float alpha      = 1.0f;     //!< 今の不透明度（kCloudStepFrames ごとにだけ変わる）
    };

    //! 雲を1つ作り直す（initial=true の時は画面の中、false の時は画面の左の外から出す）
    void SpawnCloud(Cloud& cloud, bool initial);

    //! 雲を動かす（カクカクした動きにするため、何フレームかに1回だけ動かす）
    void UpdateClouds();

    static constexpr int kCloudImageMax = 10;    //!< 雲の画像の数（cloud_01.png ～ cloud_10.png）
    static constexpr int kCloudCount    = 7;     //!< 同時に出す雲の数

    int   handleCloud_[kCloudImageMax] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    int   cloudImageW_[kCloudImageMax] = {};
    int   cloudImageH_[kCloudImageMax] = {};
    Cloud clouds_[kCloudCount];
    float cloudFrame_ = 0.0f;    //!< 雲用のフレーム数

    // --- 雲の調整用の数字（位置・大きさは1280x720基準） ---
    static constexpr float kCloudSpeed              = 0.5f;      //!< 流れる速さ（px/フレーム）の基本の値。左から右へ流れる
    static constexpr float kCloudSpeedJitter        = 0.08f;     //!< 雲ごとの速さのばらつき（0.08 → ±8%）
    static constexpr int   kCloudStepFrames         = 6;         //!< 何フレームに1回動かすか（6 = 1秒に10回。大きいほどカクカク）
    static constexpr float kCloudScaleMin           = 0.7f;      //!< 大きさの最小（画像の何倍か）
    static constexpr float kCloudScaleMax           = 1.2f;      //!< 大きさの最大
    static constexpr int   kLargeCloudMinWidth      = 400;       //!< 画像の幅がこれ以上なら「大きい雲」の画像
    static constexpr int   kLargeCloudChance        = 25;        //!< 大きい雲が出る確率（%）
    static constexpr float kSmallCloudTopMin        = 20.0f;     //!< 小さい雲の上端の高さ（最小）
    static constexpr float kSmallCloudTopMax        = 360.0f;    //!< 小さい雲の上端の高さ（最大）
    static constexpr float kLargeCloudTopMin        = 0.0f;      //!< 大きい雲の上端の高さ（最小）
    static constexpr float kLargeCloudTopMax        = 260.0f;    //!< 大きい雲の上端の高さ（最大）
    static constexpr int   kSmallCloudFadeChance    = 40;        //!< 小さい雲が途中で消えていく確率（%）
    static constexpr float kCloudFadeFrames         = 360.0f;    //!< 小さい雲が消えきるまでの時間（60fpsで6秒）
    static constexpr int   kLargeCloudDipChance     = 50;        //!< 大きい雲が途中で少し透ける確率（%）
    static constexpr float kCloudDipFrames          = 480.0f;    //!< 大きい雲が透けて戻るまでの時間（60fpsで8秒。薄くなるのは前半の4秒、戻るのは後半の4秒）
    static constexpr int   kLargeCloudRecoverChance = 50;        //!< 大きい雲が薄くなったあと、元の濃さに戻る確率（%）
    static constexpr float kLargeCloudDipAmount     = 0.4f;      //!< 大きい雲が一番透けた時に減る不透明度（0.4 → 60%まで薄くなる）
    static constexpr float kCloudStartScale         = 1.9f;      //!< カメラ演出の開始時の拡大率（空とビルの間）

    float                  promptTimer_      = 0.0f;     //!< カメラ演出が終わってからのフレーム数
    static constexpr float kPromptDelay      = 20.0f;    //!< 「- Enter to Start -」が出始めるまでの待ち（60fpsで約0.3秒）
    static constexpr float kPromptFadeFrames = 40.0f;    //!< フェードインにかける時間（60fpsで約0.7秒）
};

}    // namespace PoittersPoint
