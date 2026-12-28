// SPDX-License-Identifier: MIT
#include "pool.hpp"
#include <array>
#include <cstring>
#include <memory>
using namespace alife::sched; using model::watched; using model::fail; using model::H;
template <class F> void run_loop(Pool& p, std::size_t n, const F& f) {
  const auto a = [&f](const Chunk& l) { f(l); };
  p.execute(Partition{n, 1}, &a, [](const void* q, const Chunk& l) { (*static_cast<decltype(a)*>(q))(l); });
}
struct E { std::size_t chunk; };
/// Boucle de n lots sur des données locales ; faulty_mask : masque des lots qui lèvent. Vérifie tout.
void checked_loop(Pool& p, std::size_t n, unsigned faulty_mask, watched<int>& world) {
  std::array<watched<int>, 5> done{};
  int parsed = world;                       // état commun lu par tous les lots, écrit entre les boucles
  std::size_t first = 99, received = 99;
  for (std::size_t i = 0; i < n; ++i) if ((faulty_mask >> i & 1U) && first == 99) first = i;
  try { run_loop(p, n, [&](const Chunk& l) { if (int(world) != parsed) fail("monde différent"); ++done[l.number]; if (faulty_mask >> l.number & 1U) throw E{l.number}; }); }
  catch (const E& e) { received = e.chunk; }
  if (received != first) fail("mauvaise erreur : " + std::to_string(received) + " au lieu de " + std::to_string(first));
  for (std::size_t i = 0; i < 5; ++i) if (int(done[i]) != (i < n ? 1 : 0)) fail("lot " + std::to_string(i) + " fait " + std::to_string(int(done[i])) + " fois");
  world += 1; model::forget(1000 + H(int(world)));
}
/// n lots qui s'attendent tous : sans blocage seulement si n threads y sont.
void rendez_vous(Pool& p, std::size_t n, watched<int>& world) {
  model::atomic<int> arrived{0};
  run_loop(p, n, [&](const Chunk&) { ++arrived; arrived.wait_for([n](int v) { return v == int(n); }); });
  world += 1; model::forget(1000 + H(int(world)));
}
/// Boucles dans les lots : sur place, dans le même fil.
void nested_loops(Pool& p, std::size_t outer, std::size_t inner, watched<int>& world) {
  std::array<watched<int>, 4> done{};
  run_loop(p, outer, [&](const Chunk& e) {
    int here = model::M.current; int c = 0;
    run_loop(p, inner, [&](const Chunk&) { if (model::M.current != here) fail("boucle interne ailleurs"); ++c; });
    if (c != int(inner)) fail("boucle interne incomplète");
    done[e.number] += c;
  });
  for (std::size_t i = 0; i < outer; ++i) if (int(done[i]) != int(inner)) fail("interne");
  world += 1; model::forget(1000 + H(int(world)));
}
void check_constructor(int k, std::size_t n) {
  model::M.failing_creation = k;
  bool threw = false;
  try { Pool p{n}; } catch (const std::system_error&) { threw = true; }
  model::M.failing_creation = -1;
  if (!threw) fail("création refusée non signalée");
  for (int i = 1; i < model::M.nb; ++i) if (!model::M.f[i].finished) fail("fil restant");
}
int main(int argc, char** argv) {
  const char* alone = argc > 1 ? argv[1] : "";
  auto run_scenario = [&](const char* name, std::function<void()> f, int spurious = 0) { if (!*alone || std::strstr(name, alone)) model::explore(name, f, spurious); };
  for (int s : {0, 1, 2}) run_scenario("creation puis destruction, 2 ouvriers", [] { Pool p{3}; }, s);
  for (int s : {0, 1, 2}) run_scenario("2 fils : boucles de 2 puis 2 lots", [] { watched<int> m{0}; Pool p{2}; checked_loop(p, 2, 0, m); checked_loop(p, 2, 3, m); }, s);
  for (int s : {0, 1}) run_scenario("2 fils : 3 boucles, la 2e sans renfort", [] { watched<int> m{0}; Pool p{2}; checked_loop(p, 2, 0, m); checked_loop(p, 1, 1, m); checked_loop(p, 2, 2, m); }, s);
  for (int s : {0, 1}) run_scenario("3 fils : 1 boucle de 3 lots, tous en erreur", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 3, 7, m); }, s);
  for (int s : {0, 1}) run_scenario("3 fils : 1 boucle de 2 lots (1 renfort sur 2)", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 2, 2, m); }, s);
  run_scenario("3 fils : boucles de 2 puis 2 lots", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 2, 1, m); checked_loop(p, 2, 2, m); });
  run_scenario("3 fils : boucles de 3 puis 2 lots, erreurs", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 3, 6, m); checked_loop(p, 2, 2, m); });
  run_scenario("3 fils : boucles de 2 puis 3 lots, erreurs", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 2, 3, m); checked_loop(p, 3, 5, m); });
  run_scenario("3 fils : boucles de 3 puis 3 lots", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 3, 0, m); checked_loop(p, 3, 6, m); });
  for (int s : {0, 1}) run_scenario("rendez-vous : 2 fils, 2 boucles", [] { watched<int> m{0}; Pool p{2}; rendez_vous(p, 2, m); rendez_vous(p, 2, m); }, s);
  run_scenario("rendez-vous : 3 fils, 3 lots, 1 boucle", [] { watched<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); }, 1);
  run_scenario("rendez-vous : 3 fils, 3 puis 3 lots", [] { watched<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); rendez_vous(p, 3, m); });
  run_scenario("rendez-vous : 3 fils, 2 puis 3 lots", [] { watched<int> m{0}; Pool p{3}; rendez_vous(p, 2, m); rendez_vous(p, 3, m); });
  run_scenario("rendez-vous : 3 fils, erreur puis 3 lots", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 3, 7, m); rendez_vous(p, 3, m); });
  for (int s : {0, 1}) run_scenario("Z 3 fils : 3, 2 puis 3 lots, erreurs", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 3, 6, m); checked_loop(p, 2, 1, m); checked_loop(p, 3, 5, m); }, s);
  for (int s : {0, 1}) run_scenario("Z 3 fils : rendez-vous 3, puis 2, puis 3", [] { watched<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); rendez_vous(p, 2, m); rendez_vous(p, 3, m); }, s);
  for (int s : {0, 1}) run_scenario("Z 3 fils : 4 puis 5 lots", [] { watched<int> m{0}; Pool p{3}; checked_loop(p, 4, 10, m); checked_loop(p, 5, 18, m); }, s);
  for (int s : {0, 1}) run_scenario("imbriquee : 2 fils, 1 lot externe, 2 internes", [] { watched<int> m{0}; Pool p{2}; nested_loops(p, 1, 2, m); checked_loop(p, 2, 0, m); }, s);
  run_scenario("imbriquee : 2 fils, 2 lots externes, 2 internes", [] { watched<int> m{0}; Pool p{2}; nested_loops(p, 2, 2, m); checked_loop(p, 2, 1, m); });
  run_scenario("imbriquee : 3 fils, 2 lots externes, 2 internes", [] { watched<int> m{0}; Pool p{3}; nested_loops(p, 2, 2, m); });
  for (int k : {0, 1, 2}) run_scenario(("constructeur : 4 fils, creation " + std::to_string(k) + " refusee").c_str(), [k] { check_constructor(k, 4); }, 1);
  if (*alone == 'A') { // au hasard : 5 fils, 3 boucles
    long n = argc > 2 ? std::atol(argv[2]) : 200000; model::M.random = true; model::M.max_spurious = 3; model::M.seed = argc > 3 ? std::atol(argv[3]) : 1;
    for (long i = 0; i < n; ++i) model::run_once([&] { watched<int> m{0}; Pool p{std::size_t(2 + i % 4)}; checked_loop(p, 1 + i / 4 % 5, i / 20 % 32, m); if (i % 3 == 0) nested_loops(p, 1 + i / 7 % 4, 2, m); rendez_vous(p, 2 + i % 4, m); checked_loop(p, 1 + i / 11 % 5, i % 32, m); });
    std::printf("au hasard : %ld exécutions, %ld points\n", n, model::M.points);
  }
}
