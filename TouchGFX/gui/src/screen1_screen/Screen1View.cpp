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

    // Khởi tạo các biến Game
    score = 0;
    levelCount = 1;
    highestLevel = 1; // Level cao nhất ban đầu là 1
    gameOver = false;
    gameStarted = false; // Chờ người chơi nhấn nút để bắt đầu
    gameOverAnimating = false; // Chưa chạy animation chết

    // Lấy tọa độ ban đầu
    dX = doodle.getX();
    dY = doodle.getY();
    vY = 0;
    highestY = dY;
    buzzerFrameCount = 0;
    currentState = STATE_IDLE;
	doodle.setBitmap(touchgfx::Bitmap(BITMAP_FRONT_ID));

    // Khởi tạo Lava
    lavaLevel = 1;   // Lava bắt đầu từ level 1
    lavaHeight = 10; // Lava bắt đầu với độ cao nhỏ để thông báo có lava
    lavaDelayCounter = LAVA_DELAY_FRAMES; // Delay trước khi lava dâng
    lava.setVisible(true);  // Hiện lava
    lava.setHeight(10);     // Ban đầu lava cao 10px
    lava.setY(SCREEN_HEIGHT - 10); // Đặt lava ở đáy

    // --- INIT SHOOTING & MONSTER ---
    for (int i = 0; i < 2; i++) {
        bullets[i].active = false;
        bullets[i].x = 0;
        bullets[i].y = 0;
    }
    bulletCooldown = 0;
    lastPC13State = false;

    monster.active = false;
    lastMonsterLevel = 0;
    monsterKilledAtLevel = 0;  // Chưa bắn chết quái nào

    // Ẩn widgets ban đầu
    bullet1.setVisible(false);
    bullet2.setVisible(false);
    imp.setVisible(false);

    // Reset màn chơi
    resetLevel();
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::resetLevel()
{
    // 1. Xóa hình ảnh cũ trên màn hình
    plat0.invalidate();
    plat1.invalidate();
    plat2.invalidate();
    plat3.invalidate();
    doodle.invalidate();

    // 2. Đặt Platform 0 về đáy
    int plat0X = (SCREEN_WIDTH - plat0.getWidth()) / 2;
    int plat0Y = SCREEN_HEIGHT - plat0.getHeight() - 10;
    plat0.setXY(plat0X, plat0Y);

    // 3. Đặt Doodle lên Plat0
    dX = plat0X + (plat0.getWidth() - doodle.getWidth()) / 2;
    dY = plat0Y - doodle.getHeight() - 5;
    vY = 0;
    highestY = dY; // Reset mốc cao nhất

    // 4. Random vị trí các platform còn lại
    int seed = levelCount * 7 + 13;

    int pattern1 = seed % 5;
    int pattern2 = (seed * 3) % 6;
    int pattern3 = (seed * 5) % 7;

    plat1.setXY(platX1[pattern1], plat1.getY());
    plat2.setXY(platX2[pattern2], plat2.getY());
    plat3.setXY(platX3[pattern3], plat3.getY());

    // 5. Khởi tạo hướng di chuyển - ĐẢM BẢO PLATFORMS CẠNH NHAU NGƯỢC HƯỚNG
    // plat1 và plat2 cạnh nhau → ngược hướng
    // plat2 và plat3 cạnh nhau → ngược hướng
    // Pattern xen kẽ: plat1(phải) - plat2(trái) - plat3(phải)
    plat1Direction = 1;  // Plat1 đi sang phải
    plat2Direction = -1; // Plat2 đi sang trái (ngược plat1)
    plat3Direction = 1;  // Plat3 đi sang phải (ngược plat2)

    // 6. Vẽ lại vị trí mới
    plat0.invalidate();
    plat1.invalidate();
    plat2.invalidate();
    plat3.invalidate();
    doodle.invalidate();
}

