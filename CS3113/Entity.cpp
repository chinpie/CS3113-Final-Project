#include "Entity.h"

Entity::Entity() : mPosition{0.0f, 0.0f}, mMovement{0.0f, 0.0f},
                   mVelocity{0.0f, 0.0f}, mAcceleration{0.0f, 0.0f},
                   mScale{DEFAULT_SIZE, DEFAULT_SIZE},
                   mColliderDimensions{DEFAULT_SIZE, DEFAULT_SIZE},
                   mTexture{NULL}, mTextureType{SINGLE}, mAngle{0.0f},
                   mSpriteSheetDimensions{}, mDirection{},
                   mAnimationAtlas{{}}, mAnimationIndices{}, mFrameSpeed{0},
                   mEntityType{NOTHING} {}

Entity::Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
               EntityType entityType) : mPosition{position}, mVelocity{0.0f, 0.0f},
                                        mAcceleration{0.0f, 0.0f}, mScale{scale}, mMovement{0.0f, 0.0f},
                                        mColliderDimensions{scale}, mTexture{LoadTexture(textureFilepath)},
                                        mTextureType{SINGLE}, mDirection{}, mAnimationAtlas{{}},
                                        mAnimationIndices{}, mFrameSpeed{0}, mSpeed{DEFAULT_SPEED},
                                        mAngle{0.0f}, mEntityType{entityType} {}

Entity::Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
               TextureType textureType, Vector2 spriteSheetDimensions, std::map<Direction, std::vector<int>> animationAtlas, EntityType entityType) : mPosition{position}, mVelocity{0.0f, 0.0f},
                                                                                                                                                      mAcceleration{0.0f, 0.0f}, mMovement{0.0f, 0.0f}, mScale{scale},
                                                                                                                                                      mColliderDimensions{scale}, mTexture{LoadTexture(textureFilepath)},
                                                                                                                                                      mTextureType{ATLAS}, mSpriteSheetDimensions{spriteSheetDimensions},
                                                                                                                                                      mAnimationAtlas{animationAtlas}, mDirection{},
                                                                                                                                                      mAnimationIndices{animationAtlas.at(RIGHT)},
                                                                                                                                                      mFrameSpeed{DEFAULT_FRAME_SPEED}, mAngle{0.0f},
                                                                                                                                                      mSpeed{DEFAULT_SPEED}, mEntityType{entityType}, facing{1.0f}, prevWidth{mTexture.width / mSpriteSheetDimensions.y} {}

Entity::~Entity() { UnloadTexture(mTexture); };

void Entity::checkCollisionY(Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        // STEP 1: For every entity that our player can collide with...
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity) && collidableEntity->mEntityType == BLOCK)
        {
            // STEP 2: Calculate the distance between its centre and our centre
            //         and use that to calculate the amount of overlap between
            //         both bodies.
            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap = fabs(yDistance - (mColliderDimensions.y / 2.0f) -
                                  (collidableEntity->mColliderDimensions.y / 2.0f));

            // STEP 3: "Unclip" ourselves from the other entity, and zero our
            //         vertical velocity.
            if (mVelocity.y > 0)
            {
                mPosition.y -= yOverlap;
                mVelocity.y = 0;
                mIsCollidingBottom = true;
            }
            else if (mVelocity.y < 0)
            {
                mPosition.y += yOverlap;
                mVelocity.y = 0;
                mIsCollidingTop = true;

                if (collidableEntity->mEntityType == BLOCK)
                    collidableEntity->deactivate();
            }
        }
    }
}

