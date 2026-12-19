//---------------------------------------------------------------------------
//!	@file	Player.cpp
//! @brief	Player
//---------------------------------------------------------------------------

#include "Player.h"
#include "Npc.h"
#include "MainStage.h"
#include "Component/ComponentCameraController.h"
#include "Component/ComponentCharacterStats.h"
#include "Component/ComponentPlayerState.h"
#include "Component/ComponentPlayerPickUpTrigger.h"
#include "Component/ComponentArenaBounds.h"
#include "Component/ComponentGroundShadow.h"
#include "Component/ComponentMatch.h"
#include "Component/ComponentKnockdown.h"
#include "Component/ComponentJump.h"
#include "StageConfig.h"
#include "Game/Component/ComponentStateIdleWalk.h"
#include "Component/ComponentStateIdleWalk.h"
#include "Component/ComponentSpecialAction.h"
#include <cstring>
#include <string>
#include <vector>

namespace {
//One entry of the bottom HP row: who it is and where the HP comes from(下のHP列の1人分：誰のHPか)
struct HpEntry
{
    std::string                label;       //Name shown above the bar(バーの上に出す名前)
    ComponentCharacterStatsPtr stats;       //HP source(HPの元になるステータス)
    ComponentSpecialActionPtr  special;     //(必殺技になるステータス)
    bool                       isPlayer;    //True = the human player(プレイヤー本人ならtrue)
};

//Draw text with a black shadow so it is easy to read on any ground(どんな地面の上でも読めるように、黒い影つきで文字を描く)
void DrawTextWithShadow(int x, int y, const char* text, unsigned int color)
{
    DrawString(x + 1, y + 1, text, GetColor(0, 0, 0));
    DrawString(x, y, text, color);
}

//Bar color changes with the HP ratio: green -> yellow -> red(HPの割合でバーの色を変える：緑→黄→赤)
unsigned int GetHpBarColor(float ratio)
{
    if(ratio > 0.5f)
        return GetColor(60, 200, 60);    //Green(緑)
    if(ratio > 0.25f)
        return GetColor(240, 200, 0);    //Yellow(黄)
    return GetColor(230, 40, 40);        //Red(赤)
}

//Draw one HP panel. (x, barY) is the top-left of the bar(HPパネルを1つ描く。(x, barY)がバーの左上)
void DrawHpPanel(int x, int barY, int w, int h, const HpEntry& entry)
{
    const ComponentCharacterStats& stats = *entry.stats;

    bool  dead  = stats.IsDead();
    float ratio = stats.GetHPRatio();

    //Text line sits right above the bar. Use the current font size, so we never change the global font(文字はバーのすぐ上。今のフォントサイズを使うので、全体のフォントは変えない)
    int textY = barY - GetFontSize() - 2;

    //Name on the left. The player is yellow like the PLAYER marker. Dead = gray(左に名前。プレイヤーは頭上のPLAYERと同じ黄色。死亡は灰色)
    unsigned int nameColor = entry.isPlayer ? GetColor(255, 220, 0) : GetColor(255, 255, 255);
    if(dead)
        nameColor = GetColor(130, 130, 130);

    DrawTextWithShadow(x, textY, entry.label.c_str(), nameColor);

    //HP numbers on the right, or K.O. when dead(右にHPの数字。死んでいたらK.O.)
    std::string hpText = dead ? "K.O." : std::to_string(stats.GetHP()) + "/" + std::to_string(stats.GetMaxHP());
    int         textW  = GetDrawStringWidth(hpText.c_str(), (int)hpText.size());

    DrawTextWithShadow(x + w - textW, textY, hpText.c_str(), dead ? GetColor(230, 40, 40) : GetColor(255, 255, 255));

    //Bar: background, HP fill, border. Same look as the old player bar(バー：背景・HP・枠。前のプレイヤーのバーと同じ見た目)
    DrawBox(x, barY, x + w, barY + h, GetColor(50, 50, 50), TRUE);

    int fillW = (int)(w * ratio);
    if(!dead && fillW < 2)
        fillW = 2;    //Still alive = always show a tiny bit(生きている間は少しだけ必ず見せる)

    if(!dead)
        DrawBox(x, barY, x + fillW, barY + h, GetHpBarColor(ratio), TRUE);

    DrawBox(x, barY, x + w, barY + h, GetColor(255, 255, 255), FALSE);

    //Speed potion active: cyan outline and a thin timer line under the bar(スピードポーション中：水色の外枠と、バーの下に残り時間の細い線)
    if(stats.HasSpeedBuff()) {
        unsigned int cyan = GetColor(0, 220, 255);
        DrawBox(x - 1, barY - 1, x + w + 1, barY + h + 1, cyan, FALSE);
        DrawBox(x, barY + h + 3, x + (int)(w * stats.GetSpeedBuffRatio()), barY + h + 6, cyan, TRUE);
    }
    if(entry.special) {
        int spY = barY + h + 8;                                         // スピードバフ線のさらに少し下
        DrawBox(x, spY, x + w, spY + 4, GetColor(40, 40, 40), TRUE);    // 背景

        unsigned int spColor = entry.special->IsActive() ? GetColor(255, 140, 0) :    // 無敵中はオレンジ
                                   entry.special->IsReady() ? GetColor(255, 220, 0)
                                                            :    // 満タン時は黄色
                                   GetColor(100, 180, 255);      // 充電中は水色
        DrawBox(x, spY, x + (int)(w * entry.special->GetGaugeRatio()), spY + 4, spColor, TRUE);
    }
}
}    // namespace

