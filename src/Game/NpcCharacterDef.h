//---------------------------------------------------------------------------
//!	@file	NpcCharacterDef.h
//! @brief	[ADD] Data of each NPC character (model, animations, stats)
//!         ([追加] NPCキャラクターごとのデータ(モデル・アニメ・ステータス))
//!
//! One entry = one character from the task list "Character" (cha0002 CVS, cha0003 POLICE, cha0004 JGSDF, cha0005 BANK).
//! To add a new NPC character: add an id to NpcCharacterId and one more "case" in GetNpcCharacterDef().
//! The Npc class reads everything from here, so the AI code does not change.
//! (1つのデータ＝タスクリスト「Character」の1キャラ(cha0002 CVS、cha0003 POLICE、cha0004 JGSDF、cha0005 BANK)。
//!  新しいNPCキャラを足す時は、NpcCharacterIdにIDを足して、GetNpcCharacterDef()に「case」を1つ足す。
//!  Npcクラスはすべてここから読むので、AIのコードは変えなくてよい)
//---------------------------------------------------------------------------
#pragma once
#include <System/Scene.h>
#include <vector>

namespace PoittersPoint {

//Which NPC character(どのNPCキャラか)
enum class NpcCharacterId
{
    SALARYMAN,    //cha0001 サラリーマン(Salaryman) [ADD] The Player's default. Also an NPC when the player picks someone else
                  //([追加] プレイヤーの初期キャラ。プレイヤーが別のキャラを選んだ時はNPCとしても出る)
    CVS,          //cha0002 バイト(CVS)
    POLICE,       //cha0003 警察官(POLICE)   [ADD]([追加])
    JGSDF,        //cha0004 軍隊(JGSDF)      [ADD]([追加])
    BANK,         //cha0005 銀行員(BANK)     [ADD]([追加])

    Count
};

//Everything that makes one NPC character different(1人のNPCキャラを他と違うものにする全部のデータ)
struct NpcCharacterDef
{
    const char* id;           //Task list ID, e.g. "cha0002"(タスクリストのID。例「cha0002」)
    const char* name;         //Short English name, e.g. "CVS"(短い英語名。例「CVS」)
    const char* modelPath;    //Character model (.mv1)(キャラのモデル(.mv1))

    //Animations. Names the code uses: idle, run, carryStart, carryWalk, carryHold, throw, down, getup
    //[ADD] and guard, catch (only characters with catchGuard, played by ComponentCatchGuard)
    //(アニメ。コードが使う名前：idle, run, carryStart, carryWalk, carryHold, throw, down, getup
    // [追加] と guard, catch (catchGuardを持つキャラだけ。ComponentCatchGuardが再生する))
    std::vector<Animation::Desc> animations;

    //Stats. Each NPC gets a small random spread so they do not all play the same
    //(ステータス。NPCごとに少しランダムに散らして、全員が同じ動きにならないようにする)
    int   hpMin;    //HP = hpMin + random(0..hpRandom)
    int   hpRandom;
    float strengthMin;    //Strength = strengthMin + random(0..strengthSteps) x 0.1 (lift speed)(筋力。持ち上げの速さ)
    int   strengthSteps;
    float speedMin;    //Move per frame = speedMin + random(0..speedSteps) x 0.05 (Player = 1.0)(1フレームの移動量。プレイヤー＝1.0)
    int   speedSteps;

    //Throw(投げ)
    float throwAnimSpeed;       //Throw animation speed. Player = 1.0, bigger = faster throw(投げアニメの速さ。プレイヤー＝1.0、大きいほど速く投げる)
    float throwReleaseRatio;    //When the item leaves the hand, 0.0-1.0 of the throw animation(投げアニメの何割の所で手から離れるか)

    //Getting hit(当たった時)
    float knockbackScale;    //Knockback distance x this. 1.0 = normal, bigger = blown further(ふっとぶ距離×これ。1.0＝普通、大きいほど遠くへ飛ぶ)

    //[ADD] Can catch/guard items thrown from the front (ComponentCatchGuard). cha0003 POLICE only
    //([追加] 前から投げられた物をキャッチ・ガードできる(ComponentCatchGuard)。cha0003 POLICEだけ)
    bool catchGuard = false;

    //[ADD] Chances 0.0-1.0 for catchGuard. 1.0 = always (the first version)([追加] catchGuardの確率0.0〜1.0。1.0＝必ず(最初の版))
    float catchChance = 1.0f;    //Catch into the hands(手の中にキャッチ)
    float guardChance = 1.0f;    //Guard when not caught(キャッチしなかった時にガード)

