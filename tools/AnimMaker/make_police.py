# -*- coding: utf-8 -*-
"""
make_police.py
Animations for cha0003 "警察官 (POLICE)": guard / counter, good at catching what the others throw.
Uses the same machinery as make_knockdown.py (Police.mv1 has the same bones as Salaryman.mv1).
(cha0003「警察官(POLICE)」用のアニメ：ガード・カウンター重視。相手の投げた物をキャッチしやすい。
 make_knockdown.py と同じしくみを使う(Police.mv1 は Salaryman.mv1 と同じボーン))

Makes(作るもの):
    Guard.x : both forearms up in front of the face, a small recoil when the item hits, then the arms come down
              (16 frames = 0.53 s at 30 fps)
              (両腕を顔の前に上げて防ぎ、当たった瞬間に少しのけぞり、腕を下ろす。16フレーム＝0.53秒)
    Catch.x : both hands reach forward, take the item, pull it in to the chest and lift it over the head,
              ending in the same pose as carryHold (the end of carryStart) (12 frames = 0.4 s)
              (両手を前へ出して物を受け止め、胸へ引き寄せてから頭の上へ持ち上げる。
               最後はcarryHold(carryStartの最後)と同じ姿勢。12フレーム＝0.4秒)

Usage(使い方):
    AnimTool.exe dump data/Game/Models/Enemy/POLICE/Police.mv1 data/Game/Models/Player/Anims/Idle.mv1 bones_police.txt
    python make_police.py bones_police.txt <output folder>
    AnimTool.exe convert Guard.x Guard.mv1   (same for Catch.x)(Catch.x も同じ)
    AnimTool.exe render data/Game/Models/Enemy/POLICE/Police.mv1 Guard.mv1 Catch.mv1 quarter check.png   (look at it)(目で確認)
"""
import os
import sys

# The tool folder itself, so "import make_knockdown" works even with "python -I"(python -I でも import できるようにツールのフォルダを足す)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_knockdown as core  # noqa: E402

LEG_L, LEG_R = core.LEG_L, core.LEG_R
KNEE_L, KNEE_R = core.KNEE_L, core.KNEE_R
ARM_L_UP, ARM_L_LOW = "Arm:Left:Upper", "Arm:Left:Lower"
ARM_R_UP, ARM_R_LOW = "Arm:Right:Upper", "Arm:Right:Lower"

# ---------------------------------------------------------------------------
# Both animations are built on the REST pose (T-pose), like the CVS run, because they are left/right even.
# In the T-pose the left arm points to +X and the right arm to -X. The model looks toward -Z.
#   Upper arm "y": left + / right - = swing the arm FORWARD (90 = straight ahead)
#   Forearm "order": "zy": first "z" raises it (left + / right - = up), then "y" turns it inward (left + / right -).
#   The parent's turn is added after, so a forearm "y" of 30 on an upper arm "y" of 90 points 120 deg = ahead and inward.
# Leg "x" + = swing FORWARD, knee "x" - = bend. Body "x" - = lean forward, + = lean back.
# Legs: thigh, shin and boot are ~37 each. The two feet are kept at about the same height so both stand on the ground.
# (どちらも左右対称なので、CVSの走りと同じく「初期姿勢(Tポーズ)」をもとに作る。
#  Tポーズでは左腕は+X、右腕は-Xを向いている。モデルは-Zを向いている。
#   上腕「y」：左+ / 右- ＝腕を「前」へ振る(90でまっすぐ前)
#   前腕「order」: "zy"：先に「z」で上げ(左+ / 右- ＝上)、次に「y」で内側へ向ける(左+ / 右-)。
#   親の回転はそのあとに足されるので、上腕「y」90の上で前腕「y」30なら120度＝前で内側を向く。
#  脚「x」+＝前へ、ひざ「x」-＝曲げる。Body「x」-＝前かがみ、+＝のけぞる。
#  脚は太もも・すね・ブーツが各約37。両足がどちらも地面に立つよう、2本の足の高さをだいたいそろえている)
# ---------------------------------------------------------------------------
def guard_arms(raise_l, raise_r, inward):
    """Forearms up in front of the face, crossing a little. raise = how high, inward = how much they cross
    (前腕を顔の前に上げて少し交差させる。raise＝高さ、inward＝交差の深さ)"""
    return {
        ARM_L_UP: {"y": 90.0},
        ARM_L_LOW: {"z": raise_l, "y": inward, "order": "zy"},
        ARM_R_UP: {"y": -90.0},
        ARM_R_LOW: {"z": -raise_r, "y": -inward, "order": "zy"},
    }


