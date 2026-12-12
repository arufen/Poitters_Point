//---------------------------------------------------------------------------//
//!	@file	Main_menu.h
//! @brief	メインメニュー
//!         GAME START / HOW TO PLAY / OPTIONS / BACK TO TITLE を選ぶ画面
//!         キーボード(↑↓・W/S + Enter)、マウス(ホバー + クリック)、パッド(十字キー/スティック + A)に対応
//---------------------------------------------------------------------------//
#pragma once
#include <System/Scene.h>

namespace PoittersPoint {

class MainMenu : public Scene::Base
{
public:
    BP_CLASS_DECL(MainMenu, u8"MainMenu");

    //! @brief 初期化
    //! @return 初期化済み
    bool Init() override;

    void Update() override;

    void LateDraw() override;

    void Exit() override;

private:
    //! 画面の状態
    enum class State
    {
        FadeIn,     //!< 暗転から明転するフェードイン（操作不可）
        Select,     //!< 項目を選んでいる
        Decided,    //!< 決定した項目が点滅している（操作不可）
        Panel,      //!< HOW TO PLAY / OPTIONS のパネルを開いている
        FadeOut,    //!< 暗転してシーンを切り替える
    };

    //! メニューの項目（上から並ぶ順番）
    enum class Item
    {
        GameStart,
        HowToPlay,
        Options,
        BackToTitle,
        Count
    };

    static constexpr int kItemCount = static_cast<int>(Item::Count);

    //! 決定した項目の処理（パネルを開く or 暗転を始める）
    void Decide();

    //! 暗転し終わったあと、選んだシーンへ切り替える
    void GoToNextScene();

    //! 項目のボタンの位置を計算する（マウスの当たり判定と描画で同じ値を使う）
    void GetItemRect(int index, float& x, float& y, float& w, float& h) const;

    //! マウスが乗っている項目の番号を返す（乗っていなければ -1）
    int HitTestItem(int mx, int my) const;

    // --- 描画 ---
    void DrawBackground(int w, int h);
    void DrawParticles(int w, int h, float amount);
    void DrawLogo(int w, int h, float amount);
    void DrawItems(int w, int h);
    void DrawBottomBar(int w, int h, float amount);
    void DrawPanel(int w, int h);

    State state_      = State::FadeIn;
    int   cursor_     = 0;     //!< 選んでいる項目
    int   lastMouseX_ = -1;    //!< 前のフレームのマウス位置（動いた時だけホバーで選ぶため）
    int   lastMouseY_ = -1;

    float frame_          = 0.0f;      //!< シーン開始からのフレーム数（演出用）
    float stateFrame_     = 0.0f;      //!< 今の状態になってからのフレーム数
    float fadeAlpha_      = 255.0f;    //!< 暗転用アルファ値（255:真っ黒 ～ 0:透明）
    float panelOpen_      = 0.0f;      //!< パネルの開き具合（0:閉 ～ 1:開）
    float sweepFrame_     = 0.0f;      //!< 光の筋のタイマー（項目が変わると0に戻る）
    int   sweepCursor_    = -1;        //!< 光の筋を流している項目（cursor_ と違ったらやり直す）
    bool  sceneRequested_ = false;     //!< シーン切り替えを頼んだか（2回頼まないため）

    //! 項目ごとの「選ばれ具合」（0 ～ 1）。カーソル移動をなめらかに見せる
    float itemFocus_[kItemCount] = {};

    // --- 画像 ---
    int handleSky_      = -1;    //!< 背景の空
    int handleBuilding_ = -1;    //!< 背景のビル
    int handlePlayer_   = -1;    //!< プレイヤー（後ろ姿）
    int handleLogo_     = -1;    //!< ロゴ（職業バトラー）
    int handleGold_     = -1;    //!< 選んだ項目を塗る金色のグラデーション（Initで作る）

    // --- フォント（グローバルのフォントサイズを変えないよう、自分で持つ） ---
    int fontItem_       = -1;    //!< 項目の英語名
    int fontItemSub_    = -1;    //!< 項目の日本語名
    int fontHeader_     = -1;    //!< 「MAIN MENU」の見出し
    int fontDesc_       = -1;    //!< 下の説明文
    int fontHint_       = -1;    //!< 操作ヒント
    int fontPanelTitle_ = -1;    //!< パネルの見出し
    int fontPanelText_  = -1;    //!< パネルの本文

    // --- 調整用の数字 ---
    static constexpr float kFadeSpeed      = 255.0f / 48.0f;    //!< 1フレームの暗転・明転量（約0.8秒）
    static constexpr float kDecideFrames   = 36.0f;             //!< 決定後に点滅する時間
    static constexpr float kItemEnterDelay = 6.0f;              //!< 項目が1つずつスライドインする間隔
    static constexpr float kItemEnterTime  = 22.0f;             //!< 1つの項目がスライドインし終わる時間
    static constexpr float kSweepFrames    = 40.0f;             //!< 光の筋がボタンを横切る時間（大きいほど遅い）
    static constexpr float kSweepInterval  = 150.0f;            //!< 光の筋が出る間隔（横切る時間より大きくすること）
};

}    // namespace PoittersPoint
