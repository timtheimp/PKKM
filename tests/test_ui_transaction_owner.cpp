#include "pkkm/ui_transaction_owner.hpp"
#ifdef PKKM_OWNER_KINGDOM_TEST
#include "pkkm/kingdom.hpp"
#endif
#include <iostream>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>
using Owner = pkkm::UiTransactionOwner<int, int>;
static_assert(!std::is_copy_constructible<Owner::Lease>::value, "lease must not be copied");
static_assert(!std::is_copy_constructible<Owner>::value, "owner must not be copied");
static_assert(!std::is_aggregate<Owner::Ticket>::value, "tickets must not be forgeable aggregates");
void check(bool value) { if (!value) throw std::runtime_error("check failed"); }
template<class F> void rejects(F f) { bool rejected=false; try { f(); } catch (const std::exception&) { rejected=true; } check(rejected); }
struct ReentrantMove {
 int value = 0;
 static std::function<void()> hook;
 ReentrantMove() = default;
 explicit ReentrantMove(int v) : value(v) {}
 ReentrantMove(const ReentrantMove&) = default;
 ReentrantMove(ReentrantMove&&) noexcept = default;
 ReentrantMove& operator=(ReentrantMove&& other) noexcept {
  value = other.value;
  if (hook) hook();
  return *this;
 }
};
std::function<void()> ReentrantMove::hook;
int main() {
 try {
  { pkkm::UiTransactionOwner<ReentrantMove, ReentrantMove> x(ReentrantMove{1}, ReentrantMove{2});
    bool rejected = false;
    ReentrantMove::hook = [&] { try { auto nested = x.begin(); } catch (const std::logic_error&) { rejected = true; } };
    x.replace_document(ReentrantMove{3}); ReentrantMove::hook = {};
    check(rejected && x.document().value == 3);
    rejected = false;
    ReentrantMove::hook = [&] { try { auto nested = x.begin(); } catch (const std::logic_error&) { rejected = true; } };
    x.replace_draft(ReentrantMove{4}); ReentrantMove::hook = {};
    check(rejected && x.draft().value == 4);
  }
  { using ROwner = pkkm::UiTransactionOwner<ReentrantMove, ReentrantMove>;
    for (int destroy_at : {0, 1, 2}) {
      ROwner x(ReentrantMove{1}, ReentrantMove{2});
      auto lease = std::make_unique<ROwner::Lease>(x.begin()); auto before=x.ticket();
      int calls=0, blocked=0;
      ReentrantMove::hook = [&] {
        ++calls;
        try { (void)x.document(); } catch (const std::logic_error&) { ++blocked; }
        try { (void)x.draft(); } catch (const std::logic_error&) { ++blocked; }
        try { (void)x.ticket(); } catch (const std::logic_error&) { ++blocked; }
        if (!x.matches(before)) ++blocked;
        try { auto nested=x.begin(); } catch (const std::logic_error&) { ++blocked; }
        try { x.edit_document([](auto&){}); } catch (const std::logic_error&) { ++blocked; }
        try { x.replace_draft(ReentrantMove{9}); } catch (const std::logic_error&) { ++blocked; }
        if (lease) {
          try { x.edit_draft(*lease, [](auto&){}); } catch (const std::logic_error&) { ++blocked; }
          try { x.cancel(*lease); } catch (const std::logic_error&) { ++blocked; }
          try { x.finalize_both(*lease, [](auto&, auto&){}); } catch (const std::logic_error&) { ++blocked; }
        }
        if (calls==destroy_at) lease.reset();
      };
      x.finalize_both(*lease, [](auto& d, auto& r){ d.value=3; r.value=4; });
      ReentrantMove::hook = {};
      check(calls==2 && blocked==(destroy_at==1 ? 17 : 20));
      auto after=x.ticket();
      check(x.document().value==3 && x.draft().value==4 && !x.matches(before));
      check(after.document().revision==before.document().revision+1 && after.draft().revision==before.draft().revision+1);
      auto next=x.begin(); x.cancel(next);
    }
  }
  Owner o(1, 2); auto baseline=o.ticket();
  auto changed=baseline.document(); changed.generation=999; check(o.matches(baseline));
  o.replace_document(4); auto replaced=o.ticket(); check(replaced.document().generation > baseline.document().generation); check(replaced.document().revision > baseline.document().revision);
  o.replace_draft(5); auto drafted=o.ticket(); check(drafted.draft().generation > replaced.draft().generation); check(drafted.draft().revision > replaced.draft().revision);
  o.replace_document(1); o.replace_draft(2); baseline=o.ticket();
  o.edit_document([](int& d){ d=3; }); o.edit_document([](int& d){ d=1; });
  check(!o.matches(baseline)); check(o.document()==1); check(o.draft()==2);
  auto s=o.begin(); rejects([&]{o.begin();}); rejects([&]{o.edit_document([](int& d){d=7;});});
  o.edit_draft(s, [](int& d){d=9;});
  rejects([&]{o.finalize(s, [](int& doc, const int& draft){ doc=draft; throw std::runtime_error("invalid"); });});
  check(o.document()==1 && o.draft()==9); rejects([&]{o.begin();});
  o.finalize(s, [&](int& doc, const int& draft){ rejects([&]{o.cancel(s);}); rejects([&]{o.finalize(s, [](int&, const int&){});}); doc=draft; });
  check(o.document()==9); rejects([&]{o.cancel(s);});
  auto old=o.begin(); o.cancel(old); auto current=o.begin(); rejects([&]{o.cancel(old);});
  Owner other(0,0); rejects([&]{other.cancel(current);}); o.cancel(current);
  { Owner x(1,2); auto lease=std::make_unique<Owner::Lease>(x.begin());
    rejects([&]{ x.edit_draft(*lease, [&](int& d){ d=7; lease.reset(); }); });
    check(x.draft()==2); auto again=x.begin(); x.cancel(again);
  }
  { Owner x(1,2); auto lease=std::make_unique<Owner::Lease>(x.begin());
    x.edit_draft(*lease, [](int& d){d=8;}); auto before=x.ticket();
    rejects([&]{ x.finalize(*lease, [&](int& d, const int&){ d=7; lease.reset(); }); });
    check(x.document()==1 && x.draft()==8 && x.matches(before));
    auto retry=x.begin(); x.finalize(retry, [](int& d, const int& draft){d=draft;}); check(x.document()==8);
  }
#ifdef PKKM_OWNER_KINGDOM_TEST
  { pkkm::Kingdom k; k.name="original"; k.settlements.emplace_back(); k.settlements[0].name="city";
    using SettlementOwner = pkkm::UiTransactionOwner<pkkm::Kingdom, std::vector<pkkm::Settlement>>;
    SettlementOwner owner(k, k.settlements); auto lease=owner.begin();
    owner.edit_draft(lease, [](auto& draft){ draft[0].name="edited"; });
    auto before=owner.ticket();
    rejects([&]{ owner.finalize_both(lease, [](auto& doc, auto& draft){ doc.name="failed"; draft[0].name="failed"; throw std::runtime_error("reject"); }); });
    check(owner.matches(before) && owner.document().name=="original" && owner.draft()[0].name=="edited");
    owner.finalize_both(lease, [&](auto& doc, auto& draft){
      rejects([&]{owner.finalize_both(lease, [](auto&, auto&){});});
      rejects([&]{owner.edit_draft(lease, [](auto&){});});
      doc.settlements=draft; draft[0].name="normalized"; doc.settlements=draft;
    });
    auto after=owner.ticket();
    check(owner.document().settlements[0].name=="normalized" && owner.draft()[0].name=="normalized");
    check(after.document().revision > before.document().revision && after.draft().revision > before.draft().revision);
    check(!owner.matches(before)); rejects([&]{owner.cancel(lease);});
    auto next=owner.begin(); owner.finalize_both(next, [](auto&, auto&){});
    auto last=owner.ticket();
    check(last.document().revision > after.document().revision && last.draft().revision > after.draft().revision);
    check(last.document().generation == after.document().generation && last.draft().generation == after.draft().generation);
    auto disposable=std::make_unique<SettlementOwner::Lease>(owner.begin()); auto stable=owner.ticket();
    rejects([&]{ owner.finalize_both(*disposable, [&](auto& doc, auto& draft){ doc.name="discard"; draft.clear(); disposable.reset(); }); });
    check(owner.matches(stable) && owner.document().name=="original" && owner.draft()[0].name=="normalized");
    auto retry=owner.begin(); owner.cancel(retry);
  }
  { pkkm::Kingdom k; k.name="original"; k.settlements.emplace_back(); k.settlements[0].name="city";
    pkkm::UiTransactionOwner<pkkm::Kingdom, pkkm::Kingdom> owner(k,k);
    auto snapshot=owner.document(); snapshot.settlements[0].name="snapshot";
    check(owner.document().settlements[0].name=="city");
    auto lease=owner.begin(); auto before=owner.ticket();
    rejects([&]{owner.finalize(lease, [](pkkm::Kingdom& candidate, const pkkm::Kingdom&){candidate.settlements[0].name="changed"; throw std::runtime_error("reject");});});
    check(owner.document().settlements[0].name=="city" && owner.matches(before)); owner.cancel(lease);
    std::cout << "Kingdom value regression passed\n";
  }
  { pkkm::Kingdom live; live.name="Crownlands"; live.treasury_bp=17;
    pkkm::Settlement city; city.id="settlement-actual-1"; city.name="Riverside";
    pkkm::SettlementMagicItemStock stock; stock.tier="minor"; stock.slot_index=2;
    stock.state="generated"; stock.item_name="actual domain item"; stock.price_gp=1250;
    stock.source_table="source-table"; stock.generated_turn=4; stock.last_changed_turn=5;
    stock.resolution_kind="manual"; stock.resolution_provenance="source-capture";
    city.random_magic_item_stock.push_back(stock); live.settlements.push_back(city);
    using ActualOwner = pkkm::UiTransactionOwner<pkkm::Kingdom, pkkm::Settlement>;
    ActualOwner owner(live, city);
    auto before=owner.ticket(); auto lease=owner.begin();
    rejects([&]{owner.finalize_both(lease, [&](pkkm::Kingdom& doc, pkkm::Settlement& draft){
      doc.settlements[0].random_magic_item_stock[0].item_name="leaked into document";
      draft.random_magic_item_stock[0].item_name="candidate only";
      draft.random_magic_item_stock[0].price_gp=9999;
      throw std::runtime_error("reject actual settlement transaction");
    });});
    const auto unchanged=owner.document();
    check(owner.matches(before) && unchanged.name=="Crownlands" && unchanged.treasury_bp==17);
    const auto& kept=unchanged.settlements[0].random_magic_item_stock[0];
    check(kept.tier=="minor" && kept.slot_index==2 && kept.state=="generated" &&
      kept.item_name=="actual domain item" && kept.price_gp==1250 && kept.source_table=="source-table" &&
      kept.generated_turn==4 && kept.last_changed_turn==5 && kept.resolution_kind=="manual" &&
      kept.resolution_provenance=="source-capture");
    check(owner.draft().random_magic_item_stock[0].item_name=="actual domain item");
    owner.cancel(lease);
    auto canceled=owner.begin(); owner.cancel(canceled);
    rejects([&]{owner.finalize_both(canceled, [](auto&,auto&){});});
    auto active=owner.begin(); owner.edit_draft(active, [](pkkm::Settlement& d){d.name="draft edit";});
    auto stale=owner.ticket(); owner.cancel(active);
    rejects([&]{owner.finalize_both(active, [](auto&,auto&){});});
    check(owner.matches(stale) && owner.document().settlements[0].random_magic_item_stock[0].item_name=="actual domain item");
    auto reentrant=owner.begin(); bool nested_rejected=false;
    rejects([&]{owner.finalize_both(reentrant, [&](auto& doc, auto& draft){
      doc.settlements[0].random_magic_item_stock[0].item_name="candidate mutation";
      draft.random_magic_item_stock[0].item_name="draft mutation";
      try { auto nested=owner.begin(); } catch(const std::logic_error&) { nested_rejected=true; }
      throw std::runtime_error("outer callback rejected");
    });});
    check(nested_rejected && owner.document().settlements[0].random_magic_item_stock[0].item_name=="actual domain item" &&
      owner.draft().random_magic_item_stock[0].item_name=="actual domain item");
    owner.cancel(reentrant);
  }
#endif
  std::cout << "ui transaction owner passed\n"; return 0;
 } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
