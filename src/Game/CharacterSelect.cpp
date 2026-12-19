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
const unsigned int CPU_COLOR      = 0x8C919E;    //!< NPC（CPU）の枠・帯・札の色（灰色）
const unsigned int CHARA_COLOR    = 0x3C5A96;    //!< キャラの色（カードの下の色・タイプのタグ。全キャラ共通）
const unsigned int STAT_LOW_COLOR = 0x5AAAFF;    //!< ステータスのバーの左端の色（右へいくほど金色。全キャラ共通）

//! 帯の上の文字の色（明るい黄色・灰色の帯には紺、それ以外は白）
unsigned int BandTextColor(unsigned int band)
{
    return (band == PLAYER_COLORS[3] || band == CPU_COLOR) ? COLOR_NAVY : COLOR_WHITE;
}

//---------------------------------------------------------------------------
// ステータスの表示（NpcCharacterDef.h の数字から計算するので、調整するとバーも自動で変わる）
//---------------------------------------------------------------------------
constexpr int STAT_COUNT = 5;

const char* STAT_NAMES[STAT_COUNT] = {u8"HP", u8"パワー", u8"スピード", u8"投げ速度", u8"タフさ"};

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
constexpr float CARD_W    = 200.0f;    //!< カードの幅
constexpr float CARD_H    = 150.0f;    //!< カードの高さ
constexpr float CARD_GAP  = 16.0f;     //!< カードの間隔
constexpr float CARD_Y    = 116.0f;    //!< カードの上端
constexpr float CARD_SKEW = 16.0f;     //!< カードの傾き
constexpr float CARD_LIFT = 8.0f;      //!< 選ばれているカードが浮き上がる量

constexpr float PANEL_W   = 296.0f;    //!< プレイヤー枠の幅
constexpr float PANEL_H   = 350.0f;    //!< プレイヤー枠の高さ
constexpr float PANEL_GAP = 12.0f;     //!< プレイヤー枠の間隔
constexpr float PANEL_Y   = 292.0f;    //!< プレイヤー枠の上端

