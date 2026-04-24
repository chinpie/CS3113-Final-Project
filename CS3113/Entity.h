#ifndef ENTITY_H
#define ENTITY_H

#include "Map.h"

enum Direction
{
    LEFT,
    UP,
    RIGHT,
    DOWN,
    IDLING,
    SPINNING,
    CAUGHT,
    FALL,
    SWORDATTACK,
    SWORDATTACK2,
    SWORDATTACK3,
    CROUCH,
    DODGEROLL,
    Blood1,
    Blood2,
    Blood3,
    Blood4,
    Blood5,
    Blood6,
    Blood7,
    Blood8,
    Blood9,
    WALLCLIMB,
    DEATH
};
enum EntityStatus
{
    ACTIVE,
    INACTIVE
};
enum EntityType
{
    PLAYER,
    BLOCK,
    PLATFORM,
    NPC,
    VFX,
    NOTHING
};
enum AIType
{
    WANDERER,
    FOLLOWER,
    LERPER,
    SWORDATTACKER,
    RUNNER
};
enum AIState
{
    WALKING,
    IDLE,
    FOLLOWING
};

class Entity
{
private:
    Vector2 mPosition;
    Vector2 mMovement;
    Vector2 mVelocity;
    Vector2 mAcceleration;

    Vector2 mScale;
    Vector2 mColliderDimensions;

    Texture2D mTexture;
    TextureType mTextureType;
    Vector2 mSpriteSheetDimensions;

    std::map<Direction, std::vector<int>> mAnimationAtlas;
    std::vector<int> mAnimationIndices;
    Direction mDirection;

    Rectangle entityRec;
    float prevWidth;
    int mFrameSpeed;
    int mLastAttackFrame;
    float playerHealth = 200.0f;
    float playerStamina = 90.0f;
    float maxStamina = 90.0f;
    float StaminaRegenRate = 45;
    float StaminaRegenDelay = 0.0f;
    float maxHealth = 200.0f;
    float facing;
    float mAttackCooldown = 0.0f;
    float mDodgeCooldown = 0.0f;
    float mDecisionTimer = 0.0f;
    int mLastAttackUsed = -1;
    int mComboStep = 0;

    int mCurrentFrameIndex = 0;
    float mAnimationTime = 0.0f;
    float mTimer = 0.0f;
    float mLerpFactor = 2.0f;
    float mJumpFactor = 5.0f;

    bool mIsJumping = false;
    bool mIsPushing = false;
    bool isAttacking = false;
    float mJumpingPower = 0.0f;

    int mSpeed;
    bool mhasAttacked = false;
    float mAngle;

    bool mIsCollidingTop = false;
    bool mIsCollidingBottom = false;
    bool mIsCollidingRight = false;
    bool mIsCollidingLeft = false;
    bool canShake = false;
    bool mHasJumped = true;
    float mColliderOffsetY = 0.0f;

    Color mTint = WHITE;

    EntityStatus mEntityStatus = ACTIVE;
    EntityType mEntityType;

    AIType mAIType;
    AIState mAIState;

