#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();

protected:
    float dX, dY;
    float vY;
    const float GRAVITY = 0.4f;
    const float JUMP_FORCE = -9.0f;
    const float MOVE_SPEED = 4.0f;

    int buzzerFrameCount;
    int score;
    int levelCount;
    int highestLevel; 
    bool gameOver;
    bool gameStarted;
    bool gameOverAnimating; 
    float highestY;

    const int SCREEN_WIDTH = 240;
    const int SCREEN_HEIGHT = 320;

    const int platX1[5] = {20, 100, 160, 50, 130};
    const int platX2[6] = {140, 30, 180, 70, 120, 10};
    const int platX3[7] = {60, 150, 40, 110, 170, 80, 25};

    int plat1Direction; 
    int plat2Direction; 
    int plat3Direction; // 1: right, -1: left
    const int PLAT_MOVE_SPEED = 2; 

    int lavaLevel;           
    int lavaHeight;          
    int lavaDelayCounter;    
    const int MAX_LAVA_HEIGHT = 280; 
    const int LAVA_RISE_SPEED = 1;    
    const int LAVA_DELAY_FRAMES = 180;

    //doodle turn state
    enum DoodleState {
            STATE_IDLE,  
            STATE_LEFT, 
            STATE_RIGHT 
        };
    DoodleState currentState; 


    struct Bullet {
        bool active;
        float x, y;
    };
    Bullet bullets[2];
    int bulletCooldown;
    bool lastPC13State;
    const float BULLET_SPEED = 8.0f;

    struct Monster {
        bool active;
        float x, y;
        float vX, vY;
        int moveType;
    };
    Monster monster;
    int lastMonsterLevel;
    int monsterKilledAtLevel;  
    const float MONSTER_WIDTH = 30;
    const float MONSTER_HEIGHT = 30;

    void checkInput();
    void updatePhysics();
    void checkCollision();
    void checkHeadCollision();
    void resetLevel();
    void updateScore();

    //moving platform
    void updateMovingPlatforms();

    // lava
    void updateLava();
    void checkLavaCollision();

    //doodle image
    void updateDoodleImage(DoodleState newState);
    
    // game over animation
    void handleGameOverAnimation();

    // bullet and monster
    void shootBullet();
    void updateBullets();
    void updateMonster();
    void checkBulletMonsterCollision();
    void checkPlayerMonsterCollision();
};

#endif // SCREEN1VIEW_HPP