constexpr float BAR_H = 68.0f;    //!< 下のバーの高さ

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
    handleSky_      = LoadGraph(u8"data/Game/Title/Sky.png");
    handleBuilding_ = LoadGraph(u8"data/Game/Title/Building.png");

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

    fontTitle_  = CreateFontToHandle(nullptr, 34, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontNameEn_ = CreateFontToHandle(nullptr, 28, 8, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontNameJp_ = CreateFontToHandle(nullptr, 16, 6, DX_FONTTYPE_ANTIALIASING_8X8);
    fontPlayer_ = CreateFontToHandle(nullptr, 22, 9, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 2);
    fontText_   = CreateFontToHandle(nullptr, 18, 5, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 1);
    fontSmall_  = CreateFontToHandle(nullptr, 15, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontTiny_   = CreateFontToHandle(nullptr, 13, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontHint_   = CreateFontToHandle(nullptr, 16, 5, DX_FONTTYPE_ANTIALIASING_8X8);
    fontReady_  = CreateFontToHandle(nullptr, 44, 9, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 3);

    state_          = State::FadeIn;
    next_           = Next::MainStage;
    frame_          = 0.0f;
    stateFrame_     = 0.0f;
    fadeAlpha_      = 255.0f;
    sceneRequested_ = false;
    for(float& f : cardFocus_) f = 0.0f;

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
    for(int* handle : {&handleSky_, &handleBuilding_}) {
        if(*handle != -1) {
            DeleteGraph(*handle);
            *handle = -1;
        }
    }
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
    for(int* font : {&fontTitle_, &fontNameEn_, &fontNameJp_, &fontPlayer_, &fontText_, &fontSmall_, &fontTiny_, &fontHint_, &fontReady_}) {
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
                state_      = State::Starting;
                stateFrame_ = 0.0f;
            }
            break;
        }

    case State::Starting:
        if(stateFrame_ >= kStartingTime)
            StartFadeOut(Next::MainStage);
        break;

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

    // 演出用のタイマー
    for(Slot& slot : slots_) {
        slot.changeAnim += 1.0f;
        slot.decideAnim += 1.0f;
        slot.cancelAnim += 1.0f;
        slot.leaveAnim  += 1.0f;
        slot.joinAnim   += 1.0f;
        slot.shake       = std::max(0.0f, slot.shake - 1.0f);
    }
    for(int i = 0; i < ROSTER_COUNT && i < kRosterMax; i++) {
        bool focused = false;
        for(const Slot& slot : slots_) {
            if(slot.active && slot.cursor == i && state_ != State::FadeIn)
                focused = true;
        }
        cardFocus_[i] += ((focused ? 1.0f : 0.0f) - cardFocus_[i]) * 0.25f;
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
    slot.joinAnim   = 0.0f;
    slot.changeAnim = 0.0f;    // 参加した時もモデルをくるっと登場させる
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
        if(state_ == State::FadeIn || state_ == State::Select) {
            if(slot.npcChosen)
                slot.leaveAnim = 0.0f;    // 決まっていたキャラが消えていく演出を始める（cursor はそのキャラのまま）
            slot.npcChosen = false;
        }
    }
}

void CharacterSelect::Undecide(Slot& slot)
{
    if(!slot.decided)
        return;
    slot.decided    = false;
    slot.cancelAnim = 0.0f;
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

        // すぐに決まる。くるっと回って登場し、決定の光を出す
        slot.cursor     = target;
        slot.npcChosen  = true;
        slot.changeAnim = 0.0f;
        slot.decideAnim = 0.0f;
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
    slot.changeAnim = 0.0f;    // モデルの登場演出をやり直す
    slot.shake      = 0.0f;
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

    // 上から1枚ずつ降りてくる
    const float enter = EaseOutCubic((frame_ - 6.0f - index * 4.0f) / 20.0f);
    const float focus = (index < kRosterMax) ? cardFocus_[index] : 0.0f;

    x = (x0 + (CARD_W + CARD_GAP) * index) * sx;
    y = (CARD_Y - CARD_LIFT * focus - (1.0f - enter) * 120.0f) * sy;
    w = CARD_W * sx;
    h = CARD_H * sy;
}

void CharacterSelect::GetPanelRect(int p, float& x, float& y, float& w, float& h) const
{
    const float sx    = static_cast<float>(WINDOW_W) / 1280.0f;
    const float sy    = static_cast<float>(WINDOW_H) / 720.0f;
    const float total = PANEL_W * MatchSetup::MAX_PLAYERS + PANEL_GAP * (MatchSetup::MAX_PLAYERS - 1);
    const float x0    = (1280.0f - total) * 0.5f;

    // 下から1枚ずつせり上がってくる
    const float enter = EaseOutCubic((frame_ - 10.0f - p * 4.0f) / 22.0f);

    x = (x0 + (PANEL_W + PANEL_GAP) * p) * sx;
    y = (PANEL_Y + (1.0f - enter) * 200.0f) * sy;
    w = PANEL_W * sx;
    h = PANEL_H * sy;
}

int CharacterSelect::HitTestCard(int mx, int my) const
{
    for(int i = 0; i < ROSTER_COUNT; i++) {
        float x, y, w, h;
        GetCardRect(i, x, y, w, h);
        if(mx >= x && mx <= x + w + CARD_SKEW && my >= y && my <= y + h)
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

    const float uiAmount = EaseOutCubic(frame_ / 30.0f);

    SetDrawMode(DX_DRAWMODE_BILINEAR);

    DrawBackground(w, h);
    DrawGoldParticles(w, h, frame_, uiAmount, 24);
    DrawHeader(w, h, uiAmount);
    for(int p = 0; p < MatchSetup::MAX_PLAYERS; p++) DrawPlayerPanel(w, h, p, uiAmount);
    DrawCards(w, h, uiAmount);
    DrawBottomBar(w, h, uiAmount);

    // 試合開始の白いフラッシュ
    if(state_ == State::Starting || state_ == State::FadeOut) {
        const float t     = (state_ == State::Starting) ? stateFrame_ : kStartingTime + stateFrame_;
        const float flash = (t < 6.0f) ? t / 6.0f : std::max(0.0f, 1.0f - (t - 6.0f) / 30.0f);
        if(next_ == Next::MainStage && flash > 0.0f) {
            SetAlpha(flash * 0.8f);
            DrawBox(0, 0, w, h, GetColor(255, 252, 240), TRUE);
        }
    }

    SetDrawMode(DX_DRAWMODE_NEAREST);

    // 暗転用の黒マスク
    if(fadeAlpha_ > 0.0f) {
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(fadeAlpha_));
        DrawBox(0, 0, w, h, GetColor(0, 0, 0), TRUE);
    }
    ResetBlend();
}

//! 背景：空とビルを暗くし、斜めの帯を流す
void CharacterSelect::DrawBackground(int w, int h)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;
    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);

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

    // 全体を濃い紺で暗くする（キャラと文字を主役にする）
    SetAlpha(0.72f);
    DrawBox(0, 0, w, h, GetColor(8, 12, 32), TRUE);

    // 斜めの帯（ゆっくり右へ流れる）
    const float shift = std::fmod(frame_ * 0.3f, 220.0f) * sx;
    for(int i = -1; i < 7; i++) {
        const float bx = (i * 220.0f) * sx + shift;
        SetAdd(0.025f);
        DrawQuadrangleAA(bx + 160.0f * sx, 0.0f, bx + 230.0f * sx, 0.0f, bx + 70.0f * sx, fh, bx, fh, GetColor(255, 210, 120), TRUE);
    }

    // 上下を少し暗くして締める
    for(int i = 0; i < 24; i++) {
        const float t  = static_cast<float>(i) / 24.0f;
        const int   y0 = static_cast<int>(t * 90.0f * sy);
        const int   y1 = static_cast<int>((t + 1.0f / 24.0f) * 90.0f * sy);
        SetAlpha(0.5f * (1.0f - t));
        DrawBox(0, y0, w, y1, GetColor(5, 8, 22), TRUE);
    }

    ResetBlend();
}