void Screen1View::handleTickEvent()
{
    // Nếu đang chạy game over animation
    if (gameOverAnimating)
    {
        handleGameOverAnimation();
        return;
    }

    if (gameOver)
    {
        return;
    }

    // 1. Xử lý Input (luôn check, kể cả khi đang chờ)
    checkInput();

    // Nếu game chưa bắt đầu, chỉ chờ người chơi nhấn nút
    if (!gameStarted)
    {
        // Cập nhật hiển thị nhân vật (đứng yên)
        doodle.invalidate();
        doodle.setXY((int)dX, (int)dY);
        doodle.invalidate();
        return;
    }

    // 2. Tính toán vật lý (Trọng lực, check qua màn, check chết)
    updatePhysics();

    // 3. Di chuyển Platform (Chỉ chạy từ Level 3) - MỚI
    updateMovingPlatforms();

    // 4. Kiểm tra va chạm
    checkCollision();      // Chạm chân (nảy lên)
    checkHeadCollision();  // Đập đầu (rơi xuống)

    // 5. Cập nhật Lava
    updateLava();
    checkLavaCollision();

    // 6. Cập nhật Đạn và Quái
    updateBullets();
    updateMonster();
    checkBulletMonsterCollision();
    checkPlayerMonsterCollision();

    // 7. Cập nhật điểm số (Chỉ tăng khi leo cao)
    updateScore();

    // 7. Cập nhật hiển thị nhân vật
    // Invalidate vùng cũ
    doodle.invalidate();

    // Set tọa độ mới
    doodle.setXY((int)dX, (int)dY);

    // Invalidate vùng mới
    doodle.invalidate();

    // 8. Xử lý còi chip (Non-blocking)
    if (buzzerFrameCount > 0)
    {
        buzzerFrameCount--;
        if (buzzerFrameCount == 0)
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }
}


void Screen1View::updateDoodleImage(DoodleState newState)
{
    // Chỉ thực hiện thay đổi khi trạng thái mới KHÁC trạng thái cũ
    if (currentState != newState)
    {
        currentState = newState;

        // 1. Xóa hình cũ
        doodle.invalidate();

        // 2. Set Bitmap mới dựa trên ID
        switch (currentState)
        {
        case STATE_LEFT:
            doodle.setBitmap(touchgfx::Bitmap(BITMAP_LEFT_ID));
            break;

        case STATE_RIGHT:
            doodle.setBitmap(touchgfx::Bitmap(BITMAP_RIGHT_ID));
            break;

        case STATE_IDLE:
        default:
            doodle.setBitmap(touchgfx::Bitmap(BITMAP_FRONT_ID));
            break;
        }

        // 3. Cập nhật kích thước Widget theo ảnh mới
        doodle.setWidth(doodle.getBitmap().getWidth());
        doodle.setHeight(doodle.getBitmap().getHeight());

        // 4. Vẽ hình mới
        doodle.invalidate();
    }
}

void Screen1View::checkInput()
{
    if (gameOver) return;
    bool isMoving = false;

    // --- DI CHUYỂN NGANG ---
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5) == GPIO_PIN_RESET) // Nút Trái
    {
        dX -= MOVE_SPEED;
        updateDoodleImage(STATE_LEFT); // Chuyển sang ảnh quay trái
		isMoving = true;
    }

    else if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_4) == GPIO_PIN_RESET) // Nút Phải
    {
        dX += MOVE_SPEED;
        updateDoodleImage(STATE_RIGHT); // Chuyển sang ảnh quay phải
		isMoving = true;
    }

    if (!isMoving)
	{
		updateDoodleImage(STATE_IDLE);
	}

    // Giới hạn màn hình ngang
    if (dX < 0) dX = 0;
    else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

    // --- NÚT BẮT ĐẦU GAME / BẮN ĐẠN (PC13 - Active Low, Pull-Up) ---
    bool currentPC13 = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET);
    
    // Detect nhấn mới (falling edge: từ không nhấn -> nhấn)
    if (currentPC13 && !lastPC13State)
    {
        if (!gameStarted)
        {
            gameStarted = true;
            vY = JUMP_FORCE; // Nhảy lên khi bắt đầu
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 5;
        }
        else
        {
            // Game đang chạy -> Bắn đạn
            shootBullet();
        }
    }
    lastPC13State = currentPC13;
}

