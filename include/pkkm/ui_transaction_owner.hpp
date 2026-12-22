#pragma once

#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace pkkm {
// Experimental single-threaded primitive, not wired to native UI. ALL access
// and mutations must be routed through it; it cannot guard external aliases,
// reentrant UI paths that bypass it, threads, or side effects of callbacks.
// Contract: Document and Draft copies (including nested mutable state) must be
// independent values. Copying shared_ptr-backed mutable state is NOT sufficient;
// this semantic requirement cannot be checked by C++ type traits. Callbacks
// must not leak references to candidates or mutate owner state through aliases.
// Owner must outlive every in-progress member call and callback, including
// reentrant callbacks: destroying it there is undefined behavior. Leases and
// tickets may outlive the owner but then cannot authorize a different owner.
// On callback/copy failure, owner values and versions remain unchanged only
// under the value and callback contract; external effects are never rolled back.
// A failed finalize normally retains its lease and draft for retry. Destroying
// the lease before the commit point cancels the session: the candidate is
// discarded, the draft is retained, and a new lease is required. The commit
// point is the final lease check immediately before publication; destruction
// during no-throw assignment is too late to cancel and publication completes.
// During publication reads and ticket creation throw, and matches returns false;
// reentrant mutations are rejected. Previously returned snapshots remain valid
// values but are not live views. This is not thread synchronization.
template<class Document, class Draft> class UiTransactionOwner {
    struct Identity {};
    struct Control { std::shared_ptr<const Identity> active; };
public:
    struct Version { std::uint64_t generation = 0, revision = 0; };
    class Ticket {
        friend class UiTransactionOwner;
        std::weak_ptr<Control> owner_;
        Version document_, draft_;
        Ticket(const std::shared_ptr<Control>& owner, Version document, Version draft)
            : owner_(owner), document_(document), draft_(draft) {}
    public:
        Version document() const { return document_; }
        Version draft() const { return draft_; }
    };
    class Lease {
        friend class UiTransactionOwner;
        std::weak_ptr<Control> owner_;
        std::shared_ptr<const Identity> identity_;
        Lease(const std::shared_ptr<Control>& owner, std::shared_ptr<const Identity> id)
            : owner_(owner), identity_(std::move(id)) {}
    public:
        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;
        Lease(Lease&&) noexcept = default;
        Lease& operator=(Lease&&) = delete;
        ~Lease() { if (auto o = owner_.lock()) if (o->active == identity_) o->active.reset(); }
    };
    UiTransactionOwner(Document document, Draft draft) : document_(std::move(document)), draft_(std::move(draft)) {}
    UiTransactionOwner(const UiTransactionOwner&) = delete;
    UiTransactionOwner& operator=(const UiTransactionOwner&) = delete;
    Document document() const { readable(); return document_; }
    Draft draft() const { readable(); return draft_; }
    Ticket ticket() const { readable(); return {control_, document_version_, draft_version_}; }
    bool matches(const Ticket& t) const {
        return !publishing_ && t.owner_.lock() == control_ && equal(t.document_, document_version_) && equal(t.draft_, draft_version_);
    }
    Lease begin() {
        idle();
        auto id = std::make_shared<Identity>();
        control_->active = id;
        return Lease(control_, std::move(id));
    }
    void cancel(const Lease& lease) { require(lease); idle_callback(); control_->active.reset(); }
    template<class F> void edit_document(F f) {
        idle(); bump_check(document_version_.revision);
        Guard guard(busy_); Document candidate = document_; f(candidate);
        Guard publication(publishing_); document_ = std::move(candidate); ++document_version_.revision;
    }
    template<class F> void edit_draft(const Lease& lease, F f) {
        require(lease); idle_callback(); bump_check(draft_version_.revision);
        auto identity = lease.identity_;
        Guard guard(busy_); Draft candidate = draft_; f(candidate);
        if (control_->active != identity) throw std::logic_error("lease ended during callback");
        Guard publication(publishing_); draft_ = std::move(candidate); ++draft_version_.revision;
    }
    template<class F> void finalize(const Lease& lease, F f) {
        require(lease); idle_callback(); bump_check(document_version_.revision);
        auto identity = lease.identity_;
        Guard guard(busy_); Document candidate = document_; const Draft draft_copy = draft_; f(candidate, draft_copy);
        if (control_->active != identity) throw std::logic_error("lease ended during callback");
        Guard publication(publishing_); document_ = std::move(candidate); ++document_version_.revision; control_->active.reset();
    }
    // Publish both independently copied candidates together. The callback must
    // establish any desired relationship between them before returning.
    template<class F> void finalize_both(const Lease& lease, F f) {
        require(lease); idle_callback();
        bump_check(document_version_.revision); bump_check(draft_version_.revision);
        auto identity = lease.identity_;
        Guard guard(busy_); Document document_candidate = document_; Draft draft_candidate = draft_;
        f(document_candidate, draft_candidate);
        if (control_->active != identity) throw std::logic_error("lease ended during callback");
        Guard publication(publishing_); document_ = std::move(document_candidate); draft_ = std::move(draft_candidate);
        ++document_version_.revision; ++draft_version_.revision; control_->active.reset();
    }
    void replace_document(Document value) {
        idle(); bump_check(document_version_.generation); bump_check(document_version_.revision);
        Guard guard(busy_); Guard publication(publishing_);
        document_ = std::move(value); ++document_version_.generation; ++document_version_.revision;
    }
    void replace_draft(Draft value) {
        idle(); bump_check(draft_version_.generation); bump_check(draft_version_.revision);
        Guard guard(busy_); Guard publication(publishing_);
        draft_ = std::move(value); ++draft_version_.generation; ++draft_version_.revision;
    }
private:
    static_assert(std::is_nothrow_move_assignable<Document>::value && std::is_nothrow_move_assignable<Draft>::value,
                  "atomic commit requires no-throw move assignment");
    struct Guard { bool& busy; explicit Guard(bool& b) : busy(b) { busy = true; } ~Guard() { busy = false; } };
    static bool equal(Version a, Version b) { return a.generation == b.generation && a.revision == b.revision; }
    static void bump_check(std::uint64_t n) { if (n == std::numeric_limits<std::uint64_t>::max()) throw std::overflow_error("version exhausted"); }
    void readable() const { if (publishing_) throw std::logic_error("publication in progress"); }
    void idle_callback() const { if (busy_) throw std::logic_error("transaction callback in progress"); }
    void idle() const { idle_callback(); if (control_->active) throw std::logic_error("lease already active"); }
    void require(const Lease& lease) const {
        if (!lease.identity_ || lease.owner_.lock() != control_ || control_->active != lease.identity_) throw std::logic_error("stale or foreign lease");
    }
    Document document_;
    Draft draft_;
    Version document_version_, draft_version_;
    std::shared_ptr<Control> control_ = std::make_shared<Control>();
    bool busy_ = false;
    bool publishing_ = false;
};
}
