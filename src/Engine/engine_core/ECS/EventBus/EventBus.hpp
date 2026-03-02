#pragma once
#include <unordered_map>
#include <functional>
#include <vector>
#include <typeindex>
#include <any>
#include <memory>
#include <utility>

namespace ecs {

class World;

class EventBus {
public:
    EventBus(void) = default;

    // 1. Emit event
    template<typename Event, typename... Args>
    void publish(Args&&... args) {
        auto& evtStorage = event_queue<Event>();
        evtStorage.queue.emplace_back(std::forward<Args>(args)...);
    }

    // 2. Register listener
    template<typename Event>
    void on(std::function<void(World&, const Event&)> callback) {
        auto& listeners = listener_list<Event>();
        listeners.push_back(std::move(callback));
    }

    // 3. Dispatch events (called once per tick)
    void dispatch(World& world);

private:

    // ---- INTERFACE STORAGE ----
    class BaseStorage {
    public:
        virtual ~BaseStorage(void) = default;
        virtual void dispatch_listeners(World& world) = 0;
    };

    // ---- INTERNAL STORAGE ----
    template<typename Event>
    class EventStorage : public BaseStorage {
    public:
        std::vector<Event> queue;
        std::vector<std::function<void(World&, const Event&)>> listeners;

        void dispatch_listeners(World& world) override {
            for (const auto& ev : queue) {
                for (auto& cb : listeners)
                    cb(world, ev);
            }
            queue.clear();
        }
    };

    // retrieve or create queue if non existent
    template<typename Event>
    EventStorage<Event> &event_queue(void) {
        auto type = std::type_index(typeid(Event));
        if (!_events.contains(type))
            _events[type] = std::make_unique<EventStorage<Event>>();
        return *static_cast<EventStorage<Event>*>(_events[type].get());
    }

    // retrieve or create listener list
    template<typename Event>
    std::vector<std::function<void(World&, const Event&)>> &listener_list(void) {
        return event_queue<Event>().listeners;
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<BaseStorage>> _events;
};

}
