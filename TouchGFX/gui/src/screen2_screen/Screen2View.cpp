#include <gui/screen2_screen/Screen2View.hpp>
#include <touchgfx/Unicode.hpp>
#include <gui/model/Model.hpp>
#include <gui/common/FrontendApplication.hpp>
#include "main.h"

Screen2View::Screen2View()
{

}

void Screen2View::setupScreen()
{
    Screen2ViewBase::setupScreen();
    
    // Hiển thị highscore
    Unicode::snprintf(highScoreBuffer, HIGHSCORE_SIZE, "%d", Model::highScore);
    highScore.resizeToCurrentText();
    highScore.invalidate();
}

void Screen2View::tearDownScreen()
{
    Screen2ViewBase::tearDownScreen();
}

void Screen2View::handleTickEvent()
{
    // Nhấn PC13 để chơi lại
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET)
    {
        // Chuyển về Screen1 để chơi lại
        static_cast<FrontendApplication*>(Application::getInstance())->gotoScreen1ScreenNoTransition();
    }
}
