#include <gui/screen1_screen/Screen1View.hpp>
#include <touchgfx/Unicode.hpp>
#include "main.h" // Chứa định nghĩa GPIO
#include <images/BitmapDatabase.hpp>
#include <gui/model/Model.hpp>
#include <gui/common/FrontendApplication.hpp>

Screen1View::Screen1View()
{
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    score = 0;
    levelCount = 1;
    highestLevel = 1; 
    gameOver = false;
    gameStarted = false; // hover game start
    gameOverAnimating = false; // death animation

    // init doodle
    dX = doodle.getX();
    dY = doodle.getY();
    vY = 0;
    highestY = dY;
    buzzerFrameCount = 0;
    currentState = STATE_IDLE;
	doodle.setBitmap(touchgfx::Bitmap(BITMAP_FRONT_ID));

    // init lava
    lavaLevel = 1;   
    lavaHeight = 10; 
    lavaDelayCounter = LAVA_DELAY_FRAMES; // quick delay after game started
    lava.setVisible(true);  
    lava.setHeight(10);    
    lava.setY(SCREEN_HEIGHT - 10); 

    //bullet
    for (int i = 0; i < 2; i++) {
        bullets[i].active = false;
        bullets[i].x = 0;
        bullets[i].y = 0;
    }
    bulletCooldown = 0;
    lastPC13State = false;

    //monster
    monster.active = false;
    lastMonsterLevel = 0;
    monsterKilledAtLevel = 0; 

    bullet1.setVisible(false);
    bullet2.setVisible(false);
    imp.setVisible(false);

    resetLevel();
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::resetLevel()
{
    plat0.invalidate();
    plat1.invalidate();
    plat2.invalidate();
    plat3.invalidate();
    doodle.invalidate();

    // plat0 auto center
    int plat0X = (SCREEN_WIDTH - plat0.getWidth()) / 2;
    int plat0Y = SCREEN_HEIGHT - plat0.getHeight() - 10;
    plat0.setXY(plat0X, plat0Y);

    dX = plat0X + (plat0.getWidth() - doodle.getWidth()) / 2;
    dY = plat0Y - doodle.getHeight() - 5;
    vY = 0;
    highestY = dY;

    // Semi random plat position
    int seed = levelCount * 7 + 13;

    int pattern1 = seed % 5;
    int pattern2 = (seed * 3) % 6;
    int pattern3 = (seed * 5) % 7;

    plat1.setXY(platX1[pattern1], plat1.getY());
    plat2.setXY(platX2[pattern2], plat2.getY());
    plat3.setXY(platX3[pattern3], plat3.getY());

    //plat direction
    plat1Direction = 1; 
    plat2Direction = -1; 
    plat3Direction = 1; 

    plat0.invalidate();
    plat1.invalidate();
    plat2.invalidate();
    plat3.invalidate();
    doodle.invalidate();
}

void Screen1View::handleTickEvent()
{
    // game over animation
    if (gameOverAnimating)
    {
        handleGameOverAnimation();
        return;
    }

    if (gameOver)
    {
        return;
    }

    checkInput();

    // start game when press start button
    if (!gameStarted)
    {
        doodle.invalidate();
        doodle.setXY((int)dX, (int)dY);
        doodle.invalidate();
        return;
    }

    // game Physics
    updatePhysics();

    // Moving platform lv3+
    updateMovingPlatforms();

    // check collision
    checkCollision();     
    checkHeadCollision();  

    // update lava
    updateLava();
    checkLavaCollision();

    // update bullet and monster
    updateBullets();
    updateMonster();
    checkBulletMonsterCollision();
    checkPlayerMonsterCollision();

    // update score
    updateScore();

    // update display
    doodle.invalidate();
    doodle.setXY((int)dX, (int)dY);
    doodle.invalidate();

    // buzzer
    if (buzzerFrameCount > 0)
    {
        buzzerFrameCount--;
        if (buzzerFrameCount == 0)
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }
}

// update doodle pose
void Screen1View::updateDoodleImage(DoodleState newState)
{
    if (currentState != newState)
    {
        currentState = newState;

        doodle.invalidate();

        if (currentState == STATE_LEFT)
    {
        doodle.setBitmap(touchgfx::Bitmap(BITMAP_LEFT_ID));
    }
    else if (currentState == STATE_RIGHT)
    {
        doodle.setBitmap(touchgfx::Bitmap(BITMAP_RIGHT_ID));
    }
    else 
    {
        doodle.setBitmap(touchgfx::Bitmap(BITMAP_FRONT_ID));
    }

        // update 
        doodle.setWidth(doodle.getBitmap().getWidth());
        doodle.setHeight(doodle.getBitmap().getHeight());
        doodle.invalidate();
    }
}

void Screen1View::checkInput()
{
    if (gameOver) return;
    bool isMoving = false;

    //moving left
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5) == GPIO_PIN_RESET) 
    {
        dX -= MOVE_SPEED;
        updateDoodleImage(STATE_LEFT); 
		isMoving = true;
    } else if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_4) == GPIO_PIN_RESET) //moving right 
    {
        dX += MOVE_SPEED;
        updateDoodleImage(STATE_RIGHT); 
		isMoving = true;
    }

    if (!isMoving)
	{
		updateDoodleImage(STATE_IDLE);
	}

    // limit horizontal movement
    if (dX < 0) dX = 0;
    else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

    // start / shoot
    bool currentPC13 = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET);
    
    // ensure only one press
    if (currentPC13 && !lastPC13State)
    {
        // start game
        if (!gameStarted)
        {
            gameStarted = true;
            vY = JUMP_FORCE;
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 5;
        }
        else
        {
            // shoot bullet
            shootBullet();
        }
    }
    lastPC13State = currentPC13;
}

