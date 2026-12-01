#include "app.h"
#include "protocol.h"

#include <string.h>

namespace app {

static constexpr uint32_t PING_MS = 500;          // controller watchdog is 2 s
static constexpr uint32_t ADMIN_MS = 10 * 60 * 1000;
static const char* const ADMIN_PASSWORD = "1234";  // against accidental changes only

static hmi::State s_state;
static SendFn s_send = nullptr;
static NowFn  s_now = nullptr;
static uint32_t s_lastPing = 0;
static bool s_wasLinked = false;

void init(SendFn send, NowFn nowFn) {
    s_send = send;
    s_now = nowFn;
}

hmi::State& state() { return s_state; }
uint32_t now() { return s_now ? s_now() : 0; }

void send(const std::string& line) {
    if (s_send) s_send(line);
}

void onLine(const char* line, size_t len) {
    protocol::handleLine(s_state, line, len, now());
}

void tick() {
    uint32_t t = now();
    protocol::tick(s_state, t);
    if (t - s_lastPing >= PING_MS) {
        s_lastPing = t;
        send(protocol::cmdPing());
    }
    if (s_state.linked && !s_wasLinked) send(protocol::cmdGetState());
    s_wasLinked = s_state.linked;
}

bool tryAdmin(const char* password) {
    if (strcmp(password, ADMIN_PASSWORD) != 0) return false;
    s_state.admin = true;
    s_state.admin_until_ms = now() + ADMIN_MS;
    s_state.revision++;
    return true;
}

void leaveAdmin() {
    s_state.admin = false;
    s_state.revision++;
}

} // namespace app
