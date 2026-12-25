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
constexpr int W = NBW, L = NBL;
#ifndef RDV
#define RDV 0
#endif
int lots[L];
enum PA : unsigned char { OUVRIR, NOTIFIER, PRENDRE, FAIRE, FERMER, DORT_F, REVEIL_F, ARRET, NOTIF_ARRET, JOINDRE, FIN };
enum PO : unsigned char { VERROU, DORT, REVEILLE, O_PRENDRE, O_FAIRE, SORTIR, MORT };  // VERROU/REVEILLE : veut le verrou
struct S {
  unsigned char pa, b, n, lot, places, presents, arret, publiee, prochain[L], faits[L], encours, ob[W], olot[W], po[W], notif_f;
  bool operator==(const S& o) const { return !std::memcmp(this, &o, sizeof(S)); }
};
struct Hh { std::size_t operator()(const S& s) const { const auto* p = reinterpret_cast<const unsigned char*>(&s); std::size_t h = 1469598103934665603ULL; for (std::size_t i = 0; i < sizeof(S); ++i) h = (h ^ p[i]) * 1099511628211ULL; return h ^ (h >> 31); } };
int renforts(int b) { int r = lots[b] - 1; return r < 0 ? 0 : (r > W ? W : r); }
[[noreturn]] void mal(const char* m) { std::printf("ECHEC : %s\n", m); std::exit(1); }
template <class F> void suivants(const S& s, F emettre) {
  // --- appelant
  auto t = s;
  auto apres_boucle = [&](S& x) { if (x.faits[x.b] != lots[x.b]) mal("retour avant la fin de tous les lots"); ++x.b; x.n = 0; x.pa = x.b == L ? ARRET : OUVRIR; };
  switch (s.pa) {
    case OUVRIR: if (renforts(s.b) == 0) { t.pa = PRENDRE; } else { t.publiee = s.b + 1; t.places = renforts(s.b); t.n = 0; t.pa = NOTIFIER; } emettre(t); break;
    case NOTIFIER: if (s.po[s.n] == DORT) t.po[s.n] = REVEILLE; if (++t.n == renforts(s.b)) t.pa = PRENDRE; emettre(t); break;
    case PRENDRE: if (s.prochain[s.b] < lots[s.b]) { t.lot = t.prochain[s.b]++; t.pa = FAIRE; } else if (renforts(s.b) == 0) apres_boucle(t); else t.pa = FERMER; emettre(t); break;
    case FAIRE: if (RDV && s.prochain[s.b] < lots[s.b]) break; ++t.faits[s.b]; t.pa = PRENDRE; emettre(t); break;
    case FERMER: t.places = 0; if (s.presents == 0) { t.publiee = 0; apres_boucle(t); } else t.pa = DORT_F; emettre(t); break;
    case DORT_F: t.pa = REVEIL_F; emettre(t); break;  // réveil parasite, toujours possible... voir PARASITES
    case REVEIL_F: if (s.presents == 0) { t.publiee = 0; apres_boucle(t); } else t.pa = DORT_F; emettre(t); break;
    case ARRET: t.arret = 1; t.n = 0; t.pa = NOTIF_ARRET; emettre(t); break;
    case NOTIF_ARRET: if (s.n < W && s.po[s.n] == DORT) t.po[s.n] = REVEILLE; if (++t.n >= W) t.pa = JOINDRE; emettre(t); break;
    case JOINDRE: { bool tous = true; for (int i = 0; i < W; ++i) tous = tous && s.po[i] == MORT; if (tous) { t.pa = FIN; emettre(t); } break; }
    case FIN: break;
  }
  for (int i = 0; i < W; ++i) {
    t = s;
    switch (s.po[i]) {
      case VERROU: case REVEILLE:
        if (s.arret) t.po[i] = MORT;
        else if (s.places > 0) { if (!s.publiee) mal("place sans boucle"); --t.places; ++t.presents; t.ob[i] = s.publiee - 1; t.po[i] = O_PRENDRE; }
        else t.po[i] = DORT;
        emettre(t); break;
      case DORT: if (PARASITES) { t.po[i] = REVEILLE; emettre(t); } break;
      case O_PRENDRE: { int b = s.ob[i]; if (s.b != b || s.pa == OUVRIR) mal("ouvrier dans une boucle finie"); if (s.prochain[b] < lots[b]) { t.olot[i] = t.prochain[b]++; t.po[i] = O_FAIRE; } else { t.po[i] = SORTIR; t.olot[i] = 0; } emettre(t); break; }
      case O_FAIRE: { int b = s.ob[i]; if (s.b != b) mal("lot fait dans une boucle finie"); if (RDV && s.prochain[b] < lots[b]) break; ++t.faits[b]; t.po[i] = O_PRENDRE; t.olot[i] = 0; emettre(t); break; }
      case SORTIR: { int b = s.ob[i]; if (s.b != b) mal("erreur rangée dans une boucle finie"); --t.presents; if (t.presents == 0 && s.pa == DORT_F) t.pa = REVEIL_F; t.ob[i] = 0; t.po[i] = VERROU; emettre(t); break; }
      case MORT: break;
    }
  }
}
int main(int argc, char** argv) {
  for (int i = 0; i < L; ++i) lots[i] = std::atoi(argv[1 + i]);
  (void)argc; S d; std::memset(&d, 0, sizeof d);
  std::unordered_set<S, Hh> vus; std::deque<S> file; vus.insert(d); file.push_back(d); long fins = 0; bool blocage = false;
  while (!file.empty()) {
    S s = file.front(); file.pop_front(); int n = 0; bool parasite_seul = true;
    suivants(s, [&](const S& t) { ++n; if (!(s.pa == DORT_F && t.pa == REVEIL_F && t.presents == s.presents)) parasite_seul = false; if (vus.insert(t).second) file.push_back(t); });
    if (s.pa == FIN) ++fins; else if (n == 0 || parasite_seul) blocage = true;
  }
  std::printf("%d ouvriers, boucles", W); for (int x : lots) std::printf(" %d", x); std::printf("%s%s : %zu états, %ld fin(s), %s\n", RDV ? ", rendez-vous" : "", PARASITES ? ", réveils parasites" : "", vus.size(), fins, blocage ? "INTERBLOCAGE" : "aucun blocage");
  return blocage;
}