void Screen1View::updatePhysics()
{
    if (gameOver) return;

    vY += GRAVITY;
    dY += vY;

    // new level
    if (dY <= 0)
    {
        levelCount++;


        if (levelCount > highestLevel)
        {
            highestLevel = levelCount;
            score += 100;
        }

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 15;

        float savedX = dX;
        resetLevel();

        dX = savedX;
        dY = SCREEN_HEIGHT - doodle.getHeight() - 10;
        vY = JUMP_FORCE;

        if (dX < 0) dX = 0;
        else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

        return;
    }

    // when fall offscreen
    if (dY > SCREEN_HEIGHT)
    {
        // fall to lower level
        if (levelCount > 1)
        {
            levelCount--;

            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 10;

            float savedX = dX;
            resetLevel();

            dX = savedX;
            dY = 10;
            vY = 0;

            if (dX < 0) dX = 0;
            else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

            highestY = dY;
        }
        else
        {
            // Level 1 fall -> gameOver
            if (!gameOverAnimating)
            {
                gameOverAnimating = true;
                vY = JUMP_FORCE * 0.7f;
                dY = SCREEN_HEIGHT - doodle.getHeight();
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 30;
            }
        }
        return;
    }
}

void Screen1View::updateMovingPlatforms()
{
    // only move when level >= 3
    if (levelCount < 3) return;

    int levelPattern = levelCount % 6;

    int currentSpeed = PLAT_MOVE_SPEED + (levelCount / 5);
    if (currentSpeed > 5) currentSpeed = 5;

    //pattern for moving platforms
    bool movePlat1 = (levelPattern == 0 || levelPattern == 3 || levelPattern == 5);
    bool movePlat2 = (levelPattern == 1 || levelPattern == 3 || levelPattern == 4 || levelPattern == 5);
    bool movePlat3 = (levelPattern == 2 || levelPattern == 4 || levelPattern == 5);

    if (movePlat1)
    {
        plat1.invalidate();

        int nextX1 = plat1.getX() + (plat1Direction * currentSpeed);

        if (nextX1 <= 0)
        {
            nextX1 = 0;
            plat1Direction = 1;
        }
        else if (nextX1 >= SCREEN_WIDTH - plat1.getWidth())
        {
            nextX1 = SCREEN_WIDTH - plat1.getWidth();
            plat1Direction = -1;
        }

        plat1.setX(nextX1);
        plat1.invalidate();
    }

    if (movePlat2)
    {
        plat2.invalidate();

        int nextX2 = plat2.getX() + (plat2Direction * currentSpeed);

        if (nextX2 <= 0)
        {
            nextX2 = 0;
            plat2Direction = 1;
        }
        else if (nextX2 >= SCREEN_WIDTH - plat2.getWidth())
        {
            nextX2 = SCREEN_WIDTH - plat2.getWidth();
            plat2Direction = -1;
        }

        plat2.setX(nextX2);
        plat2.invalidate(); 
    }

    if (movePlat3)
    {
        plat3.invalidate();

        int nextX3 = plat3.getX() + (plat3Direction * currentSpeed);


        if (nextX3 <= 0)
        {
            nextX3 = 0;
            plat3Direction = 1;
        }
        else if (nextX3 >= SCREEN_WIDTH - plat3.getWidth())
        {
            nextX3 = SCREEN_WIDTH - plat3.getWidth();
            plat3Direction = -1;
        }

        plat3.setX(nextX3);
        plat3.invalidate(); 
    }
}


