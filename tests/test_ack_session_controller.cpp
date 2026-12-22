#include "pkkm/ack_session_controller.hpp"
#include <stdexcept>
#include <limits>
#include <iostream>
#include <type_traits>
static_assert(!std::is_copy_constructible<pkkm::AckSessionController::WorkflowLease>::value, "lease must be unique");
static_assert(!std::is_copy_constructible<pkkm::AckSessionController::Session>::value, "session must be unique");
namespace pkkm {
struct AckSessionControllerTestAccess {
 template<class F> static void finish_with_hook(AckSessionController& c, const AckSessionController::Session& s, F f) { c.finish_impl(s, f); }
 static void set_workflow_count(AckSessionController& c, std::size_t n) { c.workflows_->count = n; }
};
}
using namespace pkkm;
static void check(bool b) { if (!b) throw std::runtime_error("check failed"); }
template<class F> static void rejects(F f) { bool x=false; try { f(); } catch (const std::exception&) { x=true; } check(x); }
static Kingdom fixture() {
 Kingdom k; k.auto_generate_city_magic_items=true;
 Settlement s; s.id="city.a"; s.name="Legacy";
 SettlementMagicItemStock stock; stock.tier="minor"; stock.slot_index=1; stock.state="generated"; stock.item_name="ring"; stock.price_gp=1234; stock.generated_turn=1; stock.last_changed_turn=1;
 s.random_magic_item_stock.push_back(stock); k.settlements.push_back(s);
 GreenbeltHex h; h.claimed=true; h.claim_turn=1; h.settlement_id=s.id; k.greenbelt_map.hexes.push_back(h); return k;
}
int main() { try {
 { AckSessionController owner(fixture()); auto session=owner.begin(); owner.set_reason(session, "city.a", "draft"); owner.cancel(session); auto next=owner.begin(); rejects([&]{ owner.set_reason(session, "city.a", "stale"); }); rejects([&]{ owner.cancel(session); }); rejects([&]{ owner.finish(session); }); check(owner.blockers(next)[0].reason.empty()); }
 { AckSessionController a(fixture()), b(fixture()); auto first=a.begin(); auto second=b.begin(); rejects([&]{b.cancel(first);}); rejects([&]{b.set_reason(first,"city.a","foreign");}); rejects([&]{b.finish(first);}); auto moved=std::move(first); rejects([&]{a.cancel(first);}); a.cancel(moved); b.cancel(second); }
 { std::unique_ptr<AckSessionController::Session> survivor; { AckSessionController owner(fixture()); survivor.reset(new AckSessionController::Session(owner.begin())); } survivor.reset(); }
 // A cancelled handle must not release a newer session when it is destroyed.
 {
  AckSessionController owner(fixture());
  auto old = std::make_unique<AckSessionController::Session>(owner.begin());
  owner.cancel(*old);
  auto current = owner.begin();
  owner.set_reason(current, "city.a", "still active");
  old.reset();
  rejects([&]{ owner.begin(); });
  rejects([&]{ owner.open_workflow(); });
  check(owner.blockers(current)[0].reason == "still active");
  owner.finish(current);
  check(owner.snapshot().settlements[0].magic_item_upkeep_acknowledgements[0].reason == "still active");
 }
 // Moving a lease transfers its guard; destroying the moved-from lease cannot release it.
 {
  AckSessionController owner(fixture());
  std::unique_ptr<AckSessionController::WorkflowLease> moved;
  {
   auto original = owner.open_workflow();
   moved = std::make_unique<AckSessionController::WorkflowLease>(std::move(original));
   rejects([&]{ owner.begin(); });
  }
  rejects([&]{ owner.begin(); });
  moved.reset();
  auto session = owner.begin();
  owner.cancel(session);
 }
 // A lease may outlive its controller, including after move, without dangling storage.
 {
  std::unique_ptr<AckSessionController::WorkflowLease> survivor;
  {
   AckSessionController owner(fixture());
   auto lease = owner.open_workflow();
   survivor = std::make_unique<AckSessionController::WorkflowLease>(std::move(lease));
  }
  survivor.reset();
 }
 AckSessionController c(fixture());
 { auto a=c.open_workflow(); { auto b=c.open_workflow(); rejects([&]{ c.begin(); }); } rejects([&]{ c.begin(); }); }
 { auto abandoned=c.begin(); c.set_reason(abandoned,"city.a","abandoned"); }
 auto s=c.begin(); check(c.blockers(s)[0].reason.empty());
 rejects([&]{c.begin();}); rejects([&]{c.open_workflow();});
 rejects([&]{c.set_reason(s,"other", "x");}); rejects([&]{c.finish(s);});
 c.set_reason(s,"city.a", " \t\n"); rejects([&]{c.finish(s);}); check(c.blockers(s)[0].reason==" \t\n"); c.set_reason(s,"city.a", "reviewed"); c.finish(s);
 auto result=c.snapshot(); check(result.turn==2); check(result.settlements[0].magic_item_upkeep_acknowledgements.size()==1); check(result.settlements[0].magic_item_upkeep_turn==0); check(result.settlements[0].random_magic_item_stock[0].item_name=="ring"); rejects([&]{c.finish(s);});
 auto two=fixture(); auto second=two.settlements[0]; second.id="city.b"; two.settlements.push_back(second); auto hex=two.greenbelt_map.hexes[0]; hex.q=1; hex.settlement_id="city.b"; two.greenbelt_map.hexes.push_back(hex);
 AckSessionController e(two); auto es=e.begin(); check(e.blockers(es).size()==2); e.set_reason(es,"city.a","one"); rejects([&]{e.finish(es);}); check(e.snapshot().turn==1); check(e.snapshot().settlements[0].magic_item_upkeep_acknowledgements.empty()); check(e.blockers(es)[0].reason=="one"); e.set_reason(es,"city.b","two"); e.finish(es); check(e.snapshot().settlements[1].magic_item_upkeep_acknowledgements[0].reason=="two");
 auto invalid=fixture(); invalid.settlements[0].id=""; AckSessionController f(invalid); rejects([&]{f.begin();});
 AckSessionController g(fixture()); auto gs=g.begin(); rejects([&]{g.cancel(s);}); rejects([&]{g.set_reason(s,"city.a","foreign");}); rejects([&]{g.finish(s);}); g.cancel(gs);
 auto overflow=fixture(); overflow.turn=std::numeric_limits<int>::max(); overflow.settlements[0].random_magic_item_stock[0].last_changed_turn=overflow.turn;
 AckSessionController d(overflow); auto ds=d.begin(); d.set_reason(ds,"city.a","reason"); rejects([&]{d.finish(ds);}); check(d.snapshot().turn==overflow.turn); check(d.snapshot().settlements[0].magic_item_upkeep_acknowledgements.empty()); rejects([&]{d.finish(ds);});
 AckSessionController max_workflows(fixture());
 AckSessionControllerTestAccess::set_workflow_count(max_workflows, std::numeric_limits<std::size_t>::max());
 bool overflow_rejected=false; try { max_workflows.open_workflow(); } catch (const std::overflow_error&) { overflow_rejected=true; }
 check(overflow_rejected); rejects([&]{max_workflows.begin();});
 AckSessionControllerTestAccess::set_workflow_count(max_workflows, 0);
 { auto lease=max_workflows.open_workflow(); rejects([&]{max_workflows.begin();}); }
 { auto ms=max_workflows.begin(); max_workflows.cancel(ms); }
 AckSessionController reentrant(fixture()); auto rs=reentrant.begin(); reentrant.set_reason(rs,"city.a", "kept");
 int callbacks=0; bool injected=false;
 try { AckSessionControllerTestAccess::finish_with_hook(reentrant, rs, [&]{
   ++callbacks;
   rejects([&]{reentrant.finish(rs);}); rejects([&]{reentrant.cancel(rs);});
   rejects([&]{reentrant.set_reason(rs,"city.a", "changed");});
   rejects([&]{reentrant.open_workflow();});
   throw std::runtime_error("injected failure");
 }); } catch (const std::runtime_error& ex) { injected = std::string(ex.what()) == "injected failure"; }
 check(injected); check(callbacks==1); check(reentrant.snapshot().turn==1); check(reentrant.snapshot().settlements[0].magic_item_upkeep_acknowledgements.empty());
 check(reentrant.blockers(rs)[0].reason=="kept"); reentrant.finish(rs); check(reentrant.snapshot().turn==2);
 std::cout << "ack session controller passed\n"; return 0;
 } catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; } }
