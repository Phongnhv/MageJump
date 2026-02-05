<p align="center">
  <a href="https://github.com/Phongnhv/MageJump">
    <img src="TouchGFX/assets/images/front.png" alt="Logo" width="80" height="80">
  </a>

  <h3 align="center">MAGE JUMP GAME PROJECT</h3>

  <p align="center">
    Making Doodle Jump-style game on STM32F429IZIT6-DISC0 card with TouchGFX
    <br/>
    <br/>
  </p>
</p>

<p align="center">

![Contributors](https://img.shields.io/github/contributors/Phongnhv/MageJump?color=dark-green) ![Stargazers](https://img.shields.io/github/stars/Phongnhv/MageJump?style=social) ![Issues](https://img.shields.io/github/issues/Phongnhv/MageJump)

</p>

## Table Of Contents

* [About the Project](#about-the-project)
* [Built With](#built-with)
* [Getting Started](#getting-started)
  * [Prerequisites](#prerequisites)
  * [Installation](#installation)
* [Usage](#usage)
* [Roadmap](#roadmap)
* [Contributing](#contributing)
* [Authors](#authors)
* [Acknowledgements](#acknowledgements)

## About The Project

[![Demo Video](https://drive.google.com/thumbnail?id=11i-x2O48QmsQ-yK6DkZJ-i8XNV9usSJf)](https://drive.google.com/file/d/11i-x2O48QmsQ-yK6DkZJ-i8XNV9usSJf/view?usp=sharing)

![Screen Shot](123123.png)

Mage Jump is a Doodle Jump-inspired platformer game running on the STM32F429I-DISCO development board. The player controls a mage character who must jump between platforms while avoiding rising lava and defeating monsters.

## Báo cáo

### 1. Tên project & mô tả
- **Tên project:** Game Mage Jump trên STM32F429IZIT6-DISC0
- **Mô tả:** Xây dựng game nhảy lên các nền tảng (Doodle Jump-style) chạy trên STM32F429, hiển thị bằng TouchGFX. Người chơi điều khiển nhân vật mage nhảy lên các platform, tránh lava đang dâng lên, bắn hạ quái vật, tính điểm và hiển thị điểm cao nhất trong phiên.

### 2. Thiết kế phần cứng
- **Vi điều khiển/board:** STM32F429I-DISCO (STM32F429IZIT6)
- **Màn hình:** TFT LCD tích hợp 240x320 pixels (điều khiển bởi LTDC + DMA2D)
- **Nút nhấn ngoài:**
  - **PC13** (User Button): Nhảy/Bắt đầu game & Bắn đạn (GPIO Input, Pull-up)
  - **PC4**: Di chuyển sang phải (GPIO Input, Pull-up)
  - **PC5**: Di chuyển sang trái (GPIO Input, Pull-up)
- **Buzzer:** Nối **PC3** (GPIO Output, active-high)
- **Nguồn & kết nối:** Cấp nguồn qua USB ST-LINK

### 3. Thiết kế phần mềm

#### 3.1. Yêu cầu chức năng
- Hiển thị màn hình chờ và cho phép bắt đầu game bằng nút nhấn PC13.
- Điều khiển nhân vật di chuyển trái/phải bằng PC4/PC5.
- Nhân vật tự động nhảy khi chạm platform.
- Lava dâng lên dần từ dưới màn hình, tăng độ khó.
- Monster xuất hiện từ level 3 trở đi (mỗi 3 level).
- Bắn đạn để tiêu diệt monster (+200 điểm).
- Hiển thị điểm hiện tại trong game.
- Hiển thị màn hình Game Over với high score.
- Buzzer kêu "bíp" khi nhảy, bắn đạn, và sự kiện quan trọng.

#### 3.2. Chi tiết các chức năng và cách triển khai

**a) Bắt đầu game bằng nút nhấn PC13**
- Khi chưa bắt đầu game, nhấn PC13 sẽ kích hoạt game và nhân vật nhảy lần đầu.
- Sau khi game bắt đầu, PC13 được dùng để bắn đạn.

Trích từ: `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`
```cpp
void Screen1View::checkInput()
{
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
```

**b) Di chuyển trái/phải bằng PC4/PC5**
- PC5 nhấn giữ để di chuyển sang trái.
- PC4 nhấn giữ để di chuyển sang phải.
- Nhân vật sẽ đổi sprite tương ứng với hướng di chuyển.

Trích từ: `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`
```cpp
void Screen1View::checkInput()
{
    //moving left
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5) == GPIO_PIN_RESET) 
    {
        dX -= MOVE_SPEED;
        updateDoodleImage(STATE_LEFT); 
        isMoving = true;
    } 
    else if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_4) == GPIO_PIN_RESET) //moving right 
    {
        dX += MOVE_SPEED;
        updateDoodleImage(STATE_RIGHT); 
        isMoving = true;
    }
}
```

**c) Buzzer phản hồi**
- PC3 cấu hình GPIO Output, **active-high** (kéo lên HIGH thì buzzer kêu).
- Khi nhảy, bắn đạn, hoặc các sự kiện quan trọng, buzzer sẽ bíp ngắn.

Trích từ: `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`
```cpp
// buzzer
if (buzzerFrameCount > 0)
{
    buzzerFrameCount--;
    if (buzzerFrameCount == 0)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
    }
}
```

**d) Hiển thị điểm trong game**
- Điểm tăng +100 khi lên level mới.
- Điểm tăng +200 khi tiêu diệt monster.

Trích từ: `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`
```cpp
void Screen1View::updateScore()
{
    textArea1.invalidate();
    Unicode::snprintf(textArea1Buffer, TEXTAREA1_SIZE, "%d", score);
    textArea1.resizeToCurrentText();
    textArea1.invalidate(); 
}
```

**e) Game Over + hiển thị high score**
- Khi nhân vật chạm lava, va chạm monster, hoặc rơi khỏi màn hình ở level 1.
- Animation nhân vật rơi xuống trước khi chuyển màn hình Game Over.
- Cập nhật `highScore` nếu điểm hiện tại cao hơn.

Trích từ: `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`
```cpp
void Screen1View::handleGameOverAnimation()
{
    vY += GRAVITY;
    dY += vY;

    doodle.invalidate();
    doodle.setXY((int)dX, (int)dY);
    doodle.invalidate();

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
```

**f) Nút tiếp tục ở Game Over**
- Nhấn PC13 ở màn hình Game Over để quay lại chơi tiếp.

Trích từ: `TouchGFX/gui/src/screen2_screen/Screen2View.cpp`
```cpp
void Screen2View::handleTickEvent()
{
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET)
    {
        static_cast<FrontendApplication*>(Application::getInstance())->gotoScreen1ScreenNoTransition();
    }
}
```

#### 3.3. Logic game

##### **a) Vật lý nhảy và trọng lực**
- **Mỗi tick (mỗi khung hình):** Vận tốc `vY` được cộng thêm `GRAVITY = 0.4f` để mô phỏng trọng lực.
- Khi nhân vật chạm platform đang rơi xuống (vY > 0), `vY` được gán bằng `JUMP_FORCE = -9.0f` để tạo lực nhảy lên.
- Tọa độ Y được cập nhật: `dY += vY`.

##### **b) Hệ thống Platform**
- **4 platforms:** `plat0` (platform bắt đầu, cố định ở giữa dưới), `plat1`, `plat2`, `plat3`.
- **Platform di chuyển:** Từ level 3 trở đi, một số platform sẽ di chuyển qua lại theo pattern dựa trên `levelCount % 6`.
- **Tốc độ di chuyển:** Tăng dần theo level, `currentSpeed = PLAT_MOVE_SPEED + (levelCount / 5)`, tối đa 5.

##### **c) Hệ thống Level**
- Khi nhân vật chạm cạnh trên màn hình (`dY <= 0`), level tăng lên và platform được reset với vị trí mới.
- Vị trí platform được tính bằng công thức pseudo-random dựa trên `levelCount`.
- Khi rơi xuống cạnh dưới màn hình, nếu level > 1 thì giảm level, nếu level = 1 thì Game Over.

##### **d) Lava dâng lên**
- Lava bắt đầu dâng lên sau `LAVA_DELAY_FRAMES = 180` frames kể từ khi game bắt đầu.
- Lava dâng lên với tốc độ `LAVA_RISE_SPEED`, tăng dần theo level.
- Lava tối đa cao `MAX_LAVA_HEIGHT = 280` pixels, sau đó reset và tăng `lavaLevel`.
- Khi nhân vật chạm lava → Game Over animation.

##### **e) Monster (Imp)**
- **Xuất hiện:** Khi `levelCount >= 3` và `levelCount % 3 == 0`.
- **Di chuyển:**
  - `moveType = 0` (Horizontal): Monster di chuyển ngang, đổi hướng khi chạm cạnh màn hình.
  - `moveType = 1` (Vertical): Monster di chuyển từ trên xuống dưới, biến mất khi ra khỏi màn hình.
- **Tốc độ:** `2 + (levelCount / 6)`, tăng dần theo level.

##### **f) Bắn đạn**
- **Số lượng:** Tối đa 2 viên đạn cùng lúc.
- **Cooldown:** 20 frames giữa các lần bắn.
- **Tốc độ đạn:** `BULLET_SPEED = 8.0f` (bay lên trên).
- **Va chạm đạn-monster:** Kiểm tra AABB collision, nếu trúng thì monster bị tiêu diệt và +200 điểm.

##### **g) Va chạm (AABB collision)**
- **Va chạm với platform:** Kiểm tra phần dưới nhân vật (`doodleBottom`) có chạm phần trên platform không, và tâm X nhân vật có nằm trong phạm vi platform không.
- **Va chạm đầu:** Kiểm tra nếu nhân vật đang nhảy lên (vY < 0) và va chạm với đáy platform thì dừng vận tốc.
- **Va chạm với lava:** Kiểm tra `doodleBottom >= lavaTop`.
- **Va chạm với monster:** Kiểm tra overlap giữa bounding box của nhân vật và monster.

### 4. Danh sách thành viên & đóng góp
- **Đoàn Duy Tùng:** Phụ trách triển khai logic game.
- **Ngô Đức Chung:** Phụ trách triển khai logic game.
- **Nguyễn Hoàng Vĩnh Phong:** Thiết kế giao diện TouchGFX.

### Course Information

- Embedded Systems Assignment (Semester 20251) - HUST
- Topic: Mage Jump Game

### Game Logic

- **Start screen:** Press PC13 to start the game.
- **In-game controls:**
  - PC4: Move right
  - PC5: Move left
  - PC13: Shoot bullet (to kill monsters)
- **Scoring:**
  - +100 points when reaching a new level
  - +200 points when killing a monster
- **Game over conditions:**
  - Touching the rising lava
  - Colliding with a monster
  - Falling off screen at level 1

## Built With

The technologies used during the project are as follows:

* [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)
* [TouchGFX](https://www.st.com/en/development-tools/touchgfxdesigner.html)

## Getting Started

I will explain how to load the project onto your own board here.

### Prerequisites

You should have STM32CubeIDE and TouchGFX installed on your computer.
The links have been provided in the [Built With](#built-with) section.

> **Lưu ý:** Dự án yêu cầu **TouchGFX 4.22.1** để build và chạy đúng.

### Installation

Clone the repo

```sh
git clone https://github.com/Phongnhv/MageJump.git
```

### Hardware Setup

1. **Button connections:**
   - **PC13** (User Button): Built-in on STM32F429I-DISCO
   - **PC4**: External button, one pin to GND, opposite pin to PC4
   - **PC5**: External button, one pin to GND, opposite pin to PC5

2. **Buzzer connection:**
   - **+** pin → 3.3V
   - **-** pin → PC3

## Usage

After downloading the project to your computer, navigate to the 'STM32CubeIDE' folder inside the project folder and open the '.cproject' file with STM32CubeIDE. Once you have opened the project in the IDE, you can load it onto your STM32F429IZIT6-DISC0 board through the IDE.

### How to Run (Quick Steps)

1. Open `STM32CubeIDE/.cproject` in STM32CubeIDE.
2. Build the project (Debug configuration is fine).
3. Connect the STM32F429I-DISCO board via ST-LINK USB.
4. Click **Debug** or **Run** to flash and start.

### Game Controls

| Button | Action |
|--------|--------|
| PC13| Start game / Shoot bullet |
| PC4 | Move right |
| PC5 | Move left |

## Roadmap

See the [open issues](https://github.com/Phongnhv/MageJump/issues) for a list of proposed features (and known issues).

### Planned Features
- [ ] Power-ups (spring, jetpack)
- [ ] Breaking platforms
- [ ] Sound effects with different tones
- [ ] Save high score to Flash memory

## Contributing

* If you have suggestions for adding or removing features, feel free to [open an issue](https://github.com/Phongnhv/MageJump/issues/new) to discuss it.
* Please make sure you check your spelling and grammar.
* Create individual PR for each suggestion.

### Creating A Pull Request

1. Fork the Project
2. Create your Feature Branch (`git checkout -b feature/AmazingFeature`)
3. Commit your Changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the Branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request