void Entity::checkCollisionX(Entity *collidableEntities, int collisionCheckCount, float deltaTime)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];
        if (this->mDirection == DODGEROLL && collidableEntity->mEntityType == NPC)
            return;

        if (isColliding(collidableEntity))
        {
            // When standing on a platform, we're always slightly overlapping
            // it vertically due to gravity, which causes false horizontal
            // collision detections. So the solution I found is only resolve X
            // collisions if there's significant Y overlap, preventing the
            // platform we're standing on from acting like a wall.

            if (collidableEntity->mEntityType == NPC)
            {
                float xDistance = mPosition.x - collidableEntity->mPosition.x;
                float combinedHalfWidths = (mColliderDimensions.x + collidableEntity->mColliderDimensions.x) / 2.0f;
                float xOverlap = combinedHalfWidths - fabs(xDistance);

                if (xOverlap > 0.0f)
                {
                    if (mDirection == DODGEROLL)
                    {
                        if (mPosition.x < collidableEntity->mPosition.x)
                            collidableEntity->mPosition.x += xOverlap;
                        else
                            collidableEntity->mPosition.x -= xOverlap;
                        collidableEntity->mPosition.x += (mVelocity.x * deltaTime);
                    }
                    else
                    {
                        bool walkingInto = (mVelocity.x > 0 && mPosition.x < collidableEntity->mPosition.x) ||
                                           (mVelocity.x < 0 && mPosition.x > collidableEntity->mPosition.x);
                        if (walkingInto)
                        {
                            mIsPushing = true;
                            float slowSpeed = mSpeed * 0.1f;
                            if (fabs(mVelocity.x) > slowSpeed + 1.0f)
                            {
                                float speedDiff = fabs(mVelocity.x) - slowSpeed;
                                if (mVelocity.x > 0)
                                    mPosition.x -= (speedDiff * deltaTime);
                                else
                                    mPosition.x += (speedDiff * deltaTime);

                                mVelocity.x = (mVelocity.x > 0 ? 1.0f : -1.0f) * slowSpeed;
                            }
                        }
                        if (mPosition.x < collidableEntity->mPosition.x)
                            collidableEntity->mPosition.x += xOverlap;
                        else
                            collidableEntity->mPosition.x -= xOverlap;
                        collidableEntity->mPosition.x += mVelocity.x * deltaTime;
                    }
                }
            }
            else if (collidableEntity->mEntityType == BLOCK)
            {

                float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
                float yOverlap = fabs(yDistance - (mColliderDimensions.y / 2.0f) - (collidableEntity->mColliderDimensions.y / 2.0f));
                if (yOverlap < Y_COLLISION_THRESHOLD)
                    continue;
                float xDistance = fabs(mPosition.x - collidableEntity->mPosition.x);
                float xOverlap = fabs(xDistance - (mColliderDimensions.x / 2.0f) - (collidableEntity->mColliderDimensions.x / 2.0f));
                if (mVelocity.x > 0)
                {
                    mVelocity.x = 0;
                    mIsCollidingRight = true;
                }
                else if (mVelocity.x < 0)
                {
                    mVelocity.x = 0;
                    mIsCollidingLeft = true;
                }
            }
        }
    }
}

