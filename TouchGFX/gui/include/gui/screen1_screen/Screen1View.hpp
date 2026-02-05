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
    bool gameOverAnimating; // Đang chạy animation chết
    float highestY;

    const int SCREEN_WIDTH = 240;
    const int SCREEN_HEIGHT = 320;

    // Mảng vị trí cũ (giữ nguyên)
    const int platX1[5] = {20, 100, 160, 50, 130};
    const int platX2[6] = {140, 30, 180, 70, 120, 10};
    const int platX3[7] = {60, 150, 40, 110, 170, 80, 25};

    // --- CÁC BIẾN MỚI CHO MOVING PLATFORMS ---
    int plat1Direction; // 1: Phải, -1: Trái
    int plat2Direction; // 1: Phải, -1: Trái
    int plat3Direction; // 1: Phải, -1: Trái
    const int PLAT_MOVE_SPEED = 2; // Tốc độ di chuyển của Platform

    // --- CÁC BIẾN CHO LAVA ---
    int lavaLevel;           // Level hiện tại của lava
    int lavaHeight;          // Độ cao hiện tại của lava (0 -> MAX_LAVA_HEIGHT)
    int lavaDelayCounter;    // Counter để delay trước khi lava bắt đầu dâng
    const int MAX_LAVA_HEIGHT = 280;  // Độ cao tối đa của lava trước khi reset
    const int LAVA_RISE_SPEED = 1;    // Tốc độ lava dâng lên mỗi frame
    const int LAVA_DELAY_FRAMES = 180; // Delay 3 giây (60fps * 3) trước khi lava dâng

    enum DoodleState {
            STATE_IDLE,  // Đứng yên (Front)
            STATE_LEFT,  // Quay trái
            STATE_RIGHT  // Quay phải
        };
    DoodleState currentState; // Biến lưu trạng thái hiện tại

    // --- ĐẠN VÀ QUÁI ---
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
    int monsterKilledAtLevel;  // Level mà quái đã bị bắn chết (không respawn)
    const float MONSTER_WIDTH = 30;
    const float MONSTER_HEIGHT = 30;

    // --- HÀM ---
    void checkInput();
    void updatePhysics();
    void checkCollision();
    void checkHeadCollision();
    void resetLevel();
    void updateScore();

    // Hàm mới xử lý platform di chuyển
    void updateMovingPlatforms();

    // Hàm xử lý Lava
    void updateLava();
    void checkLavaCollision();

    //Hàm thay đổi ảnh
    void updateDoodleImage(DoodleState newState);
    
    // Hàm xử lý game over animation
    void handleGameOverAnimation();

    // Hàm xử lý đạn và quái
    void shootBullet();
    void updateBullets();
    void updateMonster();
    void checkBulletMonsterCollision();
    void checkPlayerMonsterCollision();
};

#endif // SCREEN1VIEW_HPP
