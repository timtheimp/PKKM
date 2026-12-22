#pragma once
#include <cstdint>
namespace pkkm {
class TurnActionsOwner {
public:
    bool acquire(std::uintptr_t window, unsigned long long document) {
        if (!window || window_) return false;
        window_ = window; document_ = document; return true;
    }
    bool usable(std::uintptr_t window, unsigned long long document, bool alive) const {
        return alive && window && window == window_ && document == document_;
    }
    bool release(std::uintptr_t window) {
        if (!window || window != window_) return false;
        window_ = 0; return true;
    }
private:
    std::uintptr_t window_ = 0;
    unsigned long long document_ = 0;
};
class CommissionDraftGuard {
public:
    explicit CommissionDraftGuard(unsigned long long document = 0) : document_(document) {}
    bool usable(unsigned long long document, bool alive) const { return alive && document == document_; }
    unsigned long long begin_selection(unsigned long long revision = 0) const { return revision; }
    bool finish_selection(unsigned long long token, unsigned long long document, bool alive,
                          unsigned long long revision, bool text_matches) const {
        return usable(document, alive) && revision == token + 1 && text_matches;
    }
private:
    unsigned long long document_;
};
}
