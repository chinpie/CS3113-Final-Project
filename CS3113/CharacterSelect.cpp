#include "CharacterSelect.h"

CharacterSelect::CharacterSelect() : Scene{{0.0f}, nullptr} {}
CharacterSelect::CharacterSelect(Vector2 origin, const char *bgHexCode) : Scene{origin, bgHexCode} {}

CharacterSelect::~CharacterSelect() { shutdown(); }

void CharacterSelect::initialise()
{
    mGameState.nextSceneID = 0;

    mGameState.bgm = LoadMusicStream("CS3113/assets/SFX/AbyssWatchers.mp3");
    SetMusicVolume(mGameState.bgm, .25f);
    PlayMusicStream(mGameState.bgm);

    mGameState.jumpSound = LoadSound("assets/game/jump.mp3");
    mGameState.swordAttackSound = LoadSound("CS3113/assets/SFX/sword.mp3");
    mGameState.swordAttackSound3 = LoadSound("CS3113/assets/SFX/sword3.mp3");
    SetSoundVolume(mGameState.swordAttackSound, .25f);
    SetSoundVolume(mGameState.swordAttackSound3, .25f);

    /*
       ----------- MAP -----------
    */
    mGameState.map = new Map(
        LEVEL_WIDTH, LEVEL_HEIGHT,   // map grid cols & rows
        (unsigned int *)mLevelData,  // grid data
        "CS3113/assets/tileset.png", // texture filepath
        TILE_DIMENSION,              // tile size
        11, 12,                      // texture cols & rows
        mOrigin                      // in-game origin
    );

    std::map<Direction, std::vector<int>> wereWolfAnimationAtlas = {
        {IDLING, {2, 3, 4, 5, 6}},
        {LEFT, {10, 11, 12, 13, 14, 15}},
        {UP, {8, 9}},
        {RIGHT, {10, 11, 12, 13, 14, 15}},
        {FALL, {0, 1}},
    };
    std::map<Direction, std::vector<int>> crowAnimationAtlas = {
        {IDLING, {2, 3, 4}},
        {LEFT, {0, 1}},
        {RIGHT, {0, 1}},
        {UP, {0, 1}},
        {FALL, {0, 1}},
    };
    std::map<Direction, std::vector<int>> knightAnimationAtlas = {
        {IDLING, {128, 129, 130, 131, 132, 133, 134, 135, 136, 137}},
        {LEFT, {138, 139, 140, 141, 142, 143, 144, 145, 146, 147}},
        {UP, {18, 19, 20}},
        {RIGHT, {138, 139, 140, 141, 142, 143, 144, 145, 146, 147}},
        {FALL, {15, 16, 17}},
        {SWORDATTACK, {96, 97, 98, 99}},
        {SWORDATTACK2, {96, 97, 98, 99, 100, 101, 102, 103, 104, 105}},
        {SWORDATTACK3, {32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54}},
        {CROUCH, {15, 16, 17}},
        {DODGEROLL, {148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159}},
        {WALLCLIMB, {0, 1, 2, 3, 4, 5, 6}},
        {DEATH, {106, 107, 108, 109, 110, 111, 112, 113, 114, 115}},
    };
    float sizeRatio = 48.0f / 64.0f;

    mGameState.player = new Entity(
        {mOrigin.x - 250.0f, mOrigin.y + 200},
        {250.0f, 150.0f},
        "CS3113/assets/knight/knight.png",
        ATLAS,
        {5, 32},
        knightAnimationAtlas,
        PLAYER);
    mGameState.enemyKnight = new Entity(
        {mOrigin.x + 400.0f, mOrigin.y + 200},
        {250.0f, 150.0f},
        "CS3113/assets/knight/evilknight.png",
        ATLAS,
        {5, 32},
        knightAnimationAtlas,
        NPC);
    mGameState.werewolf = new Entity(
        {mOrigin.x - 9999.0f, mOrigin.y - 99999.0f},
        {200.0f, 200.0f},
        "CS3113/assets/werewolf/werewolfanims.png",
        ATLAS,
        {2, 8},
        wereWolfAnimationAtlas,
        NPC);

    mGameState.BG1 = new Entity(
        {mOrigin.x - 500.0f, mOrigin.y - 200.0f},
        {3400, 1500},
        "CS3113/assets/backgrounds/arena.png",
        SINGLE,
        {1, 1},
        knightAnimationAtlas,
        BLOCK);

    mGameState.player->setJumpingPower(300.0f);
    mGameState.player->setColliderDimensions({mGameState.player->getScale().x / 4.0f,
                                              mGameState.player->getScale().y / 1.0f});
    mGameState.player->setSpeed(275);
    mGameState.enemyKnight->setJumpingPower(300.0f);
    mGameState.enemyKnight->setColliderDimensions({mGameState.enemyKnight->getScale().x / 4.0f,
                                                   mGameState.enemyKnight->getScale().y / 1.0f});
    mGameState.enemyKnight->setSpeed(200);

    mGameState.player->setAcceleration({0.0f, ACCELERATION_OF_GRAVITY - 400.0f});
    mGameState.enemyKnight->setAcceleration({0.0f, ACCELERATION_OF_GRAVITY - 400.0f});
    mGameState.enemyKnight->setAIType(SWORDATTACKER);
}

