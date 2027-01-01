#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include "app.h"
#include <algorithm>
#include <cstring>

namespace {
// Store integers most significant byte first. Never copy a C++ object onto the wire.
struct Writer
{
    uint8_t *data;
    size_t cap, used = 0;
    bool ok = true;

    void byte(int value)
    {
        if (used >= cap || value < 0 || value > 255) ok = false;
        else data[used++] = uint8_t(value);
    }
    void word(int value)
    {
        byte(value >> 8);
        byte(value & 255);
    }
    void number(uint32_t value)
    {
        word(value >> 16);
        word(value & 65535);
    }
    void pos(CCPos p) { byte(p.x); byte(p.y); }
    void config(const CCConfig &c)
    {
        byte(c.lan ? CC_LAN : c.duel ? CC_LOCAL : CC_CLASSIC);
        byte(c.w);
        byte(c.h);
        byte(c.target);
        byte(c.skill_mask);
        number(c.seed);
    }
};

struct Reader
{
    const uint8_t *data;
    size_t left;
    bool ok = true;

    uint8_t byte()
    {
        if (!left) { ok = false; return 0; }
        --left;
        return *data++;
    }
    uint16_t word()
    {
        int high = byte();
        return uint16_t(high * 256 + byte());
    }
    uint32_t number()
    {
        uint32_t high = word();
        return (high << 16) | word();
    }
    CCPos pos(const CCConfig &c)
    {
        CCPos p{byte(), byte()};
        if (p.x >= c.w || p.y >= c.h) ok = false;
        return p;
    }
    bool config(CCConfig &c)
    {
        int mode = byte();
        c.duel = mode != CC_CLASSIC;
        c.lan = mode == CC_LAN;
        c.w = byte();
        c.h = byte();
        c.target = byte();
        c.skill_mask = byte();
        c.seed = number();
        return ok && mode <= CC_LAN && c.w >= MinWidth && c.w <= CC_W &&
               c.h >= MinHeight && c.h <= CC_H && c.target >= MinTarget &&
               c.target <= MaxTarget && c.skill_mask <= 15;
    }
};
}

size_t cc_encode(const CCView *view, uint8_t *dst, size_t cap)
{
    if (!view || !dst) return 0;
    const auto &v = *view;
    if (v.cfg.w > CC_W || v.cfg.h > CC_H || v.foodCount < 0 ||
        v.foodCount > CC_FOODS || v.hazardCount > CC_HAZARDS) return 0;
    Writer w{dst, std::min(cap, size_t(CC_MAX_PAYLOAD - 4))};
    w.config(v.cfg);
    w.number(v.tick);
    w.byte(v.phase);
    int result = 0;
    if (v.phase == CC_END)
        result = v.winner ? v.winner : (v.cfg.duel ? 3 : 4);
    w.byte(result);
    w.word(v.countdown);
    for (int i = 0; i < v.cfg.w * v.cfg.h; ++i) w.byte(v.wall[i]);
    for (const auto &p : v.player)
    {
        if (p.len > CC_N) return 0;
        w.word(p.len);
        for (int i = 0; i < p.len; ++i) w.pos(p.body[i]);
        w.pos(p.lastHead);
        w.byte(p.dir);
        w.byte(p.score);
        w.byte(p.xp);
        w.byte(p.shield);
        w.byte(p.lastItem);
        w.word(p.deaths);
        w.word(p.respawn);
        w.word(p.protectTicks);
        w.word(p.boostTicks);
        w.word(p.slow);
        w.word(p.dark);
        w.word(p.trail);
        w.word(p.itemTicks);
        for (auto skill : p.skill) w.byte(skill);
        for (auto cd : p.cd) w.word(cd);
    }
    w.byte(v.foodCount);
    for (int i = 0; i < v.foodCount; ++i)
    {
        w.pos(v.food[i].pos);
        w.byte(v.food[i].kind);
    }
    w.byte(v.hazardCount);
    for (int i = 0; i < v.hazardCount; ++i)
    {
        const auto &h = v.hazard[i];
        w.pos(h.pos);
        w.byte(h.kind);
        w.byte(h.owner);
        w.byte(h.armed);
        w.word(h.ttl);
    }
    return w.ok ? w.used : 0;
}

