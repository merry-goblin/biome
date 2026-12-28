// SPDX-License-Identifier: MIT
// Modèle abstrait, état par valeurs, parcours en largeur complet : 1 appelant, W ouvriers, L boucles.
// Transitions atomiques = sections critiques, notifications une à une, prises de lot, fins de lot.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <unordered_set>
#include <vector>
constexpr int W = WORKER_COUNT, L = LOOP_COUNT;
#ifndef RENDEZVOUS
#define RENDEZVOUS 0
#endif
int chunks[L];
enum PA : unsigned char { OPEN, NOTIFY, TAKE, RUN, CLOSE, SLEEPING_F, AWAKE_F, STOP, NOTIFY_STOP, JOIN, END };
enum PO : unsigned char { LOCKING, SLEEPING, AWAKE, O_TAKE, O_RUN, LEAVE, DEAD };  // VERROU/REVEILLE : veut le verrou
struct S {
  unsigned char pa, b, n, chunk, open_places, active_workers, stopping, published, next[L], done[L], in_progress, ob[W], ochunk[W], po[W], notif_f;
  bool operator==(const S& o) const { return !std::memcmp(this, &o, sizeof(S)); }
};
struct Hh { std::size_t operator()(const S& s) const { const auto* p = reinterpret_cast<const unsigned char*>(&s); std::size_t h = 1469598103934665603ULL; for (std::size_t i = 0; i < sizeof(S); ++i) h = (h ^ p[i]) * 1099511628211ULL; return h ^ (h >> 31); } };
int helper_count(int b) { int r = chunks[b] - 1; return r < 0 ? 0 : (r > W ? W : r); }
[[noreturn]] void fail(const char* m) { std::printf("ECHEC : %s\n", m); std::exit(1); }
template <class F> void successors(const S& s, F emit) {
  // --- appelant
  auto t = s;
  auto after_loop = [&](S& x) { if (x.done[x.b] != chunks[x.b]) fail("retour avant la fin de tous les lots"); ++x.b; x.n = 0; x.pa = x.b == L ? STOP : OPEN; };
  switch (s.pa) {
    case OPEN: if (helper_count(s.b) == 0) { t.pa = TAKE; } else { t.published = s.b + 1; t.open_places = helper_count(s.b); t.n = 0; t.pa = NOTIFY; } emit(t); break;
    case NOTIFY: if (s.po[s.n] == SLEEPING) t.po[s.n] = AWAKE; if (++t.n == helper_count(s.b)) t.pa = TAKE; emit(t); break;
    case TAKE: if (s.next[s.b] < chunks[s.b]) { t.chunk = t.next[s.b]++; t.pa = RUN; } else if (helper_count(s.b) == 0) after_loop(t); else t.pa = CLOSE; emit(t); break;
    case RUN: if (RENDEZVOUS && s.next[s.b] < chunks[s.b]) break; ++t.done[s.b]; t.pa = TAKE; emit(t); break;
    case CLOSE: t.open_places = 0; if (s.active_workers == 0) { t.published = 0; after_loop(t); } else t.pa = SLEEPING_F; emit(t); break;
    case SLEEPING_F: t.pa = AWAKE_F; emit(t); break;  // réveil parasite, toujours possible... voir PARASITES
    case AWAKE_F: if (s.active_workers == 0) { t.published = 0; after_loop(t); } else t.pa = SLEEPING_F; emit(t); break;
    case STOP: t.stopping = 1; t.n = 0; t.pa = NOTIFY_STOP; emit(t); break;
    case NOTIFY_STOP: if (s.n < W && s.po[s.n] == SLEEPING) t.po[s.n] = AWAKE; if (++t.n >= W) t.pa = JOIN; emit(t); break;
    case JOIN: { bool all = true; for (int i = 0; i < W; ++i) all = all && s.po[i] == DEAD; if (all) { t.pa = END; emit(t); } break; }
    case END: break;
  }
  for (int i = 0; i < W; ++i) {
    t = s;
    switch (s.po[i]) {
      case LOCKING: case AWAKE:
        if (s.stopping) t.po[i] = DEAD;
        else if (s.open_places > 0) { if (!s.published) fail("place sans boucle"); --t.open_places; ++t.active_workers; t.ob[i] = s.published - 1; t.po[i] = O_TAKE; }
        else t.po[i] = SLEEPING;
        emit(t); break;
      case SLEEPING: if (SPURIOUS) { t.po[i] = AWAKE; emit(t); } break;
      case O_TAKE: { int b = s.ob[i]; if (s.b != b || s.pa == OPEN) fail("ouvrier dans une boucle finie"); if (s.next[b] < chunks[b]) { t.ochunk[i] = t.next[b]++; t.po[i] = O_RUN; } else { t.po[i] = LEAVE; t.ochunk[i] = 0; } emit(t); break; }
      case O_RUN: { int b = s.ob[i]; if (s.b != b) fail("lot fait dans une boucle finie"); if (RENDEZVOUS && s.next[b] < chunks[b]) break; ++t.done[b]; t.po[i] = O_TAKE; t.ochunk[i] = 0; emit(t); break; }
      case LEAVE: { int b = s.ob[i]; if (s.b != b) fail("erreur rangée dans une boucle finie"); --t.active_workers; if (t.active_workers == 0 && s.pa == SLEEPING_F) t.pa = AWAKE_F; t.ob[i] = 0; t.po[i] = LOCKING; emit(t); break; }
      case DEAD: break;
    }
  }
}
int main(int argc, char** argv) {
  for (int i = 0; i < L; ++i) chunks[i] = std::atoi(argv[1 + i]);
  (void)argc; S d; std::memset(&d, 0, sizeof d);
  std::unordered_set<S, Hh> seen; std::deque<S> queue; seen.insert(d); queue.push_back(d); long end_count = 0; bool deadlock = false;
  while (!queue.empty()) {
    S s = queue.front(); queue.pop_front(); int n = 0; bool only_spurious = true;
    successors(s, [&](const S& t) { ++n; if (!(s.pa == SLEEPING_F && t.pa == AWAKE_F && t.active_workers == s.active_workers)) only_spurious = false; if (seen.insert(t).second) queue.push_back(t); });
    if (s.pa == END) ++end_count; else if (n == 0 || only_spurious) deadlock = true;
  }
  std::printf("%d ouvriers, boucles", W); for (int x : chunks) std::printf(" %d", x); std::printf("%s%s : %zu états, %ld fin(s), %s\n", RENDEZVOUS ? ", rendez-vous" : "", SPURIOUS ? ", réveils parasites" : "", seen.size(), end_count, deadlock ? "INTERBLOCAGE" : "aucun blocage");
  return deadlock;
}
