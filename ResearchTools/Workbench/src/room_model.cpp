#include "room_model.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace research {
namespace {
bool valid_id(std::string_view id)
{
    return !id.empty() && id.size() <= 32 &&
        id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == id.npos;
}
}

RoomModel::RoomModel(std::string owner, std::size_t capacity) : owner_(std::move(owner)), capacity_(capacity)
{
    if (capacity < 2 || capacity > 32) throw std::invalid_argument("Room capacity must be between 2 and 32");
    join(owner_);
}

void RoomModel::notify(RoomEvent kind, std::string_view participant)
{
    notices_.push_back({kind, std::string(participant)});
}

RoomParticipant& RoomModel::member(std::string_view id)
{
    const auto match = std::ranges::find(participants_, id, &RoomParticipant::id);
    if (match == participants_.end()) throw std::invalid_argument("Unknown room participant");
    return *match;
}

void RoomModel::join(std::string id)
{
    if (stage_ != RoomStage::waiting || participants_.size() == capacity_)
        throw std::logic_error("Room is full or roster is locked");
    if (!valid_id(id) || std::ranges::find(participants_, id, &RoomParticipant::id) != participants_.end())
        throw std::invalid_argument("Invalid or duplicate participant ID");
    notify(RoomEvent::joined, id);
    participants_.push_back({std::move(id)});
}

void RoomModel::leave(std::string_view id)
{
    if (stage_ == RoomStage::closed) throw std::logic_error("Room is closed");
    const auto& current = member(id);
    const auto close = current.id == owner_ || stage_ != RoomStage::waiting;
    notify(RoomEvent::left, current.id);
    if (close) {
        notify(RoomEvent::closed, current.id);
        stage_ = RoomStage::closed;
        participants_.clear();
    } else {
        const auto index = &current - participants_.data();
        participants_.erase(participants_.begin() + index);
    }
}

void RoomModel::ready(std::string_view id, bool value)
{
    if (stage_ != RoomStage::waiting) throw std::logic_error("Roster is locked");
    auto& current = member(id);
    if (current.ready == value) return;
    current.ready = value;
    notify(RoomEvent::readiness, current.id);
}

void RoomModel::begin(std::string_view id)
{
    if (stage_ != RoomStage::waiting || id != owner_ || participants_.size() < 2 ||
        !std::ranges::all_of(participants_, &RoomParticipant::ready))
        throw std::logic_error("Room needs an owner request and at least two ready participants");
    stage_ = RoomStage::loading;
    notify(RoomEvent::loading, owner_);
}

void RoomModel::loaded(std::string_view id)
{
    if (stage_ != RoomStage::loading) throw std::logic_error("No loading barrier is active");
    auto& current = member(id);
    if (current.loaded) return;
    current.loaded = true;
    notify(RoomEvent::loaded, current.id);
    if (std::ranges::all_of(participants_, &RoomParticipant::loaded)) {
        stage_ = RoomStage::running;
        notify(RoomEvent::started, owner_);
    }
}

std::vector<RoomNotice> RoomModel::take_notices()
{
    return std::exchange(notices_, {});
}

std::string_view room_event_name(RoomEvent event)
{
    switch (event) {
    case RoomEvent::joined: return "joined";
    case RoomEvent::left: return "left";
    case RoomEvent::readiness: return "readiness";
    case RoomEvent::loading: return "loading";
    case RoomEvent::loaded: return "loaded";
    case RoomEvent::started: return "started";
    case RoomEvent::closed: return "closed";
    }
    throw std::invalid_argument("Unknown room event");
}
}