void Screen1View::updatePhysics()
{
    if (gameOver) return;

    // Trọng lực
    vY += GRAVITY;
    dY += vY;

    // Qua màn mới (Bay lên đỉnh) - Giữ nguyên vị trí X
    if (dY <= 0)
    {
        levelCount++;

        // CHỈ cộng điểm khi đạt level MỚI cao hơn trước
        if (levelCount > highestLevel)
        {
            highestLevel = levelCount;
            score += 100; // Thưởng qua màn MỚI
        }

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 15;

        // Lưu vị trí X hiện tại
        float savedX = dX;

        // Reset platform positions cho level mới
        resetLevel();

        // Khôi phục vị trí X và đặt doodle xuất hiện từ đáy màn hình
        dX = savedX;
        dY = SCREEN_HEIGHT - doodle.getHeight() - 10; // Xuất hiện gần đáy
        vY = JUMP_FORCE; // Vẫn đang bay lên

        // Giới hạn X trong màn hình
        if (dX < 0) dX = 0;
        else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

        return;
    }

    // Rơi xuống đáy
    if (dY > SCREEN_HEIGHT)
    {
        // Nếu đang ở level > 1 → rơi xuống level dưới
        if (levelCount > 1)
        {
            levelCount--;

            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 10;

            // Lưu vị trí X hiện tại
            float savedX = dX;

            // Reset platform positions cho level dưới
            resetLevel();

            // Khôi phục vị trí X và đặt doodle xuất hiện từ trên màn hình
            dX = savedX;
            dY = 10; // Xuất hiện gần đỉnh màn hình
            vY = 0;  // Bắt đầu rơi tự do

            // Giới hạn X trong màn hình
            if (dX < 0) dX = 0;
            else if (dX > SCREEN_WIDTH - doodle.getWidth()) dX = SCREEN_WIDTH - doodle.getWidth();

            // Reset mốc cao nhất để tránh mất điểm khi rơi xuống level dưới
            highestY = dY;
        }
        else
        {
            // Level 1 mà rơi xuống đáy → Bắt đầu animation chết
            if (!gameOverAnimating)
            {
                gameOverAnimating = true;
                vY = JUMP_FORCE * 0.7f; // Nhảy lên một đoạn trước khi rơi
                dY = SCREEN_HEIGHT - doodle.getHeight(); // Reset vị trí
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 30;
            }
        }
        return;
    }
}

void Screen1View::updateMovingPlatforms()
{
    // Logic: Chỉ di chuyển khi Level >= 3
    if (levelCount < 3) return;

    // Dùng modulo để tạo pattern khác nhau mỗi màn
    // levelPattern quyết định platform nào di chuyển
    int levelPattern = levelCount % 6;

    // Tốc độ thay đổi theo level (càng cao càng nhanh, max 5)
    int currentSpeed = PLAT_MOVE_SPEED + (levelCount / 5);
    if (currentSpeed > 5) currentSpeed = 5;

    // Pattern đa dạng hơn với 3 platforms (plat1, plat2, plat3)
    // Pattern 0 (level 3, 9, 15...): Chỉ plat1 di chuyển
    // Pattern 1 (level 4, 10, 16...): Chỉ plat2 di chuyển
    // Pattern 2 (level 5, 11, 17...): Chỉ plat3 di chuyển
    // Pattern 3 (level 6, 12, 18...): plat1 + plat2 di chuyển
    // Pattern 4 (level 7, 13, 19...): plat2 + plat3 di chuyển
    // Pattern 5 (level 8, 14, 20...): plat1 + plat2 + plat3 di chuyển

    bool movePlat1 = (levelPattern == 0 || levelPattern == 3 || levelPattern == 5);
    bool movePlat2 = (levelPattern == 1 || levelPattern == 3 || levelPattern == 4 || levelPattern == 5);
    bool movePlat3 = (levelPattern == 2 || levelPattern == 4 || levelPattern == 5);

    // --- PLATFORM 1 ---
    if (movePlat1)
    {
        plat1.invalidate(); // Xóa cũ

        int nextX1 = plat1.getX() + (plat1Direction * currentSpeed);

        // Check biên
        if (nextX1 <= 0)
        {
            nextX1 = 0;
            plat1Direction = 1; // Đổi chiều sang phải
        }
        else if (nextX1 >= SCREEN_WIDTH - plat1.getWidth())
        {
            nextX1 = SCREEN_WIDTH - plat1.getWidth();
            plat1Direction = -1; // Đổi chiều sang trái
        }

        plat1.setX(nextX1);
        plat1.invalidate(); // Vẽ mới
    }

    // --- PLATFORM 2 ---
    if (movePlat2)
    {
        plat2.invalidate(); // Xóa cũ

        int nextX2 = plat2.getX() + (plat2Direction * currentSpeed);

        // Check biên
        if (nextX2 <= 0)
        {
            nextX2 = 0;
            plat2Direction = 1; // Đổi chiều sang phải
        }
        else if (nextX2 >= SCREEN_WIDTH - plat2.getWidth())
        {
            nextX2 = SCREEN_WIDTH - plat2.getWidth();
            plat2Direction = -1; // Đổi chiều sang trái
        }

        plat2.setX(nextX2);
        plat2.invalidate(); // Vẽ mới
    }

    // --- PLATFORM 3 ---
    if (movePlat3)
    {
        plat3.invalidate(); // Xóa cũ

        int nextX3 = plat3.getX() + (plat3Direction * currentSpeed);

        // Check biên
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
        plat3.invalidate(); // Vẽ mới
    }
}