//! 見出し「CHARACTER SELECT」
void CharacterSelect::DrawHeader(int w, int h, float amount)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    const int tx = static_cast<int>(60.0f * sx);
    const int ty = static_cast<int>(26.0f * sy - (1.0f - amount) * 16.0f);

    SetAlpha(amount);
    DrawDiamond(static_cast<float>(tx) + 7.0f, static_cast<float>(ty) + 17.0f, 8.0f, COLOR_GOLD);
    DrawStringToHandle(tx + 24, ty, "CHARACTER SELECT", COLOR_GOLD, fontTitle_, COLOR_EDGE);
    DrawStringToHandle(tx + 26, ty + 40, u8"キャラクターセレクト", COLOR_DIM, fontSmall_);

    // 右へ伸びる線
    const float lineX0 = static_cast<float>(tx + 24 + TextWidth("CHARACTER SELECT", fontTitle_) + 18);
    const float lineX1 = lineX0 + (1220.0f * sx - lineX0) * amount;
    const float lineY  = static_cast<float>(ty) + 18.0f;
    DrawLineAA(lineX0, lineY, lineX1, lineY, COLOR_GOLD, 1.5f);
    SetAlpha(amount * 0.35f);
    DrawLineAA(lineX0, lineY + 4.0f, lineX0 + (lineX1 - lineX0) * 0.8f, lineY + 4.0f, COLOR_GOLD, 1.0f);

    ResetBlend();
}

