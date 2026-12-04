#pragma once

#include "game/Game.h"
#include "game/Buttons.h"
#include "game/Display.h"
#ifndef SIMON_AUTONOMOUS
#include "communication/Node.h"
#endif

namespace Simon {

// Связывает независимую игровую модель с шиной и драйверами.
class Application {
public:
    void begin();
    void update();

private:
    Game game_;
    Buttons buttons_;
    Display display_;
#ifndef SIMON_AUTONOMOUS
    Node node_;
#endif
    uint8_t loggedStage_ = 0xFF;
};

} // namespace Simon
