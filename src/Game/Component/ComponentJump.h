#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentJump);

//[ADD] Jump. The owner needs a collision with UseGravity() (Player / Npc capsule).
//A jump sets the falling speed of that collision upward, then normal gravity brings the owner back down.
//"Standing" = a line cast straight down hits the Ground model (the stage hitbox) close under the feet.
//The Player calls TryJump() on Space / pad A, the NPC AI calls it to reach items on desks.
//([追加] ジャンプ。オーナーにはUseGravity()付きの当たり判定が必要(Player/Npcのカプセル)。
// ジャンプはその当たり判定の落下の速さを上向きにする。あとは普通の重力で下に戻る。
// 「立っている」＝真下に飛ばした線が、足のすぐ下でGroundモデル(ステージの当たり判定)に当たる。
// プレイヤーはSpace/パッドAでTryJump()を呼び、NPCのAIは机の上のアイテムに届くように呼ぶ)
class ComponentJump : public Component
{
public:
    BP_COMPONENT_DECL(ComponentJump, u8"ジャンプ");

    void Init() override;

    void Update() override;

    void GUI() override;

    //Jump if standing on the floor. Returns true if we jumped(床に立っていればジャンプする。ジャンプしたらtrue)
    bool TryJump();

    //True if the floor is right under the feet and we are not going up(足のすぐ下に床があって、上に向かっていなければtrue)
    bool IsGrounded() const;

    //For the NPC AI: true if walking toward dir runs into something we can jump ONTO (a desk).
    //Something taller than a jump (wall, pillar) is false, so the NPC does not hop at walls forever
    //(NPCのAI用：dirへ歩くと、上に「乗れる」物(机)にぶつかるならtrue。
    // ジャンプより高い物(壁・柱)はfalseなので、NPCが壁に向かってずっと跳ねることはない)
    bool ShouldJumpOver(const float3& dir) const;

private:
    //Line check against the Ground model (the stage hitbox). hitPos gets the hit point(Groundモデル(ステージの当たり判定)への線のチェック。hitPosに当たった点が入る)
    bool CastGround(const float3& from, const float3& to, float3* hitPos = nullptr) const;

    float height_   = 18.0f;    //Jump height. Set from StageConfig in Init(ジャンプの高さ。InitでStageConfigから入れる)
    float cooldown_ = 0.0f;     //Seconds until we can jump again(次にジャンプできるまでの秒数)

    //Cached Ground object, so we do not search the scene every jump(ジャンプのたびにシーンを探さないように、Groundオブジェクトを覚えておく)
    mutable std::weak_ptr<::Object> ground_;

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{
    CEREAL_SAVELOAD(arc, ver)
    {
        arc(CEREAL_NVP(height_));
        arc(cereal::make_nvp("Component", cereal::base_class<Component>(this)));
    }
};

CEREAL_CLASS_VERSION(ComponentJump, 1);
