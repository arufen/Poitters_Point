//---------------------------------------------------------------------------
//!	@file	PoittersPoint_Ground.h
//! @brief	PoittersPoint_Ground
//---------------------------------------------------------------------------
#pragma once
#include <System/Scene.h>

namespace PoittersPoint {
USING_PTR(Ground);
class Ground : public Object
{
public:
    BP_OBJECT_DECL(Ground, "PoittersPoint::Ground");

    //! @brief 初期化
    //! @return 初期化終了
    bool Init() override;

    //[ADD] True if (x, z) is a good place to spawn something: a line cast straight down hits the stage hitbox
    //on the low floor. Desk tops, the curtain blocker, wall tops and outside the room (no floor) are all false.
    //Always true on the old Stage2
    //([追加] (x, z)が何かを出すのにいい場所ならtrue：真下に飛ばした線がステージの当たり判定の「低い床」に当たる。
    // 机の上・カーテン前のブロック・壁の上・部屋の外(床がない)はすべてfalse。前のStage2では常にtrue)
    static bool IsSpawnFloor(float x, float z);

    //[ADD] Random spot inside the arena box that passes IsSpawnFloor(). margin = distance from the arena edge
    //([追加] アリーナの範囲内で、IsSpawnFloor()を通るランダムな場所。margin＝アリーナの端からの距離)
    static float3 RandomSpawnPoint(float margin, float y);
};
}    // namespace PoittersPoint