namespace PoittersPoint {
//! @brief 初期化 / Initialize
//! @return 初期化終了 / Initialization finished
bool Player::Init()
{
    Super::Init();

    SetName("Player");

    //[DELETE] "auto player = Scene::Object::Create<Object>("Player");" was here. It made a SECOND, empty object also named "Player"
    //that was never used, and anything that searched for "Player" by name could find that empty one instead of us
    //([削除] ここに「auto player = Scene::Object::Create<Object>("Player");」があった。使われない空のオブジェクトを
    // もう1つ「Player」という名前で作っていたので、名前で「Player」を探す処理が、自分ではなくその空のほうを見つけることがあった)
    //[CHANGE] Model, animations, stats and knockback now come from NpcCharacterDef.h, so the player can be any character.
    //Salaryman by default (the same model, animations and numbers as before). MainStage switches it to the picked character
    //([変更] モデル・アニメ・ステータス・ふっとびはNpcCharacterDef.hから読むので、プレイヤーはどのキャラにもなれる。
    // 初期はサラリーマン(前と同じモデル・アニメ・数字)。MainStageが選ばれたキャラに切り替える)
    ApplyCharacter(NpcCharacterId::SALARYMAN);
    SetTranslate({0, 5, 0});

    AddComponent<ComponentPlayerState>();
    AddComponent<ComponentCameraController>();

    auto col = AddComponent<ComponentCollisionCapsule>()    //
                   ->SetRadius(3.0f)
                   ->SetHeight(23.4f);

    col->UseGravity();
    //[ADD] Stronger gravity (StageConfig). The engine multiplies this by 100 inside([追加] 強めの重力(StageConfig)。エンジンの中で100倍される)
    col->SetGravity(float3{0.0f, -StageConfig::CHARACTER_GRAVITY / 100.0f, 0.0f});
    col->SetCollisionGroup(ComponentCollision::CollisionGroup::PLAYER);

    AddComponent<ComponentPlayerPickUpTrigger>();

    //[ADD] Jump (Space / pad A), to get on desks([追加] ジャンプ(Space/パッドA)。机に乗るため)
    AddComponent<ComponentJump>();

    //Invisible wall, so the player can not fall off the stage(見えない壁。プレイヤーがステージから落ちないように)
    AddComponent<ComponentArenaBounds>();

    //Round shadow under the feet(足元の丸い影)
    AddComponent<ComponentGroundShadow>()->SetRadius(StageConfig::PLAYER_SHADOW_RADIUS);

    //(ComponentKnockdown was added by ApplyCharacter() above: slide back, drop the item, red bar until getting up)
    //(ComponentKnockdownは上のApplyCharacter()で追加済み：後ろに滑って、物を落とし、起き上がるまで赤いバー)

    //UI
    UI_key_e = LoadGraph("data/Game/UI/E_Key.png");

    return true;
}

//[ADD] Become a character from NpcCharacterDef.h (the same data the NPCs use)
//([追加] NpcCharacterDef.hのキャラになる(NPCと同じデータ))
void Player::ApplyCharacter(NpcCharacterId id)
{
    characterId_    = id;
    const auto& def = GetNpcCharacterDef(id);

    //Animations: the data calls the move animation "run", but ComponentStateIdleWalk plays "walk", so add it under both names
    //(アニメ：データでは移動アニメを「run」と呼ぶが、ComponentStateIdleWalkは「walk」を再生するので、両方の名前で入れる)
    std::vector<Animation::Desc> anims = def.animations;
    for(const auto& a : def.animations) {
        if(a.name_ == "run") {
            Animation::Desc walk = a;
            walk.name_           = "walk";
            anims.push_back(walk);
        }
    }

    //Remove the old model first, so this can switch characters after Init()(先に古いモデルを外すので、Init()の後でもキャラを変えられる)
    RemoveComponent<ComponentModel>();
    AddComponent<ComponentModel>(def.modelPath)->SetAnimation(anims);

    //Stats with a small random spread, like the NPCs(NPCと同じく、少しランダムに散らしたステータス)
    auto stats = GetComponent<ComponentCharacterStats>();
    if(!stats)
        stats = AddComponent<ComponentCharacterStats>();
    stats->SetMaxHP(def.hpMin + GetRand(def.hpRandom), true)
        ->SetStrength(def.strengthMin + GetRand(def.strengthSteps) * 0.1f)
        ->SetSpeed(def.speedMin + GetRand(def.speedSteps) * 0.05f);
    stats->SetThrowPower(def.throwPower, def.hitPower);    //[ADD] cha0004 JGSDF: throws far and hard([追加] cha0004 軍隊：遠く・強く投げる)
    stats->SetItemSkill(def.itemSkill);                    //[ADD] cha0005 BANK: good with items([追加] cha0005 銀行員：アイテムの扱いがうまい)

    //The player walks with ComponentStateIdleWalk, so its speed is copied there every frame in Update()
    //(プレイヤーはComponentStateIdleWalkで歩くので、速さはUpdate()で毎フレームそこへ写す)
    moveSpeed_ = stats->GetSpeed() / stats->GetSpeedMultiplier();    //Without the potion buff(ポーションのバフ抜き)

    //Throw timing of this character(このキャラの投げのタイミング)
    throwAnimSpeed_    = def.throwAnimSpeed > 0.0f ? def.throwAnimSpeed : 1.0f;
    throwReleaseRatio_ = def.throwReleaseRatio;

    //Getting hit: light characters are blown further(当たった時：軽いキャラは遠くへ飛ぶ)
    auto knock = GetComponent<ComponentKnockdown>();
    if(!knock)
        knock = AddComponent<ComponentKnockdown>();
    knock->SetKnockbackScale(def.knockbackScale);
    // [ADD] SALARYMAN（サラリーマン）の時だけスペシャルアクション（残業モード）を使えるようにする
    // [ADD] CSV（バイト）の時だけスペシャルアクション（ワンオペの極み）を使えるようにする
    if(id == NpcCharacterId::SALARYMAN) {
        auto special = GetComponent<ComponentSpecialAction>();
        if(!special)
            special = AddComponent<ComponentSpecialAction>();
        special->SetType(SpecialActionType::Invincible)->SetDuration(5.0f)->SetChargeTime(20.0f);
    }
    else if(id == NpcCharacterId::CVS) {
        auto special = GetComponent<ComponentSpecialAction>();
        if(!special)
            special = AddComponent<ComponentSpecialAction>();
        special->SetType(SpecialActionType::SpeedLift)
            ->SetDuration(5.0f)
            ->SetChargeTime(20.0f)
            ->SetSpeedMultiplier(1.5f);    // 移動速度1.5倍（お好みで調整してください）
    }
    else {
        RemoveComponent<ComponentSpecialAction>();
    }
}

void Player::Update()
{
    Super::Update();

    //[ADD] Walk speed of the chosen character (the speed potion is added inside ComponentStateIdleWalk)
    //([追加] 選んだキャラの歩く速さ(スピードポーションはComponentStateIdleWalkの中で掛けられる))
    if(auto walk = GetComponent<ComponentStateIdleWalk>()) {
        float spMult = 1.0f;
        if(auto special = GetComponent<ComponentSpecialAction>())
            spMult = special->GetSpeedMultiplier();

        walk->SetMoveSpeed(moveSpeed_ * spMult);
    }

    //Frozen during the countdown, after K.O. and after the match ended: no walking, no pickup, no throw
    //(カウントダウン中・K.O.後・試合終了後は動けない：歩けない、拾えない、投げられない)
    if(!ComponentMatch::CanAct(this)) {
        if(auto walk = GetComponent<ComponentStateIdleWalk>())
            walk->SetStatus(Component::StatusBit::Enable, false);

        //[CHANGE] While the down/getup animation is playing (or lying after K.O.), do NOT play "idle" over it
        //([変更] down/getupのアニメ中(K.O.で倒れたままの時も)は、上から「idle」を再生しない)
        auto knock     = GetComponent<ComponentKnockdown>();
        bool knockAnim = knock && knock->IsPlayingKnockAnimation();
        if(auto mdl = GetComponent<ComponentModel>(); mdl && !knockAnim)
            mdl->PlayAnimationNoSame("idle", true);

        //[ADD] Getting hit cancels a throw that was in progress (the item was already dropped)
        //([追加] 当たったら途中の投げを取り消す(物はもう落としている))
        throwTimer_    = 0.0f;
        throwReleased_ = false;
        return;
    }

    auto pickUpTrigger = GetComponent<ComponentPlayerPickUpTrigger>();

    if(!pickUpTrigger)
        return;

    auto mdl  = GetComponent<ComponentModel>();
    auto walk = GetComponent<ComponentStateIdleWalk>();

    bool lifting = pickUpTrigger->IsLifting();
    bool holding = pickUpTrigger->HasItem();

    //持ち上げが終わったら、次の持ち上げで速さを再計算させる(持ち上げが終わったら次の持ち上げで速さを再計算する)
    if(!lifting)
        liftAnimStarted_ = false;

    //再生中の投げアニメ：腕伸展フレーム付近でアイテムを離す
    if(throwTimer_ > 0.0f) {
        throwTimer_ += GetDeltaTime();

        if(!throwReleased_ && throwTimer_ >= throwReleaseTime_) {
            throwReleased_ = true;
            pickUpTrigger->ThrowItem();
        }

        //アニメーション再生が終わったら通常に戻す
        if(throwTimer_ >= throwAnimTime_) {
            throwTimer_    = 0.0f;
            throwReleased_ = false;
        }
    }

    //アイテムを持ち上げている間と投げている間は動けない。歩くコンポーネントをオフ/オンする(持ち上げ中と投げ中は動けない。歩くコンポーネントをオフ/オンする)
    if(walk)
        walk->SetStatus(Component::StatusBit::Enable, !lifting && throwTimer_ <= 0.0f);

    //[ADD] Jump: Space / pad A. Not while lifting or throwing (same rule as walking). Only when standing on the floor
    //([追加] ジャンプ：Space/パッドA。持ち上げ中・投げ中はできない(歩くのと同じルール)。床に立っている時だけ)
    if(!lifting && throwTimer_ <= 0.0f && (Input::IsKeyDown(KEY_INPUT_SPACE) || IsPadOn(PAD_ID::PAD_A))) {
        if(auto jump = GetComponent<ComponentJump>())
            jump->TryJump();
    }

    //持ち上げ中はOR_Animsの「持ち始め」モーションを1回だけ再生(持ち上げ中はOR_Animsの持ち始めモーションを1回だけ再生)
    if(lifting) {
        if(walk)
            walk->SetAnimationsEnabled(false);

        auto special     = GetComponent<ComponentSpecialAction>();
        bool instantLift = (special && special->IsSpeedLiftActive());

        if(mdl) {
            // 即時持ち上げ（dur <= 0.001f）なら最大速度で再生、そうでなければ dur に合わせる
            float native = mdl->GetAnimationTotalTime("carryStart");
            float dur    = pickUpTrigger->GetLiftDuration();
            if(instantLift || dur <= 0.001f) {
                mdl->SetAnimationSpeed("carryStart", maxLiftAnimSpeed_);
            }
            //持ち上げの初回だけ、物の大きさに応じた速さをcarryStartに設定する(大きくて重い物ほどゆっくり、小さい物ほど速く)
            else if(!liftAnimStarted_) {
                liftAnimStarted_ = true;

                float native = mdl->GetAnimationTotalTime("carryStart");    //速度1.0fでの総フレーム数(frame単位)
                float dur    = pickUpTrigger->GetLiftDuration();            //物の大きさで決まった持ち上げ時間(秒)

                //play_time_はframe単位で dt*kAnimFps_*speed 進むので、dur秒で終わる速さ = native / (kAnimFps_ * dur)
                float speed = 1.0f;
                if(native > 0.0f && dur > 0.001f)
                    speed = native / (kAnimFps_ * dur);

                if(speed < minLiftAnimSpeed_)
                    speed = minLiftAnimSpeed_;
                if(speed > maxLiftAnimSpeed_)
                    speed = maxLiftAnimSpeed_;

                mdl->SetAnimationSpeed("carryStart", speed);
            }

            mdl->PlayAnimationNoSame("carryStart", false, 0.2f, 0.0f);
        }

        return;
    }

    //投げ中はアニメ再生に任せてタイマーを待つ(投げ中はアニメ再生に任せてタイマーを待つ)
    if(throwTimer_ > 0.0f)
        return;

    if(holding) {
        //歩くコンポーネントにidle/walkで上書きさせない(歩くコンポーネントにidle/walkで上書きさせない)
        if(walk)
            walk->SetAnimationsEnabled(false);

        if(mdl) {
            //歩く時はOR_AnimsのCarry_walk、 stand時はCarry_start_1の終点ポーズを保持(歩く時はOR_AnimsのCarry_walk、立っている時はCarry_start_1の終点ポーズを保持)
            if(Input::IsKey(KEY_INPUT_W) || Input::IsKey(KEY_INPUT_S) || Input::IsKey(KEY_INPUT_A) || Input::IsKey(KEY_INPUT_D))
                mdl->PlayAnimationNoSame("carryWalk", true, 0.2f, 0.0f);
            else
                mdl->PlayAnimationNoSame("carryHold", false, 0.3f, 33.0f);    //終点ポーズ(start_time=33f)
        }
    }
    else if(walk) {
        //手ぶら：歩くコンポーネントにidle/walkを戻す(手ぶら：歩くコンポーネントにidle/walkを戻す)
        walk->SetAnimationsEnabled(true);
    }

    //Eキー：持っていれば投げる、持っていなければ拾う。1回押しのみ有効(Eキー：持っていれば投げる、持っていなければ拾う。1回押しのみ有効)
    if(!Input::IsKeyDown(KEY_INPUT_E))
        return;

    if(holding) {
        //実再生長(frame)を読み取り、腕伸展フレーム位置(割合)でアイテムを離すようにリリース/終了時刻を決める
        float native = mdl ? mdl->GetAnimationTotalTime("throw") : 0.0f;

        //投げアニメ開始
        if(mdl)
            mdl->PlayAnimation("throw", false, 0.2f, 0.0f);

        //nativeはframe単位。実秒=frame/kAnimFps_。腕伸展は全体のthrowReleaseRatio_位置で投げる
        if(native > 0.0f) {
            //[CHANGE] Divide by the animation speed: a faster throw (e.g. CVS 2.5x) also ends sooner
            //([変更] アニメの速さで割る：速い投げ(例：CVSは2.5倍)は早く終わる)
            throwAnimTime_    = native / (kAnimFps_ * throwAnimSpeed_);
            throwReleaseTime_ = throwAnimTime_ * throwReleaseRatio_;
        }

        throwTimer_    = 0.01f;
        throwReleased_ = false;
    }
    else {
        pickUpTrigger->PickUpItem();
    }
}

void Player::PostDraw()
{
    //Always show who the player is(いつもプレイヤーが誰か分かるように表示する)
    DrawPlayerMarker();
    DrawPickUpIcon();
    DrawHpHud();
}

void Player::DrawPickUpIcon()
{
    auto pickUpTrigger = GetComponent<ComponentPlayerPickUpTrigger>();
    if(!pickUpTrigger)
        return;

    auto item = pickUpTrigger->GetNearbyItem();
    if(!item)
        return;

    //Item world position -> screen position, so the icon floats right above the item(アイテムのワールド座標を画面座標に変換して、アイテムの真上にアイコンを出す)
    float3        pos        = item->GetTranslate();
    DxLib::VECTOR world_pos  = {pos.x, pos.y + 5.0f, pos.z};
    DxLib::VECTOR screen_pos = ConvWorldPosToScreenPos(world_pos);

    DrawRotaGraphF(screen_pos.x, screen_pos.y, 0.05f, 0.0f, UI_key_e, 1);
}

void Player::DrawHpHud()
{
    //Collect everyone who has HP. The player is always first (left), then the NPCs(HPを持つ全員を集める。プレイヤーが一番左、そのあとNPC)
    std::vector<HpEntry> entries;

    if(auto myStats = GetComponent<ComponentCharacterStats>()) {
        auto mySpecial = GetComponent<ComponentSpecialAction>();
        entries.push_back({"PLAYER", myStats, mySpecial, true});
    }

    //[CHANGE] Show the character name (CVS / POLICE / JGSDF) instead of "NPC 1, NPC 2...", so you can tell who is who
    //([変更] 「NPC 1, NPC 2…」ではなくキャラ名(CVS/POLICE/JGSDF)を出す。誰が誰か分かるように)
    for(auto& npc : Scene::GetObjectsPtr<PoittersPoint::Npc>()) {
        if(auto npcStats = npc->GetComponent<ComponentCharacterStats>())
            entries.push_back({npc->GetCharacterDef().name, npcStats, nullptr, false});
    }

    if(entries.empty())
        return;

    //Layout in pixels(レイアウト(ピクセル))
    const int barH   = 18;    //Bar height(バーの高さ)
    const int gap    = 30;    //Space between panels(パネルの間隔)
    const int margin = 20;    //Space from the screen edge(画面の端からの余白)
    int       count  = (int)entries.size();

    //Each panel is 200px like before, but gets smaller if the window is too narrow(1パネル200pxだが、画面が狭い時は小さくする)
    int panelW = 200;
    int maxW   = (WINDOW_W - margin * 2 - gap * (count - 1)) / count;
    if(panelW > maxW)
        panelW = maxW;

    //Center the whole row, put it at the bottom(列全体を中央にそろえて、画面の下に置く)
    int totalW = panelW * count + gap * (count - 1);
    int startX = (WINDOW_W - totalW) / 2;
    int barY   = WINDOW_H - margin - barH;

    for(int i = 0; i < count; ++i) DrawHpPanel(startX + i * (panelW + gap), barY, panelW, barH, entries[i]);
}

void Player::DrawPlayerMarker()
{
    //Head position in the world, then convert to the screen position(頭の位置をワールド座標で決めて、画面の位置に変換する)
    float3        pos        = GetTranslate();
    DxLib::VECTOR world_pos  = {pos.x, pos.y + markerHeight_, pos.z};
    DxLib::VECTOR screen_pos = ConvWorldPosToScreenPos(world_pos);

    //Do not draw when the player is behind the camera(カメラの後ろにいる時は描かない)
    if(screen_pos.z <= 0.0f || screen_pos.z >= 1.0f)
        return;

    int x = (int)screen_pos.x;
    int y = (int)screen_pos.y;

    unsigned int markColor    = GetColor(255, 220, 0);    //Yellow(黄色)
    unsigned int outlineColor = GetColor(0, 0, 0);        //Black outline so it is easy to read(読みやすいように黒い縁取り)

    //Triangle that points down at the head. The tip is at (x, y)(頭を指す下向きの三角形。先端が(x, y))
    DrawTriangle(x, y + 1, x - 10, y - 15, x + 10, y - 15, outlineColor, TRUE);
    DrawTriangle(x, y - 2, x - 7, y - 14, x + 7, y - 14, markColor, TRUE);

    //Text above the triangle, centered(三角形の上に文字を中央ぞろえで描く)
    const char* text = "PLAYER";
    int         tx   = x - GetDrawStringWidth(text, (int)strlen(text)) / 2;
    int         ty   = y - 34;

    //Draw 4 black copies around the text to make an outline(まわりに黒い文字を4つ描いて縁取りにする)
    DrawString(tx - 1, ty, text, outlineColor);
    DrawString(tx + 1, ty, text, outlineColor);
    DrawString(tx, ty - 1, text, outlineColor);
    DrawString(tx, ty + 1, text, outlineColor);
    DrawString(tx, ty, text, markColor);
}

}    // namespace PoittersPoint
