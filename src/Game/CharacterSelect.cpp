//---------------------------------------------------------------------------//
//!	@file	CharacterSelect.cpp
//! @brief	キャラクターセレクト
//---------------------------------------------------------------------------//
#include "CharacterSelect.h"
#include "Main_menu.h"
#include "MainStage.h"
#include "UiCommon.h"
#include <System/Scene.h>
#include <WinMain.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace PoittersPoint {

// 色・イージング・キーの形などはメインメニューと共通（UiCommon.h）
using namespace Ui;

namespace {

//---------------------------------------------------------------------------
// 画面に並べるキャラ（左から順番）
//---------------------------------------------------------------------------
struct RosterEntry
{
    NpcCharacterId id;            //!< 試合で使うキャラ（selectable=false の時は使わない）
    bool           selectable;    //!< 選べるか（false = COMING SOON）
    const char*    code;          //!< タスクリストのID
    const char*    nameEn;        //!< 英語名
    const char*    nameJp;        //!< 日本語名
    const char*    type;          //!< タイプ（〇〇型）
    const char*    desc;          //!< 説明文（下のバーに出す）
    const char*    image;         //!< 用意した PNG のファイル名（data/Game/CharaSelect/ の中。無ければ3Dモデルを撮影した絵を使う）
    unsigned int   color;         //!< キャラのテーマ色（カードの色・タグの色）

    // 3D表示用。選べるキャラは NpcCharacterDef.h のモデルと idle アニメを使うので nullptr でよい
    // （選べないキャラは NpcCharacterDef.h に無いので、ここで直接指定する）
    const char* previewModel = nullptr;    //!< モデル(.mv1)
    const char* previewIdle  = nullptr;    //!< 待機アニメ(.mv1)
};

// 用意した PNG を置くフォルダ（無くてもよい）
const char* PORTRAIT_DIR = "data/Game/CharaSelect/";

// clang-format off
const RosterEntry ROSTER[] = {
    { NpcCharacterId::SALARYMAN, true,  "cha0001", "SALARYMAN", u8"サラリーマン", u8"バランス型",
      u8"クセがなく扱いやすい、バランス型の会社員。迷ったらまずはこのキャラから！",
      "Salaryman.png", 0x5AAAFF },
    { NpcCharacterId::CVS,       true,  "cha0002", "CVS",       u8"バイト",       u8"スピード型",
      u8"足が速く、投げるモーションも最速。ただしHPが低く、吹っ飛ばされやすい。",
      "CVS.png",       0x3CD278 },
    { NpcCharacterId::POLICE,    true,  "cha0003", "POLICE",    u8"警察官",       u8"ディフェンス型",
      u8"HPが多く、攻撃を受けても吹っ飛びにくい。粘り強く戦える守りのプロ。",
      "Police.png",    0xE64646 },
    { NpcCharacterId::JGSDF,     true,  "cha0004", "JGSDF",     u8"軍隊",         u8"パワー型",
      u8"力持ちで、重い物もすばやく持ち上げる。そのぶん移動は遅め。",
      "JGSDF.png",     0x96AA50 },
    { NpcCharacterId::Count,     false, "cha0005", "BANK",      u8"銀行員",       "???",
      u8"現在準備中のキャラクターです。登場をお楽しみに！",
      "Bank.png",      0xFFC83C,
      "data/Game/Models/Enemy/BANK/Bank.mv1", "data/Game/Models/Enemy/BANK/Anims/Idle.mv1" },
};
// clang-format on

constexpr int ROSTER_COUNT = static_cast<int>(sizeof(ROSTER) / sizeof(ROSTER[0]));

//---------------------------------------------------------------------------
// 色：プレイヤーの区別だけに色を使い、キャラの色は1色にそろえる（見やすくするため）
//---------------------------------------------------------------------------
const unsigned int PLAYER_COLORS[MatchSetup::MAX_PLAYERS] = {
    0xFF4646,    // 1P 赤
    0x3C8CFF,    // 2P 青
    0x3CD25A,    // 3P 緑
    0xFFC828,    // 4P 黄
};
const unsigned int CPU_COLOR = 0x8C8C8C;    //!< NPC（CPU）の帯・札の色（灰色）

// 画面の色（灰色だけ。色はプレイヤーの区別にだけ使う）
const unsigned int SEL_BG        = 0x3A3A3A;    //!< 背景（暗い灰色）
const unsigned int SEL_PANEL     = 0x2C2C2C;    //!< カード・プレイヤー枠の塗り（背景より少し暗い）
const unsigned int SEL_LINE      = 0x6A6A6A;    //!< ふだんの枠線
const unsigned int SEL_TEXT      = 0xE6E6E6;    //!< ふつうの文字
const unsigned int SEL_SUB       = 0x9A9A9A;    //!< 補足の文字
const unsigned int SEL_BAR_EMPTY = 0x4A4A4A;    //!< ステータスのバーの空き
const unsigned int SEL_BAR_FILL  = 0xD0D0D0;    //!< ステータスのバーの中身
const unsigned int SEL_DARK      = 0x202020;    //!< 明るい帯の上の文字
const unsigned int SEL_TYPE_BG   = 0x404040;    //!< タイプの札（「バランス型」など）の塗り
const unsigned int SEL_TYPE_LINE = 0x8A8A8A;    //!< タイプの札の枠
const unsigned int SEL_INFO_BG   = 0x1E2E5A;    //!< 下の説明の帯（紺色）
const unsigned int SEL_INFO_HINT = 0xB4C0DC;    //!< 下の説明の帯の操作案内の文字

//! 帯の上の文字の色（明るい黄色・灰色の帯には黒っぽい文字、それ以外は白）
unsigned int BandTextColor(unsigned int band)
{
    return (band == PLAYER_COLORS[3] || band == CPU_COLOR) ? SEL_DARK : COLOR_WHITE;
}

//---------------------------------------------------------------------------
// ステータスの表示（NpcCharacterDef.h の数字から計算するので、調整するとバーも自動で変わる）
//---------------------------------------------------------------------------
constexpr int STAT_COUNT = 5;

const char* STAT_NAMES[STAT_COUNT] = {u8"HP", u8"パワー", u8"スピード", u8"投げ速度", u8"タフさ"};

//! ステータスごとの色（バーと数字に使う。項目ごとに色を変えて見分けやすくする）
const unsigned int STAT_COLORS[STAT_COUNT] = {
    0x5CC85C,    // HP       緑
    0xE0604A,    // パワー   赤
    0x4AA8E8,    // スピード 青
    0xE8B03C,    // 投げ速度 オレンジ
    0xA884E8,    // タフさ   紫
};

//! キャラの数字を 0～1 にする（バーの長さ）
void ComputeStats(const NpcCharacterDef& def, float out[STAT_COUNT])
{
    // ランダムに散らす分は真ん中の値を使う
    const float hp       = def.hpMin + def.hpRandom * 0.5f;
    const float strength = def.strengthMin + def.strengthSteps * 0.05f;
    const float speed    = def.speedMin + def.speedSteps * 0.025f;
    const float throwSp  = def.throwAnimSpeed;
    const float tough    = def.knockbackScale > 0.0f ? 1.0f / def.knockbackScale : 1.0f;

    // 分母はバーが満タンになる値（今いるキャラの一番上より少し上）
    out[0] = Clamp01(hp / 20.0f);
    out[1] = Clamp01(strength / 2.2f);
    out[2] = Clamp01(speed / 1.4f);
    out[3] = Clamp01(throwSp / 2.5f);
    out[4] = Clamp01(tough / 1.6f);
}

//---------------------------------------------------------------------------
// レイアウト（1280x720 基準）
//---------------------------------------------------------------------------
constexpr float CARD_W   = 200.0f;    //!< カードの幅
constexpr float CARD_H   = 150.0f;    //!< カードの高さ
constexpr float CARD_GAP = 16.0f;     //!< カードの間隔
constexpr float CARD_Y   = 64.0f;     //!< カードの上端（上の札が入るよう、少しあける）

constexpr float PANEL_W   = 296.0f;    //!< プレイヤー枠の幅
constexpr float PANEL_H   = 380.0f;    //!< プレイヤー枠の高さ
constexpr float PANEL_GAP = 12.0f;     //!< プレイヤー枠の間隔
constexpr float PANEL_Y   = 228.0f;    //!< プレイヤー枠の上端

constexpr float BAR_H = 56.0f;    //!< 下の説明・操作案内の行の高さ

//---------------------------------------------------------------------------
// 入力（プレイヤーごと。1Pはキーボード＋マウス＋パッド1、2P以降はそのパッドだけ）
//---------------------------------------------------------------------------
PAD_NO PadOf(int player)
{
    return static_cast<PAD_NO>(player);
}

bool PressLeft(int p)
{
    const bool key = (p == 0) && (Input::IsKeyDown(KEY_INPUT_LEFT) || Input::IsKeyDown(KEY_INPUT_A));
    return key || IsPadOn(PAD_ID::PAD_D_LEFT, PadOf(p)) || IsPadOn(PAD_ID::PAD_LEFT, PadOf(p));
}

bool PressRight(int p)
{
    const bool key = (p == 0) && (Input::IsKeyDown(KEY_INPUT_RIGHT) || Input::IsKeyDown(KEY_INPUT_D));
    return key || IsPadOn(PAD_ID::PAD_D_RIGHT, PadOf(p)) || IsPadOn(PAD_ID::PAD_RIGHT, PadOf(p));
}

bool PressDecide(int p)
{
    const bool key = (p == 0) && (Input::IsKeyDown(KEY_INPUT_RETURN) || Input::IsKeyDown(KEY_INPUT_SPACE));
    return key || IsPadOn(PAD_ID::PAD_A, PadOf(p)) || IsPadOn(PAD_ID::PAD_START, PadOf(p));
}

//! 戻る（Escはゲーム終了に使われているので、BackSpaceにする）
bool PressBack(int p)
{
    const bool key = (p == 0) && Input::IsKeyDown(KEY_INPUT_BACK);
    return key || IsPadOn(PAD_ID::PAD_B, PadOf(p));
}

//! ファイルがあるか（無いファイルを読もうとしてログを汚さないため）
bool FileExists(const std::string& path)
{
    FILE* fp = nullptr;
    if(fopen_s(&fp, path.c_str(), "rb") != 0 || !fp)
        return false;
    fclose(fp);
    return true;
}

//! 画面全体を1色で塗る
//! DrawBox(int版)で画面全体を不透明に塗ると、DxLibが内部で「画面クリア」に置き換えてしまい、
//! このプロジェクトの描画先(HDRテクスチャ)に描かれず真っ黒になる。float版のDrawBoxAAならふつうに描かれる
void FillScreen(int w, int h, unsigned int color)
{
    DrawBoxAA(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), color, TRUE);
}

