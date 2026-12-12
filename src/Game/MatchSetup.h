//---------------------------------------------------------------------------
//!	@file	MatchSetup.h
//! @brief	Who plays which character in the next match. The CharacterSelect scene fills it, MainStage reads it
//!         (次の試合で誰がどのキャラを使うか。CharacterSelectシーンが書いて、MainStageが読む)
//!
//! Made for up to 4 players. Today only player 1 exists (playerCount = 1).
//! The characters nobody picked join the match as NPCs, until there are FIGHTER_COUNT fighters.
//! (最大4人まで入るように作ってある。今はプレイヤー1人だけ(playerCount = 1)。
//!  誰も選ばなかったキャラは、FIGHTER_COUNT人になるまでNPCとして試合に出る)
//---------------------------------------------------------------------------
#pragma once
#include "NpcCharacterDef.h"
#include <vector>

namespace PoittersPoint {

struct MatchSetup
{
    static constexpr int MAX_PLAYERS   = 4;    //Most human players at once (one per pad)(同時に遊べる人間の最大数(パッド1つに1人))
    static constexpr int FIGHTER_COUNT = 4;    //Players + NPCs in one match(1試合のプレイヤー＋NPCの人数)

    int playerCount = 1;    //Human players in the next match(次の試合の人間の数)

    //Character of each player. Only [0 .. playerCount-1] are used(各プレイヤーのキャラ。[0〜playerCount-1]だけ使う)
    NpcCharacterId playerCharacter[MAX_PLAYERS] = {
        NpcCharacterId::SALARYMAN,
        NpcCharacterId::CVS,
        NpcCharacterId::POLICE,
        NpcCharacterId::JGSDF,
    };

    //NPC characters chosen on the CharacterSelect screen (picked at random there). Empty = not chosen yet
    //(キャラクターセレクトで決まったNPCのキャラ（あの画面でランダムに選ぶ）。空なら未決定)
    std::vector<NpcCharacterId> npcCharacter;

    //The NPC line-up. Uses npcCharacter when it has the right number of NPCs,
    //otherwise the characters nobody picked, in NpcCharacterId order, until FIGHTER_COUNT fighters
    //(NPCの顔ぶれ。npcCharacter の人数が合っていればそれを使う。
    // 合わなければ、誰も選ばなかったキャラをNpcCharacterIdの順に、FIGHTER_COUNT人になるまで)
    std::vector<NpcCharacterId> GetNpcLineUp() const
    {
        const int npcCount = FIGHTER_COUNT - playerCount;
        if(static_cast<int>(npcCharacter.size()) == npcCount)
            return npcCharacter;

        std::vector<NpcCharacterId> lineUp;

        for(int i = 0; i < static_cast<int>(NpcCharacterId::Count) && static_cast<int>(lineUp.size()) < npcCount; i++) {
            const auto id    = static_cast<NpcCharacterId>(i);
            bool       taken = false;
            for(int p = 0; p < playerCount; p++) {
                if(playerCharacter[p] == id)
                    taken = true;
            }
            if(!taken)
                lineUp.push_back(id);
        }
        return lineUp;
    }
};

//The one shared setup. Kept between matches, so Retry on the Result screen uses the same characters
//(共有の設定は1つだけ。試合をまたいで残るので、リザルトのRetryでも同じキャラで遊べる)
inline MatchSetup& CurrentMatchSetup()
{
    static MatchSetup setup;
    return setup;
}

}    // namespace PoittersPoint
