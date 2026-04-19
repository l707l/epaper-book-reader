#ifndef BUTTON_MANAGER_H
#define BUTTON_MANAGER_H

#include <stdint.h>

enum class Button {
    None,
    Up,
    Down,
    Select,
    Back
};

class ButtonManager {
public:
    ButtonManager();

    void init();
    // Returns the button that was just pressed (with debounce)
    Button read();
    // Returns true if the button is currently held down
    bool isHeld(Button btn);
    // Returns true if button was just pressed (not held)
    Button getPressed();
    // Update internal state — call every loop iteration
    void update();

    uint32_t lastActivityMs() const { return m_lastActivity; }

private:
    uint8_t m_pinUp, m_pinDown, m_pinSelect, m_pinBack;
    uint32_t m_lastUp, m_lastDown, m_lastSelect, m_lastBack;
    uint32_t m_lastActivity;
    Button m_lastRead;
};

#endif // BUTTON_MANAGER_H
