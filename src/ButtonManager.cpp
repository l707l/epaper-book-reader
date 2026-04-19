#include "ButtonManager.h"
#include "Config.h"
#include <Arduino.h>

ButtonManager::ButtonManager()
    : m_pinUp(BTN_UP_PIN), m_pinDown(BTN_DOWN_PIN)
    , m_pinSelect(BTN_SELECT_PIN), m_pinBack(BTN_BACK_PIN)
    , m_lastUp(0), m_lastDown(0), m_lastSelect(0), m_lastBack(0)
    , m_lastActivity(0), m_lastRead(Button::None)
{
}

void ButtonManager::init() {
    pinMode(m_pinUp, INPUT_PULLUP);
    pinMode(m_pinDown, INPUT_PULLUP);
    pinMode(m_pinSelect, INPUT_PULLUP);
    pinMode(m_pinBack, INPUT_PULLUP);
}

Button ButtonManager::read() {
    update();
    Button btn = m_lastRead;
    m_lastRead = Button::None;
    return btn;
}

Button ButtonManager::getPressed() {
    return read();
}

bool ButtonManager::isHeld(Button btn) {
    uint32_t now = millis();
    switch (btn) {
        case Button::Up:    return digitalRead(m_pinUp) == BTN_UP_STATE;
        case Button::Down:  return digitalRead(m_pinDown) == BTN_DOWN_STATE;
        case Button::Select: return digitalRead(m_pinSelect) == BTN_SELECT_STATE;
        case Button::Back:  return digitalRead(m_pinBack) == BTN_BACK_STATE;
        default: return false;
    }
}

void ButtonManager::update() {
    uint32_t now = millis();

    // Only one button press per read
    if (m_lastRead != Button::None) return;

    // Debounce: require stable reading for BUTTON_DEBOUNCE_MS ms
    bool up    = digitalRead(m_pinUp)    == BTN_UP_STATE;
    bool down  = digitalRead(m_pinDown)  == BTN_DOWN_STATE;
    bool sel   = digitalRead(m_pinSelect) == BTN_SELECT_STATE;
    bool back  = digitalRead(m_pinBack)  == BTN_BACK_STATE;

    if (up && (now - m_lastUp > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Up;
        m_lastUp = now;
        m_lastActivity = now;
    } else if (down && (now - m_lastDown > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Down;
        m_lastDown = now;
        m_lastActivity = now;
    } else if (sel && (now - m_lastSelect > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Select;
        m_lastSelect = now;
        m_lastActivity = now;
    } else if (back && (now - m_lastBack > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Back;
        m_lastBack = now;
        m_lastActivity = now;
    }
}