//! 上に並ぶキャラのカード。選んでいるプレイヤーの色の札と枠がつく
void CharacterSelect::DrawCards(int w, int h, float amount)
{
    const float sx   = static_cast<float>(w) / 1280.0f;
    const float skew = CARD_SKEW * sx;

    for(int i = 0; i < ROSTER_COUNT; i++) {
        const RosterEntry& e = ROSTER[i];

        float x, y, cw, ch;
        GetCardRect(i, x, y, cw, ch);

        const float enter = EaseOutCubic((frame_ - 6.0f - i * 4.0f) / 20.0f);
        if(enter <= 0.0f)
            continue;

        const float f     = (i < kRosterMax) ? cardFocus_[i] : 0.0f;
        const float alpha = enter * amount;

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

        // 平行四辺形の4つの角（左上・右上・右下・左下）
        const float x0 = x + skew, y0 = y;
        const float x1 = x + cw + skew;
        const float x2 = x + cw, y2 = y + ch;
        const float x3 = x;

        // 1) 外側のにじむ光（選ばれているカード）
        if(f > 0.01f) {
            for(int g = 4; g >= 1; g--) {
                const float o = g * 3.0f;
                SetAdd(0.05f * f * alpha);
                DrawQuadrangleAA(x0 - o, y0 - o, x1 + o, y0 - o, x2 + o, y2 + o, x3 - o, y2 + o, GetColor(255, 180, 50), TRUE);
            }
        }

        // 2) 土台：紺 + 下の方にキャラの色（全キャラ共通の1色）
        SetAlpha(alpha * 0.9f);
        DrawQuadrangleAA(x0, y0, x1, y0, x2, y2, x3, y2, COLOR_NAVY, TRUE);
        SetAlpha(alpha * (0.3f + 0.25f * f));
        const float my = y + ch * 0.5f;
        const float mk = (my - y0) / ch;
        DrawQuadrangleAA(x0 - skew * mk, my, x1 - skew * mk, my, x2, y2, x3, y2, CHARA_COLOR, TRUE);

        // 3) 顔の絵：平行四辺形の中に完全に収まる四角の中だけに描く（はみ出さない）
        const int ix0    = static_cast<int>(x + skew) + 4;
        const int ix1    = static_cast<int>(x + cw) - 4;
        const int iy0    = static_cast<int>(y) + 4;
        const int iy1    = static_cast<int>(y + ch) - 28;
        const int handle = (i < kRosterMax) ? handlePortrait_[i] : -1;
        SetAlpha(alpha * (0.8f + 0.2f * f));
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
            DrawSilhouette((ix0 + ix1) * 0.5f - sw * 0.5f, static_cast<float>(iy0) + 4.0f, sw, sh, CHARA_COLOR, alpha);
            SetDrawArea(0, 0, w, h);
        }

        // 4) 下の名前
        const unsigned int nameCol = e.selectable ? LerpColor(COLOR_TEXT, COLOR_GOLD, f) : COLOR_DIM;
        SetAlpha(alpha);
        DrawCenter(static_cast<int>(x + skew * 0.5f + cw * 0.5f), static_cast<int>(y2) - 22, e.nameJp, nameCol, fontSmall_);

        // 5) 選べないキャラは暗くして「COMING SOON」
        if(!e.selectable) {
            SetAlpha(alpha * 0.55f);
            DrawQuadrangleAA(x0, y0, x1, y0, x2, y2, x3, y2, GetColor(4, 6, 16), TRUE);
            SetAlpha(alpha);
            DrawCenter(static_cast<int>(x + skew * 0.5f + cw * 0.5f), static_cast<int>(y + ch * 0.36f), "COMING SOON", COLOR_PALE_GOLD, fontSmall_);
        }

        // 6) 枠線：ふだんは暗い金色。選んでいるプレイヤーがいれば、その色の枠を外側へ重ねていく
        SetAlpha(alpha * 0.7f);
        DrawLineAA(x0, y0, x1, y0, COLOR_DARK_GOLD, 1.5f);
        DrawLineAA(x1, y0, x2, y2, COLOR_DARK_GOLD, 1.5f);
        DrawLineAA(x2, y2, x3, y2, COLOR_DARK_GOLD, 1.5f);
        DrawLineAA(x3, y2, x0, y0, COLOR_DARK_GOLD, 1.5f);
        for(int k = 0; k < ownerCount; k++) {
            const unsigned int col = PLAYER_COLORS[owners[k]];
            const float        o   = 1.5f + k * 4.0f;
            SetAlpha(alpha * f);
            DrawLineAA(x0 - o, y0 - o, x1 + o, y0 - o, col, 3.0f);
            DrawLineAA(x1 + o, y0 - o, x2 + o, y2 + o, col, 3.0f);
            DrawLineAA(x2 + o, y2 + o, x3 - o, y2 + o, col, 3.0f);
            DrawLineAA(x3 - o, y2 + o, x0 - o, y0 - o, col, 3.0f);
        }

        // 7) 札：プレイヤーは「1P」「2P」…（決定した人は「1P OK!」）、NPCは「CPU」。カードの上に横に並べる
        {
            struct Tag
            {
                char         text[16];
                bool         cpu;
                bool         decided;
                int          width;
                float        bobSeed;
                unsigned int color;
            };
            Tag tags[MatchSetup::MAX_PLAYERS + 1];
            int tagCount = 0;
            for(int k = 0; k < ownerCount; k++) {
                Tag&      t = tags[tagCount++];
                const int p = owners[k];
                t.cpu       = false;
                t.decided   = slots_[p].decided;
                t.bobSeed   = static_cast<float>(p);
                t.color     = PLAYER_COLORS[p];
                snprintf(t.text, sizeof(t.text), t.decided ? "%dP OK!" : "%dP", p + 1);
            }
            if(npcHere) {
                Tag& t    = tags[tagCount++];
                t.cpu     = true;
                t.decided = false;
                t.bobSeed = 0.0f;
                t.color   = CPU_COLOR;
                snprintf(t.text, sizeof(t.text), "CPU");
            }

            int totalW = 0;
            for(int k = 0; k < tagCount; k++) {
                tags[k].width  = TextWidth(tags[k].text, fontSmall_) + 16;
                totalW        += tags[k].width + (k > 0 ? 6 : 0);
            }

            int tx = static_cast<int>(x + skew * 0.5f + cw * 0.5f) - totalW / 2;
            for(int k = 0; k < tagCount; k++) {
                const Tag& t = tags[k];
                // プレイヤーの札はカードが選ばれると出てくる。NPCの札はいつも出ている
                const float a   = alpha * (t.cpu ? 1.0f : f);
                const float bob = (t.cpu || t.decided) ? 0.0f : std::sin(frame_ * 0.12f + t.bobSeed) * 3.0f;
                const int   ty  = static_cast<int>(y0 - 34.0f + bob);

                // 紺地にプレイヤーの色の文字（決定したらプレイヤーの色の地）。NPCは灰色
                const unsigned int line = t.color;
                const unsigned int fill = t.decided ? t.color : COLOR_NAVY;
                const unsigned int text = t.decided ? BandTextColor(t.color) : line;

                if(a > 0.01f) {
                    SetAlpha(a);
                    DrawRoundRect(tx, ty, tx + t.width, ty + 22, 6, 6, fill, TRUE);
                    DrawRoundRect(tx, ty, tx + t.width, ty + 22, 6, 6, line, FALSE);
                    const float ax = static_cast<float>(tx + t.width / 2);
                    DrawTriangleAA(ax - 6.0f, static_cast<float>(ty + 22), ax + 6.0f, static_cast<float>(ty + 22), ax, static_cast<float>(ty + 29), line, TRUE);
                    DrawCenter(tx + t.width / 2, ty + 3, t.text, text, fontSmall_);
                }
                tx += t.width + 6;
            }
        }
    }

    ResetBlend();
}