void Screen1View::checkCollision()
{
    if (gameOver) return;

    if (vY > 0)
    {
        Drawable* platforms[] = { &plat0, &plat1, &plat2, &plat3 };

        int doodleBottom = (int)dY + doodle.getHeight();
        int doodleCenterX = (int)dX + (doodle.getWidth() / 2);

        for (int i = 0; i < 4; i++)
        {
            int pX = platforms[i]->getX();
            int pY = platforms[i]->getY();
            int pW = platforms[i]->getWidth();
            int pH = platforms[i]->getHeight();

            // Collide with a platform
            if (doodleBottom >= pY && doodleBottom <= (pY + pH + 10) &&
                doodleCenterX >= pX && doodleCenterX <= (pX + pW))
            {
                // Jump
                vY = JUMP_FORCE;

                // buzzer
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 3;
                break;
            }
        }
    }
}

void Screen1View::checkHeadCollision()
{
    if (gameOver) return;
    if (vY < 0)
    {
        Drawable* platforms[] = { &plat0, &plat1, &plat2, &plat3 };

        const int HEAD_OFFSET_Y = 10;
        const int SHOULDER_OFFSET_X = 5;

        int doodleRealTop = (int)dY + HEAD_OFFSET_Y;
        int doodleRealLeft = (int)dX + SHOULDER_OFFSET_X;
        int doodleRealRight = (int)dX + doodle.getWidth() - SHOULDER_OFFSET_X;

        for (int i = 0; i < 4; i++)
        {
            int pX = platforms[i]->getX();
            int pY = platforms[i]->getY();
            int pW = platforms[i]->getWidth();
            int pH = platforms[i]->getHeight();
            int pBottom = pY + pH;

            bool isHittingHead = (doodleRealTop <= pBottom) &&        
                                 (doodleRealTop >= (pBottom - 15));   

            bool isHorizontalOverlap = (doodleRealRight >= pX) && (doodleRealLeft <= (pX + pW));

            if (isHittingHead && isHorizontalOverlap)
            {
                vY = 0;


                dY = pBottom - HEAD_OFFSET_Y + 1;

                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 2; 

                break;
            }
        }
    }
}

void Screen1View::updateScore()
{
    textArea1.invalidate();
    Unicode::snprintf(textArea1Buffer, TEXTAREA1_SIZE, "%d", score);
    textArea1.resizeToCurrentText();
    textArea1.invalidate(); 
}

void Screen1View::updateLava()
{
    if (gameOver) return;

    //Lava catch up
    if (lavaLevel < levelCount - 2)
    {
        lavaLevel++;
        lavaHeight = 0;
    }

    int currentLavaSpeed = 1 + (levelCount / 5);
    
    //Delay
    if (lavaDelayCounter > 0)
    {
        lavaDelayCounter--;
    }
    else
    {
        static int lavaFrameCounter = 0;
        lavaFrameCounter++;
        if (lavaFrameCounter >= 3) 
        {
            lavaFrameCounter = 0;
            lavaHeight += currentLavaSpeed;
        }
    }

    if (lavaHeight >= MAX_LAVA_HEIGHT)
    {
        lavaHeight = 0;
        lavaLevel++;
    }

    if (levelCount == lavaLevel)
    {
        lava.setVisible(true);
        lava.invalidate();

        int lavaY = SCREEN_HEIGHT - lavaHeight;
        lava.setY(lavaY);
        lava.setHeight(lavaHeight);

        lava.invalidate();
    }
    else
    {
        lava.setVisible(false);
        lava.invalidate();
    }
}

void Screen1View::checkLavaCollision()
{
    if (gameOver) return;

    if (levelCount != lavaLevel) return;

    int doodleBottom = (int)dY + doodle.getHeight();

    int lavaTop = SCREEN_HEIGHT - lavaHeight;

    if (doodleBottom >= lavaTop)
    {
        if (!gameOverAnimating)
        {
            gameOverAnimating = true;
            vY = JUMP_FORCE * 0.7f;
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 30;
        }
    }
}