bool cc_decode(const uint8_t *src, size_t len, CCView *out)
{
    if (!src || !out || len > CC_MAX_PAYLOAD - 4) return false;
    Reader r{src, len};
    // Publish the new frame only after all fields and array bounds have been checked.
    CCView v{};
    if (!r.config(v.cfg)) return false;
    v.tick = r.number();
    int phase = r.byte(), result = r.byte();
    if (phase > CC_END || result > 4 || (phase == CC_END) != (result != 0) ||
        (v.cfg.duel && result == 4) || (!v.cfg.duel && (result == 2 || result == 3))) return false;
    v.phase = RoundPhase(phase);
    v.winner = result <= 2 ? result : 0;
    v.countdown = r.word();
    int cells = v.cfg.w * v.cfg.h;
    for (int i = 0; i < cells; ++i)
    {
        v.wall[i] = r.byte();
        if (v.wall[i] > 1) return false;
    }
    for (auto &p : v.player)
    {
        p.len = r.word();
        if (p.len > cells || r.left < 2u * p.len + 35) return false;
        for (int i = 0; i < p.len; ++i) p.body[i] = r.pos(v.cfg);
        p.lastHead = r.pos(v.cfg);
        p.dir = r.byte();
        p.score = r.byte();
        p.xp = r.byte();
        int shield = r.byte(), item = r.byte();
        if (p.dir > CC_LEFT || p.score > v.cfg.target || shield > 1 || item > CC_SHIELD) return false;
        p.shield = shield;
        p.lastItem = ItemKind(item);
        p.deaths = r.word();
        p.respawn = r.word();
        p.protectTicks = r.word();
        p.boostTicks = r.word();
        p.slow = r.word();
        p.dark = r.word();
        p.trail = r.word();
        p.itemTicks = r.word();
        for (auto &skill : p.skill)
        {
            skill = r.byte();
            if (skill > CC_SLOTS) return false;
        }
        for (auto &cd : p.cd) cd = r.word();
    }
    v.foodCount = r.byte();
    if (v.foodCount > CC_FOODS) return false;
    for (int i = 0; i < v.foodCount; ++i)
    {
        v.food[i].pos = r.pos(v.cfg);
        int kind = r.byte();
        if (kind > CC_CACHE) return false;
        v.food[i].kind = FoodKind(kind);
    }
    v.hazardCount = r.byte();
    if (v.hazardCount > CC_HAZARDS) return false;
    for (int i = 0; i < v.hazardCount; ++i)
    {
        auto &h = v.hazard[i];
        h.pos = r.pos(v.cfg);
        h.kind = r.byte();
        h.owner = r.byte();
        h.armed = r.byte();
        h.ttl = r.word();
        if (h.kind < 1 || h.kind > 2 || h.owner > 1 || h.armed > 1) return false;
    }
    if (!r.ok || r.left) return false;
    *out = v;
    return true;
}

enum Message { Hello = 1, Config, Ready, Start, Input, Snapshot, Result, Rematch, Ping, Error };
constexpr int Port = 27015;

static void queueFrame(Room &room, Message type, const uint8_t *data = nullptr, size_t size = 0)
{
    auto &out = room.outgoing;
    size_t offset = out.size();
    out.resize(offset + 8 + size);
    Writer w{out.data() + offset, 8};
    w.word(0x4343);
    w.byte(CC_VERSION);
    w.byte(type);
    w.number(uint32_t(size));
    if (size) std::memcpy(out.data() + offset + 8, data, size);
}