//! プレイヤー1人分の枠：選んだキャラの3Dモデル・名前・タイプ・ステータス・READY
void CharacterSelect::DrawPlayerPanel(int w, int h, int p, float amount)
{
    const float sx = static_cast<float>(w) / 1280.0f;
    const float sy = static_cast<float>(h) / 720.0f;

    float px, py, pw, ph;
    GetPanelRect(p, px, py, pw, ph);
    const float enter = EaseOutCubic((frame_ - 10.0f - p * 4.0f) / 22.0f) * amount;
    if(enter <= 0.0f)
        return;

    const Slot&        slot = slots_[p];
    const bool         cpu  = !slot.active && slot.npc;              // NPCの枠
    const unsigned int pcol = cpu ? CPU_COLOR : PLAYER_COLORS[p];    // プレイヤーの色（NPCは灰色）
    const unsigned int btxt = BandTextColor(pcol);                   // 帯の上の文字の色
    const int          x0 = static_cast<int>(px), y0 = static_cast<int>(py);
    const int          x1 = static_cast<int>(px + pw), y1 = static_cast<int>(py + ph);
    const int          cx    = (x0 + x1) / 2;
    const int          bandH = static_cast<int>(30.0f * sy);

    char label[8];
    snprintf(label, sizeof(label), "%dP", p + 1);

    //-----------------------------------------------------------------------
    // 参加していなくて、NPCもいない枠：暗くして「参加するには」を出す
    //-----------------------------------------------------------------------
    if(!slot.active && !slot.npc) {
        SetAlpha(enter * 0.55f);
        DrawRoundRect(x0, y0, x1, y1, 10, 10, GetColor(10, 14, 32), TRUE);
        SetAlpha(enter * 0.5f);
        DrawRoundRect(x0, y0, x1, y1, 10, 10, COLOR_DIM, FALSE);

        // 大きな「2P」を薄く
        SetAlpha(enter * 0.18f);
        DrawExtendStringToHandle(
            cx - static_cast<int>(TextWidth(label, fontReady_) * 1.4f / 2), y0 + static_cast<int>(100.0f * sy), 1.4, 1.4, label, pcol, fontReady_);

        // 案内（点滅）
        const float blink = 0.55f + 0.45f * std::sin(frame_ * 0.08f + p);
        SetAlpha(enter * (kEnableJoin ? blink : 0.7f));
        if(kEnableJoin) {
            DrawCenter(cx, y0 + static_cast<int>(210.0f * sy), "PRESS  A  TO JOIN", COLOR_TEXT, fontSmall_);
            DrawCenter(cx, y0 + static_cast<int>(232.0f * sy), u8"パッドの A ボタンで参加", COLOR_DIM, fontTiny_);
        }
        else {
            DrawCenter(cx, y0 + static_cast<int>(210.0f * sy), u8"4人プレイは準備中", COLOR_TEXT, fontSmall_);
            DrawCenter(cx, y0 + static_cast<int>(232.0f * sy), u8"（パッドで参加できるようになります）", COLOR_DIM, fontTiny_);
        }
        ResetBlend();
        return;
    }

    //-----------------------------------------------------------------------
    // 参加している枠（プレイヤー）と、NPCの枠（CPU・灰色）
    //-----------------------------------------------------------------------
    const RosterEntry& e       = ROSTER[slot.cursor];
    const float        open    = cpu ? 1.0f : EaseOutBack(slot.joinAnim / 16.0f);    // 参加した時にポンと開く
    const bool         waiting = cpu && !slot.npcChosen;                             // NPCのキャラがまだ決まっていない

    // 決定の度合い（1:決定中。取り消すと 1→0 にゆっくり下がって、READY や太い枠が消えていく）
    const float decideAmt = slot.decided ? 1.0f : 1.0f - EaseOutCubic(slot.cancelAnim / kCancelFrames);

    // 本体（紺）と枠。決定したら太いプレイヤーの色の枠。NPCはいつも灰色の枠
    SetAlpha(enter * 0.88f);
    DrawRoundRect(x0, y0, x1, y1, 10, 10, COLOR_NAVY, TRUE);
    SetAlpha(enter);
    DrawRoundRect(x0, y0, x1, y1, 10, 10, cpu ? pcol : COLOR_DARK_GOLD, FALSE);
    if(decideAmt > 0.0f) {
        SetAlpha(enter * decideAmt);
        DrawRoundRect(x0, y0, x1, y1, 10, 10, pcol, FALSE);
        DrawRoundRect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 10, 10, pcol, FALSE);
        DrawRoundRect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 9, 9, pcol, FALSE);
    }

    // 上の帯：プレイヤーの色で「1P」（NPCは灰色で「CPU」）と、今の状態
    SetAlpha(enter * (0.9f * open));
    DrawRoundRect(x0, y0, x1, y0 + bandH + 10, 10, 10, pcol, TRUE);
    DrawBox(x0, y0 + bandH, x1, y0 + bandH + 10, COLOR_NAVY, TRUE);    // 帯の下の角を四角く見せる
    SetAlpha(enter);
    DrawStringToHandle(x0 + 12, y0 + 4, cpu ? "CPU" : label, btxt, fontPlayer_);
    {
        const char* status = "SELECT";
        if(cpu)
            status = (slot.npcChosen || !kEnableJoin) ? "NPC" : u8"A ボタンで参加";
        else if(slot.decided)
            status = "READY!";
        const int sw = TextWidth(status, fontSmall_);
        DrawStringToHandle(x1 - 12 - sw, y0 + 8, status, btxt, fontSmall_);
    }

    // NPCのキャラがまだ決まっていない：モデルは出さず、「？」と案内だけ
    // 決まっていたキャラが取り消された直後は、登場の逆回しでくるっと回りながら消えていき、そのあと「？」が出てくる
    if(waiting) {
        const float footY  = static_cast<float>(y0) + 214.0f * sy;
        const float leaveT = Clamp01(slot.leaveAnim / kLeaveFrames);                            // 0:消え始め → 1:消え終わり
        const float showQ  = Clamp01((slot.leaveAnim - kLeaveFrames * 0.5f) / kLeaveFrames);    // 「？」と案内の出具合

        SetAlpha(0.5f * enter);
        DrawOvalAA(static_cast<float>(cx), footY, 90.0f * sx, 14.0f * sy, 40, pcol, FALSE, 1.5f);

        if(leaveT < 1.0f) {
            const float fade = 1.0f - EaseOutCubic(leaveT);
            DrawModel3D(slot.cursor, static_cast<float>(cx), footY, 168.0f * sy, kSwitchFrames * (1.0f - leaveT), enter * fade);

            // 名前も一緒に消えていく
            const int nameY = y0 + static_cast<int>(222.0f * sy);
            SetAlpha(enter * fade);
            DrawStringToHandle(x0 + 16, nameY, e.nameEn, COLOR_GOLD, fontNameEn_, COLOR_EDGE);
            DrawStringToHandle(x0 + 18, nameY + 32, e.nameJp, COLOR_WHITE, fontNameJp_);
        }

        if(showQ > 0.0f) {
            const float qa  = EaseOutCubic(showQ);
            const float bob = std::sin(frame_ * 0.06f + p) * 4.0f;
            const float pop = 0.6f + 0.4f * EaseOutBack(showQ);    // 小さい所からポンと出る
            const int   qw  = TextWidth("?", fontReady_);
            const int   qh  = GetFontSizeToHandle(fontReady_);
            const float qcy = y0 + 80.0f * sy + qh + bob;    // 「？」の真ん中の高さ
            SetAlpha(enter * 0.35f * qa);
            DrawExtendStringToHandle(
                cx - static_cast<int>(qw * 2.0f * pop / 2), static_cast<int>(qcy - qh * 2.0f * pop / 2), 2.0 * pop, 2.0 * pop, "?", pcol, fontReady_);

            SetAlpha(enter * 0.85f * qa);
            DrawCenter(cx, y0 + static_cast<int>(240.0f * sy), u8"だれが出るかは", COLOR_TEXT, fontSmall_);
            DrawCenter(cx, y0 + static_cast<int>(262.0f * sy), u8"全員が READY になると決まります", COLOR_TEXT, fontSmall_);
            SetAlpha(enter * 0.6f * qa);
            DrawCenter(cx, y0 + static_cast<int>(296.0f * sy), u8"（NPCはランダムで選ばれます）", COLOR_DIM, fontTiny_);
        }
        ResetBlend();
        return;
    }

    // 3Dモデル：足元の台と光の輪、モデル本体
    const float footY = static_cast<float>(y0) + 214.0f * sy;
    SetAdd(0.2f * enter);
    DrawOvalAA(static_cast<float>(cx), footY, 90.0f * sx, 14.0f * sy, 40, pcol, TRUE);
    SetAlpha(0.7f * enter);
    DrawOvalAA(static_cast<float>(cx), footY, 90.0f * sx, 14.0f * sy, 40, pcol, FALSE, 1.5f);
    {
        const float rt = slot.changeAnim / kSwitchFrames;
        if(rt < 1.0f) {
            const float k = EaseOutCubic(rt);
            SetAdd(0.7f * (1.0f - rt) * enter);
            DrawOvalAA(static_cast<float>(cx), footY, (30.0f + 100.0f * k) * sx, (5.0f + 15.0f * k) * sy, 40, pcol, FALSE, 3.0f);
        }
    }

    // モデル（キャラを変えた時はくるっと回って登場）
    const float modelAlpha = enter * EaseOutCubic(slot.changeAnim / 10.0f);
    if(!DrawModel3D(slot.cursor, static_cast<float>(cx), footY, 168.0f * sy, slot.changeAnim, modelAlpha)) {
        const float sh = 168.0f * sy;
        DrawSilhouette(cx - sh * 0.275f, footY - sh, sh * 0.55f, sh, CHARA_COLOR, modelAlpha);
    }

    // NPCのキャラが決まった瞬間の光
    if(cpu && slot.npcChosen) {
        const float flash = std::max(0.0f, 1.0f - slot.decideAnim / 16.0f);
        if(flash > 0.0f) {
            SetAdd(0.45f * flash * enter);
            DrawRoundRect(x0, y0, x1, y1, 10, 10, COLOR_WHITE, TRUE);
        }
    }

    // 選べないキャラは「COMING SOON」
    if(!e.selectable) {
        SetAlpha(enter * 0.8f);
        DrawBox(x0 + 20, y0 + static_cast<int>(116.0f * sy), x1 - 20, y0 + static_cast<int>(144.0f * sy), GetColor(8, 12, 32), TRUE);
        SetAlpha(enter);
        DrawCenter(cx, y0 + static_cast<int>(122.0f * sy), "COMING SOON", COLOR_PALE_GOLD, fontSmall_);
    }

    // 名前（英語・日本語）とタイプのタグ
    const int nameY = y0 + static_cast<int>(222.0f * sy);
    SetAlpha(enter);
    DrawStringToHandle(x0 + 16, nameY, e.nameEn, COLOR_GOLD, fontNameEn_, COLOR_EDGE);
    DrawStringToHandle(x0 + 18, nameY + 32, e.nameJp, COLOR_WHITE, fontNameJp_);
    {
        const int tw = TextWidth(e.type, fontTiny_);
        const int rx = x1 - 14;
        const int tx = rx - tw - 16;
        const int ty = nameY + 34;
        DrawRoundRect(tx, ty, rx, ty + 18, 9, 9, CHARA_COLOR, TRUE);
        DrawStringToHandle(tx + 8, ty + 2, e.type, COLOR_WHITE, fontTiny_);
    }

    // ステータス（小さいバー）
    float stats[STAT_COUNT] = {};
    if(e.selectable)
        ComputeStats(GetNpcCharacterDef(e.id), stats);

    const float grow   = EaseOutCubic(slot.changeAnim / 24.0f);    // バーは左から伸びる
    const int   segs   = 10;
    const int   segGap = 3;
    const int   barX0  = x0 + static_cast<int>(92.0f * sx);
    const int   barX1  = x1 - 16;
    const int   segW   = (barX1 - barX0 - segGap * (segs - 1)) / segs;
    const int   segH   = 8;
    const int   statY  = y0 + static_cast<int>(276.0f * sy);
    const int   step   = static_cast<int>(14.0f * sy);

    for(int s = 0; s < STAT_COUNT; s++) {
        const int ry = statY + s * step;
        SetAlpha(enter);
        DrawStringToHandle(x0 + 18, ry - 3, STAT_NAMES[s], COLOR_TEXT, fontTiny_);

        const float value  = stats[s] * segs * grow;
        const int   filled = e.selectable ? std::max(1, static_cast<int>(std::ceil(value - 0.001f))) : 0;
        for(int k = 0; k < segs; k++) {
            const int bx = barX0 + k * (segW + segGap);
            if(k < filled) {
                SetAlpha(enter);
                DrawBox(bx, ry, bx + segW, ry + segH, LerpColor(STAT_LOW_COLOR, COLOR_GOLD, static_cast<float>(k) / (segs - 1)), TRUE);
            }
            else {
                SetAlpha(enter * 0.6f);
                DrawBox(bx, ry, bx + segW, ry + segH, GetColor(30, 38, 70), TRUE);
            }
        }
        if(!e.selectable) {
            SetAlpha(enter);
            DrawStringToHandle(barX0 + 4, ry - 3, "???", COLOR_DIM, fontTiny_);
        }
    }

    // 決定した時の「READY!」：モデルの上に斜めの帯と大きい文字
    // 取り消した時は、帯が閉じながら文字が小さくなって消えていく
    const bool canceling = !slot.decided && slot.cancelAnim < kCancelFrames;
    if(slot.decided || canceling) {
        const float c     = canceling ? EaseOutCubic(slot.cancelAnim / kCancelFrames) : 0.0f;    // 0 → 1 で消える
        const float t     = canceling ? 999.0f : slot.decideAnim;
        const float pop   = EaseOutBack(t / 14.0f) * (1.0f - c);
        const float a     = Clamp01(t / 6.0f) * enter * (1.0f - c);
        const float cy    = static_cast<float>(y0) + 132.0f * sy;
        const float bandR = 30.0f * sy * pop;
        const float l     = static_cast<float>(x0 + 6);
        const float r     = static_cast<float>(x1 - 6);
        const float sk    = 14.0f * sx;

        SetAlpha(0.82f * a);
        DrawQuadrangleAA(l + sk, cy - bandR, r + sk, cy - bandR, r - sk, cy + bandR, l - sk, cy + bandR, GetColor(10, 14, 36), TRUE);
        SetDrawArea(x0 + 2, y0, x1 - 2, y1);
        SetAlpha(a);
        DrawLineAA(l + sk, cy - bandR, r + sk, cy - bandR, pcol, 2.0f);
        DrawLineAA(l - sk, cy + bandR, r - sk, cy + bandR, pcol, 2.0f);
        SetDrawArea(0, 0, w, h);

        const char* text  = "READY!";
        const float scale = (1.0f + (1.0f - Clamp01(t / 10.0f)) * 0.8f) * (1.0f - 0.4f * c);    // 大きく出て、元の大きさへ（消える時は縮む）
        const int   tw    = TextWidth(text, fontReady_);
        const int   fh    = GetFontSizeToHandle(fontReady_);
        DrawExtendStringToHandle(
            static_cast<int>(cx - tw * scale * 0.5f), static_cast<int>(cy - fh * scale * 0.5f), scale, scale, text, pcol, fontReady_, COLOR_EDGE);

        // 決定した瞬間の光
        const float flash = std::max(0.0f, 1.0f - t / 16.0f);
        if(flash > 0.0f) {
            SetAdd(0.5f * flash * enter);
            DrawRoundRect(x0, y0, x1, y1, 10, 10, pcol, TRUE);
        }
    }

    ResetBlend();
}

