#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace research {
enum class RoomStage { waiting, loading, running, closed };
enum class RoomEvent { joined, left, readiness, loading, loaded, started, closed };

struct RoomParticipant {
    std::string id;
    bool ready = false;
    bool loaded = false;
};

struct RoomNotice {
    RoomEvent event;
    std::string participant;
};

class RoomModel {
public:
    RoomModel(std::string owner, std::size_t capacity);
    void join(std::string id);
    void leave(std::string_view id);
    void ready(std::string_view id, bool value);
    void begin(std::string_view id);
    void loaded(std::string_view id);
    RoomStage stage() const { return stage_; }
    std::span<const RoomParticipant> participants() const { return participants_; }
    std::vector<RoomNotice> take_notices();
private:
    RoomParticipant& member(std::string_view id);
    void notify(RoomEvent kind, std::string_view participant);
    std::string owner_;
    std::size_t capacity_;
    RoomStage stage_ = RoomStage::waiting;
    std::vector<RoomParticipant> participants_;
    std::vector<RoomNotice> notices_;
};

std::string_view room_event_name(RoomEvent event);
}