void sendSnapshot(App &app)
{
    const auto &v = app.game.view;
    uint8_t data[CC_MAX_PAYLOAD];
    Writer w{data, 4};
    w.number(app.room.round);
    size_t n = cc_encode(&v, data + 4, sizeof(data) - 4);
    if (n) queueFrame(app.room, v.phase == CC_END ? Result : Snapshot, data, n + 4);
}

void sendConfig(App &app)
{
    auto &room = app.room;
    // A fresh map invalidates all votes and turns from the previous round.
    room.started = false;
    room.seq = 0;
    room.rematch[0] = room.rematch[1] = false;
    app.ready[0] = app.ready[1] = false;
    ++room.round;
    uint8_t data[13];
    Writer w{data, sizeof(data)};
    w.number(room.round);
    w.config(app.game.view.cfg);
    queueFrame(room, Config, data, sizeof(data));
    sendSnapshot(app); // The guest previews the host's map without running the core.
}

void sendVote(App &app)
{
    auto &room = app.room;
    bool replay = app.page == Page::Result;
    bool &vote = replay ? room.rematch[!room.host] : app.ready[!room.host];
    vote = !vote;
    if (room.host) return;
    uint8_t data[5];
    Writer w{data, sizeof(data)};
    w.number(room.round);
    w.byte(vote);
    queueFrame(room, replay ? Rematch : Ready, data, sizeof(data));
}

void sendTurn(App &app, int direction)
{
    auto &room = app.room;
    if (room.host)
    {
        cc_submit(app.game, direction);
        return;
    }
    uint8_t data[10];
    Writer w{data, sizeof(data)};
    w.number(room.round);
    w.number(++room.seq);
    w.byte(direction);
    w.byte(0);
    queueFrame(room, Input, data, sizeof(data));
}

void closeRoom(App &app)
{
    auto &room = app.room;
    if (room.peer != INVALID_SOCKET) closesocket(room.peer);
    if (room.listener != INVALID_SOCKET) closesocket(room.listener);
    if (room.host || room.connecting || room.connected || room.peer != INVALID_SOCKET)
        WSACleanup();
    room = {};
    app.hosting = false;
}

static void disconnectRoom(App &app, const std::string &reason)
{
    showPage(app, Page::Home);
    app.error = reason;
}

void openRoom(App &app)
{
    auto &room = app.room;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(Port);
    if (!app.hosting && inet_pton(AF_INET, app.ip.c_str(), &addr.sin_addr) != 1)
    {
        app.error = "Enter a valid IPv4 address.";
        return;
    }
    WSADATA info;
    if (WSAStartup(MAKEWORD(2, 2), &info))
        return disconnectRoom(app, "Network unavailable.");
    room.host = app.hosting;
    room.connecting = !room.host;
    SOCKET &s = room.host ? room.listener : room.peer;
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    u_long nonblocking = 1;
    if (s == INVALID_SOCKET || ioctlsocket(s, FIONBIO, &nonblocking))
        return disconnectRoom(app, "Cannot open TCP socket.");
    if (room.host)
    {
        if (bind(s, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) || listen(s, 4))
            return disconnectRoom(app, "Cannot host on TCP port 27015.");
        INTERFACE_INFO interfaces[32];
        DWORD bytes = 0;
        if (!WSAIoctl(s, SIO_GET_INTERFACE_LIST, nullptr, 0, interfaces, sizeof(interfaces), &bytes, nullptr, nullptr))
        {
            for (unsigned i = 0; i < bytes / sizeof(INTERFACE_INFO); ++i)
            {
                auto &entry = interfaces[i];
                if (!(entry.iiFlags & IFF_UP) || (entry.iiFlags & IFF_LOOPBACK)) continue;
                room.addresses.push_back(inet_ntoa(entry.iiAddress.AddressIn.sin_addr));
            }
        }
        if (room.addresses.empty()) room.addresses.push_back("127.0.0.1");
    }
    else
    {
        app.error.clear();
        room.addresses.push_back(app.ip);
        if (connect(s, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) &&
            WSAGetLastError() != WSAEWOULDBLOCK)
            return disconnectRoom(app, "Cannot connect to host.");
    }
}