void CharacterSelect::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    stageWon = true;

    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mGameState.enemyKnight,
        1);
    if (fabs(mGameState.player->getMovement().x) > 0 || fabs(mGameState.player->getMovement().y) > 0)
    {
        hasMoved = true;
    }
    if (hasMoved || mGameState.player->getDirection() == DODGEROLL || mGameState.player->getDirection() == SWORDATTACK)
    {
        mGameState.enemyKnight->update(
            deltaTime,
            mGameState.player,
            mGameState.map,
            mGameState.player,
            0);
    }
    if (mGameState.player->isAttackColliding(mGameState.enemyKnight))
    {
        std::map<Direction, std::vector<int>> bloodAnimationAtlas = {
            {Blood1, {0, 1, 2, 3, 4, 5, 6, 7}},
            {Blood2, {14, 15, 16, 17, 18, 19, 20, 21, 22}},
            {Blood3, {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125}},
            {Blood4, {0}},
            {Blood5, {0}},
            {RIGHT, {0}},
        };

        Entity *bloodEffect = new Entity(
            {mOrigin.x + 500.0f, mOrigin.y + 200.0f},
            {100, 100},
            "CS3113/assets/blood/blood.png",
            ATLAS,
            {9, 14},
            bloodAnimationAtlas,
            VFX);
        if (mGameState.player->getEntityFacing() == LEFT)
        {
            bloodEffect->setEntityFacing(LEFT);
        }
        else
        {
            bloodEffect->setEntityFacing(RIGHT);
        }

        bloodEffect->setDirection(Blood3);
        bloodEffect->setFrameSpeed(20);
        float bloodOffset = (mGameState.player->getEntityFacing() > 0) ? 80.0f : -80.0f;
        bloodEffect->setPosition({mGameState.enemyKnight->getPosition().x + bloodOffset, mGameState.enemyKnight->getPosition().y + 20.0f});
        mGameState.bloodEffects.push_back(bloodEffect);
    }
    else if (mGameState.enemyKnight->isAttackColliding(mGameState.player))
    {
        std::map<Direction, std::vector<int>> bloodAnimationAtlas = {
            {Blood1, {0, 1, 2, 3, 4, 5, 6, 7}},
            {Blood2, {14, 15, 16, 17, 18, 19, 20, 21, 22}},
            {Blood3, {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125}},
            {Blood4, {0}},
            {Blood5, {0}},
            {RIGHT, {0}},
        };

        Entity *bloodEffect = new Entity(
            {mOrigin.x + 500.0f, mOrigin.y + 200.0f},
            {100, 100},
            "CS3113/assets/blood/blood.png",
            ATLAS,
            {9, 14},
            bloodAnimationAtlas,
            VFX);
        if (mGameState.enemyKnight->getEntityFacing() == LEFT)
        {
            bloodEffect->setEntityFacing(LEFT);
        }
        else
        {
            bloodEffect->setEntityFacing(RIGHT);
        }

        bloodEffect->setDirection(Blood3);
        bloodEffect->setFrameSpeed(20);
        float bloodOffset = (mGameState.enemyKnight->getEntityFacing() > 0) ? 80.0f : -80.0f;
        bloodEffect->setPosition({mGameState.player->getPosition().x + bloodOffset, mGameState.enemyKnight->getPosition().y + 20.0f});
        mGameState.bloodEffects.push_back(bloodEffect);
    }

    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        mGameState.bloodEffects[index]->update(deltaTime, mGameState.player, mGameState.map, nullptr, 0);
    }
    if (mGameState.player->justStartedAttack())
    {

        PlaySound(mGameState.swordAttackSound);
    }
    else if (mGameState.enemyKnight->justStartedAttack())
    {
        PlaySound(mGameState.swordAttackSound3);
    }
    if (mGameState.enemyKnight->getDirection() == DEATH)
    {
        mGameState.nextSceneID = 3;
    }
}

void CharacterSelect::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));
    mGameState.BG1->render();
    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        mGameState.bloodEffects[index]->render();
    }
    mGameState.player->render();
    mGameState.map->render();

    mGameState.enemyKnight->render();
}

void CharacterSelect::shutdown()
{
    delete mGameState.BG1;
    delete mGameState.player;
    delete mGameState.map;
    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        delete mGameState.bloodEffects[index];
    }
    mGameState.bloodEffects.clear();

    UnloadMusicStream(mGameState.bgm);
    UnloadSound(mGameState.jumpSound);
    UnloadSound(mGameState.swordAttackSound);
    UnloadSound(mGameState.swordAttackSound3);
}