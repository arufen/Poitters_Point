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
        FadeIn,     //!< 白から明けるフェードイン（操作不可）
        Select,     //!< 項目を選んでいる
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
    void DrawItems();
    void DrawPanel(int w, int h);

    State state_      = State::FadeIn;
    int   cursor_     = 0;     //!< 選んでいる項目
    int   lastMouseX_ = -1;    //!< 前のフレームのマウス位置（動いた時だけホバーで選ぶため）
    int   lastMouseY_ = -1;

    float frame_          = 0.0f;      //!< シーン開始からのフレーム数（演出用）
    float stateFrame_     = 0.0f;      //!< 今の状態になってからのフレーム数
    float fadeAlpha_      = 255.0f;    //!< フェード用アルファ値（255:真っ白/真っ黒 ～ 0:透明）
    float panelOpen_      = 0.0f;      //!< パネルの開き具合（0:閉 ～ 1:開）
    bool  sceneRequested_ = false;     //!< シーン切り替えを頼んだか（2回頼まないため）

    // --- フォント（グローバルのフォントサイズを変えないよう、自分で持つ） ---
    int fontItem_       = -1;    //!< 項目の名前
    int fontItemSub_    = -1;    //!< パネルの小見出し
    int fontHeader_     = -1;    //!< パネルの項目見出し
    int fontHint_       = -1;    //!< 操作ヒント
    int fontPanelTitle_ = -1;    //!< パネルの見出し
    int fontPanelText_  = -1;    //!< パネルの本文

    // --- 調整用の数字 ---
    static constexpr float kFadeSpeed = 255.0f / 48.0f;    //!< 1フレームの暗転・明転量（約0.8秒）
};

}    // namespace PoittersPoint