# Ready: braced stance, left foot forward, chin down, forearms shielding the face
# (構え：左足を前に踏んばり、あごを引き、前腕で顔を守る)
GUARD_READY = {
    "root": {"rot": 0.0, "z": 0.0, "feet": True},
    "bones": dict({
        "Body": {"x": -6.0},
        "Head": {"x": -6.0},
        LEG_L: {"x": 22.0}, KNEE_L: {"x": -30.0},
        LEG_R: {"x": -15.0},
    }, **guard_arms(40.0, 34.0, 42.0)),
}

# The item hits: pushed back a little, upper body snaps back, knees give, arms pressed toward the face
# (物が当たる：少し押され、上半身がのけぞり、ひざが沈み、腕が顔へ押しつけられる)
GUARD_HIT = {
    "root": {"rot": 0.0, "z": 5.0, "feet": True},
    "bones": dict({
        "Body": {"x": 10.0},
        "Chest": {"x": 4.0},
        "Head": {"x": -4.0},
        LEG_L: {"x": 26.0}, KNEE_L: {"x": -42.0},
        LEG_R: {"x": -12.0}, KNEE_R: {"x": -12.0},
    }, **guard_arms(36.0, 30.0, 46.0)),
}

# Holding the guard for a moment after the hit (a bit lower than READY)(当たった後、少しガードを保つ(READYより少し低い))
GUARD_HOLD = {
    "root": {"rot": 0.0, "z": 2.0, "feet": True},
    "bones": dict({
        "Body": {"x": -2.0},
        "Head": {"x": -4.0},
        LEG_L: {"x": 20.0}, KNEE_L: {"x": -28.0},
        LEG_R: {"x": -13.0},
    }, **guard_arms(34.0, 30.0, 40.0)),
}

# Arms come down, standing up straight again (the game blends into idle from here)
# (腕を下ろして、また普通に立つ(ゲームはここからidleへつなぐ))
GUARD_END = {
    "root": {"rot": 0.0, "z": 0.0, "feet": True},
    "bones": {
        "Body": {"x": -2.0},
        ARM_L_UP: {"z": -70.0, "y": 15.0, "order": "zy"},
        ARM_L_LOW: {"y": 30.0},
        ARM_R_UP: {"z": 70.0, "y": -15.0, "order": "zy"},
        ARM_R_LOW: {"y": -30.0},
        LEG_L: {"x": 6.0}, LEG_R: {"x": -4.0},
    },
}

ANIM_GUARD = [(0, GUARD_READY, "linear"), (2, GUARD_HIT, "out"), (7, GUARD_HOLD, "inout"), (10, GUARD_HOLD, "linear"),
              (16, GUARD_END, "inout")]

# ---------------------------------------------------------------------------
# Catch(キャッチ)
# ---------------------------------------------------------------------------
def catch_arms(swing, lift, elbow_up, inward):
    """Both hands forward. swing = upper arm forward (90 = straight ahead), lift = raise the whole arm (90 = straight up),
    elbow_up = forearm up, inward = forearm toward the middle. The upper arm swings first ("y") and is raised after ("x"),
    so going from lift 0 to 90 raises the arms in front of the body, up over the head
    (両手を前へ。swing＝上腕を前へ(90でまっすぐ前)、lift＝腕全体を上げる(90で真上)、elbow_up＝前腕を上へ、
     inward＝前腕を真ん中へ。上腕は先に前へ振り(「y」)、あとで上げる(「x」)ので、liftを0→90にすると
     腕は体の前を通って頭の上まで上がる)"""
    return {
        ARM_L_UP: {"y": swing, "x": lift, "order": "yx"},
        ARM_L_LOW: {"z": elbow_up, "y": inward, "order": "zy"},
        ARM_R_UP: {"y": -swing, "x": lift, "order": "yx"},
        ARM_R_LOW: {"z": -elbow_up, "y": -inward, "order": "zy"},
    }


