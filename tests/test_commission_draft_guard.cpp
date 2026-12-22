#include "pkkm/commission_draft_guard.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
int main() {
    pkkm::TurnActionsOwner owner;
    assert(owner.acquire(11, 1));
    assert(!owner.acquire(22, 2));
    assert(owner.usable(11, 1, true));
    assert(!owner.usable(22, 1, true));
    assert(!owner.usable(11, 2, true));
    assert(!owner.release(22));
    assert(owner.usable(11, 1, true));
    assert(owner.release(11));
    assert(!owner.usable(11, 1, true));
    assert(owner.acquire(22, 2));
    assert(!owner.usable(11, 2, true));
    pkkm::CommissionDraftGuard draft(1);
    assert(draft.usable(1, true));
    assert(!draft.usable(2, true)); // A draft cannot preview or apply to B
    auto token = draft.begin_selection();
    assert(!draft.finish_selection(token, 2, true, 1, true)); // document changed during SetWindowText
    assert(!draft.finish_selection(token, 1, false, 1, true)); // window destroyed
    assert(!draft.finish_selection(token, 1, true, 2, true)); // reentrant edit
    assert(!draft.finish_selection(token, 1, true, 1, false)); // text differs
    assert(draft.finish_selection(token, 1, true, 1, true));
    auto cancelled = draft.begin_selection();
    assert(!draft.finish_selection(cancelled, 1, true, 0, false)); // menu cancellation
}