//! 下のバー：1Pが選んでいるキャラの説明と、操作のヒント
void CharacterSelect::DrawBottomBar(int w, int h, float amount)
{
    const float sx   = static_cast<float>(w) / 1280.0f;
    const float sy   = static_cast<float>(h) / 720.0f;
    const int   barH = static_cast<int>(BAR_H * sy);
    const int   barY = DrawBottomBand(w, h, barH, amount);

    const RosterEntry& e     = ROSTER[slots_[0].cursor];
    const bool         ready = (state_ == State::Ready || state_ == State::Starting);

    const char* msg = e.desc;
    if(ready)
        msg = u8"全員準備OK！ もう一度決定で試合開始。戻るで選び直し";
    else if(slots_[0].decided)
        msg = u8"ほかのプレイヤーを待っています…";

    const int fh = GetFontSizeToHandle(fontText_);
    const int tx = static_cast<int>(40.0f * sx);
    const int ty = barY + (barH - fh) / 2;
    SetAlpha(amount);
    DrawDiamond(static_cast<float>(tx) + 5.0f, static_cast<float>(ty) + fh * 0.5f, 5.0f, COLOR_GOLD);
    DrawStringToHandle(tx + 18, ty, msg, ready ? COLOR_PALE_GOLD : COLOR_WHITE, fontText_, COLOR_EDGE);

    const Hint selectHints[] = {
        {     u8"←→", u8"選択"},
        {"Enter / A", u8"決定"},
        {   "BS / B", u8"戻る"}
    };
    const Hint readyHints[] = {
        {"Enter / A",   u8"試合開始"},
        {   "BS / B", u8"キャンセル"}
    };
    const int kh = GetFontSizeToHandle(fontHint_) + 8;
    DrawHintsRight(w - static_cast<int>(30.0f * sx), barY + (barH - kh) / 2, ready ? readyHints : selectHints, ready ? 2 : 3, fontHint_, amount);

    ResetBlend();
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
bool CharacterSelect::DrawModel3D(int rosterIndex, float cx, float footY, float wantH, float changeAnim, float alpha)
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

    // --- いつもは正面を向いて立っている ---
    // キャラを変えた時だけ：小さくジャンプしながら、くるっと1回転して正面で止まる（少し縮んだ所からポンと大きくなる）
    const float t     = Clamp01(changeAnim / kSwitchFrames);
    const float spin  = (1.0f - EaseOutCubic(t)) * DX_TWO_PI_F;       // 1回転 → 0（正面）
    const float hop   = std::sin(t * DX_PI_F) * pv.height * 0.06f;    // 跳んで着地する
    const float scale = 0.88f + 0.12f * EaseOutBack(changeAnim / (kSwitchFrames * 0.7f));

    MV1SetPosition(pv.model, VGet(0.0f, -pv.minY * scale + hop, 0.0f));    // 足元を高さ0にそろえる
    MV1SetRotationXYZ(pv.model, VGet(0.0f, spin, 0.0f));                   // 0 でカメラの方（正面）を向く
    MV1SetScale(pv.model, VGet(scale, scale, scale));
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
void CharacterSelect::DrawSilhouette(float x, float y, float w, float h, unsigned int rimColor, float alpha)
{
    if(alpha <= 0.0f)
        return;

    const float cx    = x + w * 0.5f;
    const float headR = w * 0.2f;
    const float headY = y + h * 0.12f;
    const float shY   = y + h * 0.27f;    // 肩の高さ
    const float wstY  = y + h * 0.62f;    // 腰の高さ
    const float footY = y + h;

    const unsigned int body = GetColor(18, 24, 50);

    // ふちの光（テーマ色）を少し大きく描いてから、本体を重ねる
    for(int pass = 0; pass < 2; pass++) {
        const float        o   = (pass == 0) ? 3.0f : 0.0f;
        const unsigned int col = (pass == 0) ? rimColor : body;
        SetAlpha(alpha * (pass == 0 ? 0.6f : 0.95f));

        DrawCircleAA(cx, headY, headR + o, 32, col, TRUE);
        DrawQuadrangleAA(cx - w * 0.42f - o, shY + w * 0.08f, cx + w * 0.42f + o, shY + w * 0.08f, cx + w * 0.3f + o, wstY, cx - w * 0.3f - o, wstY, col, TRUE);
        DrawCircleAA(cx - w * 0.34f, shY + w * 0.1f, w * 0.1f + o, 16, col, TRUE);
        DrawCircleAA(cx + w * 0.34f, shY + w * 0.1f, w * 0.1f + o, 16, col, TRUE);
        DrawQuadrangleAA(cx - w * 0.28f - o, wstY - 1.0f, cx - w * 0.02f, wstY - 1.0f, cx - w * 0.06f, footY, cx - w * 0.26f - o, footY, col, TRUE);
        DrawQuadrangleAA(cx + w * 0.02f, wstY - 1.0f, cx + w * 0.28f + o, wstY - 1.0f, cx + w * 0.26f + o, footY, cx + w * 0.06f, footY, col, TRUE);
    }

    ResetBlend();
}

}    // namespace PoittersPoint