void Screen1View::handleGameOverAnimation()
{
    vY += GRAVITY;
    dY += vY;

    doodle.invalidate();
    doodle.setXY((int)dX, (int)dY);
    doodle.invalidate();

    if (buzzerFrameCount > 0)
    {
        buzzerFrameCount--;
        if (buzzerFrameCount == 0)
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }

    if (dY > SCREEN_HEIGHT + 50)
    {
        gameOver = true;
        gameOverAnimating = false;
        if (score > Model::highScore)
        {
            Model::highScore = score;
        }
        static_cast<FrontendApplication*>(Application::getInstance())->gotoScreen2ScreenNoTransition();
    }
}

//shooting
void Screen1View::shootBullet()
{
    // Cooldown for bullets
    if (bulletCooldown > 0) return;

    // Find free bullet
    for (int i = 0; i < 2; i++) {
        if (!bullets[i].active) {
            bullets[i].active = true;
            bullets[i].x = dX + doodle.getWidth() / 2 - 5;
            bullets[i].y = dY;
            bulletCooldown = 20; 
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET); // ISD1820 - tiếng bắn
            buzzerFrameCount = 2;
            break;
        }
    }
}

void Screen1View::updateBullets()
{
    if (bulletCooldown > 0) bulletCooldown--;

    for (int i = 0; i < 2; i++) {
        if (bullets[i].active) {
            bullets[i].y -= BULLET_SPEED;
            if (bullets[i].y < -20) {
                bullets[i].active = false;
            }
        }
    }

    bullet1.invalidate(); 
    if (bullets[0].active) {
        bullet1.setXY((int)bullets[0].x, (int)bullets[0].y);
        bullet1.setVisible(true);
    } else {
        bullet1.setVisible(false);
    }
    bullet1.invalidate();

    bullet2.invalidate();
    if (bullets[1].active) {
        bullet2.setXY((int)bullets[1].x, (int)bullets[1].y);
        bullet2.setVisible(true);
    } else {
        bullet2.setVisible(false);
    }
    bullet2.invalidate();
}

void Screen1View::updateMonster()
{
    if (levelCount < 3) {
        if (monster.active) {
            imp.invalidate();
            monster.active = false;
            imp.setVisible(false);
            imp.invalidate();
        }
        return;
    }

    bool shouldSpawn = (levelCount % 3 == 0) && !monster.active && (monsterKilledAtLevel != levelCount);

    if (shouldSpawn) {
        monster.active = true;
        lastMonsterLevel = levelCount;

        monster.moveType = (levelCount / 3) % 2;

        if (monster.moveType == 0) {
            monster.x = 0;
            monster.y = 50 + (levelCount % 100);
            monster.vX = 2 + (levelCount / 6);
            monster.vY = 0;
        } else {
            monster.x = 50 + (levelCount % 150);
            monster.y = 0;
            monster.vX = 0;
            monster.vY = 2 + (levelCount / 6);
        }
    }

    if (monster.active) {
        imp.invalidate();
        
        monster.x += monster.vX;
        monster.y += monster.vY;
        if (monster.moveType == 0) {
            if (monster.x <= 0 || monster.x >= SCREEN_WIDTH - MONSTER_WIDTH) {
                monster.vX = -monster.vX;
            }
        }
        else {
            if (monster.y > SCREEN_HEIGHT) {
                monster.active = false;
            }
        }

        imp.setXY((int)monster.x, (int)monster.y);
        imp.setVisible(true);
        imp.invalidate();
    } else {
        if (imp.isVisible()) {
            imp.invalidate();
            imp.setVisible(false);
            imp.invalidate();
        }
    }
}

void Screen1View::checkBulletMonsterCollision()
{
    if (!monster.active) return;

    for (int i = 0; i < 2; i++) {
        if (bullets[i].active) {
            if (bullets[i].x < monster.x + MONSTER_WIDTH &&
                bullets[i].x + 10 > monster.x &&
                bullets[i].y < monster.y + MONSTER_HEIGHT &&
                bullets[i].y + 10 > monster.y)
            {
                // Hit!
                monster.active = false;
                bullets[i].active = false;
                monsterKilledAtLevel = levelCount;  
                score += 200;

                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 10;
            }
        }
    }
}

void Screen1View::checkPlayerMonsterCollision()
{
    if (!monster.active || gameOverAnimating) return;

    if (dX < monster.x + MONSTER_WIDTH &&
        dX + doodle.getWidth() > monster.x &&
        dY < monster.y + MONSTER_HEIGHT &&
        dY + doodle.getHeight() > monster.y)
    {
        gameOverAnimating = true;
        vY = JUMP_FORCE * 0.7f;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 30;
    }
}
