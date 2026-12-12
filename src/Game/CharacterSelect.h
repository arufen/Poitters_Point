//---------------------------------------------------------------------------//
//!	@file	CharacterSelect.h
//! @brief	キャラクターセレクト
//!         試合で使うキャラを選ぶ画面。選んだキャラは MatchSetup.h に書き、MainStage がそれを読む
//!
//!         画面の作り（最大4人で遊ぶ時に、だれがどのキャラを選んだか分かるようにしてある）
//!          ・上：キャラのカード。選んでいるプレイヤーの色の札（1P赤/2P青/3P緑/4P黄）と枠、NPCの札（CPU・灰色）がつく
//!          ・下：プレイヤーごとの枠（1P～4P）。選んだキャラの3Dモデル・名前・ステータス・READY を出す
//!                参加していない枠は灰色の「CPU」の枠。最初は空で、全員が READY になるとランダムでキャラが決まる
//!          ・キャラごとの色はやめて1色にそろえ、色はプレイヤーの区別だけに使う（見やすくするため）
//!
//!         操作：1Pはキーボード(←→・A/D + Enter)・マウス・パッド1。2P～4Pはそれぞれのパッド
//!         2P～4Pの参加は、試合がまだ1人用なので kEnableJoin=false で止めてある（デバッグ画面からは参加させられる）
//---------------------------------------------------------------------------//
#pragma once
#include <System/Scene.h>
#include "MatchSetup.h"

namespace PoittersPoint {

class CharacterSelect : public Scene::Base
{
public:
    BP_CLASS_DECL(CharacterSelect, u8"CharacterSelect");

    //! @brief 初期化
    //! @return 初期化済み
    bool Init() override;

    void Update() override;

    void LateDraw() override;

    void Exit() override;

    //! デバッグ画面：2P～4Pを参加させて、4人の時の見た目を確かめられる
    void GUI() override;

private:
    //! 画面の状態
    enum class State
    {
        FadeIn,      //!< 暗転から明転（操作不可）
        Select,      //!< キャラを選んでいる（参加している全員が決定すると Ready へ）
        Ready,       //!< 全員決定済み。もう一度決定で試合開始、戻るでキャンセル
        Starting,    //!< 試合開始の演出（フラッシュ）
        FadeOut,     //!< 暗転してシーンを切り替える
    };

    //! 暗転のあとに行く先
    enum class Next
    {
        MainStage,    //!< 試合
        MainMenu,     //!< メインメニューへ戻る
    };

    //! プレイヤー1人分の選択状態
    struct Slot
    {
        bool  active     = false;     //!< このプレイヤーが参加しているか
        bool  npc        = false;     //!< 参加していない枠（試合ではNPCになる）
        bool  npcChosen  = false;     //!< NPCのキャラが決まったか（決まると cursor がそのキャラ）
        float cancelAnim = 999.0f;    //!< 決定を取り消してからのフレーム数（READY が消えていく演出に使う）
        float leaveAnim  = 999.0f;    //!< NPCのキャラが未決定に戻ってからのフレーム数（モデルが消えていく演出に使う）
        int   cursor     = 0;         //!< 選んでいるキャラ（ROSTER の番号）
        bool  decided    = false;     //!< 決定したか
        float changeAnim = 999.0f;    //!< キャラを変えてからのフレーム数（モデルの登場演出に使う）
        float decideAnim = 0.0f;      //!< 決定してからのフレーム数（READY の演出に使う）
        float shake      = 0.0f;      //!< 選べないキャラを決定しようとした時の揺れ（フレーム数）
        float joinAnim   = 0.0f;      //!< 参加してからのフレーム数（枠が開く演出に使う）
    };

    //! 3Dモデル（キャラごとに1つ。Initで読み込む）
    struct Preview
    {
        int   model  = -1;      //!< モデル
        int   anim   = -1;      //!< 待機アニメの入ったモデル
        int   attach = -1;      //!< アタッチしたアニメの番号
        float total  = 0.0f;    //!< アニメの長さ（フレーム）
        float time   = 0.0f;    //!< アニメの再生位置（フレーム）
        float speed  = 1.0f;    //!< アニメの速さ
        float minY   = 0.0f;    //!< モデルの足元の高さ（モデルの単位）
        float height = 1.0f;    //!< モデルの高さ（モデルの単位）
    };

    // --- 更新 ---
    void UpdateSlotInput(int p);              //!< 参加しているプレイヤー1人分の入力
    void UpdateJoin(int p);                   //!< 参加していないプレイヤーの「参加」入力
    void MoveCursor(Slot& slot, int dir);     //!< カーソルを左右に動かす
    void SetCursor(Slot& slot, int index);    //!< カーソルを指定のキャラに合わせる
    void Join(int p);                         //!< プレイヤーを参加させる
    void UpdateNpcSlots();                    //!< 参加していない枠をNPCの枠にする。Select の間はNPCのキャラを未決定に戻す
    void Undecide(Slot& slot);                //!< 決定を取り消す（READY が消えていく演出を始める）
    void ChooseNpcs();                        //!< 全員 READY になった時：NPCのキャラをランダムに決める
    bool AllDecided() const;                  //!< 参加している全員が決定したか
    void StartFadeOut(Next next);             //!< 暗転を始める
    void GoToNextScene();                     //!< 暗転し終わったあと、次のシーンへ切り替える
    void WriteMatchSetup() const;             //!< 選んだキャラを MatchSetup に書く

