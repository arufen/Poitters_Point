#include "Game/Component/ComponentJump.h"
#include "Game/Ground.h"
#include "Game/StageConfig.h"
#include <System/Component/ComponentCollisionCapsule.h>
#include <cmath>

namespace SC = PoittersPoint::StageConfig;

void ComponentJump::Init()
{
    Super::Init();
    height_ = SC::JUMP_HEIGHT;
}

void ComponentJump::Update()
{
    Super::Update();

    if(cooldown_ > 0.0f)
        cooldown_ -= GetDeltaTime();
}

bool ComponentJump::IsGrounded() const
{
    auto owner = GetOwner();

    //Going up = in the middle of a jump, not standing(上に向かっている＝ジャンプの途中。立っていない)
    if(auto col = owner->GetComponent<ComponentCollisionCapsule>()) {
        if((float)col->GetFallVelocity().y > 0.0f)
            return false;
    }

    //Short line from a bit above the feet to a bit below them. Same check as ComponentGroundShadow
    //(足の少し上から少し下までの短い線。ComponentGroundShadowと同じチェック)
    float3 pos = owner->GetTranslate();
    return CastGround(pos + float3(0.0f, 5.0f, 0.0f), pos - float3(0.0f, SC::JUMP_GROUND_CHECK, 0.0f));
}

bool ComponentJump::CastGround(const float3& from, const float3& to, float3* hitPos) const
{
    //Find the Ground once and remember it(Groundを1回だけ探して覚える)
    auto ground = ground_.lock();
    if(!ground) {
        auto grounds = Scene::GetObjectsPtr<PoittersPoint::Ground>();
        if(grounds.empty())
            return false;
        ground  = grounds.front();
        ground_ = ground;
    }

    auto model = ground->GetComponent<ComponentModel>();
    if(!model)
        return false;

    MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(model->GetModel(), -1, cast(from), cast(to));
    if(!hit.HitFlag)
        return false;

    if(hitPos)
        *hitPos = float3(hit.HitPosition.x, hit.HitPosition.y, hit.HitPosition.z);
    return true;
}

bool ComponentJump::ShouldJumpOver(const float3& dir) const
{
    float3 flat = float3((float)dir.x, 0.0f, (float)dir.z);
    if((float)length(flat) < 0.001f)
        return false;
    flat = normalize(flat);

    float3 pos  = GetOwner()->GetTranslate();
    float3 side = float3(-(float)flat.z, 0.0f, (float)flat.x);    //Right angle to the walk direction(歩く方向に直角)

    //3 lines forward at knee height: middle and both sides of the body, so a desk corner is not missed
    //(ひざの高さで前へ3本の線：体の真ん中と両側。机の角も見逃さない)
    const float knee   = 3.0f;
    const float radius = 3.0f;    //Same as the capsule(カプセルと同じ)
    for(float s : {0.0f, -radius, radius}) {
        float3 from = pos + float3(0.0f, knee, 0.0f) + side * s;
        float3 to   = from + flat * SC::NPC_JUMP_LOOK_AHEAD;

        float3 wallHit;
        if(!CastGround(from, to, &wallHit))
            continue;    //Nothing in front on this line(この線の前には何もない)

        //Something is in front. Look down onto it from a little above jump height, just past its front face, to find its top
        //(前に何かある。ジャンプの高さより少し上から、その前の面の少し奥へ下向きに見て、上の面を探す)
        float3 probe = wallHit + flat * 2.0f;
        float3 top   = float3((float)probe.x, (float)pos.y + height_ + 2.0f, (float)probe.z);
        float3 down  = float3((float)probe.x, (float)pos.y, (float)probe.z);

        float3 topHit;
        if(!CastGround(top, down, &topHit))
            continue;    //No top found: the line started inside something taller than a jump (wall/pillar)(上の面がない：線がジャンプより高い物(壁・柱)の中から始まった)

        //Height of that top above our feet. Between "a small step" and "just under the jump height" = we can land on it.
        //A wall gives no top or only the floor (about 0), so it is skipped
        //(その上の面の、足からの高さ。「小さな段差」と「ジャンプの高さのすぐ下」の間＝乗れる。壁は上の面がないか床だけ(約0)なので外れる)
        float climb = (float)topHit.y - (float)pos.y;
        if(climb > 1.0f && climb < height_ - 1.0f)
            return true;    //Low enough to land on: a desk(乗れる低さ：机)
    }
    return false;
}

bool ComponentJump::TryJump()
{
    if(cooldown_ > 0.0f || !IsGrounded())
        return false;

    auto col = GetOwner()->GetComponent<ComponentCollisionCapsule>();
    if(!col || !col->IsUseGravity())
        return false;

    //Speed needed to reach height_: v = sqrt(2 * g * h)(height_まで届く速さ：v = sqrt(2 * g * h))
    float g = std::fabs((float)col->GetGravityAccel().y);
    if(g <= 0.0f)
        return false;

    float v = std::sqrt(2.0f * g * height_);
    col->SetFallVelocity(float3(0.0f, v, 0.0f));

    cooldown_ = SC::JUMP_COOLDOWN;
    return true;
}

void ComponentJump::GUI()
{
    Super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode("Jump")) {
            bool enable = GetStatus(StatusBit::Enable);
            if(ImGui::Checkbox(u8"有効", &enable))
                SetStatus(StatusBit::Enable, enable);

            ImGui::DragFloat(u8"ジャンプの高さ", &height_, 0.5f, 0.0f, 200.0f);
            ImGui::Text(IsGrounded() ? "Grounded" : "In the air");

            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentJump)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentJump)