    void checkCollisionY(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionY(Map *map);

    void checkCollisionX(Entity *collidableEntities, int collisionCheckCount, float deltaTime);
    void checkCollisionX(Map *map);

    void resetColliderFlags()
    {
        mIsCollidingTop = false;
        mIsCollidingBottom = false;
        mIsCollidingRight = false;
        mIsCollidingLeft = false;
    }

    void animate(float deltaTime);
    void AIActivate(Entity *target, float deltaTime);
    void AIWander();
    void AIFollow(Entity *target);
    void AILerp(Entity *target, float deltaTime);
    void AIRun(Entity *target, float deltaTime);
    void AISwordAttack(Entity *target, float deltaTime);

public:
    static constexpr int DEFAULT_SIZE = 250;
    static constexpr int DEFAULT_SPEED = 200;
    static constexpr int DEFAULT_FRAME_SPEED = 4;
    static constexpr float Y_COLLISION_THRESHOLD = 0.5f;

    Entity();
    Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
           EntityType entityType);
    Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
           TextureType textureType, Vector2 spriteSheetDimensions,
           std::map<Direction, std::vector<int>> animationAtlas,
           EntityType entityType);
    ~Entity();

    bool isColliding(Entity *other);

    bool isAttackColliding(Entity *other);

    void update(float deltaTime, Entity *player, Map *map,
                Entity *collidableEntities, int collisionCheckCount);
    void render();
    void normaliseMovement() { Normalise(&mMovement); }

    void jump() { mIsJumping = true; }
    void activate() { mEntityStatus = ACTIVE; }
    void deactivate() { mEntityStatus = INACTIVE; }
    void displayCollider();

    bool isActive() { return mEntityStatus == ACTIVE ? true : false; }

    void moveUp()
    {
        mMovement.y = -1;
        mDirection = UP;
    }
    void moveDown()
    {
        mMovement.y = 1;
        mDirection = DOWN;
    }
    void moveLeft()
    {
        mMovement.x = -1;
        mDirection = LEFT;
    }
    void moveRight()
    {
        mMovement.x = 1;
        mDirection = RIGHT;
    }

    void resetMovement() { mMovement = {0.0f, 0.0f}; }

    Vector2 getPosition() const { return mPosition; }
    Vector2 getMovement() const { return mMovement; }
    Vector2 getVelocity() const { return mVelocity; }
    Vector2 getAcceleration() const { return mAcceleration; }
    Vector2 getScale() const { return mScale; }
    Vector2 getColliderDimensions() const { return mScale; }
    Vector2 getSpriteSheetDimensions() const { return mSpriteSheetDimensions; }
    Texture2D getTexture() const { return mTexture; }
    TextureType getTextureType() const { return mTextureType; }
    Direction getDirection() const { return mDirection; }
    int getFrameSpeed() const { return mFrameSpeed; }
    float getJumpingPower() const { return mJumpingPower; }
    bool isJumping() const { return mIsJumping; }
    bool animationLock()
    {
        return (mDirection == SWORDATTACK ||
                mDirection == DODGEROLL ||
                mDirection == WALLCLIMB ||
                mDirection == SWORDATTACK2 ||
                mDirection == SWORDATTACK3 ||
                mDirection == DEATH);
    }
    int getSpeed() const { return mSpeed; }
    float getAngle() const { return mAngle; }
    EntityType getEntityType() const { return mEntityType; }
    AIType getAIType() const { return mAIType; }
    AIState getAIState() const { return mAIState; }

    bool isCollidingTop() const { return mIsCollidingTop; }
    bool isCollidingBottom() const { return mIsCollidingBottom; }

    std::map<Direction, std::vector<int>> getAnimationAtlas() const { return mAnimationAtlas; }
    std::vector<Direction> swordAttacks = {SWORDATTACK, SWORDATTACK2, SWORDATTACK3};

    void setPosition(Vector2 newPosition)
    {
        mPosition = newPosition;
    }
    void setFrameIndex(int newIndex)
    {
        mCurrentFrameIndex = newIndex;
    }
    void setMovement(Vector2 newMovement)
    {
        mMovement = newMovement;
    }
    void setAcceleration(Vector2 newAcceleration)
    {
        mAcceleration = newAcceleration;
    }
    void setVelocity(Vector2 newVelocity)
    {
        mVelocity = newVelocity;
    }
    void setScale(Vector2 newScale)
    {
        mScale = newScale;
    }
    void setTexture(const char *textureFilepath)
    {
        mTexture = LoadTexture(textureFilepath);
    }
    void setColliderDimensions(Vector2 newDimensions)
    {
        mColliderDimensions = newDimensions;
    }
    void setSpriteSheetDimensions(Vector2 newDimensions)
    {
        mSpriteSheetDimensions = newDimensions;
    }
    void setSpeed(int newSpeed)
    {
        mSpeed = newSpeed;
    }
    void FrameSpecificMovement();
    void setFrameSpeed(int newSpeed)
    {
        mFrameSpeed = newSpeed;
    }
    void setJumpingPower(float newJumpingPower)
    {
        mJumpingPower = newJumpingPower;
    }
    void setAngle(float newAngle)
    {
        mAngle = newAngle;
    }
    void setEntityType(EntityType entityType)
    {
        mEntityType = entityType;
    }
    void setDirection(Direction newDirection)
    {
        mDirection = newDirection;

        if (mTextureType == ATLAS)
            mAnimationIndices = mAnimationAtlas.at(mDirection);
    }
    void setAIState(AIState newState)
    {
        mAIState = newState;
    }
    void setAIType(AIType newType)
    {
        mAIType = newType;
    }
    EntityStatus checkActive()
    {
        return mEntityStatus;
    }
    void setTimer(int newTime)
    {
        mTimer = newTime;
    }
    float getTimer()
    {
        return mTimer;
    }
    void setLerpFactor(float factor)
    {
        mLerpFactor = factor;
    }
    float getLerpFactor() const
    {
        return mLerpFactor;
    }
    bool getCanShake() const
    {
        return canShake;
    }
    void setCanShake(bool value)
    {
        canShake = value;
    }
    void setTint(Color newColor)
    {
        mTint = newColor;
    }
    void simpleAttack()
    {
        mDirection = SWORDATTACK;
    }
    float getHealth()
    {
        return playerHealth;
    }
    void setHealth(float newHealth)
    {
        playerHealth = newHealth;
    }
    float getStamina()
    {
        return playerStamina;
    }
    void setStamina(float newStamina);

    float getMaxHealth()
    {
        return maxHealth;
    }
    float getMaxStamina()
    {
        return maxStamina;
    }
    float setStaminaDelay(float newDelay)
    {
        StaminaRegenDelay = newDelay;
    }
    Direction getEntityFacing()
    {
        if (facing >= 0)
        {
            return RIGHT;
        }
        else
        {
            return LEFT;
        }
    }
    void setEntityFacing(Direction dir)
    {
        if (dir == LEFT)
        {
            facing = -1.0f;
        }
        else if (dir == RIGHT)
        {
            facing = 1.0f;
        }
    }
    void dodgeRoll()
    {
        if (mIsCollidingBottom)
        {
            mDirection = DODGEROLL;
            mCurrentFrameIndex = 0;
            mAnimationTime = 0.0f;
        }
    }
    void transform(std::map<Direction, std::vector<int>> newAtlas, Texture2D newTexture,
                   Vector2 newSpriteSheetDimensions)
    {
        mAnimationAtlas = newAtlas;
        mTexture = newTexture;
        mSpriteSheetDimensions = newSpriteSheetDimensions;
    }
    bool justStartedAttack()
    {
        for (int i = 0; i < swordAttacks.size(); ++i)
        {
            if (mDirection == swordAttacks[i] && mCurrentFrameIndex == 0)
            {
                return true;
            }
        }
        return false;
    }
};

#endif // ENTITY_H