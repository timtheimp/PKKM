#pragma once
#include "pkkm/buildings.hpp"
#include "pkkm/kingdom.hpp"
#include <memory>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <type_traits>

namespace pkkm {
// Isolated, single-threaded model. All live state must be owned here and all
// changes routed through this controller; it does not guard external Kingdoms,
// native windows, callbacks, message queues, or threads.
class AckSessionController {
    struct Generation {};
    struct SessionState { std::shared_ptr<const Generation> active; };
    struct Workflows { std::size_t count = 0; };
public:
    class WorkflowLease {
        friend class AckSessionController;
        explicit WorkflowLease(std::shared_ptr<Workflows> owner) noexcept : owner_(std::move(owner)) {}
        std::shared_ptr<Workflows> owner_;
    public:
        WorkflowLease(const WorkflowLease&) = delete;
        WorkflowLease& operator=(const WorkflowLease&) = delete;
        WorkflowLease(WorkflowLease&&) noexcept = default;
        WorkflowLease& operator=(WorkflowLease&&) = delete;
        ~WorkflowLease() { if (owner_) --owner_->count; }
    };
    class Session {
        friend class AckSessionController;
        Session(std::shared_ptr<SessionState> owner, std::shared_ptr<const Generation> generation) : owner_(owner), generation_(std::move(generation)) {}
        std::weak_ptr<SessionState> owner_;
        std::shared_ptr<const Generation> generation_;
    public:
        Session(const Session&) = delete;
        Session& operator=(const Session&) = delete;
        Session(Session&&) noexcept = default;
        Session& operator=(Session&&) = delete;
        ~Session() { if (auto owner = owner_.lock()) if (owner->active == generation_) owner->active.reset(); }
    };
    explicit AckSessionController(Kingdom initial) : state_(std::move(initial)) {}
    AckSessionController(const AckSessionController&) = delete;
    AckSessionController& operator=(const AckSessionController&) = delete;
    Kingdom snapshot() const { return state_; }
    WorkflowLease open_workflow() {
        if (session_->active) throw std::logic_error("acknowledgement session is exclusive");
        if (workflows_->count == std::numeric_limits<std::size_t>::max()) throw std::overflow_error("too many workflows");
        ++workflows_->count;
        return WorkflowLease(workflows_);
    }
    Session begin() {
        if (session_->active || workflows_->count) throw std::logic_error("workflow already open");
        auto current = collect(state_);
        if (current.empty()) throw std::logic_error("no acknowledgeable blockers");
        auto fresh = std::make_shared<Generation>();
        drafts_ = std::move(current); session_->active = fresh;
        return Session(session_, std::move(fresh));
    }
    std::vector<CityUpkeepAcknowledgement> blockers(const Session& handle) const {
        require_active(handle); return drafts_;
    }
    void set_reason(const Session& handle, const std::string& id, const std::string& reason) {
        require_mutable_session(handle);
        for (auto& draft : drafts_) if (draft.settlement_id == id) { draft.reason = reason; return; }
        throw std::invalid_argument("unknown blocker");
    }
    void cancel(const Session& handle) { require_mutable_session(handle); session_->active.reset(); drafts_.clear(); }
    void finish(const Session& handle) { finish_impl(handle, [] {}); }
private:
    friend struct AckSessionControllerTestAccess;
    template<class Hook> void finish_impl(const Session& handle, Hook hook) {
        require_mutable_session(handle);
        struct Guard {
            bool& flag;
            explicit Guard(bool& value) : flag(value) { flag = true; }
            ~Guard() { flag = false; }
        } guard(finishing_);
        const auto& drafts = drafts_;
        const auto current = collect(state_);
        if (current.size() != drafts.size()) throw std::logic_error("blockers changed");
        for (std::size_t i=0; i<current.size(); ++i)
            if (current[i].settlement_id != drafts[i].settlement_id || current[i].turn != drafts[i].turn || current[i].status != drafts[i].status)
                throw std::logic_error("blockers changed");
        Kingdom candidate = state_;
        advance_turn(candidate, drafts);
        hook(); // Private test seam: production finish supplies a no-op.
        require_active(handle);
        state_ = std::move(candidate);
        session_->active.reset(); drafts_.clear();
    }
private:
    static std::vector<CityUpkeepAcknowledgement> collect(const Kingdom& k) {
        std::vector<CityUpkeepAcknowledgement> out;
        for (const auto& city : query_city_magic_item_upkeep(k).cities) {
            if (!city.blocks_progress) continue;
            const char* status = city.classification == CityUpkeepClassification::LegacyAmbiguous ? "legacy_ambiguous" :
                city.classification == CityUpkeepClassification::Unlinked ? "unlinked" : nullptr;
            if (!status) throw std::logic_error("blocker requires resolution");
            out.push_back({city.settlement_id, k.turn, status, {}});
        }
        return out;
    }
    void require_active(const Session& handle) const {
        if (!handle.generation_ || handle.owner_.lock() != session_ || session_->active != handle.generation_) throw std::logic_error("stale or foreign session");
    }
    void require_mutable_session(const Session& handle) const {
        require_active(handle);
        if (finishing_) throw std::logic_error("finish already in progress");
    }
    static_assert(std::is_nothrow_move_assignable<Kingdom>::value, "commit must not throw");
    Kingdom state_;
    std::shared_ptr<SessionState> session_ = std::make_shared<SessionState>();
    std::shared_ptr<Workflows> workflows_ = std::make_shared<Workflows>();

    bool finishing_ = false;
    std::vector<CityUpkeepAcknowledgement> drafts_;
};
}