void Screen1View::checkCollision()
{
    if (gameOver) return;

    // Chỉ check khi đang rơi xuống (vY > 0)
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

            // Va chạm chân doodle với mặt trên platform
            if (doodleBottom >= pY && doodleBottom <= (pY + pH + 10) &&
                doodleCenterX >= pX && doodleCenterX <= (pX + pW))
            {
                // 1. Nảy lên
                vY = JUMP_FORCE;

                // 2. Kêu bíp
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 3;

                // QUAN TRỌNG: Không cộng điểm ở đây nữa để tránh farm điểm tại chỗ

                break;
            }
        }
    }
}

void Screen1View::checkHeadCollision()
{
    if (gameOver) return;

    // Chỉ kiểm tra khi nhân vật đang bay lên (vận tốc âm)
    if (vY < 0)
    {
        Drawable* platforms[] = { &plat0, &plat1, &plat2, &plat3 };

        // --- TÙY CHỈNH ĐỘ CHÍNH XÁC (HITBOX) ---

        // OFFSET_Y: Số pixel trong suốt từ mép trên ảnh đến chỏm đầu/mũ nhân vật.
        // Tăng số này lên nếu bạn thấy nó va chạm quá sớm (còn cách xa đã đụng).
        // Giảm đi nếu thấy đầu lún sâu vào gạch mới đụng.
        const int HEAD_OFFSET_Y = 10;

        // OFFSET_X: Thu hẹp chiều ngang một chút để vai không bị vướng khi đi sát mép
        const int SHOULDER_OFFSET_X = 5;

        // Tính toán toạ độ va chạm thực tế (Hitbox)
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

            // ĐIỀU KIỆN VA CHẠM MỚI:
            // 1. Y: Đỉnh đầu thực tế nằm trong vùng đáy của platform
            //    Ta cho phép một khoảng "xuyên thấu" nhỏ (khoảng 15px từ đáy lên)
            //    để đảm bảo phát hiện va chạm kịp thời nhưng không bắt lỗi khi đã nhảy vượt qua.
            // 2. X: Chiều ngang nhân vật nằm trong phạm vi chiều ngang platform

            bool isHittingHead = (doodleRealTop <= pBottom) &&          // Đầu đã chạm hoặc vượt qua đáy
                                 (doodleRealTop >= (pBottom - 15));     // Nhưng chưa vượt quá xa (tránh kẹt khi đã nhảy lên trên)

            bool isHorizontalOverlap = (doodleRealRight >= pX) && (doodleRealLeft <= (pX + pW));

            if (isHittingHead && isHorizontalOverlap)
            {
                // Xử lý va chạm
                vY = 0; // Dừng bay lên ngay lập tức

                // Đẩy nhân vật xuống đúng vị trí dưới đáy platform (trừ đi offset đã cộng)
                // Cộng thêm 1px để tách hẳn ra khỏi platform
                dY = pBottom - HEAD_OFFSET_Y + 1;

                // Hiệu ứng âm thanh
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 2; // Kêu ngắn

                break; // Đã chạm 1 cái thì dừng check
            }
        }
    }
}