//! 枠線を描く（thick px の太さで内側へ重ねる）
void DrawFrame(int x0, int y0, int x1, int y1, unsigned int color, int thick)
{
    for(int k = 0; k < thick; k++) DrawBox(x0 + k, y0 + k, x1 - k, y1 - k, color, FALSE);
}

//! 文字の中央ぞろえ
void DrawCenter(int cx, int y, const char* text, unsigned int color, int font, unsigned int edge = 0)
{
    DrawStringToHandle(cx - TextWidth(text, font) / 2, y, text, color, font, edge);
}

}    // namespace

//===========================================================================
// 初期化・終了
//===========================================================================

//! @brief 初期化
//! @return 初期化済み
bool CharacterSelect::Init()
{
    // 用意した PNG（無いキャラは -1 のまま。3Dモデルを撮影した絵を使う）
    for(int i = 0; i < ROSTER_COUNT && i < kRosterMax; i++) {
        const std::string path = std::string(PORTRAIT_DIR) + ROSTER[i].image;
        handlePortrait_[i]     = FileExists(path) ? LoadGraph(path.c_str()) : -1;
    }

    // 3Dモデル（待機アニメつき）。選べるキャラは NpcCharacterDef.h と同じモデル・アニメを使う
    for(int i = 0; i < ROSTER_COUNT && i < kRosterMax; i++) {
        const RosterEntry& e  = ROSTER[i];
        Preview&           pv = preview_[i];
        pv                    = Preview{};

        std::string modelPath = e.previewModel ? e.previewModel : "";
        std::string idlePath  = e.previewIdle ? e.previewIdle : "";
        int         idleIndex = 0;
        if(e.selectable) {
            const NpcCharacterDef& def = GetNpcCharacterDef(e.id);
            modelPath                  = def.modelPath;
            for(const auto& a : def.animations) {
                if(a.name_ == "idle") {
                    idlePath  = a.file_path_;
                    idleIndex = static_cast<int>(a.animation_index_);
                    pv.speed  = a.animation_speed_;
                }
            }
        }
        if(modelPath.empty() || !FileExists(modelPath))
            continue;

        pv.model = MV1LoadModel(modelPath.c_str());
        if(pv.model == -1)
            continue;

        if(!idlePath.empty() && FileExists(idlePath)) {
            pv.anim = MV1LoadModel(idlePath.c_str());
            if(pv.anim != -1) {
                pv.attach = MV1AttachAnim(pv.model, idleIndex, pv.anim, TRUE);
                if(pv.attach != -1)
                    pv.total = MV1GetAttachAnimTotalTime(pv.model, pv.attach);
            }
        }

        // モデルの大きさを測る（カメラの距離を決めるのに使う。どのキャラも同じくらいの大きさに映る）
        MV1SetupReferenceMesh(pv.model, -1, TRUE);
        MV1RefreshReferenceMesh(pv.model, -1, TRUE);
        const MV1_REF_POLYGONLIST ref = MV1GetReferenceMesh(pv.model, -1, TRUE);
        pv.minY                       = ref.MinPosition.y;
        pv.height                     = std::max(1.0f, ref.MaxPosition.y - ref.MinPosition.y);
        MV1TerminateReferenceMesh(pv.model, -1, TRUE);

        // 影になる所も明るくするため、マテリアルの環境色を拡散色と同じにする
        // （環境色が黒のままだと、ライトの環境光を上げても明るくならない）
        for(int m = 0; m < MV1GetMaterialNum(pv.model); m++) MV1SetMaterialAmbColor(pv.model, m, MV1GetMaterialDifColor(pv.model, m));
    }

    // カードの絵を3Dモデルから作る（PNG を用意しなくてもカードに顔が出る）
    RenderCardThumbnails();

    fontName_   = CreateFontToHandle(nullptr, 24, 6, DX_FONTTYPE_ANTIALIASING_8X8);
    fontPlayer_ = CreateFontToHandle(nullptr, 20, 7, DX_FONTTYPE_ANTIALIASING_8X8);
    fontText_   = CreateFontToHandle(nullptr, 18, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontSmall_  = CreateFontToHandle(nullptr, 15, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontTiny_   = CreateFontToHandle(nullptr, 13, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontHint_   = CreateFontToHandle(nullptr, 16, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontReady_  = CreateFontToHandle(nullptr, 40, 7, DX_FONTTYPE_ANTIALIASING_8X8);

    state_          = State::FadeIn;
    next_           = Next::MainStage;
    frame_          = 0.0f;
    stateFrame_     = 0.0f;
    fadeAlpha_      = 255.0f;
    sceneRequested_ = false;

    // プレイヤーの席。今は1Pだけ参加。前回選んだキャラにカーソルを合わせておく
    const MatchSetup& setup = CurrentMatchSetup();
    for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) {
        Slot& slot = slots_[p];
        slot       = Slot{};
        for(int i = 0; i < ROSTER_COUNT; i++) {
            if(ROSTER[i].selectable && ROSTER[i].id == setup.playerCharacter[p])
                slot.cursor = i;
        }
    }
    Join(0);

    // 参加していない枠はNPCの枠（キャラは全員 READY になってから決まる）
    UpdateNpcSlots();

    lastMouseX_ = GetMouseX();
    lastMouseY_ = GetMouseY();

    return true;
}

void CharacterSelect::Exit()
{
    for(int* list : {handlePortrait_, cardThumb_}) {
        for(int i = 0; i < kRosterMax; i++) {
            if(list[i] != -1) {
                DeleteGraph(list[i]);
                list[i] = -1;
            }
        }
    }
    for(Preview& pv : preview_) {
        if(pv.model != -1)
            MV1DeleteModel(pv.model);
        if(pv.anim != -1)
            MV1DeleteModel(pv.anim);
        pv = Preview{};
    }
    for(int* font : {&fontName_, &fontPlayer_, &fontText_, &fontSmall_, &fontTiny_, &fontHint_, &fontReady_}) {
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

void CharacterSelect::Update()
{
    frame_      += 1.0f;
    stateFrame_ += 1.0f;

    switch(state_) {
    case State::FadeIn:
        fadeAlpha_ -= kFadeSpeed;
        if(fadeAlpha_ <= 0.0f) {
            fadeAlpha_  = 0.0f;
            state_      = State::Select;
            stateFrame_ = 0.0f;
        }
        break;

    case State::Select:
        for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) {
            if(slots_[p].active)
                UpdateSlotInput(p);
            else
                UpdateJoin(p);
            if(state_ != State::Select)    // 戻るでメニューへ行く時など
                break;
        }
        if(state_ == State::Select && AllDecided()) {
            state_      = State::Ready;
            stateFrame_ = 0.0f;
            ChooseNpcs();    // 全員 READY → NPCのキャラをランダムで決める
        }
        break;

    case State::Ready:
        {
            // 誰かが決定 → 試合開始。誰かが戻る → その人の決定を取り消して選び直し
            const bool click      = IsMouseDown(MOUSE_INPUT_LEFT);
            const bool rightClick = IsMouseDown(MOUSE_INPUT_RIGHT);
            bool       start      = click;
            for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) {
                if(!slots_[p].active)
                    continue;
                if(PressBack(p) || (p == 0 && rightClick)) {
                    Undecide(slots_[p]);
                    state_      = State::Select;
                    stateFrame_ = 0.0f;
                    start       = false;
                    break;
                }
                if(PressDecide(p))
                    start = true;
            }
            if(start && state_ == State::Ready) {
                WriteMatchSetup();
                StartFadeOut(Next::MainStage);    // すぐに暗転して試合へ
            }
            break;
        }

    case State::FadeOut:
        fadeAlpha_ += kFadeSpeed;
        if(fadeAlpha_ >= 255.0f) {
            fadeAlpha_ = 255.0f;
            GoToNextScene();
        }
        break;
    }

    // NPCの枠（参加していない枠）の管理
    UpdateNpcSlots();

    // マウスの位置は毎フレーム覚えておく（動いた時だけホバーで選ぶため）
    lastMouseX_ = GetMouseX();
    lastMouseY_ = GetMouseY();

    // 選べないキャラを決定しようとした時の揺れ
    for(Slot& slot : slots_) slot.shake = std::max(0.0f, slot.shake - 1.0f);

    // アニメーション用のタイマー（キャラを変えてから・決定してから・取り消してからのフレーム数）
    for(Slot& slot : slots_) {
        slot.changeAnim += 1.0f;
        slot.decideAnim += 1.0f;
        slot.cancelAnim += 1.0f;
    }

    // 3Dモデル：待機アニメを進める（アニメはエンジンと同じく 30フレーム/秒）
    for(Preview& pv : preview_) {
        if(pv.attach == -1 || pv.total <= 0.0f)
            continue;
        pv.time = std::fmod(pv.time + GetDeltaTime() * 30.0f * pv.speed, pv.total);
        MV1SetAttachAnimTime(pv.model, pv.attach, pv.time);
    }
}

//! 参加しているプレイヤー1人分の入力（Select の間だけ呼ばれる）
void CharacterSelect::UpdateSlotInput(int p)
{
    Slot& slot = slots_[p];

    // 決定済みの人は「戻る」で取り消しだけできる
    if(slot.decided) {
        if(PressBack(p) || (p == 0 && IsMouseDown(MOUSE_INPUT_RIGHT)))
            Undecide(slot);
        return;
    }

    if(PressLeft(p))
        MoveCursor(slot, -1);
    if(PressRight(p))
        MoveCursor(slot, +1);

    // マウスは1Pだけ：動いた時だけ、乗っているカードを選ぶ
    bool clickDecide = false;
    if(p == 0) {
        const int  mx    = GetMouseX();
        const int  my    = GetMouseY();
        const int  hover = HitTestCard(mx, my);
        const bool moved = (mx != lastMouseX_ || my != lastMouseY_);
        if(moved && hover >= 0)
            SetCursor(slot, hover);
        if(IsMouseDown(MOUSE_INPUT_LEFT) && hover >= 0) {
            SetCursor(slot, hover);
            clickDecide = true;
        }
    }

    if(PressDecide(p) || clickDecide) {
        if(ROSTER[slot.cursor].selectable) {
            slot.decided    = true;
            slot.decideAnim = 0.0f;
        }
        else {
            slot.shake = kShakeTime;    // 選べないキャラ：カードを揺らして知らせる
        }
    }
    else if(PressBack(p)) {
        if(p == 0)
            StartFadeOut(Next::MainMenu);    // 1Pが何も決めていない時の「戻る」はメインメニューへ
        else
            slot.active = false;    // 2P～4Pは抜ける
    }
}

//! 参加していないプレイヤーの「参加」入力（2P～4P。パッドの決定ボタンで参加）
void CharacterSelect::UpdateJoin(int p)
{
    if(!kEnableJoin || p == 0)
        return;
    if(PressDecide(p))
        Join(p);
}

void CharacterSelect::Join(int p)
{
    Slot& slot      = slots_[p];
    slot.active     = true;
    slot.npc        = false;    // NPCの代わりにプレイヤーが入る（カーソルはそのまま）
    slot.npcChosen  = false;
    slot.decided    = false;
    slot.changeAnim = 0.0f;    // モデルをフェードインさせる
}

void CharacterSelect::UpdateNpcSlots()
{
    // 参加していない枠がNPCの枠（試合の人数 FIGHTER_COUNT になるまで）
    int activeCount = 0;
    for(const Slot& slot : slots_) {
        if(slot.active)
            activeCount++;
    }
    int npcLeft = MatchSetup::FIGHTER_COUNT - activeCount;

    for(Slot& slot : slots_) {
        if(slot.active || npcLeft <= 0) {
            slot.npc       = false;
            slot.npcChosen = false;
            continue;
        }
        npcLeft--;
        slot.npc     = true;
        slot.decided = false;

        // まだ READY になっていない間は、NPCのキャラは未決定（モデルも出さない）
        if(state_ == State::FadeIn || state_ == State::Select)
            slot.npcChosen = false;
    }
}

void CharacterSelect::Undecide(Slot& slot)
{
    if(!slot.decided)
        return;
    slot.decided    = false;
    slot.cancelAnim = 0.0f;    // READY が縮んで消えていく
}

void CharacterSelect::ChooseNpcs()
{
    // 候補：プレイヤーが選んでいない、選べるキャラ（なるべく同じキャラが重ならないように）
    std::vector<int> pool;
    for(int i = 0; i < ROSTER_COUNT; i++) {
        if(!ROSTER[i].selectable)
            continue;
        bool taken = false;
        for(const Slot& slot : slots_) {
            if(slot.active && slot.cursor == i)
                taken = true;
        }
        if(!taken)
            pool.push_back(i);
    }

    for(Slot& slot : slots_) {
        if(!slot.npc)
            continue;

        int target = 0;
        if(!pool.empty()) {
            // 残っている候補からランダムに1つ取る
            const int k = GetRand(static_cast<int>(pool.size()) - 1);
            target      = pool[k];
            pool.erase(pool.begin() + k);
        }
        else {
            // 候補が足りない時は、選べるキャラ全部からランダム（重なってもよい）
            do {
                target = GetRand(ROSTER_COUNT - 1);
            } while(!ROSTER[target].selectable);
        }

        slot.cursor     = target;
        slot.npcChosen  = true;
        slot.changeAnim = 0.0f;    // 決まったキャラをフェードインさせる
    }
}

void CharacterSelect::MoveCursor(Slot& slot, int dir)
{
    SetCursor(slot, (slot.cursor + dir + ROSTER_COUNT) % ROSTER_COUNT);
}

void CharacterSelect::SetCursor(Slot& slot, int index)
{
    if(slot.cursor == index)
        return;
    slot.cursor     = index;
    slot.shake      = 0.0f;
    slot.changeAnim = 0.0f;    // モデル・名前・ステータスを出し直す
}

bool CharacterSelect::AllDecided() const
{
    bool any = false;
    for(const Slot& slot : slots_) {
        if(!slot.active)
            continue;
        any = true;
        if(!slot.decided)
            return false;
    }
    return any;
}

void CharacterSelect::StartFadeOut(Next next)
{
    next_       = next;
    state_      = State::FadeOut;
    stateFrame_ = 0.0f;
}

void CharacterSelect::WriteMatchSetup() const
{
    MatchSetup& setup = CurrentMatchSetup();
    setup.playerCount = 0;
    for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) {
        if(!slots_[p].active)
            continue;
        setup.playerCharacter[setup.playerCount] = ROSTER[slots_[p].cursor].id;
        setup.playerCount++;
    }

    // ランダムで決まったNPCのキャラ（MainStage は GetNpcLineUp() でこれを使う）
    setup.npcCharacter.clear();
    for(const Slot& slot : slots_) {
        if(slot.npc && slot.npcChosen)
            setup.npcCharacter.push_back(ROSTER[slot.cursor].id);
    }
}

void CharacterSelect::GoToNextScene()
{
    if(sceneRequested_)
        return;
    sceneRequested_ = true;

    // シーンはキャッシュされるので、古いものを先に解放して最初からやり直す
    if(next_ == Next::MainStage) {
        Scene::ReleaseScene(Scene::GetScene<PoittersPoint_MainStage>());
        Scene::Change(Scene::GetScene<PoittersPoint_MainStage>());
    }
    else {
        Scene::ReleaseScene(Scene::GetScene<MainMenu>());
        Scene::Change(Scene::GetScene<MainMenu>());
    }
}

void CharacterSelect::GetCardRect(int index, float& x, float& y, float& w, float& h) const
{
    const float sx    = static_cast<float>(WINDOW_W) / 1280.0f;
    const float sy    = static_cast<float>(WINDOW_H) / 720.0f;
    const float total = CARD_W * ROSTER_COUNT + CARD_GAP * (ROSTER_COUNT - 1);
    const float x0    = (1280.0f - total) * 0.5f;

    x = (x0 + (CARD_W + CARD_GAP) * index) * sx;
    y = CARD_Y * sy;
    w = CARD_W * sx;
    h = CARD_H * sy;
}

void CharacterSelect::GetPanelRect(int p, float& x, float& y, float& w, float& h) const
{
    const float sx    = static_cast<float>(WINDOW_W) / 1280.0f;
    const float sy    = static_cast<float>(WINDOW_H) / 720.0f;
    const float total = PANEL_W * MatchSetup::MAX_PLAYERS + PANEL_GAP * (MatchSetup::MAX_PLAYERS - 1);
    const float x0    = (1280.0f - total) * 0.5f;

    x = (x0 + (PANEL_W + PANEL_GAP) * p) * sx;
    y = PANEL_Y * sy;
    w = PANEL_W * sx;
    h = PANEL_H * sy;
}

int CharacterSelect::HitTestCard(int mx, int my) const
{
    for(int i = 0; i < ROSTER_COUNT; i++) {
        float x, y, w, h;
        GetCardRect(i, x, y, w, h);
        if(mx >= x && mx <= x + w && my >= y && my <= y + h)
            return i;
    }
    return -1;
}

//===========================================================================
// デバッグ画面
//===========================================================================

void CharacterSelect::GUI()
{
    Super::GUI();

    ImGui::Begin("CharacterSelect");
    {
        ImGui::Text(u8"4人プレイの見た目の確認用（2P～4Pを参加させる）");
        ImGui::Separator();
        for(int p = 1; p < MatchSetup::MAX_PLAYERS; p++) {
            Slot& slot = slots_[p];
            ImGui::PushID(p);

            bool active = slot.active;
            if(ImGui::Checkbox((std::string(u8"参加 ") + std::to_string(p + 1) + "P").c_str(), &active)) {
                if(active)
                    Join(p);
                else
                    slot.active = false;
            }
            if(slot.active) {
                ImGui::SameLine();
                if(ImGui::Button("<"))
                    MoveCursor(slot, -1);
                ImGui::SameLine();
                if(ImGui::Button(">"))
                    MoveCursor(slot, +1);
                ImGui::SameLine();
                ImGui::Text("%s", ROSTER[slot.cursor].nameEn);
                ImGui::SameLine();
                bool decided = slot.decided;
                if(ImGui::Checkbox(u8"決定", &decided)) {
                    if(!decided) {
                        Undecide(slot);
                    }
                    else if(ROSTER[slot.cursor].selectable) {
                        slot.decided    = true;
                        slot.decideAnim = 0.0f;
                    }
                }
            }
            ImGui::PopID();
        }
    }
    ImGui::End();
}

//===========================================================================
// 描画
//===========================================================================

void CharacterSelect::LateDraw()
{
    const int w = WINDOW_W;
    const int h = WINDOW_H;

    SetDrawMode(DX_DRAWMODE_BILINEAR);

    FillScreen(w, h, SEL_BG);    // 背景は暗い灰色一色
    for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) DrawPlayerPanel(w, h, p);
    DrawCards(w, h);
    DrawBottomBar(w, h);

    SetDrawMode(DX_DRAWMODE_NEAREST);

    // 暗転用の黒マスク
    if(fadeAlpha_ > 0.0f) {
        SetAlpha(fadeAlpha_ / 255.0f);
        FillScreen(w, h, GetColor(0, 0, 0));
    }
    ResetBlend();
}

//! 上に並ぶキャラのカード。選んでいるプレイヤーの色の枠と札がつく
void CharacterSelect::DrawCards(int w, int h)
{
    const float sx = static_cast<float>(w) / 1280.0f;

    for(int i = 0; i < ROSTER_COUNT; i++) {
        const RosterEntry& e = ROSTER[i];

        float x, y, cw, ch;
        GetCardRect(i, x, y, cw, ch);

        // このカードを選んでいるプレイヤー（何人でも）と、このキャラで出るNPC
        int   owners[MatchSetup::MAX_PLAYERS];
        int   ownerCount = 0;
        bool  npcHere    = false;
        float shake      = 0.0f;
        for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) {
            if(slots_[p].active && slots_[p].cursor == i) {
                owners[ownerCount++] = p;
                shake                = std::max(shake, slots_[p].shake);
            }
            if(slots_[p].npc && slots_[p].npcChosen && slots_[p].cursor == i)    // NPCはキャラが決まってから
                npcHere = true;
        }

        // 選べないキャラを決定しようとした時の揺れ
        if(shake > 0.0f)
            x += std::sin(shake * 1.8f) * shake * 0.5f * sx;

        const int x0 = static_cast<int>(x);
        const int y0 = static_cast<int>(y);
        const int x1 = static_cast<int>(x + cw);
        const int y1 = static_cast<int>(y + ch);
        const int cx = (x0 + x1) / 2;

        // 1) 土台
        DrawBox(x0, y0, x1, y1, SEL_PANEL, TRUE);

        // 2) 顔の絵（カードの上の方の四角の中）
        const int ix0    = x0 + 4;
        const int ix1    = x1 - 4;
        const int iy0    = y0 + 4;
        const int iy1    = y1 - 28;
        const int handle = (i < kRosterMax) ? handlePortrait_[i] : -1;
        if(handle != -1) {
            // 用意した PNG：画像の上の方（顔・上半身）を、枠と同じ縦横比で切り出す
            int gw = 0, gh = 0;
            GetGraphSize(handle, &gw, &gh);
            const int srcH = std::min(gh, gw * (iy1 - iy0) / std::max(1, ix1 - ix0));
            DrawRectExtendGraph(ix0, iy0, ix1, iy1, 0, 0, gw, srcH, handle, TRUE);
        }
        else if(i < kRosterMax && cardThumb_[i] != -1) {
            // PNG が無い：3Dモデルを撮影して作った絵（証明写真のような正面の顔）
            DrawExtendGraph(ix0, iy0, ix1, iy1, cardThumb_[i], TRUE);
        }
        else {
            // モデルも無い：人影の上半身
            SetDrawArea(ix0, iy0, ix1, iy1);
            const float sh = static_cast<float>(iy1 - iy0) * 2.2f;
            const float sw = sh * 0.55f;
            DrawSilhouette(cx - sw * 0.5f, static_cast<float>(iy0) + 4.0f, sw, sh);
            SetDrawArea(0, 0, w, h);
        }

        // 3) 下の名前。選べないキャラは「COMING SOON」も出す
        DrawCenter(cx, y1 - 22, e.nameJp, e.selectable ? SEL_TEXT : SEL_SUB, fontSmall_);
        if(!e.selectable)
            DrawCenter(cx, y0 + static_cast<int>(ch * 0.36f), "COMING SOON", SEL_SUB, fontSmall_);

        // 4) 枠線：ふだんは灰色。選んでいるプレイヤーがいれば、その色の枠を外側へ重ねていく
        DrawBox(x0, y0, x1, y1, SEL_LINE, FALSE);
        for(int k = 0; k < ownerCount; k++) {
            const int o = 1 + k * 4;
            SetAlpha(EaseOutCubic(slots_[owners[k]].changeAnim / kChangeFrames));    // カーソルが来た時にフェードイン
            DrawFrame(x0 - o - 2, y0 - o - 2, x1 + o + 2, y1 + o + 2, PLAYER_COLORS[owners[k]], 3);
        }
        ResetBlend();

        // 5) 札：プレイヤーは「1P」「2P」…（決定した人は「1P OK」）、NPCは「CPU」。カードの上に横に並べる
        struct Tag
        {
            char         text[16];
            bool         filled;    //!< 塗りつぶすか（決定した人・NPC）
            unsigned int color;
            int          width;
        };
        Tag tags[MatchSetup::MAX_PLAYERS + 1];
        int tagCount = 0;
        for(int k = 0; k < ownerCount; k++) {
            Tag&      t = tags[tagCount++];
            const int p = owners[k];
            t.filled    = slots_[p].decided;
            t.color     = PLAYER_COLORS[p];
            snprintf(t.text, sizeof(t.text), t.filled ? "%dP OK" : "%dP", p + 1);
        }
        if(npcHere) {
            Tag& t   = tags[tagCount++];
            t.filled = true;
            t.color  = CPU_COLOR;
            snprintf(t.text, sizeof(t.text), "CPU");
        }

        int totalW = 0;
        for(int k = 0; k < tagCount; k++) {
            tags[k].width  = TextWidth(tags[k].text, fontSmall_) + 16;
            totalW        += tags[k].width + (k > 0 ? 6 : 0);
        }

        int       tx = cx - totalW / 2;
        const int ty = y0 - 34;
        for(int k = 0; k < tagCount; k++) {
            const Tag& t = tags[k];
            DrawBox(tx, ty, tx + t.width, ty + 22, t.filled ? t.color : SEL_PANEL, TRUE);
            DrawBox(tx, ty, tx + t.width, ty + 22, t.color, FALSE);
            DrawCenter(tx + t.width / 2, ty + 3, t.text, t.filled ? BandTextColor(t.color) : t.color, fontSmall_);
            tx += t.width + 6;
        }
    }
}

