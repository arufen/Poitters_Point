//---------------------------------------------------------------------------
//!	@file	MainStage.cpp
//! @brief	MainStage
//---------------------------------------------------------------------------

#include "MainStage.h"
//#include "TutorialX_GameOver.h"

#include "Player.h"
#include "Npc.h"
#include "MatchSetup.h"
#include "Ground.h"
#include "Item.h"
#include "ConsumableItem.h"
#include "StageConfig.h"
#include "Title.h"

#include "MainCamera.h"
#include "Component/ComponentMatch.h"
//#include "TutorialX_Enemy.h"

namespace PoittersPoint {

//! @brief 初期化 / Initialize
//! @return 初期化済み / Initialized
bool PoittersPoint_MainStage::Init()
{
    // 最初に1回動作する
    // ただし trueを返さなければ Initに何回も来る仕様。

    Scene::Object::Create<Ground>();

    //[ADD] Office stage: the model you see, with NO collision (the hitbox is a separate model inside Ground)
    //([追加] オフィスステージ：見える方のモデル。当たり判定なし(当たり判定はGroundの中の別モデル))
    if(StageConfig::USE_OFFICE_STAGE) {
        if(auto office = Scene::Object::Create<Object>("OfficeStage")) {
            office->AddComponent<ComponentModel>(StageConfig::OFFICE_STAGE_MODEL);
            const float s = StageConfig::OFFICE_STAGE_SCALE;
            office->SetScaleAxisXYZ(float3{s, s, s});                                           //same size as the hitbox(当たり判定と同じ大きさ)
            office->SetRotationAxisXYZ(float3{0.0f, StageConfig::OFFICE_STAGE_ROT_Y, 0.0f});    //same turn as the hitbox(当たり判定と同じ回転)
        }
    }

    //[CHANGE] Who plays which character comes from the CharacterSelect screen (MatchSetup.h)
    //([変更] 誰がどのキャラを使うかは、キャラセレクト画面(MatchSetup.h)から来る)
    const MatchSetup& setup = CurrentMatchSetup();

    // Spawn player (already requested) / プレイヤーを1体生成（既に存在として扱う）
    //(Only player 1 for now. For 2-4 players, create one Player per setup.playerCharacter[] here)
    //(今はプレイヤー1だけ。2〜4人にする時は、ここでsetup.playerCharacter[]ごとにPlayerを作る)
    if(auto player = Scene::Object::Create<Player>())
        player->ApplyCharacter(setup.playerCharacter[0]);

    // Spawn NPCs and make them able to throw objects at NPC or player / NPCを生成し、NPC同士・プレイヤーに投げられるようにする
    //[CHANGE] One NPC per character nobody picked (e.g. the player picks CVS -> Salaryman, POLICE, JGSDF are NPCs).
    //Each is set up from NpcCharacterDef.h
    //([変更] 誰も選ばなかったキャラが1体ずつNPCになる(例：プレイヤーがCVS → サラリーマン・警察官・軍隊がNPC)。
    // それぞれNpcCharacterDef.hから作る)
    for(NpcCharacterId id : setup.GetNpcLineUp()) {
        auto npc = Scene::Object::Create<Npc>();
        if(!npc)
            continue;

        npc->ApplyCharacter(id);    //[ADD] Model, animations and stats of this character([追加] このキャラのモデル・アニメ・ステータス)

        // Give some randomness / ランダム性を追加
        float3 pos = {20.0f + (GetRand(80) - 40), 5.0f, 20.0f + (GetRand(80) - 40)};
        //[ADD] Office: start on the floor, never on a desk(オフィス：床の上から始める。机の上には出さない)
        if(StageConfig::USE_OFFICE_STAGE)
            pos = Ground::RandomSpawnPoint(StageConfig::SPAWN_EDGE_MARGIN, StageConfig::ARENA_FLOOR_Y + 5.0f);
        npc->SetTranslate(pos);
    }

    Scene::Object::Create<Camera>();

    //Throwable items (rocks, chest, TNT...) all come from the spawner. Edit the pool in StageConfig.h
    //Called after Player/Npc, so items do not spawn on top of them
    //(投げるアイテム(石・チェスト・TNT...)はすべてスポナーから出る。プールはStageConfig.hで変える
    // Player/Npcの後に呼ぶので、キャラの真上にはアイテムが出ない)
    itemSpawner_.Init();

    // Spawn consumable items (apple, golden apple, speed potion) at random places in the arena
    // 消費アイテム(リンゴ・金のリンゴ・スピードポーション)をアリーナのランダムな場所に配置
    for(int i = 0; i < 6; ++i) {
        auto consumable = Scene::Object::Create<ConsumableItem>();
        if(consumable) {
            float rx = (GetRand(200) - 100);
            float rz = (GetRand(200) - 100);
            consumable->SetTranslate({rx, 60.0f, rz});
            //[ADD] Office: drop onto the floor only(オフィス：床の上にだけ落とす)
            if(StageConfig::USE_OFFICE_STAGE)
                consumable->SetTranslate(Ground::RandomSpawnPoint(StageConfig::SPAWN_EDGE_MARGIN, 60.0f));
        }
    }

    //The match: countdown, timer, game over -> Result scene. Created last, after all the characters
    //(試合：カウントダウン、タイマー、ゲームオーバー→Resultシーン。キャラを全員作った後、最後に作る)
    if(auto match = Scene::Object::Create<::Object>("Match"))
        match->AddComponent<ComponentMatch>();
    if(auto pause = Scene::Object::Create<::Object>("Pause"))
        pause_ = pause->AddComponent<ComponentPause>();

    return true;
}

void PoittersPoint_MainStage::Update()
{
    if(pause_ && pause_->IsPaused()) {
        return;
    }

    itemSpawner_.Update(GetDeltaTime());
}

void PoittersPoint_MainStage::GUI()
{
    Super::GUI();
    itemSpawner_.GUI();
}

}    // namespace PoittersPoint
