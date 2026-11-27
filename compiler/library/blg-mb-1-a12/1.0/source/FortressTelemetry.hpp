#ifndef InitFunctions_HPP
#define InitFunctions_HPP

#include "bt.c"

namespace fortress {
struct Event {
    uint32_t milliseconds;
    uint16_t sequence;
    uint8_t kind;
    uint8_t value;
};

constexpr unsigned queueSize = 32;
static Event queue[queueSize];
static volatile unsigned head;
static volatile unsigned tail;
static uint16_t sequence;
static uint32_t lastHeartbeat;

// Modems call this from their sample interrupt. No UART work happens here.
static inline void record(uint8_t kind, uint8_t value) {
    const uint32_t mask = __get_PRIMASK();
    __disable_irq();
    const uint16_t number = sequence++;
    const unsigned next = (head + 1) % queueSize;
    if (next != tail) {
        queue[head] = {millis(), number, kind, value};
        head = next;
    }
    __set_PRIMASK(mask);
}

static void hex(uint8_t *out, unsigned digits, uint32_t value) {
    while (digits != 0) {
        out[--digits] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
}

static void start() {
    initBT();
    lastHeartbeat = millis();
    record('H', 0);
}

static void poll() {
    static uint8_t frame[18] = {'@', 'F'};
    static unsigned offset = sizeof(frame);

    const uint32_t now = millis();
    if (now - lastHeartbeat >= 1000) {
        lastHeartbeat = now;
        record('H', 0);
    }
    if (offset == sizeof(frame)) {
        if (tail == head) return;
        const Event event = queue[tail];
        tail = (tail + 1) % queueSize;
        frame[2] = event.kind;
        hex(frame + 3, 4, event.sequence);
        hex(frame + 7, 8, event.milliseconds);
        hex(frame + 15, 2, event.value);
        frame[17] = '\n';
        offset = 0;
    }
    if (USART1->ISR & USART_ISR_TXE_TXFNF) {
        USART1->TDR = frame[offset++];
    }
}
}

static void loopAction() {
    fortress::poll();
}

#endif
