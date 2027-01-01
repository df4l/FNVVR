#include "test.h"
#include "../vr_stealth.h"

using namespace dxvk::stealth;

TEST_CASE(stealth_requires_hidden_and_sneak) {
  CHECK(hidden(true, false, false, false, 0));
  CHECK(hidden(true, false, false, false, -1));
  CHECK(!hidden(false, false, false, false, 0));
  CHECK(!hidden(true, true, false, false, 0));
  CHECK(!hidden(true, false, true, false, 0));
  CHECK(!hidden(true, false, false, true, 0));
  CHECK(!hidden(true, false, false, false, 1));
}

TEST_CASE(stealth_shot_uses_launch_state_and_handles_reuse) {
  Shots shots;
  shots.launch(123, true);
  shots.launch(456, false);
  CHECK(shots.concealed(123, false));
  CHECK(!shots.concealed(456, true));
  shots.launch(123, false);
  CHECK(!shots.concealed(123, true));
  CHECK(shots.concealed(0, true));
  CHECK(!shots.concealed(999, false));
}

TEST_CASE(stealth_nonlethal_and_nested_hits_do_not_leak) {
  Context c;
  c.begin(17, true);
  CHECK(c.hit(17));
  CHECK(!c.quiet(17, 20, 20));
  c.begin(18, false);
  CHECK(!c.hit(17));
  CHECK(!c.hit(18));
  c.end();
  CHECK(c.hit(17));
  c.end();
  CHECK(!c.hit(17));
}

TEST_CASE(stealth_inventory_kill_is_victim_and_killer_specific) {
  Context c;
  c.killing = 17;
  CHECK(c.quiet(17, 20, 20));
  CHECK(!c.quiet(17, 19, 20));
  CHECK(!c.quiet(18, 20, 20));
  CHECK(!c.quiet(17, 17, 17));
  CHECK(!c.quiet(17, 0, 0));
}

TEST_CASE(stealth_queued_deaths_consume_one_matching_event) {
  Deferred d;
  d.put({12, 9, 14, true});
  d.put({12, 9, 14, false});
  CHECK(!d.take(13, 9, 14));
  CHECK(!d.take(12, 8, 14));
  CHECK(!d.take(12, 9, 15));
  CHECK(d.take(12, 9, 14));
  CHECK(!d.take(12, 9, 14));
  CHECK(!d.take(12, 9, 14));
}

TEST_CASE(stealth_faction_penalty_requires_a_protected_death) {
  Context c;
  c.begin(31, true);
  CHECK(!c.exemptFromCrime(31));
  c.killing = 31;
  CHECK(c.exemptFromCrime(31));
  CHECK(!c.exemptFromCrime(32));
  c.killing = 0;
  c.end();
  CHECK(!c.exemptFromCrime(31));
  CHECK(!c.exemptFromCrime(0));
}