# Reach: both hands out in front at chest height, ready to take it(受け止める直前：両手を胸の高さで前へ出す)
CATCH_REACH = {
    "root": {"rot": 0.0, "z": 0.0, "feet": True},
    "bones": dict({
        "Body": {"x": -8.0},
        "Head": {"x": -4.0},
        LEG_L: {"x": 14.0}, KNEE_L: {"x": -14.0},
        LEG_R: {"x": -6.0}, KNEE_R: {"x": -2.0},
    }, **catch_arms(82.0, -4.0, -2.0, 10.0)),
}

# Absorb: the item is in the hands, pulled in to the chest, knees bend, a little pushed back
# (受け止めた：物を胸へ引き寄せ、ひざを曲げて勢いを殺す。少し押される)
CATCH_ABSORB = {
    "root": {"rot": 0.0, "z": 4.0, "feet": True},
    "bones": dict({
        "Body": {"x": 6.0},
        "Head": {"x": 2.0},
        LEG_L: {"x": 22.0}, KNEE_L: {"x": -40.0},
        LEG_R: {"x": 16.0}, KNEE_R: {"x": -34.0},
    }, **catch_arms(70.0, 6.0, -4.0, 38.0)),
}

# Lift: standing up again, the item goes up in front of the face(持ち上げ：立ち上がりながら、物を顔の前から上へ)
CATCH_LIFT = {
    "root": {"rot": 0.0, "z": 2.0, "feet": True},
    "bones": dict({
        "Body": {"x": 0.0},
        LEG_L: {"x": 10.0}, KNEE_L: {"x": -12.0},
        LEG_R: {"x": -2.0}, KNEE_R: {"x": -6.0},
    }, **catch_arms(88.0, 50.0, 0.0, 22.0)),
}

# Over the head: arms straight up, the same as the end of carryStart (carryHold takes over after this)
# (頭の上：腕を真上に。carryStartの最後と同じ姿勢(このあとcarryHoldに切りかわる))
CATCH_OVERHEAD = {
    "root": {"rot": 0.0, "z": 0.0, "feet": True},
    "bones": dict({
        LEG_L: {"x": 2.0}, LEG_R: {"x": -2.0},
    }, **catch_arms(90.0, 88.0, -6.0, 14.0)),
}

ANIM_CATCH = [(0, CATCH_REACH, "linear"), (3, CATCH_ABSORB, "out"), (6, CATCH_LIFT, "inout"), (10, CATCH_OVERHEAD, "out"),
              (12, CATCH_OVERHEAD, "linear")]


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    rest, _idle = core.load_bones(sys.argv[1])
    out_dir = sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)

    for name, timeline in (("Guard", ANIM_GUARD), ("Catch", ANIM_CATCH)):
        rig = core.Rig(rest)
        base_world = {i: rest[i][2] for i in rig.order}
        frames = core.bake(rig, timeline)
        core.write_x(os.path.join(out_dir, name + ".x"), rig, base_world, name, frames)

        # Hands and feet per frame, so the pose can be checked without the game(ゲームなしで確認できるよう、手と足の位置を出す)
        idx = {rig.names[i]: i for i in rig.order}
        print("== %s (%d frames)" % (name, len(frames)))
        for f, w in enumerate(frames):
            hl, hr = w[idx["Arm:Left:Lower_end_end"]][3], w[idx["Arm:Right:Lower_end_end"]][3]
            fl, fr = w[idx["Leg:Left:Lower_end_end"]][3], w[idx["Leg:Right:Lower_end_end"]][3]
            print("  f%2d handL(%6.1f,%6.1f,%6.1f) handR(%6.1f,%6.1f,%6.1f) footL.y=%5.1f footR.y=%5.1f" %
                  (f, hl[0], hl[1], hl[2], hr[0], hr[1], hr[2], fl[1], fr[1]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
