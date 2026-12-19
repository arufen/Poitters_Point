//---------------------------------------------------------------------------
//!	@file	TutorialX_Camera.cpp
//! @brief	TutorialX_Camera
//---------------------------------------------------------------------------

#include "MainCamera.h"
#include "MainStage.h"
#include "Component/ComponentGroupCamera.h"

namespace PoittersPoint {
//! @brief 初期化
//! @return 初期化終了
bool Camera::Init()
{
    Super::Init();

    SetName("Camera");

    AddComponent<ComponentCamera>()    //
        ->SetPositionAndTarget({0, 190, -310}, {0, 0, 0})
        //[ADD] The default Near is 0.01, so far away the depth is not exact and things lying on a desk flicker (z-fighting).
        //The camera is always 120-520 away, so Near 10 / Far 3000 is safe and much more exact
        //([追加] デフォルトのNearは0.01なので、遠くだと奥行きが正確でなく、机の上の物がちらつく(Zファイティング)。
        // カメラはいつも120〜520離れているので、Near 10 / Far 3000で安全で、ずっと正確になる)
        ->SetNearFar(10.0f, 3000.0f);

    //Poitter's Point style camera: follows the middle of every character still alive and zooms to fit them
    //(ポイッターズポイント風カメラ：生きているキャラ全員の真ん中を追いかけて、全員が入るようにズームする)
    AddComponent<ComponentGroupCamera>();

    return true;
}
}    // namespace PoittersPoint
