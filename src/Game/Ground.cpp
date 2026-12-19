//---------------------------------------------------------------------------
//!	@file	PoittersPoint_Player.cpp
//! @brief	PoittersPoint_Player
//---------------------------------------------------------------------------

#include "Ground.h"
#include "MainStage.h"
#include "StageConfig.h"
#include <cmath>

namespace PoittersPoint {
//! @brief 初期化
//! @return 初期化終了
bool Ground::Init()
{
    Super::Init();

    SetName("Ground");

    //[ADD] Office stage: Ground only holds the hidden hitbox model. The model you see is the "OfficeStage" object (MainStage.cpp)
    //Ground keeps its name, so item landing (Item::OnHit) and the round shadows still find it
    //([追加] オフィスステージ：Groundは見えない当たり判定モデルだけを持つ。見える方は「OfficeStage」オブジェクト(MainStage.cpp)
    // Groundの名前はそのままなので、アイテムの着地(Item::OnHit)と丸い影は今まで通りGroundを見つける)
    if(StageConfig::USE_OFFICE_STAGE) {
        auto model = AddComponent<ComponentModel>(StageConfig::OFFICE_COLLISION_MODEL);
        model->SetStatus(Component::StatusBit::NoDraw, true);    //collision only, never drawn(当たり判定だけ、描画しない)

        const float s = StageConfig::OFFICE_STAGE_SCALE;
        SetScaleAxisXYZ(float3{s, s, s});
        SetRotationAxisXYZ(float3{0.0f, StageConfig::OFFICE_STAGE_ROT_Y, 0.0f});    //same turn as the model you see(見える方と同じ回転)

        //[CHANGE] true = refresh the collision every frame. With false it was built in Init, before the model got its
        //position/scale/rotation (that happens in ComponentModel::Update), so the hitbox never worked. Only ~560 triangles, so it is cheap
        //([変更] true＝毎フレーム当たり判定を更新する。falseだとInitで、モデルに位置・大きさ・回転が入る前(ComponentModel::Updateで入る)に
        // 作られて、当たり判定が効かなかった。三角形は約560個だけなので軽い)
        AddComponent<ComponentCollisionModel>()->AttachToModel(true);

        //[ADD] Put the hitbox at its real place/size/turn right now, so IsSpawnFloor() already works during MainStage::Init
        //(normally this only happens in the first Update/Draw)
        //([追加] 当たり判定を今すぐ本当の位置・大きさ・回転にする。MainStage::Initの間からIsSpawnFloor()が使えるように
        // (普通は最初のUpdate/Drawで初めて入る))
        if(auto mdl = model->GetModelClass()) {
            mdl->setWorldMatrix(model->GetWorldMatrix());
            MV1RefreshCollInfo(model->GetModel(), -1);
        }
        return true;
    }

    //auto ground = Scene::Object::Create<Object>("Ground");
    auto   model = AddComponent<ComponentModel>("data/Game/Models/Stage/Stage2.mv1");
    float3 size  = {2.0f, 2.0f, 2.0f};
    SetScaleAxisXYZ(size);
    AddComponent<ComponentCollisionModel>()->AttachToModel();

    return true;
}

bool Ground::IsSpawnFloor(float x, float z)
{
    if(!StageConfig::USE_OFFICE_STAGE)
        return true;

    auto grounds = Scene::GetObjectsPtr<Ground>();
    if(grounds.empty())
        return true;    //No stage yet: do not block spawning(ステージがまだない：スポーンを止めない)

    auto model = grounds.front()->GetComponent<ComponentModel>();
    if(!model)
        return true;

    //From high above everything, straight down to below the floor. The first thing it hits is what an item would land on
    //(すべてより高い所から、床の下までまっすぐ下へ。最初に当たる物が、アイテムが着地する物)
    float3 top    = {x, StageConfig::SPAWN_RAY_TOP_Y, z};
    float3 bottom = {x, StageConfig::ARENA_FLOOR_Y - 50.0f, z};

    MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(model->GetModel(), -1, cast(top), cast(bottom));
    if(!hit.HitFlag)
        return false;    //No floor here = outside the room(ここに床がない＝部屋の外)

    //Low and flat = the real floor. Higher = desk, blocker or wall top(低くて平ら＝本当の床。高い＝机・ブロック・壁の上)
    bool low  = hit.HitPosition.y <= StageConfig::ARENA_FLOOR_Y + StageConfig::SPAWN_MAX_FLOOR_HEIGHT;
    bool flat = std::fabs(hit.Normal.y) > 0.7f;
    return low && flat;
}

float3 Ground::RandomSpawnPoint(float margin, float y)
{
    float minX = StageConfig::ARENA_MIN_X + margin;
    float maxX = StageConfig::ARENA_MAX_X - margin;
    float minZ = StageConfig::ARENA_MIN_Z + margin;
    float maxZ = StageConfig::ARENA_MAX_Z - margin;

    auto rand01 = []() { return GetRand(10000) / 10000.0f; };

    //Try random spots until one is on the floor. If none is (should not happen), use the arena center
    //(床の上の場所が見つかるまでランダムに試す。見つからなければ(普通はない)アリーナの真ん中)
    for(int i = 0; i < 64; ++i) {
        float x = minX + (maxX - minX) * rand01();
        float z = minZ + (maxZ - minZ) * rand01();
        if(IsSpawnFloor(x, z))
            return {x, y, z};
    }
    return {(minX + maxX) * 0.5f, y, (minZ + maxZ) * 0.5f};
}
}    // namespace PoittersPoint