void Entity::checkCollisionY(Map *map)
{
    if (map == nullptr)
        return;

    Vector2 topCentreProbe = {mPosition.x, mPosition.y - (mColliderDimensions.y / 2.0f)};
    Vector2 topLeftProbe = {mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f)};
    Vector2 topRightProbe = {mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f)};

    Vector2 bottomCentreProbe = {mPosition.x, mPosition.y + (mColliderDimensions.y / 2.0f)};
    Vector2 bottomLeftProbe = {mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f)};
    Vector2 bottomRightProbe = {mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f)};

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;
    if ((map->isSolidTileAt(topCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y < 0.0f)
    {
        mPosition.y += yOverlap;
        mVelocity.y = 0.0f;
        mIsCollidingTop = true;
    }
    if ((map->isSolidTileAt(bottomCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y > 0.0f)
    {
        mPosition.y -= yOverlap;
        mVelocity.y = 0.0f;
        mIsCollidingBottom = true;
    }
}

void Entity::checkCollisionX(Map *map)
{
    if (map == nullptr)
        return;

    Vector2 leftCentreProbe = {mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y};
    Vector2 leftTopProbe = {mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f)};
    Vector2 leftBottomProbe = {mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f)};

    Vector2 rightCentreProbe = {mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y};
    Vector2 rightTopProbe = {mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f)};
    Vector2 rightBottomProbe = {mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f)};

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // COLLISION ON RIGHT (moving right)
    if ((map->isSolidTileAt(rightCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(rightTopProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(rightBottomProbe, &xOverlap, &yOverlap)) &&
        mVelocity.x > 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x -= xOverlap * 1.01f; // push left
        mVelocity.x = 0.0f;
        mIsCollidingRight = true;
    }

    // COLLISION ON LEFT (moving left)
    if ((map->isSolidTileAt(leftCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(leftTopProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(leftBottomProbe, &xOverlap, &yOverlap)) &&
        mVelocity.x < 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x += xOverlap * 1.01; // push right
        mVelocity.x = 0.0f;
        mIsCollidingLeft = true;
    }
}

bool Entity::isColliding(Entity *other)
{
    if (!other->isActive() || other == this)
        return false;

    float xDistance = fabs(mPosition.x - other->getPosition().x) -
                      ((mColliderDimensions.x + other->getColliderDimensions().x) / 2.0f);
    float yDistance = fabs(mPosition.y - other->getPosition().y) -
                      ((mColliderDimensions.y + other->getColliderDimensions().y) / 2.0f);
    if (xDistance < 0.0f && yDistance < 0.0f)
    {
        return true;
    }
    return false;
}

bool Entity::isAttackColliding(Entity *other)
{
    if (!other->isActive() || other == this)
        return false;
    if (other->mDirection == DODGEROLL)
        return false;

    if (mCurrentFrameIndex != mLastAttackFrame)
    {
        mhasAttacked = false;
    }

    if (!mhasAttacked &&
        ((mDirection == SWORDATTACK3 && (mCurrentFrameIndex == 1 || mCurrentFrameIndex == 2 || mCurrentFrameIndex >= 5)) ||
         (mDirection == SWORDATTACK2 && (mCurrentFrameIndex == 1 || mCurrentFrameIndex == 5)) ||
         (mDirection == SWORDATTACK && mCurrentFrameIndex == 1)))
    {
        float sWidth = mColliderDimensions.x;
        float sHeight = mColliderDimensions.y / 2.0f;
        float sCenterX, sCenterY;

        sCenterY = (mPosition.y - mColliderDimensions.y / 2.0f) + (mColliderDimensions.y / 2.0f) + (sHeight / 2.0f);

        if (facing > 0.0f)
            sCenterX = (mPosition.x + mColliderDimensions.x / 2.0f) + (sWidth / 2.0f);
        else
            sCenterX = mPosition.x - (mColliderDimensions.x / 2.0f) - (sWidth / 2.0f);

        if (fabs(sCenterX - other->mPosition.x) < (sWidth + other->mColliderDimensions.x) / 2.0f &&
            fabs(sCenterY - other->mPosition.y) < (sHeight + other->mColliderDimensions.y) / 2.0f)
        {
            float knockbackAmount = 280.0f;
            float knockbackDir = (other->mPosition.x > mPosition.x) ? 1.0f : -1.0f;

            other->mVelocity.x = knockbackDir * knockbackAmount;
            mhasAttacked = true;
            mLastAttackFrame = mCurrentFrameIndex;

            if ((other->mEntityType == PLAYER || other->mEntityType == NPC) && other->getHealth() > 0.0f)
            {
                other->setHealth(other->getHealth() - 20.0f);
            }
            if (other->getHealth() <= 0.0f)
            {
                other->setHealth(0.0f);
            }
            return true;
        }
    }
    return false;
}

void Entity::animate(float deltaTime)
{
    if (!animationLock())
    {

        if (!mIsCollidingBottom && mVelocity.y < 0.0f)
        {
            mDirection = UP;
        }
        else if (!mIsCollidingBottom && mVelocity.y > 0.0f && mEntityType != VFX)
        {
            mDirection = FALL;
        }
    }

    mAnimationIndices = mAnimationAtlas.at(mDirection);

    mAnimationTime += deltaTime;
    float framesPerSecond = 1.0f / mFrameSpeed;

    if (mAnimationTime >= framesPerSecond)
    {

        mAnimationTime = 0.0f;
        bool isAtLastFrame = (mCurrentFrameIndex >= mAnimationIndices.size() - 1);
        if (mDirection == DEATH)
        {
            if (!isAtLastFrame)
            {
                mCurrentFrameIndex++;
            }
        }
        else
        {
            mCurrentFrameIndex++;

            if (mCurrentFrameIndex >= mAnimationIndices.size())
            {
                mCurrentFrameIndex = 0;
                if (animationLock())
                {
                    mDirection = IDLING;
                }
            }
        }
    }
}

void Entity::AIWander() { moveLeft(); }

void Entity::AIFollow(Entity *target)
{
    switch (mAIState)
    {
    case IDLE:
        if (Vector2Distance(mPosition, target->getPosition()) < 250.0f)
            mAIState = WALKING;
        break;

    case WALKING:
        float distance = Vector2Distance(mPosition, target->getPosition());

        if (distance < 120.0f && !animationLock())
        {
            mMovement.x = 0;
            mVelocity.x = 0;
            mCurrentFrameIndex = 0;
            mhasAttacked = false;
            mLastAttackFrame = -1;
            setEntityFacing(target->getPosition().x < mPosition.x ? LEFT : RIGHT);
            mDirection = SWORDATTACK;
        }
        // Too far — walk toward them
        else if (!animationLock())
        {
            if (mPosition.x > target->getPosition().x)
                moveLeft();
            else
                moveRight();
        }
        break;
    }
}

void Entity::AILerp(Entity *target, float deltaTime)
{
    switch (mAIState)
    {
    case IDLE:
        if (Vector2Distance(mPosition, target->getPosition()) < 140.0f)
            mAIState = FOLLOWING;
        break;

    case FOLLOWING:
    {
        Vector2 targetPos = target->getPosition();
        float t = mLerpFactor * deltaTime;

        mPosition.x = mPosition.x + (targetPos.x - mPosition.x) * t;
        mPosition.y = mPosition.y + (targetPos.y - mPosition.y) * t;

        if (mPosition.x > targetPos.x)
            setDirection(LEFT);
        else
            setDirection(RIGHT);
        break;
    }

    default:
        break;
    }
}
void Entity::AISwordAttack(Entity *target, float deltaTime)
{

    float distance = Vector2Distance(mPosition, target->getPosition());

    if (isAttacking)
    {
        bool checkPlayerPosition = ((target->getPosition().x < mPosition.x - 300.0f && (facing == 1.0f)) ||
                                    (target->getPosition().x > mPosition.x + 300.0f && (facing == -1.0f)));
        if (checkPlayerPosition)
        {
            mCurrentFrameIndex = 0;
            isAttacking = false;

            mMovement.x = (target->getPosition().x < mPosition.x) ? -1.0f : 1.0f;
            return;
        }
        return;
    }
    if (GetRandomValue(1, 100) <= 10 && !animationLock())
    {
        this->dodgeRoll();
        return;
    }
    else if (!animationLock())
    {
        switch (mAIState)
        {
        case IDLE:
            if (distance < 1500.0f)
                mAIState = WALKING;
            break;

        case WALKING:
            if (distance < 120.0f)
            {
                int curAttack = GetRandomValue(0, 1);
                mDirection = swordAttacks[curAttack];
                mVelocity.x = 0;
                mMovement.x = 0;
                mCurrentFrameIndex = 0;
            }
            else
            {
                if (distance < 1500.0f)
                {
                    if (mPosition.x > target->getPosition().x)
                        moveLeft();
                    else
                        moveRight();
                    if (distance > 300.0f)
                    {
                        mDirection = SWORDATTACK3;
                    }
                }
            }
            break;
        }
    }
}

void Entity::FrameSpecificMovement()
{

    if (mDirection == SWORDATTACK3 && mCurrentFrameIndex >= 8 && mCurrentFrameIndex <= 10)
    {
        mVelocity.x = 200 * facing;
    }
}

void Entity::AIActivate(Entity *target, float deltaTime)
{
    switch (mAIType)
    {
    case WANDERER:
        AIWander();
        break;

    case FOLLOWER:
        AIFollow(target);
        break;

    case LERPER:
        AILerp(target, deltaTime);
        break;
    case SWORDATTACKER:
        AISwordAttack(target, deltaTime);
        break;
    default:
        break;
    }
}

void Entity::update(float deltaTime, Entity *player, Map *map,
                    Entity *collidableEntities, int collisionCheckCount)
{
    if (mEntityStatus == INACTIVE)
        return;
    float curSpeed = mIsPushing ? (mSpeed * 0.1f) : mSpeed;
    mIsPushing = false;
    if (GetLength(mMovement) == 0 && !animationLock() && mEntityType != VFX)
    {
        mDirection = IDLING;
    }
    if (this->getHealth() <= 0.0f && mDirection != DEATH)
    {
        mDirection = DEATH;
        mCurrentFrameIndex = 0;
        this->setSpeed(0);
    }

    if (mDirection == DODGEROLL)
    {
        mFrameSpeed = 14;
    }
    else
    {
        mFrameSpeed = DEFAULT_FRAME_SPEED;
    }
    if (mEntityType != VFX)
    {
        if (prevWidth < 0)
            facing = -1.0f;
        else if (prevWidth > 0)
            facing = 1.0f;
    }
    bool usingStamina = (mDirection == SWORDATTACK ||
                         mDirection == SWORDATTACK2 || mDirection == DODGEROLL ||
                         mDirection == UP);
    if (usingStamina)
    {
        StaminaRegenDelay = 0.5f;
    }
    else if (StaminaRegenDelay > 0)
    {
        StaminaRegenDelay -= deltaTime;
    }
    if (StaminaRegenDelay <= 0 && playerStamina < maxStamina)
    {
        playerStamina += StaminaRegenRate * deltaTime;
    }
    else if (playerStamina > maxStamina)
        playerStamina = maxStamina;

    if (mEntityType == NPC && mDirection != DEATH)
        AIActivate(player, deltaTime);
    isAttacking = false;
    for (int i = 0; i < swordAttacks.size(); ++i)
    {
        if (mDirection == swordAttacks[i])
        {
            isAttacking = true;
            break;
        }
    }

    if (isAttacking)
    {
        if (mEntityType == PLAYER)
        {
            for (int i = 0; i < collisionCheckCount; i++)
            {
                if (collidableEntities[i].mEntityType == NPC)
                {
                    isAttackColliding(&collidableEntities[i]);
                }
            }
        }
        else if (mEntityType == NPC && player != nullptr)
        {
            isAttackColliding(player);
        }
    }

    resetColliderFlags();
    if (mDirection == DODGEROLL)
    {
        float rollDecay = 1.7 - (float(mCurrentFrameIndex) / (float)mAnimationIndices.size());
        mVelocity.x = facing * mSpeed * rollDecay;
    }

    if (fabs(mVelocity.x) < mSpeed && !animationLock())
    {
        mVelocity.x = mMovement.x * curSpeed;
    }
    else
    {
        mVelocity.x *= 0.95f;
    }
    FrameSpecificMovement();

    mVelocity.x += mAcceleration.x * deltaTime;
    mVelocity.y += mAcceleration.y * deltaTime;

    // ––––– JUMPING ––––– //
    if (mIsJumping)
    {
        // STEP 1: Immediately return the flag to its original false state
        mIsJumping = false;

        // STEP 2: The player now acquires an upward velocity
        mVelocity.y -= mJumpingPower;
    }
    if (mDirection == Blood3 && mCurrentFrameIndex >= 11)
    {
        mCurrentFrameIndex = 11;
        mColliderDimensions = {0, 0};
        mAcceleration = {0, 900};
    }
    if (mEntityType == PLAYER && mDirection != WALLCLIMB)
    {
        if (!mIsCollidingBottom)
        {
            int gridX = floor((mPosition.x - map->getLeftBoundary()) / map->getTileSize());
            int gridY = floor((mPosition.y - map->getTopBoundary()) / map->getTileSize());
            int sideCol = (facing > 0) ? gridX + 1 : gridX - 1;
            bool wallToSide = map->isTileAtGrid(sideCol, gridY);
            bool spaceAboveWall = !map->isTileAtGrid(sideCol, gridY - 1);
            bool spaceForHead = !map->isTileAtGrid(gridX, gridY - 1);
            if (wallToSide && spaceAboveWall && spaceForHead)
            {
                this->setTexture("CS3113/assets/knight/WallClimb.png");
                this->setSpriteSheetDimensions({1, 7});
                mDirection = WALLCLIMB;
                this->setScale({mScale.x * 1.5f, mScale.y * 1.5f});
                mCurrentFrameIndex = 0;
                mVelocity = {0, 0};
                mAcceleration.y = 0;
            }
        }
    }
    if (mDirection == WALLCLIMB)
    {
        if (mCurrentFrameIndex >= 5)
        {
            mPosition.y -= (map->getTileSize() + mScale.y / 2.0f);
            mPosition.x += (facing * (map->getTileSize() * 0.5f));
            this->setTexture("CS3113/assets/knight/knight.png");
            this->setSpriteSheetDimensions({5, 32});
            this->setScale({mScale.x / 1.5f, mScale.y / 1.5f});
            mDirection = IDLING;
            mAcceleration.y = {981.0f - 400.0f};
        }
    }

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(collidableEntities, collisionCheckCount);
    checkCollisionY(map);
    mPosition.x += mVelocity.x * deltaTime;
    checkCollisionX(collidableEntities, collisionCheckCount, deltaTime);
    checkCollisionX(map);

    if (mTextureType == ATLAS)
        animate(deltaTime);
}

void Entity::render()
{
    if (mEntityStatus == INACTIVE)
        return;

    Rectangle textureArea;

    switch (mTextureType)
    {
    case SINGLE:
        // Whole texture (UV coordinates)
        textureArea = {
            // top-left corner
            0.0f, 0.0f,

            // bottom-right corner (of texture)
            static_cast<float>(mTexture.width),
            static_cast<float>(mTexture.height)};
        break;
    case ATLAS:
    {
        entityRec = getUVRectangle(
            &mTexture,
            mAnimationIndices[mCurrentFrameIndex],
            mSpriteSheetDimensions.x,
            mSpriteSheetDimensions.y);

        if (mEntityType == VFX)
        {
            if (facing < 0.0f)
                entityRec.width = -fabs(entityRec.width);
            else
                entityRec.width = fabs(entityRec.width);
        }
        else
        {
            if (mMovement.x == -1)
                entityRec.width = -fabs(entityRec.width);
            else if (mMovement.x == 1)
                entityRec.width = fabs(entityRec.width);
            else if (mMovement.x == 0)
                entityRec.width = prevWidth;

            prevWidth = entityRec.width;
        }

        textureArea = entityRec;
        break;
    }

    default:
        break;
    }

    // Destination rectangle – centred on gPosition
    Rectangle destinationArea = {
        mPosition.x,
        mPosition.y,
        static_cast<float>(mScale.x),
        static_cast<float>(mScale.y)};

    // Origin inside the source texture (centre of the texture)
    Vector2 originOffset = {
        static_cast<float>(mScale.x) / 2.0f,
        static_cast<float>(mScale.y) / 2.0f};

    // Render the texture on screen
    DrawTexturePro(
        mTexture,
        textureArea, destinationArea, originOffset,
        mAngle, mTint);

    // displayCollider();
}

void Entity::displayCollider()
{
    // draw the collision box
    Rectangle colliderBox = {
        mPosition.x - mColliderDimensions.x / 2.0f,
        mPosition.y - mColliderDimensions.y / 2.0f,
        mColliderDimensions.x,
        mColliderDimensions.y};
    if (mEntityType == PLAYER)
    {
        float sWidth = mColliderDimensions.x;
        float sHeight = mColliderDimensions.y / 2.0f;
        float drawX;
        float drawY = mPosition.y + (sHeight / 4.0f) - (sHeight / 2.0f);

        if (facing > 0.0f) // Right
        {
            drawX = mPosition.x + (mColliderDimensions.x / 2.0f);
        }
        else // Left
        {
            drawX = mPosition.x - (mColliderDimensions.x / 2.0f) - sWidth;
        }

        DrawRectangleLines(drawX, drawY, sWidth, sHeight, BLUE);
    }
    DrawRectangleLines(
        colliderBox.x,      // Top-left X
        colliderBox.y,      // Top-left Y
        colliderBox.width,  // Width
        colliderBox.height, // Height
        GREEN               // Color
    );
}
void Entity::setStamina(float newStamina)
{
    playerStamina = newStamina;
    if (playerStamina < -50.0f)
        playerStamina = -50.0f;
    else if (playerStamina > maxStamina)
        playerStamina = maxStamina;
}