    //! 位置（マウスの当たり判定と描画で同じ値を使う）
    void GetCardRect(int index, float& x, float& y, float& w, float& h) const;
    void GetPanelRect(int p, float& x, float& y, float& w, float& h) const;
    int  HitTestCard(int mx, int my) const;

    // --- 描画 ---
    void DrawBackground(int w, int h);
    void DrawHeader(int w, int h, float amount);
    void DrawCards(int w, int h, float amount);
    void DrawPlayerPanel(int w, int h, int p, float amount);
    void DrawBottomBar(int w, int h, float amount);

    //! 3Dモデルを描く。cx=中心X、footY=足元Y、wantH=画面上の高さ(px)。描けなかったら false
    bool DrawModel3D(int rosterIndex, float cx, float footY, float wantH, float changeAnim, float alpha);

    //! カードの絵を3Dモデルから作る（証明写真のように、正面から顔～胸を撮影する）。Initで1回だけ呼ぶ
    void RenderCardThumbnails();

    //! 3Dモデル用のライトに切り替える / 元に戻す（ほかのシーンのライトに影響しないように）
    void BeginModelLight();
    void EndModelLight();

    //! 3Dモデルの色の設定（選べないキャラは黒い影にする）
    void SetModelLook(int rosterIndex, float alpha);

    //! モデルも画像も無いキャラの代わりに描く人影（x,y,w,h の箱の中に、足元をそろえて描く）
    void DrawSilhouette(float x, float y, float w, float h, unsigned int rimColor, float alpha);

    Slot slots_[MatchSetup::MAX_PLAYERS];

    State state_          = State::FadeIn;
    Next  next_           = Next::MainStage;
    float frame_          = 0.0f;      //!< シーン開始からのフレーム数
    float stateFrame_     = 0.0f;      //!< 今の状態になってからのフレーム数
    float fadeAlpha_      = 255.0f;    //!< 暗転用アルファ値（255:真っ黒 ～ 0:透明）
    bool  sceneRequested_ = false;     //!< シーン切り替えを頼んだか（2回頼まないため）

    int lastMouseX_ = -1;    //!< 前のフレームのマウス位置（動いた時だけホバーで選ぶため）
    int lastMouseY_ = -1;

    // --- 画像 ---
    int handleSky_      = -1;    //!< 背景の空
    int handleBuilding_ = -1;    //!< 背景のビル

    static constexpr int kRosterMax                  = 8;
    int                  handlePortrait_[kRosterMax] = {-1, -1, -1, -1, -1, -1, -1, -1};    //!< 用意された PNG（あればカードに使う）
    int                  cardThumb_[kRosterMax]      = {-1, -1, -1, -1, -1, -1, -1, -1};    //!< 3Dモデルを撮影して作ったカードの絵
    float                cardFocus_[kRosterMax]      = {};                                  //!< カードごとの「選ばれ具合」（0 ～ 1）
    Preview              preview_[kRosterMax];

    static constexpr int kThumbW = 256;    //!< カードの絵の幅(px)。カードの絵の枠と同じ縦横比にする
    static constexpr int kThumbH = 172;    //!< カードの絵の高さ(px)

    // ライトを元に戻すための保存場所
    VECTOR  savedLightDir_ = {};
    COLOR_F savedLightDif_ = {};
    COLOR_F savedLightAmb_ = {};

    // --- フォント ---
    int fontTitle_  = -1;    //!< 「CHARACTER SELECT」
    int fontNameEn_ = -1;    //!< キャラの英語名
    int fontNameJp_ = -1;    //!< キャラの日本語名
    int fontPlayer_ = -1;    //!< 「1P」などのプレイヤー番号
    int fontText_   = -1;    //!< 下のバーの説明文
    int fontSmall_  = -1;    //!< タグ・カードの名前
    int fontTiny_   = -1;    //!< ステータス名
    int fontHint_   = -1;    //!< 操作ヒント
    int fontReady_  = -1;    //!< 「READY!」

    // --- 調整用の数字 ---
    static constexpr bool  kEnableJoin   = false;             //!< 2P～4Pがパッドで参加できるか（試合が複数人に対応したら true にする）
    static constexpr float kFadeSpeed    = 255.0f / 48.0f;    //!< 1フレームの暗転・明転量（約0.8秒）
    static constexpr float kStartingTime = 40.0f;             //!< 試合開始の演出の長さ
    static constexpr float kShakeTime    = 18.0f;             //!< 選べないキャラの揺れの長さ
    static constexpr float kSwitchFrames = 26.0f;             //!< キャラを変えた時の演出（くるっと1回転して正面で止まる）の長さ
    static constexpr float kCancelFrames = 14.0f;             //!< 決定を取り消した時に READY が消えていく長さ
    static constexpr float kLeaveFrames  = 16.0f;             //!< NPCが未決定に戻る時にモデルが消えていく長さ
    static constexpr float kLightAmbient = 0.55f;             //!< モデルの環境光（影になる所の明るさ。大きいほど全体が明るい）
};

}    // namespace PoittersPoint