    //[ADD] cha0004 JGSDF: throw power. 1.0 = normal([追加] cha0004 軍隊：投げの力。1.0＝普通)
    //Note: comes after catchChance / guardChance, so a character that sets throwPower must also write those two
    //(注意：catchChance / guardChance の後ろなので、throwPowerを書くキャラはその2つも書くこと)
    float throwPower = 1.0f;    //Throw distance x this(投げる距離×これ)
    float hitPower   = 1.0f;    //Damage and knockback of our throws x this(自分が投げた物のダメージ・ふっとび×これ)

    //[ADD] cha0005 BANK: how good at items and special items (Chest / TNT). 1.0 = normal
    //  Consumables (apple, golden apple, speed potion): heal x this, potion seconds x this, pickup range x this
    //  Chest we threw: more items inside. TNT we threw: does not hurt ourselves (only when bigger than 1.0)
    //Note: comes after throwPower / hitPower, so a character that sets itemSkill must also write those two
    //([追加] cha0005 銀行員：アイテムと特殊アイテム(チェスト・TNT)の扱いのうまさ。1.0＝普通
    //  消費アイテム(リンゴ・金のリンゴ・スピードポーション)：回復量×これ、ポーションの秒数×これ、取れる距離×これ
    //  自分が投げたチェスト：中身が増える。自分が投げたTNT：自分はダメージを受けない(1.0より大きい時だけ)
    // 注意：throwPower / hitPower の後ろなので、itemSkillを書くキャラはその2つも書くこと)
    float itemSkill = 1.0f;
};

//The data of one character(1キャラのデータ)
inline const NpcCharacterDef& GetNpcCharacterDef(NpcCharacterId id)
{
    //cha0002 バイト(CVS): fast legs, the fastest throw motion, but low HP and easily blown away
    //(cha0002 バイト(CVS)：足が速く、投げるモーションも最速。ただしHPが低く吹き飛びやすい)
    //CVS.mv1 has the same bones as the Salaryman, so the Player's carry/throw animations fit it too
    //(CVS.mv1はサラリーマンと同じボーンなので、プレイヤーの持つ・投げるアニメもそのまま使える)
    static const float CVS_THROW_SPEED = 2.5f;    //2.5x the Player = the fastest throw(プレイヤーの2.5倍＝最速の投げ)

    static const NpcCharacterDef CVS = {
        "cha0002",
        "CVS",
        "data/Game/Models/Enemy/CVS/CVS.mv1",
        {
          // name          file                                                    index speed
            {"idle", "data/Game/Models/Enemy/CVS/Anims/Idle.mv1", 0, 1.0f},                 // 待機 / idle
            {"run", "data/Game/Models/Enemy/CVS/Anims/Run.mv1", 0, 1.3f},                   // [新規] 走る / run (tools/AnimMaker/make_cvs.py)
            {"carryStart", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},    // 持ち上げ / lift (Player)
            {"carryWalk", "data/Game/Models/Player/OR_Anims/Carry_walk.mv1", 3, 1.8f},      // 持って歩く / carry walk (Player)
            {"carryHold", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},     // 持って立つ / carry hold (Player)
            {"throw", "data/Game/Models/Player/OR_Anims/Throw.mv1", 0, CVS_THROW_SPEED},    // 投げる / throw (Player, faster)
            {"down", "data/Game/Models/Enemy/CVS/Anims/Down.mv1", 0, 1.0f},                 // [新規] 大きく吹き飛ぶ / big blow-away
            {"getup", "data/Game/Models/Enemy/CVS/Anims/GetUp.mv1", 0, 1.0f},               // [新規] 跳ね起きる / hop-up
        },
        6, //HP 6-9: low (Player 10-19)(HP6〜9：低い(プレイヤーは10〜19))
        3,
        0.8f, //Strength 0.8-1.2: average(筋力0.8〜1.2：ふつう)
        4,
        1.15f, //Speed 1.15-1.35: faster than the Player (1.0)(速さ1.15〜1.35：プレイヤー(1.0)より速い)
        4,
        CVS_THROW_SPEED,
        28.0f / 82.0f, //Same release moment as the Player's throw animation(プレイヤーの投げアニメと同じ離す瞬間)
        1.6f, //Blown 1.6x further(1.6倍遠くへ吹き飛ぶ)
    };

    //-----------------------------------------------------------------------
    //[ADD] cha0003 警察官(POLICE): high defense, good at catching thrown items (guard / counter)
    //More HP, hard to blow away, and [ADD] catches/guards items thrown from the front (ComponentCatchGuard),
    //[CHANGE] only while the hands are free:
    //  CATCH (60%) and throw it right back, otherwise sometimes GUARD (30%: less damage, no fall-down), the rest is a normal hit.
    //  Carrying / lifting / throwing = no catch, no guard (before: busy hands always guarded)
    //Guard.mv1 / Catch.mv1 are made with tools/AnimMaker/make_police.py
    //Note: POLICE/Anims/Idle.mv1 has NO animation inside (0 animations), so the Salaryman's Idle is borrowed
    //([追加] cha0003 警察官(POLICE)：防御力が高く、投げられた物をキャッチしやすい(ガード・カウンター重視)
    // HPが多く、吹き飛びにくい。[追加] 前から投げられた物をキャッチ・ガードする(ComponentCatchGuard)。
    // [変更] ただし手が空いている時だけ：
    //   キャッチ(60%)してすぐ投げ返す。しなければ時々ガード(30%：ダメージが減る、倒れない)。残りは普通に当たる。
    //   運び中・持ち上げ中・投げ中はキャッチもガードもしない(前：手がふさがっていると必ずガードしていた)
    // Guard.mv1 / Catch.mv1 は tools/AnimMaker/make_police.py で作った
    // 注意：POLICE/Anims/Idle.mv1の中にはアニメが入っていない(0個)ので、サラリーマンのIdleを借りている)
    //-----------------------------------------------------------------------
    static const NpcCharacterDef POLICE = {
        "cha0003",
        "POLICE",
        "data/Game/Models/Enemy/POLICE/Police.mv1",
        {
          // name          file                                                    index speed
            {"idle", "data/Game/Models/Player/Anims/Idle.mv1", 0, 1.0f},                    // 待機 (借り物/borrowed: Salaryman)
            {"run", "data/Game/Models/Enemy/POLICE/Anims/Running.mv1", 0, 1.0f},            // 走る / run (POLICE)
            {"carryStart", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},    // 持ち上げ / lift (Player)
            {"carryWalk", "data/Game/Models/Player/OR_Anims/Carry_walk.mv1", 3, 1.5f},      // 持って歩く / carry walk (Player)
            {"carryHold", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},     // 持って立つ / carry hold (Player)
            {"throw", "data/Game/Models/Player/OR_Anims/Throw.mv1", 0, 1.3f},               // 投げる / throw (Player)
            {"down", "data/Game/Models/Player/OR_Anims/Down.mv1", 0, 1.0f},                 // 倒れる / down (Player)
            {"getup", "data/Game/Models/Player/OR_Anims/GetUp.mv1", 0, 1.0f},               // 起き上がる / get up (Player)
            {"guard", "data/Game/Models/Enemy/POLICE/Anims/Guard.mv1", 0, 1.0f},            // [新規] 腕で顔を守る / guard (make_police.py)
            {"catch", "data/Game/Models/Enemy/POLICE/Anims/Catch.mv1", 0, 1.0f},            // [新規] 受け止めて頭上へ / catch (make_police.py)
        },
        14, //HP 14-19: tough(HP14〜19：タフ)
        5,
        0.9f, //Strength 0.9-1.2(筋力0.9〜1.2)
        3,
        0.95f, //Speed 0.95-1.1: about the Player(速さ0.95〜1.1：プレイヤーくらい)
        3,
        1.3f, //Throw a little faster than the Player(投げはプレイヤーより少し速い)
        28.0f / 82.0f,
        0.7f, //Hard to blow away(吹き飛びにくい)
        true, //[ADD] Catch/guard from the front([追加] 前からの物をキャッチ・ガード)
        0.6f, //[ADD] Catches 60% of front hits when the hands are free([追加] 手が空いていれば前からの物の60%をキャッチ)
        0.3f, //[CHANGE] Otherwise guards only 30% of them (was 70%), the rest is a normal hit([変更] それ以外は30%だけガード(前は70%)。残りは普通に当たる)
    };

    //-----------------------------------------------------------------------
    //[ADD] cha0004 軍隊(JGSDF): lifts big objects (big rocks) fast and throws very far, but moves slowly
    //Very strong (fast lifting) and slow. [ADD] Throws very far (throwPower) and hits very hard (hitPower)
    //Only Idle exists for JGSDF, so it walks with the Salaryman's Walking
    //([追加] cha0004 軍隊(JGSDF)：大型オブジェクト(大岩など)を高速で持ち上げ、超遠くまで投げられる。移動速度は遅め
    // とても力持ち(持ち上げが速い)で遅い。[追加] 超遠くまで投げ(throwPower)、当たると威力が絶大(hitPower)
    // JGSDFにはIdleしかないので、サラリーマンのWalkingで歩く)
    //-----------------------------------------------------------------------
    static const NpcCharacterDef JGSDF = {
        "cha0004",
        "JGSDF",
        "data/Game/Models/Enemy/JGSDF/Jgsdf.mv1",
        {
          // name          file                                                    index speed
            {"idle", "data/Game/Models/Enemy/JGSDF/Anims/Idle.mv1", 0, 1.0f},               // 待機 / idle (JGSDF)
            {"run", "data/Game/Models/Player/Anims/Walking.mv1", 0, 2.6f},                  // 歩く / walk (借り物/borrowed: Salaryman)
            {"carryStart", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},    // 持ち上げ / lift (Player)
            {"carryWalk", "data/Game/Models/Player/OR_Anims/Carry_walk.mv1", 3, 1.2f},      // 持って歩く / carry walk (Player)
            {"carryHold", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},     // 持って立つ / carry hold (Player)
            {"throw", "data/Game/Models/Player/OR_Anims/Throw.mv1", 0, 1.2f},               // 投げる / throw (Player)
            {"down", "data/Game/Models/Player/OR_Anims/Down.mv1", 0, 1.0f},                 // 倒れる / down (Player)
            {"getup", "data/Game/Models/Player/OR_Anims/GetUp.mv1", 0, 1.0f},               // 起き上がる / get up (Player)
        },
        12, //HP 12-17(HP12〜17)
        5,
        1.8f, //Strength 1.8-2.2: lifts big rocks fast(筋力1.8〜2.2：大岩も速く持ち上げる)
        4,
        0.7f, //Speed 0.7-0.85: slow(速さ0.7〜0.85：遅め)
        3,
        1.2f,
        28.0f / 82.0f,
        0.8f, //A bit hard to blow away(少し吹き飛びにくい)
        false, //No catch/guard(キャッチ・ガードなし)
        1.0f, //catchChance (not used)(catchChance（使わない）)
        1.0f, //guardChance (not used)(guardChance（使わない）)
        1.8f, //[ADD] Throws 1.8x as far: "very far"([追加] 1.8倍遠くへ投げる：「超遠く」)
        1.5f, //[ADD] Direct hit: damage and knockback x1.5([追加] 直撃時のダメージとふっとびが1.5倍)
    };

    //-----------------------------------------------------------------------
    //[ADD] cha0005 銀行員(BANK): low throw speed and low base stamina, but great with items and special items
    //  Low HP, slow throw motion, throws a little shorter.
    //  itemSkill 1.5: apples heal 1.5x, speed potion lasts 1.5x, picks up consumables from 1.5x further away,
    //  a Chest BANK throws drops more items, and BANK's own TNT does not hurt BANK
    //Only Idle exists for BANK, so it walks with the Salaryman's Walking (like JGSDF)
    //([追加] cha0005 銀行員(BANK)：投擲速度や基礎体力は控えめだが、アイテムや特殊操作の扱いに優れる
    // HPが低く、投げのモーションが遅く、少し近くにしか投げられない。
    // itemSkill 1.5：リンゴの回復1.5倍、スピードポーションの時間1.5倍、消費アイテムを1.5倍遠くから取れる、
    // 自分が投げたチェストは中身が増える、自分が投げたTNTでは自分はダメージを受けない
    // BANKにはIdleしかないので、サラリーマンのWalkingで歩く(軍隊と同じ))
    //-----------------------------------------------------------------------
    static const NpcCharacterDef BANK = {
        "cha0005",
        "BANK",
        "data/Game/Models/Enemy/BANK/Bank.mv1",
        {
          // name          file                                                    index speed
            {"idle", "data/Game/Models/Enemy/BANK/Anims/Idle.mv1", 0, 1.0f},                // 待機 / idle (BANK)
            {"run", "data/Game/Models/Player/Anims/Walking.mv1", 0, 3.3f},                  // 歩く / walk (借り物/borrowed: Salaryman)
            {"carryStart", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},    // 持ち上げ / lift (Player)
            {"carryWalk", "data/Game/Models/Player/OR_Anims/Carry_walk.mv1", 3, 1.5f},      // 持って歩く / carry walk (Player)
            {"carryHold", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},     // 持って立つ / carry hold (Player)
            {"throw", "data/Game/Models/Player/OR_Anims/Throw.mv1", 0, 0.8f},               // 投げる / throw (Player, slower)
            {"down", "data/Game/Models/Player/OR_Anims/Down.mv1", 0, 1.0f},                 // 倒れる / down (Player)
            {"getup", "data/Game/Models/Player/OR_Anims/GetUp.mv1", 0, 1.0f},               // 起き上がる / get up (Player)
        },
        8, //HP 8-11: low (Salaryman 10-20)(HP8〜11：低い(サラリーマンは10〜20))
        3,
        0.8f, //Strength 0.8-1.1: a little weak(筋力0.8〜1.1：少し弱い)
        3,
        1.0f, //Speed 1.0-1.1: about the Player(速さ1.0〜1.1：プレイヤーくらい)
        2,
        0.8f, //Throw motion 0.8x: slow(投げのモーション0.8倍：遅め)
        28.0f / 82.0f,
        1.1f, //A bit easy to blow away(少し吹き飛びやすい)
        false, //No catch/guard(キャッチ・ガードなし)
        1.0f, //catchChance (not used)(catchChance（使わない）)
        1.0f, //guardChance (not used)(guardChance（使わない）)
        0.85f, //Throws 0.85x as far: "low throw speed"(0.85倍の距離：「投擲速度は控えめ」)
        1.0f, //Normal hit power(当てる力はふつう)
        1.5f, //[ADD] itemSkill: great with items and special items([追加] アイテム・特殊アイテムの扱いがうまい)
    };

    //-----------------------------------------------------------------------
    //[ADD] cha0001 サラリーマン(Salaryman): the all-rounder. Same numbers the Player used before character select
    //Used by the Player (Player::ApplyCharacter) and by an NPC when the player picks another character
    //No run animation, so it walks with Walking (fast playback), like the Player always did
    //([追加] cha0001 サラリーマン：バランス型。キャラセレクト前のプレイヤーと同じ数字
    // プレイヤー(Player::ApplyCharacter)と、プレイヤーが別のキャラを選んだ時のNPCが使う
    // 走るアニメが無いので、今までのプレイヤーと同じくWalkingを速く再生して歩く)
    //-----------------------------------------------------------------------
    static const NpcCharacterDef SALARYMAN = {
        "cha0001",
        "SALARYMAN",
        "data/Game/Models/Player/Salaryman.mv1",
        {
          // name          file                                                    index speed
            {"idle", "data/Game/Models/Player/Anims/Idle.mv1", 0, 1.0f},                    // 待機 / idle
            {"run", "data/Game/Models/Player/Anims/Walking.mv1", 0, 3.3f},                  // 歩く / walk
            {"carryStart", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},    // 持ち上げ / lift
            {"carryWalk", "data/Game/Models/Player/OR_Anims/Carry_walk.mv1", 3, 1.5f},      // 持って歩く / carry walk
            {"carryHold", "data/Game/Models/Player/OR_Anims/Carry_start.mv1", 0, 1.0f},     // 持って立つ / carry hold
            {"throw", "data/Game/Models/Player/OR_Anims/Throw.mv1", 0, 1.0f},               // 投げる / throw
            {"down", "data/Game/Models/Player/OR_Anims/Down.mv1", 0, 1.0f},                 // 倒れる / down
            {"getup", "data/Game/Models/Player/OR_Anims/GetUp.mv1", 0, 1.0f},               // 起き上がる / get up
        },
        10, //HP 10-20: average, same as the old Player(HP10〜20：ふつう。前のプレイヤーと同じ)
        10,
        0.8f, //Strength 0.8-1.3(筋力0.8〜1.3)
        5,
        1.0f, //Speed 1.0: the base(速さ1.0：基準)
        0,
        1.0f, //Throw at normal speed(投げはふつうの速さ)
        28.0f / 82.0f,
        1.0f, //Normal knockback(ふつうに吹き飛ぶ)
    };

    switch(id) {
    case NpcCharacterId::SALARYMAN:
        return SALARYMAN;
    case NpcCharacterId::POLICE:
        return POLICE;
    case NpcCharacterId::JGSDF:
        return JGSDF;
    case NpcCharacterId::BANK:
        return BANK;
    case NpcCharacterId::CVS:
    default:
        return CVS;
    }
}

}    // namespace PoittersPoint