// Each side accepts only the messages its peer is allowed to send.
static bool receiveMessage(App &app, int type, Reader r)
{
    auto &room = app.room;
    if (room.host && !room.connected)
    {
        if (type != Hello || r.left) return false;
        room.connected = true;
        if (app.page == Page::Preview) sendConfig(app);
        return true;
    }
    if (type == Ping) return !r.left;
    if (r.left < 4) return false;
    uint32_t round = r.number();
    if (room.host)
    {
        if (type == Ready || type == Rematch)
        {
            if (r.left != 1) return false;
            int vote = r.byte();
            if (vote > 1) return false;
            if (round == room.round && type == Ready && app.page == Page::Preview)
                app.ready[1] = vote;
            if (round == room.round && type == Rematch && app.page == Page::Result)
                room.rematch[1] = vote;
            return true;
        }
        if (type != Input || r.left != 6) return false;
        uint32_t seq = r.number();
        int dir = r.byte(), slot = r.byte();
        if (dir > CC_LEFT || slot) return false;
        if (room.started && round == room.round && seq > room.seq)
        {
            room.seq = seq;
            cc_submit(app.game, dir, 1);
        }
        return true;
    }

    if (type == Config)
    {
        CCConfig cfg{};
        if (r.left != 9 || !r.config(cfg) || !cfg.lan || cfg.skill_mask) return false;
        if (round <= room.round) return true;
        room.round = round;
        room.seq = 0;
        room.started = room.hasSnapshot = false;
        room.rematch[0] = room.rematch[1] = false;
        app.ready[0] = app.ready[1] = false;
        app.game = {};
        app.game.view.cfg = cfg;
        showPage(app, Page::Preview);
        return true;
    }
    if (type == Start)
    {
        if (r.left || !room.round) return false;
        if (round == room.round && !room.started)
        {
            room.started = true;
            room.hasSnapshot = false;
            showPage(app, Page::Playing);
        }
        return true;
    }
    if ((type != Snapshot && type != Result) || !room.round) return false;
    if (round != room.round) return true;
    CCView next{};
    auto &v = app.game.view;
    if (!cc_decode(r.data, r.left, &next) || !next.cfg.lan || next.cfg.skill_mask ||
        next.cfg.seed != v.cfg.seed || next.cfg.w != v.cfg.w || next.cfg.h != v.cfg.h ||
        next.cfg.target != v.cfg.target || (type == Result && next.phase != CC_END) ||
        (!room.started && (next.tick || next.phase != CC_COUNTDOWN))) return false;
    // A final result may replace a regular snapshot from the same tick.
    if (app.page == Page::Result || (room.hasSnapshot &&
        (next.tick < v.tick || (next.tick == v.tick && type != Result)))) return true;
    room.hasSnapshot = true;
    v = next;
    if (v.phase == CC_END) showPage(app, Page::Result);
    return true;
}

static void rejectPeer(SOCKET s, const char *reason)
{
    Room reply;
    queueFrame(reply, Error, reinterpret_cast<const uint8_t *>(reason), std::strlen(reason));
    send(s, reinterpret_cast<const char *>(reply.outgoing.data()), int(reply.outgoing.size()), 0);
    shutdown(s, SD_SEND);
    closesocket(s);
}