void Screen1View::updateScore()
{
    // Hàm này chỉ cập nhật hiển thị UI
    // Điểm được cộng trong updatePhysics() khi qua level mới
    textArea1.invalidate(); // Xóa số cũ
    Unicode::snprintf(textArea1Buffer, TEXTAREA1_SIZE, "%d", score);
    textArea1.resizeToCurrentText();
    textArea1.invalidate(); // Vẽ số mới
}

void Screen1View::updateLava()
{
    if (gameOver) return;

    // Nếu lavaLevel nhỏ hơn 2 level so với levelCount → Lava catch up
    if (lavaLevel < levelCount - 1)
    {
        lavaLevel++;
        lavaHeight = 0; // Reset lava height khi lên level mới
    }

    // Tốc độ lava tăng theo level (chậm hơn ban đầu, tăng dần)
    // Base speed = 1, tăng thêm 1 mỗi 5 level
    int currentLavaSpeed = 1 + (levelCount / 5);
    
    // Delay trước khi lava bắt đầu dâng
    if (lavaDelayCounter > 0)
    {
        lavaDelayCounter--;
    }
    else
    {
        // Tăng lava height theo thời gian (chậm hơn - chỉ tăng mỗi vài frame)
        static int lavaFrameCounter = 0;
        lavaFrameCounter++;
        if (lavaFrameCounter >= 3) // Tăng mỗi 3 frame
        {
            lavaFrameCounter = 0;
            lavaHeight += currentLavaSpeed;
        }
    }

    // Nếu lava đạt max → reset và tăng lava level
    if (lavaHeight >= MAX_LAVA_HEIGHT)
    {
        lavaHeight = 0;
        lavaLevel++;
    }

    // Chỉ render lava khi player đang ở cùng level với lava
    if (levelCount == lavaLevel)
    {
        // Hiện lava với độ cao tương ứng
        lava.setVisible(true);
        lava.invalidate();

        // Đặt lava từ đáy màn hình lên
        int lavaY = SCREEN_HEIGHT - lavaHeight;
        lava.setY(lavaY);
        lava.setHeight(lavaHeight);

        lava.invalidate();
    }
    else
    {
        // Ẩn lava khi không cùng level
        lava.setVisible(false);
        lava.invalidate();
    }
}

void Screen1View::checkLavaCollision()
{
    if (gameOver) return;

    // Chỉ check va chạm khi lava đang hiển thị (cùng level)
    if (levelCount != lavaLevel) return;

    // Tọa độ đáy chân doodle
    int doodleBottom = (int)dY + doodle.getHeight();

    // Tọa độ đỉnh lava
    int lavaTop = SCREEN_HEIGHT - lavaHeight;

    // Nếu chân doodle chạm hoặc chìm vào lava → Bắt đầu animation chết
    if (doodleBottom >= lavaTop)
    {
        if (!gameOverAnimating)
        {
            gameOverAnimating = true;
            vY = JUMP_FORCE * 0.7f; // Nhảy lên một đoạn trước khi rơi
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
            buzzerFrameCount = 30;
        }
    }
}

void Screen1View::handleGameOverAnimation()
{
    // Áp dụng trọng lực cho animation rơi
    vY += GRAVITY;
    dY += vY;

    // Cập nhật vị trí nhân vật
    doodle.invalidate();
    doodle.setXY((int)dX, (int)dY);
    doodle.invalidate();

    // Xử lý còi chip
    if (buzzerFrameCount > 0)
    {
        buzzerFrameCount--;
        if (buzzerFrameCount == 0)
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }

    // Khi nhân vật rơi khỏi màn hình → chuyển sang Screen2
    if (dY > SCREEN_HEIGHT + 50)
    {
        gameOver = true;
        gameOverAnimating = false;

        // Cập nhật highscore nếu score cao hơn
        if (score > Model::highScore)
        {
            Model::highScore = score;
        }

        // Chuyển sang Screen2 (Game Over Screen)
        // LƯU Ý: Cần generate Screen2 trong TouchGFX Designer trước!
        static_cast<FrontendApplication*>(Application::getInstance())->gotoScreen2ScreenNoTransition();
    }
}

// --- SHOOTING & MONSTER IMPLEMENTATION ---

