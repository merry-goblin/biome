// SPDX-License-Identifier: MIT
#include "pool.hpp"
#include <array>
#include <cstring>
#include <memory>
using namespace alife::sched; using modele::donnee; using modele::echec; using modele::H;
template <class F> void boucle(Pool& p, std::size_t n, const F& f) {
  const auto a = [&f](const Lot& l) { f(l); };
  p.executer(Decoupage{n, 1}, &a, [](const void* q, const Lot& l) { (*static_cast<decltype(a)*>(q))(l); });
}
struct E { std::size_t lot; };
/// Boucle de n lots sur des données locales ; fautifs : masque des lots qui lèvent. Vérifie tout.
void verifiee(Pool& p, std::size_t n, unsigned fautifs, donnee<int>& monde) {
  std::array<donnee<int>, 5> faits{};
  int lu = monde;                       // état commun lu par tous les lots, écrit entre les boucles
  std::size_t premier = 99, recu = 99;
  for (std::size_t i = 0; i < n; ++i) if ((fautifs >> i & 1U) && premier == 99) premier = i;
  try { boucle(p, n, [&](const Lot& l) { if (int(monde) != lu) echec("monde différent"); ++faits[l.numero]; if (fautifs >> l.numero & 1U) throw E{l.numero}; }); }
  catch (const E& e) { recu = e.lot; }
  if (recu != premier) echec("mauvaise erreur : " + std::to_string(recu) + " au lieu de " + std::to_string(premier));
  for (std::size_t i = 0; i < 5; ++i) if (int(faits[i]) != (i < n ? 1 : 0)) echec("lot " + std::to_string(i) + " fait " + std::to_string(int(faits[i])) + " fois");
  monde += 1; modele::oublier(1000 + H(int(monde)));
}
/// n lots qui s'attendent tous : sans blocage seulement si n threads y sont.
void rendez_vous(Pool& p, std::size_t n, donnee<int>& monde) {
  modele::atomic<int> arrives{0};
  boucle(p, n, [&](const Lot&) { ++arrives; arrives.attendre([n](int v) { return v == int(n); }); });
  monde += 1; modele::oublier(1000 + H(int(monde)));
}
/// Boucles dans les lots : sur place, dans le même fil.
void imbriquee(Pool& p, std::size_t externes, std::size_t internes, donnee<int>& monde) {
  std::array<donnee<int>, 4> faits{};
  boucle(p, externes, [&](const Lot& e) {
    int ici = modele::M.cour; int c = 0;
    boucle(p, internes, [&](const Lot&) { if (modele::M.cour != ici) echec("boucle interne ailleurs"); ++c; });
    if (c != int(internes)) echec("boucle interne incomplète");
    faits[e.numero] += c;
  });
  for (std::size_t i = 0; i < externes; ++i) if (int(faits[i]) != int(internes)) echec("interne");
  monde += 1; modele::oublier(1000 + H(int(monde)));
}
void constructeur(int k, std::size_t n) {
  modele::M.echec_creation = k;
  bool leve = false;
  try { Pool p{n}; } catch (const std::system_error&) { leve = true; }
  modele::M.echec_creation = -1;
  if (!leve) echec("création refusée non signalée");
  for (int i = 1; i < modele::M.nb; ++i) if (!modele::M.f[i].finie) echec("fil restant");
}
int main(int argc, char** argv) {
  const char* seul = argc > 1 ? argv[1] : "";
  auto essai = [&](const char* nom, std::function<void()> f, int paras = 0) { if (!*seul || std::strstr(nom, seul)) modele::explorer(nom, f, paras); };
  for (int s : {0, 1, 2}) essai("creation puis destruction, 2 ouvriers", [] { Pool p{3}; }, s);
  for (int s : {0, 1, 2}) essai("2 fils : boucles de 2 puis 2 lots", [] { donnee<int> m{0}; Pool p{2}; verifiee(p, 2, 0, m); verifiee(p, 2, 3, m); }, s);
  for (int s : {0, 1}) essai("2 fils : 3 boucles, la 2e sans renfort", [] { donnee<int> m{0}; Pool p{2}; verifiee(p, 2, 0, m); verifiee(p, 1, 1, m); verifiee(p, 2, 2, m); }, s);
  for (int s : {0, 1}) essai("3 fils : 1 boucle de 3 lots, tous en erreur", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 3, 7, m); }, s);
  for (int s : {0, 1}) essai("3 fils : 1 boucle de 2 lots (1 renfort sur 2)", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 2, 2, m); }, s);
  essai("3 fils : boucles de 2 puis 2 lots", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 2, 1, m); verifiee(p, 2, 2, m); });
  essai("3 fils : boucles de 3 puis 2 lots, erreurs", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 3, 6, m); verifiee(p, 2, 2, m); });
  essai("3 fils : boucles de 2 puis 3 lots, erreurs", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 2, 3, m); verifiee(p, 3, 5, m); });
  essai("3 fils : boucles de 3 puis 3 lots", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 3, 0, m); verifiee(p, 3, 6, m); });
  for (int s : {0, 1}) essai("rendez-vous : 2 fils, 2 boucles", [] { donnee<int> m{0}; Pool p{2}; rendez_vous(p, 2, m); rendez_vous(p, 2, m); }, s);
  essai("rendez-vous : 3 fils, 3 lots, 1 boucle", [] { donnee<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); }, 1);
  essai("rendez-vous : 3 fils, 3 puis 3 lots", [] { donnee<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); rendez_vous(p, 3, m); });
  essai("rendez-vous : 3 fils, 2 puis 3 lots", [] { donnee<int> m{0}; Pool p{3}; rendez_vous(p, 2, m); rendez_vous(p, 3, m); });
  essai("rendez-vous : 3 fils, erreur puis 3 lots", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 3, 7, m); rendez_vous(p, 3, m); });
  for (int s : {0, 1}) essai("Z 3 fils : 3, 2 puis 3 lots, erreurs", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 3, 6, m); verifiee(p, 2, 1, m); verifiee(p, 3, 5, m); }, s);
  for (int s : {0, 1}) essai("Z 3 fils : rendez-vous 3, puis 2, puis 3", [] { donnee<int> m{0}; Pool p{3}; rendez_vous(p, 3, m); rendez_vous(p, 2, m); rendez_vous(p, 3, m); }, s);
  for (int s : {0, 1}) essai("Z 3 fils : 4 puis 5 lots", [] { donnee<int> m{0}; Pool p{3}; verifiee(p, 4, 10, m); verifiee(p, 5, 18, m); }, s);
  for (int s : {0, 1}) essai("imbriquee : 2 fils, 1 lot externe, 2 internes", [] { donnee<int> m{0}; Pool p{2}; imbriquee(p, 1, 2, m); verifiee(p, 2, 0, m); }, s);
  essai("imbriquee : 2 fils, 2 lots externes, 2 internes", [] { donnee<int> m{0}; Pool p{2}; imbriquee(p, 2, 2, m); verifiee(p, 2, 1, m); });
  essai("imbriquee : 3 fils, 2 lots externes, 2 internes", [] { donnee<int> m{0}; Pool p{3}; imbriquee(p, 2, 2, m); });
  for (int k : {0, 1, 2}) essai(("constructeur : 4 fils, creation " + std::to_string(k) + " refusee").c_str(), [k] { constructeur(k, 4); }, 1);
  if (*seul == 'A') { // au hasard : 5 fils, 3 boucles
    long n = argc > 2 ? std::atol(argv[2]) : 200000; modele::M.aleatoire = true; modele::M.parasites_max = 3; modele::M.graine = argc > 3 ? std::atol(argv[3]) : 1;
    for (long i = 0; i < n; ++i) modele::executer_une([&] { donnee<int> m{0}; Pool p{std::size_t(2 + i % 4)}; verifiee(p, 1 + i / 4 % 5, i / 20 % 32, m); if (i % 3 == 0) imbriquee(p, 1 + i / 7 % 4, 2, m); rendez_vous(p, 2 + i % 4, m); verifiee(p, 1 + i / 11 % 5, i % 32, m); });
    std::printf("au hasard : %ld exécutions, %ld points\n", n, modele::M.points);
  }
}