void pollRoom(App &app, double now)
{
    auto &room = app.room;
    if (room.host)
    {
        SOCKET incoming = accept(room.listener, nullptr, nullptr);
        if (incoming != INVALID_SOCKET)
        {
            if (room.peer != INVALID_SOCKET) rejectPeer(incoming, "Room full.");
            else
            {
                room.peer = incoming; // Inherits nonblocking mode from the listener.
                room.lastReceive = room.lastPing = now;
            }
        }
        else if (WSAGetLastError() != WSAEWOULDBLOCK)
            return disconnectRoom(app, "Cannot accept connections.");
    }
    if (room.peer == INVALID_SOCKET) return;
    SOCKET s = room.peer;
    if (room.connecting)
    {
        if (!room.lastReceive) room.lastReceive = now;
        fd_set writable, failed;
        FD_ZERO(&writable);
        FD_ZERO(&failed);
        FD_SET(s, &writable);
        FD_SET(s, &failed);
        timeval timeout{};
        int count = select(0, nullptr, &writable, &failed, &timeout);
        if (count < 0 || FD_ISSET(s, &failed))
            return disconnectRoom(app, "Cannot connect. Check the IP and port.");
        if (now - room.lastReceive > 5) return disconnectRoom(app, "Connection timed out.");
        if (!count) return;
        room.connecting = false;
        room.connected = true;
        room.lastReceive = room.lastPing = now;
        queueFrame(room, Hello);
    }

    // TCP can split a frame or deliver several frames in one read.
    // Keep incomplete bytes for the next pass and limit work per display frame.
    auto &in = room.incoming;
    uint8_t buffer[8192];
    for (int i = 0; i < 16; ++i)
    {
        int n = recv(s, reinterpret_cast<char *>(buffer), sizeof(buffer), 0);
        if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK) break;
        if (n <= 0) return disconnectRoom(app, "Other player disconnected.");
        in.insert(in.end(), buffer, buffer + n);
        size_t offset = 0;
        while (in.size() - offset >= 8)
        {
            Reader header{in.data() + offset, 8};
            if (header.word() != 0x4343) return disconnectRoom(app, "Invalid LAN header.");
            if (header.byte() != CC_VERSION)
            {
                rejectPeer(s, "Different LAN version.");
                room.peer = INVALID_SOCKET;
                if (room.host && !room.connected)
                {
                    in.clear();
                    return;
                }
                return disconnectRoom(app, "Different LAN version.");
            }
            int type = header.byte();
            size_t size = header.number();
            if (size > CC_MAX_PAYLOAD) return disconnectRoom(app, "Invalid LAN length.");
            if (in.size() - offset < size + 8) break;
            const uint8_t *data = in.data() + offset + 8;
            if (type == Error && size && size <= 96 &&
                std::all_of(data, data + size, [](uint8_t c){ return c >= 32 && c <= 126; }))
                return disconnectRoom(app, std::string(reinterpret_cast<const char *>(data), size));
            if (!receiveMessage(app, type, {data, size}))
                return disconnectRoom(app, "Invalid LAN message.");
            room.lastReceive = now;
            offset += size + 8;
        }
        in.erase(in.begin(), in.begin() + offset);
    }
    if (now - room.lastReceive > 5) return disconnectRoom(app, "Connection timed out.");
    if (!room.connected) return;
    if (room.host && app.page == Page::Result && room.rematch[0] && room.rematch[1])
        newRound(app, true);
    if (room.host && app.page == Page::Preview && app.ready[0] && app.ready[1])
    {
        uint8_t data[4];
        Writer w{data, sizeof(data)};
        w.number(room.round);
        queueFrame(room, Start, data, sizeof(data));
        room.started = true;
        showPage(app, Page::Playing);
        sendSnapshot(app);
    }
    if (now - room.lastPing >= 1)
    {
        queueFrame(room, Ping);
        room.lastPing = now;
    }
    auto &out = room.outgoing;
    if (out.size() > 32 * CC_MAX_PAYLOAD) return disconnectRoom(app, "Connection too slow.");
    if (!out.empty())
    {
        int n = send(s, reinterpret_cast<const char *>(out.data()), int(out.size()), 0);
        // Retain the unsent suffix if the socket accepted only part of the queue.
        if (n > 0) out.erase(out.begin(), out.begin() + n);
        else if (WSAGetLastError() != WSAEWOULDBLOCK)
            return disconnectRoom(app, "Connection lost.");
    }
}