void Screen1View::shootBullet()
{
    // Cooldown để tránh bắn liên tục
    if (bulletCooldown > 0) return;

    // Tìm viên đạn chưa active
    for (int i = 0; i < 2; i++) {
        if (!bullets[i].active) {
            bullets[i].active = true;
            bullets[i].x = dX + doodle.getWidth() / 2 - 5; // Giữa Doodle
            bullets[i].y = dY;
            bulletCooldown = 20; // 20 frame cooldown
            
            // Sound
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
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

    // Update visual bullet1 - Invalidate TRƯỚC khi thay đổi
    bullet1.invalidate(); // Xóa vị trí cũ
    if (bullets[0].active) {
        bullet1.setXY((int)bullets[0].x, (int)bullets[0].y);
        bullet1.setVisible(true);
    } else {
        bullet1.setVisible(false);
    }
    bullet1.invalidate(); // Vẽ vị trí mới

    // Update visual bullet2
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
    // Monster chỉ xuất hiện từ level 3 trở lên, mỗi 3 level spawn 1 lần
    // Level 3, 6, 9, 12... sẽ có monster
    
    // Nếu đang ở level < 3 và có monster active -> ẩn nó đi
    if (levelCount < 3) {
        if (monster.active) {
            imp.invalidate();
            monster.active = false;
            imp.setVisible(false);
            imp.invalidate();
        }
        return;
    }

    // Kiểm tra spawn: level chia hết cho 3 VÀ chưa active VÀ chưa bị bắn chết ở level này
    bool shouldSpawn = (levelCount % 3 == 0) && !monster.active && (monsterKilledAtLevel != levelCount);

    if (shouldSpawn) {
        monster.active = true;
        lastMonsterLevel = levelCount;

        // Quyết định loại di chuyển dựa trên level
        // level 3,9,15... -> Ngang (type 0), level 6,12,18... -> Dọc (type 1)
        monster.moveType = (levelCount / 3) % 2;

        if (monster.moveType == 0) {
            // Bay Ngang
            monster.x = 0;
            monster.y = 50 + (levelCount % 100);
            monster.vX = 2 + (levelCount / 6);
            monster.vY = 0;
        } else {
            // Bay Dọc
            monster.x = 50 + (levelCount % 150);
            monster.y = 0;
            monster.vX = 0;
            monster.vY = 2 + (levelCount / 6);
        }
    }

    // Di chuyển monster
    if (monster.active) {
        // Invalidate TRƯỚC khi di chuyển (để xóa vị trí cũ)
        imp.invalidate();
        
        monster.x += monster.vX;
        monster.y += monster.vY;

        // Bay Ngang: Bounce
        if (monster.moveType == 0) {
            if (monster.x <= 0 || monster.x >= SCREEN_WIDTH - MONSTER_WIDTH) {
                monster.vX = -monster.vX;
            }
        }
        // Bay Dọc: Reset khi xuống đáy
        else {
            if (monster.y > SCREEN_HEIGHT) {
                monster.active = false;
            }
        }

        imp.setXY((int)monster.x, (int)monster.y);
        imp.setVisible(true);
        imp.invalidate(); // Vẽ vị trí mới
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
            // AABB Collision
            if (bullets[i].x < monster.x + MONSTER_WIDTH &&
                bullets[i].x + 10 > monster.x &&
                bullets[i].y < monster.y + MONSTER_HEIGHT &&
                bullets[i].y + 10 > monster.y)
            {
                // Hit!
                monster.active = false;
                bullets[i].active = false;
                monsterKilledAtLevel = levelCount;  // Ghi nhớ level đã bắn chết quái
                score += 50;

                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
                buzzerFrameCount = 10;
            }
        }
    }
}

void Screen1View::checkPlayerMonsterCollision()
{
    if (!monster.active || gameOverAnimating) return;

    // AABB Collision Doodle vs Monster
    if (dX < monster.x + MONSTER_WIDTH &&
        dX + doodle.getWidth() > monster.x &&
        dY < monster.y + MONSTER_HEIGHT &&
        dY + doodle.getHeight() > monster.y)
    {
        // Chạm quái -> Game Over Animation
        gameOverAnimating = true;
        vY = JUMP_FORCE * 0.7f;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 30;
    }
}