//! プレイヤー1人分の枠：選んだキャラの3Dモデル・名前・タイプ・ステータス・READY
void CharacterSelect::DrawPlayerPanel(int w, int h, int p)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    float px, py, pw, ph;
    GetPanelRect(p, px, py, pw, ph);

    const Slot&        slot = slots_[p];
    const bool         cpu  = !slot.active && slot.npc;              // NPCの枠
    const unsigned int pcol = cpu ? CPU_COLOR : PLAYER_COLORS[p];    // プレイヤーの色（NPCは灰色）
    const int          x0 = static_cast<int>(px), y0 = static_cast<int>(py);
    const int          x1 = static_cast<int>(px + pw), y1 = static_cast<int>(py + ph);
    const int          cx    = (x0 + x1) / 2;
    const int          bandH = static_cast<int>(30.0f * sy);

    char label[8];
    snprintf(label, sizeof(label), "%dP", p + 1);

    //-----------------------------------------------------------------------
    // 参加していなくて、NPCもいない枠：灰色の枠に案内だけ
    //-----------------------------------------------------------------------
    if(!slot.active && !slot.npc) {
        DrawBox(x0, y0, x1, y1, SEL_PANEL, TRUE);
        DrawBox(x0, y0, x1, y1, SEL_LINE, FALSE);
        DrawStringToHandle(x0 + 12, y0 + 6, label, SEL_SUB, fontPlayer_);
        DrawCenter(cx, y0 + static_cast<int>(200.0f * sy), kEnableJoin ? u8"パッドの A ボタンで参加" : u8"4人プレイは準備中", SEL_SUB, fontSmall_);
        return;
    }

    //-----------------------------------------------------------------------
    // 参加している枠（プレイヤー）と、NPCの枠（CPU・灰色）
    //-----------------------------------------------------------------------
    const RosterEntry& e       = ROSTER[slot.cursor];
    const bool         waiting = cpu && !slot.npcChosen;    // NPCのキャラがまだ決まっていない

    // READY の出具合（0:出ていない ～ 1:出きった）。決定すると上がり、取り消すと下がる
    const float readyAmt = slot.decided ? EaseOutCubic(slot.decideAnim / kReadyInFrames) : 1.0f - EaseOutCubic(slot.cancelAnim / kReadyOutFrames);

    // 本体と枠。決定したらプレイヤーの色の太い枠がフェードインする
    DrawBox(x0, y0, x1, y1, SEL_PANEL, TRUE);
    DrawBox(x0, y0, x1, y1, SEL_LINE, FALSE);
    if(readyAmt > 0.0f) {
        SetAlpha(readyAmt);
        DrawFrame(x0, y0, x1, y1, pcol, 3);
        ResetBlend();
    }

    // 上の帯：プレイヤーの色で「1P」（NPCは灰色で「CPU」）と、今の状態
    const unsigned int btxt = BandTextColor(pcol);
    DrawBox(x0, y0, x1, y0 + bandH, pcol, TRUE);
    DrawStringToHandle(x0 + 12, y0 + (bandH - GetFontSizeToHandle(fontPlayer_)) / 2, cpu ? "CPU" : label, btxt, fontPlayer_);
    // 帯の右の状態：NPCの枠だけ「NPC」を出す（プレイヤーの枠は何も出さない。READY は枠の中の帯で分かる）
    if(cpu) {
        const char* status = (slot.npcChosen || !kEnableJoin) ? "NPC" : u8"A ボタンで参加";
        const int   sw     = TextWidth(status, fontSmall_);
        DrawStringToHandle(x1 - 12 - sw, y0 + (bandH - GetFontSizeToHandle(fontSmall_)) / 2, status, btxt, fontSmall_);
    }

    // NPCのキャラがまだ決まっていない：モデルは出さず、「？」だけ
    if(waiting) {
        DrawCenter(cx, y0 + static_cast<int>(100.0f * sy), "?", SEL_SUB, fontReady_);
        return;
    }

    // キャラを変えた時の出具合（0 → 1）。モデルは少し下からフェードインし、名前などもフェードインする
    const float appear = EaseOutCubic(slot.changeAnim / kChangeFrames);

    // 3Dモデル（足元を枠の中の決まった高さにそろえる）
    const float footY = static_cast<float>(y0) + 214.0f * sy + (1.0f - appear) * 10.0f * sy;
    if(!DrawModel3D(slot.cursor, static_cast<float>(cx), footY, 168.0f * sy, appear)) {
        const float sh = 168.0f * sy;
        SetAlpha(appear);
        DrawSilhouette(cx - sh * 0.275f, footY - sh, sh * 0.55f, sh);
    }

    SetAlpha(appear);

    // 選べないキャラは「COMING SOON」
    if(!e.selectable) {
        DrawBox(x0 + 20, y0 + static_cast<int>(116.0f * sy), x1 - 20, y0 + static_cast<int>(144.0f * sy), SEL_PANEL, TRUE);
        DrawCenter(cx, y0 + static_cast<int>(122.0f * sy), "COMING SOON", SEL_SUB, fontSmall_);
    }

    // 名前と、右にタイプの札（「バランス型」など。枠で囲んで見やすくする）
    const int nameY  = y0 + static_cast<int>(224.0f * sy);
    const int nameFh = GetFontSizeToHandle(fontName_);
    DrawStringToHandle(x0 + 16, nameY, e.nameJp, SEL_TEXT, fontName_);
    {
        const int tw   = TextWidth(e.type, fontSmall_);
        const int tfh  = GetFontSizeToHandle(fontSmall_);
        const int padX = 8;
        const int padY = 3;
        const int bx1  = x1 - 16;
        const int bx0  = bx1 - tw - padX * 2;
        const int by0  = nameY + (nameFh - tfh) / 2 - padY;    // 名前の高さの真ん中にそろえる
        const int by1  = by0 + tfh + padY * 2;
        DrawBox(bx0, by0, bx1, by1, SEL_TYPE_BG, TRUE);
        DrawBox(bx0, by0, bx1, by1, SEL_TYPE_LINE, FALSE);
        DrawStringToHandle(bx0 + padX, by0 + padY, e.type, SEL_TEXT, fontSmall_);
    }

    // ステータス：名前・10マスの目盛り・数字（1～10）。マスの数と数字は同じ
    // キャラを変えた時は、マスが左から順に埋まっていく
    float stats[STAT_COUNT] = {};
    if(e.selectable)
        ComputeStats(GetNpcCharacterDef(e.id), stats);

    // 数字は1文字ずつ同じ幅のマスに入れて、右の端と位がきれいにそろうようにする
    int digitW = 0;
    for(const char* d : {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"}) digitW = std::max(digitW, TextWidth(d, fontSmall_));
    const int numRight = x1 - 16;    // 数字の右端
    const int numW     = digitW * 2;

    const int   segs    = 10;
    const int   segGap  = 3;
    const int   barH    = static_cast<int>(10.0f * sy);
    const int   labelFh = GetFontSizeToHandle(fontSmall_);
    const int   barX0   = x0 + static_cast<int>(96.0f * sx);
    const int   barX1   = numRight - numW - 10;    // 右に数字を置く分あける
    const int   segW    = (barX1 - barX0 - segGap * (segs - 1)) / segs;
    const int   statY   = y0 + static_cast<int>(266.0f * sy);
    const int   step    = static_cast<int>(22.0f * sy);
    const float fill    = EaseOutCubic(slot.changeAnim / kStatFillFrames);    // マスが埋まっていく進み具合

    for(int s = 0; s < STAT_COUNT; s++) {
        const int rowY = statY + s * step;               // 文字の上端
        const int barY = rowY + (labelFh - barH) / 2;    // バーは文字の高さの真ん中
        ResetBlend();
        DrawStringToHandle(x0 + 16, rowY, STAT_NAMES[s], SEL_TEXT, fontSmall_);

        if(!e.selectable) {
            SetAlpha(appear);
            DrawStringToHandle(barX0, rowY, "???", SEL_SUB, fontSmall_);
            continue;
        }

        const int value  = std::clamp(static_cast<int>(std::ceil(stats[s] * segs - 0.001f)), 1, segs);
        const int filled = static_cast<int>(std::ceil(value * fill - 0.001f));
        for(int k = 0; k < segs; k++) {
            const int bx = barX0 + k * (segW + segGap);
            DrawBox(bx, barY, bx + segW, barY + barH, k < filled ? STAT_COLORS[s] : SEL_BAR_EMPTY, TRUE);
        }

        char num[4];
        snprintf(num, sizeof(num), "%d", value);
        const int len = static_cast<int>(std::strlen(num));
        SetAlpha(appear);
        for(int c = 0; c < len; c++) {
            const char ch[2] = {num[c], '\0'};
            const int  cellX = numRight - (len - c) * digitW;    // 右から1の位、10の位のマス
            DrawStringToHandle(cellX + (digitW - TextWidth(ch, fontSmall_)) / 2, rowY, ch, STAT_COLORS[s], fontSmall_);
        }
    }
    ResetBlend();

    // 決定したら「READY」：モデルの上に、少し右肩上がりに傾いたプレイヤーの色の帯と文字
    // 帯の左上と右下の角には黒い三角をつける
    // 出る時は帯が真ん中から左右へ伸びて、文字が少し遅れてフェードインする。取り消すと逆に縮んで消える
    if(readyAmt > 0.0f) {
        const float bcx   = static_cast<float>(cx);
        const float bcy   = static_cast<float>(y0) + 132.0f * sy;
        const float fullW = (static_cast<float>(x1 - x0) * 0.5f) - 28.0f * sx;    // 帯の幅の半分（左右をあけて枠とくっつかないように）
        const float hw    = fullW * readyAmt;
        const float hh    = 24.0f * sy;                           // 帯の高さの半分
        const float angle = -kReadyTiltDeg * DX_PI_F / 180.0f;    // 画面はyが下向きなので、マイナスで右肩上がり
        const float ca    = std::cos(angle);
        const float sa    = std::sin(angle);

        // 帯の中の座標 (u, v)（中心が0、右と下がプラス）を画面の座標にする
        auto toScreen = [&](float u, float v, float& outX, float& outY) {
            outX = bcx + u * ca - v * sa;
            outY = bcy + u * sa + v * ca;
        };

        float ax, ay, bx, by, cx2, cy2, dx, dy;
        toScreen(-hw, -hh, ax, ay);    // 左上
        toScreen(hw, -hh, bx, by);     // 右上
        toScreen(hw, hh, cx2, cy2);    // 右下
        toScreen(-hw, hh, dx, dy);     // 左下
        DrawQuadrangleAA(ax, ay, bx, by, cx2, cy2, dx, dy, pcol, TRUE);

        // 黒い三角：左上の角と右下の角（帯が短い間は帯からはみ出さない大きさにする）
        const float tri = std::min(hh * 1.1f, hw);
        float       px1, py1, px2, py2;
        toScreen(-hw + tri, -hh, px1, py1);
        toScreen(-hw, -hh + tri, px2, py2);
        DrawTriangleAA(ax, ay, px1, py1, px2, py2, GetColor(0, 0, 0), TRUE);
        toScreen(hw - tri, hh, px1, py1);
        toScreen(hw, hh - tri, px2, py2);
        DrawTriangleAA(cx2, cy2, px1, py1, px2, py2, GetColor(0, 0, 0), TRUE);

        // 文字も帯と同じだけ傾ける（文字の真ん中を中心に回す）。出る時は帯が半分ほど伸びてからフェードイン
        const float textAmt = slot.decided ? Clamp01((slot.decideAnim - kReadyInFrames * 0.4f) / (kReadyInFrames * 0.6f)) : readyAmt;
        if(textAmt > 0.0f) {
            const char* text = "READY";
            const int   tw   = TextWidth(text, fontReady_);
            const int   fh   = GetFontSizeToHandle(fontReady_);
            SetAlpha(textAmt);
            DrawRotaStringFToHandle(bcx, bcy, 1.0, 1.0, tw * 0.5, fh * 0.5, angle, btxt, fontReady_, 0, FALSE, text);
            ResetBlend();
        }
    }
}

//! 下の紺色の帯：1Pが選んでいるキャラの説明と、操作の案内
void CharacterSelect::DrawBottomBar(int w, int h)
{
    const float sx   = static_cast<float>(w) / 1280.0f;
    const float sy   = static_cast<float>(h) / 720.0f;
    const int   barH = static_cast<int>(BAR_H * sy);
    const int   barY = h - barH;

    DrawBox(0, barY, w, h, SEL_INFO_BG, TRUE);

    const RosterEntry& e     = ROSTER[slots_[0].cursor];
    const bool         ready = (state_ == State::Ready);

    const char* msg = e.desc;
    if(ready)
        msg = u8"全員準備OK。もう一度決定で試合開始、戻るで選び直し";
    else if(slots_[0].decided)
        msg = u8"ほかのプレイヤーを待っています";

    const int fh = GetFontSizeToHandle(fontText_);
    DrawStringToHandle(static_cast<int>(40.0f * sx), barY + (barH - fh) / 2, msg, COLOR_WHITE, fontText_);

    const char* hint = ready ? u8"Enter / A : 試合開始　　BS / B : キャンセル" : u8"←→ : 選択　　Enter / A : 決定　　BS / B : 戻る";
    const int   hh   = GetFontSizeToHandle(fontHint_);
    DrawStringToHandle(w - static_cast<int>(30.0f * sx) - TextWidth(hint, fontHint_), barY + (barH - hh) / 2, hint, SEL_INFO_HINT, fontHint_);
}

//===========================================================================
// 3Dモデル
//===========================================================================

//! 3Dモデルの色の設定。選べないキャラは黒い影のように描く（正体はお楽しみ）
void CharacterSelect::SetModelLook(int rosterIndex, float alpha)
{
    const int  model  = preview_[rosterIndex].model;
    const bool hidden = !ROSTER[rosterIndex].selectable;
    MV1SetOpacityRate(model, alpha);
    MV1SetDifColorScale(model, hidden ? GetColorF(0.05f, 0.06f, 0.12f, 1.0f) : GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
    MV1SetAmbColorScale(model, hidden ? GetColorF(0.0f, 0.0f, 0.0f, 1.0f) : GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
    MV1SetSpcColorScale(model, hidden ? GetColorF(0.0f, 0.0f, 0.0f, 1.0f) : GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
}

//! 3Dモデルを描く。正面を向いて待機アニメで動く。キャラを変えた時はくるっと回って登場する
//! 足元が (cx, footY)、画面上の高さが wantH(px) になるようにカメラを置く
bool CharacterSelect::DrawModel3D(int rosterIndex, float cx, float footY, float wantH, float alpha)
{
    if(rosterIndex < 0 || rosterIndex >= kRosterMax)
        return false;
    const Preview& pv = preview_[rosterIndex];
    if(pv.model == -1)
        return false;
    if(alpha <= 0.0f)
        return true;

    const int w = WINDOW_W;
    const int h = WINDOW_H;

    // 正面を向いて立っている（待機アニメだけで動く）
    MV1SetPosition(pv.model, VGet(0.0f, -pv.minY, 0.0f));    // 足元を高さ0にそろえる
    MV1SetRotationXYZ(pv.model, VGet(0.0f, 0.0f, 0.0f));     // 0 でカメラの方（正面）を向く
    MV1SetScale(pv.model, VGet(1.0f, 1.0f, 1.0f));
    SetModelLook(rosterIndex, alpha);

    // --- カメラ：モデルの高さが画面上で wantH になる距離から、体の真ん中を見る ---
    const float fov     = 30.0f * DX_PI_F / 180.0f;
    const float dist    = pv.height * static_cast<float>(h) / (wantH * 2.0f * std::tan(fov * 0.5f));
    const float centerY = pv.height * 0.5f;

    SetCameraScreenCenter(cx, footY - wantH * 0.5f);    // カメラの中心を枠の中にずらす
    SetupCamera_Perspective(fov);
    SetCameraNearFar(dist * 0.1f, dist * 10.0f);
    SetCameraPositionAndTarget_UpVecY(VGet(0.0f, centerY + pv.height * 0.04f, -dist), VGet(0.0f, centerY, 0.0f));

    // 2Dの背景の上に描くので、Zバッファーだけ消してから描く（枠どうしは重ならない）
    ClearDrawScreenZBuffer();
    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);
    ResetBlend();

    BeginModelLight();
    MV1DrawModel(pv.model);
    EndModelLight();

    // カメラを元に戻す（ほかのシーンや2D描画に影響しないように。値は WinMain の初期設定と同じ）
    SetCameraScreenCenter(static_cast<float>(w) * 0.5f, static_cast<float>(h) * 0.5f);
    SetCameraNearFar(1.0f, 150.0f);
    SetupCamera_Perspective(45.0f * DX_PI_F / 180.0f);

    return true;
}

//! ライト：正面の少し上から当てて、環境光も上げる（暗い所ができないように）
//! EndModelLight() で元に戻すので、ほかのシーンのライトには影響しない
void CharacterSelect::BeginModelLight()
{
    savedLightDir_ = GetLightDirection();
    savedLightDif_ = GetLightDifColor();
    savedLightAmb_ = GetLightAmbColor();
    SetLightDirection(VNorm(VGet(0.25f, -0.45f, 1.0f)));    // カメラ側(手前)から奥へ、少し上・左から
    SetLightDifColor(GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
    SetLightAmbColor(GetColorF(kLightAmbient, kLightAmbient, kLightAmbient, 1.0f));
}

void CharacterSelect::EndModelLight()
{
    SetLightDirection(savedLightDir_);
    SetLightDifColor(savedLightDif_);
    SetLightAmbColor(savedLightAmb_);
}

//! カードの絵を3Dモデルから作る（証明写真のように、正面・顔の高さから、顔～胸を撮る）
//! 背景は透明なので、カードの色が透けて見える
void CharacterSelect::RenderCardThumbnails()
{
    const int oldScreen = GetDrawScreen();

    for(int i = 0; i < ROSTER_COUNT && i < kRosterMax; i++) {
        Preview& pv = preview_[i];
        if(pv.model == -1)
            continue;

        cardThumb_[i] = MakeScreen(kThumbW, kThumbH, TRUE);    // 透明つきの描画先
        if(cardThumb_[i] == -1)
            continue;

        SetDrawScreen(cardThumb_[i]);            // ※描画先を変えるとカメラ設定が初期化されるので、この後で設定する
        FillGraph(cardThumb_[i], 0, 0, 0, 0);    // 透明で塗りつぶす
        ClearDrawScreenZBuffer();
        SetUseZBuffer3D(TRUE);
        SetWriteZBuffer3D(TRUE);
        ResetBlend();

        // 待機アニメの最初のポーズで、まっすぐ正面を向かせる
        if(pv.attach != -1)
            MV1SetAttachAnimTime(pv.model, pv.attach, 0.0f);
        MV1SetPosition(pv.model, VGet(0.0f, -pv.minY, 0.0f));
        MV1SetRotationXYZ(pv.model, VGet(0.0f, 0.0f, 0.0f));
        MV1SetScale(pv.model, VGet(1.0f, 1.0f, 1.0f));
        SetModelLook(i, 1.0f);

        // 頭の位置：頭の骨があればそこから、無ければ高さの割合で決める
        float headX = 0.0f;
        float headY = pv.height * 0.75f;    // 頭の付け根（首）の高さ
        for(const char* name : {"mixamorig:Head", "Head", "head", "mixamorig1:Head"}) {
            const int frame = MV1SearchFrame(pv.model, name);
            if(frame >= 0) {
                const VECTOR pos = MV1GetFramePosition(pv.model, frame);
                headX            = pos.x;
                headY            = pos.y;
                break;
            }
        }
        const float headTop  = pv.height;    // 頭のてっぺん（モデルの一番上）
        const float headSize = std::max(headTop - headY, pv.height * 0.12f);

        // 証明写真のように：頭のてっぺんの少し上から、胸のあたりまでを、顔の高さの正面から撮る
        // 望遠ぎみ（画角が狭い）にすると、上から見下ろしたようなゆがみが出にくい
        const float fov     = 14.0f * DX_PI_F / 180.0f;
        const float topY    = headTop + headSize * 0.25f;    // 写真の上端（頭の上に少し余白）
        const float bottomY = headY - headSize * 0.75f;      // 写真の下端（胸のあたり）
        const float viewH   = topY - bottomY;
        const float centerY = (topY + bottomY) * 0.5f;
        const float dist    = viewH / (2.0f * std::tan(fov * 0.5f));
        const float eyeY    = headY + headSize * 0.45f;    // カメラは顔の高さ（見下ろさない）

        SetCameraScreenCenter(kThumbW * 0.5f, kThumbH * 0.5f);
        SetupCamera_Perspective(fov);
        SetCameraNearFar(dist * 0.2f, dist * 5.0f);
        // カメラの高さは顔、見る点は写真の真ん中と同じ高さにして、水平に撮る（上下のずれは画面中心で調整）
        SetCameraPositionAndTarget_UpVecY(VGet(headX, eyeY, -dist), VGet(headX, eyeY, 0.0f));
        const float shiftPx = (eyeY - centerY) / viewH * kThumbH;    // 写真の真ん中が絵の真ん中に来るようにずらす
        SetCameraScreenCenter(kThumbW * 0.5f, kThumbH * 0.5f - shiftPx);

        BeginModelLight();
        MV1DrawModel(pv.model);
        EndModelLight();
    }

    // 描画先とカメラを元に戻す
    SetDrawScreen(oldScreen);
    SetCameraScreenCenter(static_cast<float>(WINDOW_W) * 0.5f, static_cast<float>(WINDOW_H) * 0.5f);
    SetCameraNearFar(1.0f, 150.0f);
    SetupCamera_Perspective(45.0f * DX_PI_F / 180.0f);
}

//! モデルも画像も無いキャラの代わりの人影（頭・肩・胴）。足元を y+h にそろえる
void CharacterSelect::DrawSilhouette(float x, float y, float w, float h)
{
    const float cx    = x + w * 0.5f;
    const float headR = w * 0.2f;
    const float headY = y + h * 0.12f;
    const float shY   = y + h * 0.27f;    // 肩の高さ
    const float wstY  = y + h * 0.62f;    // 腰の高さ
    const float footY = y + h;

    const unsigned int col = GetColor(85, 85, 85);

    DrawCircleAA(cx, headY, headR, 32, col, TRUE);
    DrawQuadrangleAA(cx - w * 0.42f, shY + w * 0.08f, cx + w * 0.42f, shY + w * 0.08f, cx + w * 0.3f, wstY, cx - w * 0.3f, wstY, col, TRUE);
    DrawCircleAA(cx - w * 0.34f, shY + w * 0.1f, w * 0.1f, 16, col, TRUE);
    DrawCircleAA(cx + w * 0.34f, shY + w * 0.1f, w * 0.1f, 16, col, TRUE);
    DrawQuadrangleAA(cx - w * 0.28f, wstY - 1.0f, cx - w * 0.02f, wstY - 1.0f, cx - w * 0.06f, footY, cx - w * 0.26f, footY, col, TRUE);
    DrawQuadrangleAA(cx + w * 0.02f, wstY - 1.0f, cx + w * 0.28f, wstY - 1.0f, cx + w * 0.26f, footY, cx + w * 0.06f, footY, col, TRUE);
}

}    // namespace PoittersPoint
