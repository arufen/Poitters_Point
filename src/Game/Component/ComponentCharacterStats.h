#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentCharacterStats);

//Stats for any character (Player or NPC): HP, strength, speed. Also tells how long lifting an item takes.
//(キャラクター共通のステータス：HP・筋力・速度。アイテムを持ち上げる時間も計算する。PlayerもNPCも同じものを使う)
class ComponentCharacterStats : public Component
{
public:
    BP_COMPONENT_DECL(ComponentCharacterStats, u8"キャラクターステータス");

    void Init() override;

    void Update() override;

    void GUI() override;

    //Set max HP. If fill is true, HP becomes full too(最大HPを設定。fillがtrueなら現在HPも満タンにする)
    ComponentCharacterStatsPtr SetMaxHP(int maxHp, bool fill = true);

    //Strength: stronger = lifts heavy items faster(筋力：強いほど重い物を早く持ち上げられる)
    ComponentCharacterStatsPtr SetStrength(float strength);

    //Move speed per frame(1フレームの移動量)
    ComponentCharacterStatsPtr SetSpeed(float speed);

    //[ADD] cha0004 JGSDF: throw distance x throwPower, damage and knockback x hitPower. 1.0 = normal
    //([追加] cha0004 軍隊：投げる距離×throwPower、ダメージとふっとび×hitPower。1.0＝普通)
    ComponentCharacterStatsPtr SetThrowPower(float throwPower, float hitPower);

    //[ADD] cha0005 BANK: how good at items (consumables, Chest, TNT). 1.0 = normal
    //([追加] cha0005 銀行員：アイテム(消費アイテム・チェスト・TNT)の扱いのうまさ。1.0＝普通)
    ComponentCharacterStatsPtr SetItemSkill(float itemSkill);

    //Give damage. Returns true if HP really went down(ダメージを与える。HPが実際に減ったらtrue)
    bool TakeDamage(int damage);

    //Heal HP(HPを回復する)
    void Heal(int amount);

    //How many seconds this character needs to lift an item of this weight(このキャラがその重さのアイテムを持ち上げるのにかかる秒数)
    float GetLiftTime(float itemWeight) const;

    int GetHP() const { return hp_; }
    int GetMaxHP() const { return maxHp_; }

    //HP from 0.0 to 1.0, good for HP bar(HPの割合。HPバー用)
    float GetHPRatio() const { return maxHp_ > 0 ? (float)hp_ / (float)maxHp_ : 0.0f; }
    bool  IsDead() const { return hp_ <= 0; }
    float GetStrength() const { return strength_; }
    float GetThrowPower() const { return throwPower_; }    //[ADD] Throw distance x this([追加] 投げる距離×これ)
    float GetHitPower() const { return hitPower_; }        //[ADD] Damage/knockback of our throws x this([追加] 自分が投げた物のダメージ・ふっとび×これ)
    float GetItemSkill() const { return itemSkill_; }      //[ADD] cha0005 BANK: item handling x this([追加] cha0005 銀行員：アイテムの扱い×これ)
    //Move speed with the speed buff included(スピードバフを含めた移動速度)
    float GetSpeed() const { return speed_ * GetSpeedMultiplier(); }

    //Start a speed buff. multiplier 1.2 = 20% faster, for "seconds". A new one refreshes the old one, no stacking
    //(スピードバフを始める。multiplier 1.2＝20%速い、秒数は"seconds"。新しいバフは古いバフを上書きし、重ねがけしない)
    void ApplySpeedBuff(float multiplier, float seconds);

    bool HasSpeedBuff() const { return speedBuffTimer_ > 0.0f; }

    //1.0 normally, buffed value while the buff is active. Movement code multiplies by this(普段は1.0、バフ中はバフの倍率。移動処理はこれを掛ける)
    float GetSpeedMultiplier() const { return HasSpeedBuff() ? speedBuffMultiplier_ : 1.0f; }

    //Buff time left from 1.0 to 0.0, good for UI(バフの残り時間 1.0〜0.0。UI用)
    float GetSpeedBuffRatio() const { return speedBuffTotal_ > 0.0f ? speedBuffTimer_ / speedBuffTotal_ : 0.0f; }

private:
    int   hp_       = 15;      //Current HP(現在のHP)
    int   maxHp_    = 15;      //Max HP(最大HP)
    float strength_ = 1.0f;    //Strength(筋力)
    float speed_    = 1.0f;    //Move speed(移動速度)

    //[ADD] Not saved, set from NpcCharacterDef every match([追加] 保存しない。試合ごとにNpcCharacterDefから入る)
    float throwPower_ = 1.0f;    //Throw distance x this(投げる距離×これ)
    float hitPower_   = 1.0f;    //Damage/knockback of our throws x this(自分が投げた物のダメージ・ふっとび×これ)
    float itemSkill_  = 1.0f;    //[ADD] cha0005 BANK: item handling x this([追加] cha0005 銀行員：アイテムの扱い×これ)

    float liftTimeScale_ = 0.3f;    //Bigger = lifting takes longer(大きいほど持ち上げに時間がかかる)
    float maxLiftTime_   = 3.5f;    //Longest lift time in seconds(持ち上げ時間の最大秒数)

    //Speed buff. Only used while playing, not saved(スピードバフ。プレイ中だけ使うので保存しない)
    float speedBuffMultiplier_ = 1.0f;
    float speedBuffTimer_      = 0.0f;    //Seconds left(残り秒数)
    float speedBuffTotal_      = 0.0f;    //Seconds at the start(開始時の秒数)

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{
    CEREAL_SAVELOAD(arc, ver)
    {
        arc(CEREAL_NVP(hp_), CEREAL_NVP(maxHp_), CEREAL_NVP(strength_), CEREAL_NVP(speed_), CEREAL_NVP(liftTimeScale_), CEREAL_NVP(maxLiftTime_));

        arc(cereal::make_nvp("Component", cereal::base_class<Component>(this)));
    }
};

CEREAL_CLASS_VERSION(ComponentCharacterStats, 4);
