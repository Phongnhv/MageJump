#include <gui/screen1_screen/Screen1View.hpp>
#include <touchgfx/Unicode.hpp>
#include "main.h" // Chứa định nghĩa GPIO
#include <images/BitmapDatabase.hpp>

Screen1View::Screen1View()
{
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    // Khởi tạo các biến Game
    score = 0;
    levelCount = 1;
    gameOver = false;

    // Lấy tọa độ ban đầu
    dX = doodle.getX();
    dY = doodle.getY();
    vY = 0;
    highestY = dY;
    buzzerFrameCount = 0;
    currentState = STATE_IDLE;
	doodle.setBitmap(touchgfx::Bitmap(BITMAP_FRONT_ID));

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

    // 5. Khởi tạo hướng di chuyển cho Level 3 (MỚI)
    plat1Direction = 1;  // Plat1 đi sang phải
    plat3Direction = -1; // Plat3 đi sang trái

    // 6. Vẽ lại vị trí mới
    plat0.invalidate();
    plat1.invalidate();
    plat2.invalidate();
    plat3.invalidate();
    doodle.invalidate();
}

void Screen1View::handleTickEvent()
{
    if (gameOver)
    {
        // TODO: Xử lý khi game over (hiện popup, nút restart...)
        return;
    }

    // 1. Xử lý Input
    checkInput();

    // 2. Tính toán vật lý (Trọng lực, check qua màn, check chết)
    updatePhysics();

    // 3. Di chuyển Platform (Chỉ chạy từ Level 3) - MỚI
    updateMovingPlatforms();

    // 4. Kiểm tra va chạm
    checkCollision();      // Chạm chân (nảy lên)
    checkHeadCollision();  // Đập đầu (rơi xuống)

    // 5. Cập nhật điểm số (Chỉ tăng khi leo cao) - ĐÃ SỬA
    updateScore();

    // 6. Cập nhật hiển thị nhân vật
    // Invalidate vùng cũ
    doodle.invalidate();

    // Set tọa độ mới
    doodle.setXY((int)dX, (int)dY);

    // Invalidate vùng mới
    doodle.invalidate();

    // 7. Xử lý còi chip (Non-blocking)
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

    // --- NÚT NHẢY (DEBUG/CHEAT) ---
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET)
    {
        vY = JUMP_FORCE;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 5;
    }
}

void Screen1View::updatePhysics()
{
    if (gameOver) return;

    // Trọng lực
    vY += GRAVITY;
    dY += vY;

    // Qua màn mới (Bay lên đỉnh)
    if (dY <= 0)
    {
        levelCount++;
        score += 100; // Thưởng qua màn

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 15;

        resetLevel();
        return;
    }

    // Game Over (Rơi xuống đáy)
    if (dY > SCREEN_HEIGHT)
    {
        gameOver = true;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
        buzzerFrameCount = 30;
        return;
    }
}

void Screen1View::updateMovingPlatforms()
{
    // Logic: Chỉ di chuyển khi Level >= 3
    if (levelCount < 3) return;

    // --- PLATFORM 1 ---
    plat1.invalidate(); // Xóa cũ

    int nextX1 = plat1.getX() + (plat1Direction * PLAT_MOVE_SPEED);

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

    // --- PLATFORM 3 ---
    plat3.invalidate(); // Xóa cũ

    int nextX3 = plat3.getX() + (plat3Direction * PLAT_MOVE_SPEED);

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
    if (gameOver) return;

    // Logic tính điểm: Chỉ cộng khi dY nhỏ hơn highestY (tức là cao hơn về mặt hiển thị)
    if (dY < highestY)
    {
        int heightGain = (int)(highestY - dY);

        // Chia 10 để điểm số tăng hợp lý, không quá nhanh
        score += heightGain / 10;

        // Cập nhật mốc cao nhất
        highestY = dY;

        // Cập nhật UI (Sử dụng invalidate đúng cách)
        textArea1.invalidate(); // Xóa số cũ
        Unicode::snprintf(textArea1Buffer, TEXTAREA1_SIZE, "%d", score);
        textArea1.resizeToCurrentText();
        textArea1.invalidate(); // Vẽ số mới
    }
}
