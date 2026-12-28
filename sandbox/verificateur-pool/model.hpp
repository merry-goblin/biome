// SPDX-License-Identifier: MIT
// Vérificateur maison : exécute le VRAI pool.cpp sur des fibres, avec des primitives simulées, et
// parcourt tous les entrelacements (DFS sans état + élagage par histoire « happens-before »).
#pragma once
#include <cxxabi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>
extern "C" void fibre_echanger(void** de, void* vers);
asm(R"(
.text
.weak fibre_echanger
fibre_echanger:
  pushq %rbp
  pushq %rbx
  pushq %r12
  pushq %r13
  pushq %r14
  pushq %r15
  movq %rsp,(%rdi)
  movq %rsi,%rsp
  popq %r15
  popq %r14
  popq %r13
  popq %r12
  popq %rbx
  popq %rbp
  ret
)");
namespace modele {
using H = std::uint64_t;
inline H mix(H a, H b) { a ^= b + 0x9e3779b97f4a7c15ULL + (a << 12) + (a >> 4); a *= 0xff51afd7ed558ccdULL; a ^= a >> 33; a *= 0xc4ceb9fe1a85ec53ULL; return a ^ (a >> 29); }
constexpr int MAXT = 8;
struct VC { std::uint32_t c[MAXT]{}; void joindre(const VC& o) { for (int i = 0; i < MAXT; ++i) if (o.c[i] > c[i]) c[i] = o.c[i]; } bool avant(const VC& o) const { for (int i = 0; i < MAXT; ++i) if (c[i] > o.c[i]) return false; return true; } };
struct Globals { void* pris; unsigned non_pris; };
struct Fibre {
  void* sp{}; std::vector<char> pile; std::function<void()> corps; Globals eh{};
  bool vivante{}, finie{}; std::function<bool()> prete; bool dort{}; const void* cond{}; H hist{}; VC vc; const char* op{""}; std::uint32_t crees{};
};
struct Choix { int n, pris; };
struct Partage { H id{}; virtual H valeur() const = 0; Partage(); Partage(const Partage&) = delete; virtual ~Partage(); };
struct Monde { std::vector<Partage*> partages; std::uint32_t crees[MAXT]{};
  Fibre f[MAXT]; int nb{}, cour{}; void* sp_ord{};
  std::vector<Choix> pile_choix; std::size_t prof{}; bool elague{}; std::unordered_set<H> vus;
  std::vector<std::string> trace; bool tracer{}; int parasites_max{}, parasites{}; long executions{}, etats{}, points{};
  int echec_creation{-1}, creations{}; long objets_vivants{};
  H objets{};  // hash commutatif des (objet, dernière histoire)
  bool aleatoire{}; std::uint64_t graine{1};
};
inline Monde M;
[[noreturn]] inline void echec(const std::string& m) {
  std::fflush(stdout);
  std::printf("ECHEC : %s (exécution %ld, %zu choix)\n", m.c_str(), M.executions, M.pile_choix.size());
  std::size_t d = M.trace.size() > 60 ? M.trace.size() - 60 : 0;
  for (std::size_t i = d; i < M.trace.size(); ++i) std::printf("  %s\n", M.trace[i].c_str());
  std::fflush(stdout); std::_Exit(1);
}
inline Fibre& moi() { return M.f[M.cour]; }
inline void rendre() {  // vers l'ordonnanceur
  int c = M.cour; Globals* g = reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals());
  M.f[c].eh = *g; fibre_echanger(&M.f[c].sp, M.sp_ord);
  *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = M.f[c].eh;
}
inline Partage::Partage() { id = H(M.cour) * 100000 + ++M.crees[M.cour]; M.partages.push_back(this); }
inline Partage::~Partage() { for (std::size_t i = M.partages.size(); i-- > 0;) if (M.partages[i] == this) { M.partages.erase(M.partages.begin() + long(i)); break; } }
template <class T> H bits(const T& v) { H h = 0; static_assert(sizeof(T) <= 8); __builtin_memcpy(&h, &v, sizeof(T)); return h; }
inline void observer(H v) { moi().hist = mix(moi().hist, v + 7); }
#ifdef VALEURS
inline void oublier(H etape) { moi().hist = mix(etape, H(M.cour) + 31); }  // plus aucune variable locale vivante
#else
inline void oublier(H) {}
#endif
struct Miroir : Partage { const std::size_t* p; explicit Miroir(const std::size_t* q) : p{q} {} H valeur() const override { return *p; } void lire() { observer(*p); } };
struct Objet {
  H id{}, h{}; std::uint32_t magie{0xCAFEu};
  Objet() { id = mix(moi().hist, ++moi().crees); h = id; M.objets += mix(id, h); }
  ~Objet() { M.objets -= mix(id, h); magie = 0xDEADu; }
  Objet(const Objet&) = delete; Objet& operator=(const Objet&) = delete;
  void toucher(int code) { if (magie != 0xCAFEu) echec("objet détruit touché"); M.objets -= mix(id, h); 
#ifdef VALEURS
    moi().hist = mix(moi().hist, H(code)); M.objets += mix(id, h); }
#else
    h = moi().hist = mix(mix(moi().hist, h), H(code)); M.objets += mix(id, h); }
#endif
};
inline void point(const char* op, std::function<bool()> prete = {}) { Fibre& x = moi(); x.op = op; x.hist = mix(x.hist, 1000); x.prete = std::move(prete); rendre(); x.prete = {}; }
struct mutex : Partage {
  H valeur() const override { return H(tenant + 1); }
  Objet o; int tenant{-1}; VC vc;
  void prendre() { tenant = M.cour; o.toucher(1); moi().vc.joindre(vc); }
  void lock() { if (o.magie != 0xCAFEu) echec("verrou détruit"); if (tenant == M.cour) echec("verrou repris par son tenant"); point("lock", [this] { return tenant < 0; }); prendre(); }
  void unlock() { if (tenant != M.cour) echec("unlock par un autre"); o.toucher(2); vc = moi().vc; ++moi().vc.c[M.cour]; tenant = -1; }
  ~mutex() { if (tenant >= 0) echec("verrou détruit en étant pris"); }
};
struct condition_variable {
  Objet o; int dormeurs{};
  ~condition_variable() { if (dormeurs) echec("condition détruite avec un dormeur"); }
  template <class P> void wait(std::unique_lock<mutex>& g, P p) { while (!p()) attendre(g); }
  void attendre(std::unique_lock<mutex>& g) {
    point("wait"); o.toucher(3); mutex* m = g.mutex(); m->unlock(); ++dormeurs;
    Fibre& x = moi(); x.dort = true; x.cond = this;
    point("dort", [&x, m] { return !x.dort && m->tenant < 0; });
    --dormeurs; m->prendre();
  }
  void notify_one() noexcept { point("notify"); o.toucher(4); reveiller(false); }
  void notify_all() noexcept { point("notify_all"); o.toucher(5); reveiller(true); }
  void reveiller(bool tous) { // l'appelant choisit : un seul dormeur attendu par condition ; s'il y en a plusieurs, le premier
    int n = 0; for (int i = 0; i < M.nb; ++i) if (M.f[i].dort && M.f[i].cond == this) ++n;
    if (n > 1 && !tous) { static bool dit = false; if (!dit) { std::printf("(note : plusieurs dormeurs sur une condition)\n"); dit = true; } }
    for (int i = 0; i < M.nb; ++i) if (M.f[i].dort && M.f[i].cond == this) { M.f[i].dort = false; if (!tous) break; } }
};
template <class T> struct atomic : Partage {
  H valeur() const override { return bits(v); }
  Objet o; T v; VC vc; atomic(T x = T{}) : v{x} {}
  void sync(int c) { o.toucher(c); moi().vc.joindre(vc); vc = moi().vc; ++moi().vc.c[M.cour]; }
  T operator++(int) { point("fetch_add"); sync(6); observer(bits(v)); return v++; }
  T operator++() { point("fetch_add"); sync(6); observer(bits(v)); return ++v; }
  T load() { point("load"); sync(7); observer(bits(v)); return v; }
  operator T() { return load(); }
  T operator=(T x) { point("store"); sync(8); v = x; return x; }
  void attendre(std::function<bool(T)> p) { point("attendre", [this, p] { return p(v); }); sync(9); observer(bits(v)); }
};
template <class T> struct donnee : Partage { H valeur() const override { return bits(v); }  // donnée ordinaire : toute course est signalée
  T v{}; VC ecr; int qui{-1}; VC lec; std::uint32_t magie{0xBEEFu}; const char* nom{""};
  donnee() = default; donnee(T x) : v{x} { noter_e(); }
  ~donnee() { noter_e(); magie = 0xDEADu; }
  void noter_l() const { auto& s = const_cast<donnee&>(*this); if (magie != 0xBEEFu) echec("donnée détruite lue"); if (!ecr.avant(moi().vc)) echec("course : lecture"); s.lec.c[M.cour] = moi().vc.c[M.cour]; }
  void noter_e() { if (magie != 0xBEEFu) echec("donnée détruite écrite"); if (!ecr.avant(moi().vc) || !lec.avant(moi().vc)) echec("course : écriture"); ecr = VC{}; ecr.c[M.cour] = moi().vc.c[M.cour]; }
  operator T() const { noter_l(); observer(bits(v)); return v; }
  donnee& operator=(T x) { noter_e(); v = x; return *this; }
  donnee& operator++() { noter_l(); noter_e(); ++v; return *this; }
  donnee& operator--() { noter_l(); noter_e(); --v; return *this; }
  donnee& operator+=(T x) { noter_l(); noter_e(); v += x; return *this; }
};
extern "C" inline void fibre_debut() { 
  *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = M.f[M.cour].eh;
  M.f[M.cour].corps(); M.f[M.cour].corps = {}; M.f[M.cour].finie = true; rendre(); std::abort(); }
inline int creer(std::function<void()> c) {
  if (M.nb >= MAXT) echec("trop de fibres");
  int i = M.nb++; Fibre& x = M.f[i]; if (x.pile.empty()) x.pile.resize(128 * 1024);
  x.corps = std::move(c); x.finie = false; x.vivante = true; x.dort = false; x.cond = nullptr; x.prete = {}; x.op = "départ"; x.eh = {}; x.crees = 0; x.vc = VC{};
  if (i > 0) { x.hist = H(100 + i); x.vc = moi().vc; ++moi().vc.c[M.cour]; } else x.hist = 1;
  x.vc.c[i] = 1;
  auto top = reinterpret_cast<std::uintptr_t>(x.pile.data() + x.pile.size()) & ~std::uintptr_t{15};
  void** s = reinterpret_cast<void**>(top); *--s = nullptr; *--s = reinterpret_cast<void*>(&fibre_debut); for (int k = 0; k < 6; ++k) *--s = nullptr; x.sp = s;
  return i;
}
class jthread {
  int id{-1};
 public:
  jthread() = default;
  template <class F> explicit jthread(F f) { point("créer"); if (M.creations++ == M.echec_creation) throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again)); moi().hist = mix(moi().hist, 77); id = creer(std::function<void()>(f)); }
  jthread(jthread&& o) noexcept : id{std::exchange(o.id, -1)} {}
  jthread& operator=(jthread&& o) noexcept { fini(); id = std::exchange(o.id, -1); return *this; }
  ~jthread() { fini(); }
  void fini() { if (id < 0) return; int i = id; id = -1; point("join", [i] { return M.f[i].finie; }); if (false) moi().hist = 0; moi().vc.joindre(M.f[i].vc); }
};
/// Une exécution complète. Rend faux quand tout est exploré.
inline void executer_une(const std::function<void()>& prog) {
  M.nb = 0; M.cour = 0; M.prof = 0; M.elague = false; M.trace.clear(); M.parasites = M.parasites_max; M.creations = 0; M.objets = 0; M.partages.clear(); for (auto& c : M.crees) c = 0;
  creer(prog);
  while (true) {
    int opt[2 * MAXT], n = 0; bool toutes = true;
    for (int i = 0; i < M.nb; ++i) { Fibre& x = M.f[i]; if (x.finie) continue; toutes = false; if (!x.prete || x.prete()) opt[n++] = i; }
    if (toutes) break;
    if (n == 0) echec("INTERBLOCAGE");
    if (M.parasites > 0) for (int i = 0; i < M.nb; ++i) if (!M.f[i].finie && M.f[i].dort) opt[n++] = i + 100;
    ++M.points; int c = 0;
    if (M.aleatoire) { M.graine = M.graine * 6364136223846793005ULL + 1442695040888963407ULL; c = int((M.graine >> 33) % unsigned(n)); }
    else if (M.prof < M.pile_choix.size()) c = M.pile_choix[M.prof++].pris;
    else if (!M.elague) {
      
#ifdef VALEURS
      H h = 0; for (const Partage* p : M.partages) h += mix(p->id, p->valeur()); for (int i = 0; i < M.nb; ++i) if (M.f[i].dort) h += mix(H(i) + 5000, reinterpret_cast<H>(M.f[i].cond));
#else
      H h = M.objets;
#endif
      for (int i = 0; i < M.nb; ++i) h = mix(h, mix(M.f[i].hist, H(M.f[i].finie) * 4 + H(M.f[i].dort) * 2 + 1)); h = mix(h, H(M.parasites) * 64 + H(M.nb));
      if (!M.vus.insert(h).second) M.elague = true; else { ++M.etats; M.pile_choix.push_back({n, 0}); ++M.prof; }
    }
    int i = opt[c];
    if (i >= 100) { M.f[i - 100].dort = false; --M.parasites; M.f[i-100].hist = mix(M.f[i-100].hist, 55); if (M.tracer) M.trace.push_back("réveil parasite de " + std::to_string(i - 100)); continue; }
    if (M.tracer) M.trace.push_back("t" + std::to_string(i) + " " + M.f[i].op);
    M.cour = i; Globals g = *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals());
    fibre_echanger(&M.sp_ord, M.f[i].sp);
    *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = g;
  }
  ++M.executions;
}
inline void explorer(const char* nom, const std::function<void()>& prog, int parasites = 0, long max_etats = 40'000'000) {
  M.vus.clear(); M.pile_choix.clear(); M.executions = M.etats = M.points = 0; M.parasites_max = parasites; M.tracer = std::getenv("TRACE") != nullptr;
  bool complet = true;
  while (true) {
    executer_une(prog);
    while (!M.pile_choix.empty() && M.pile_choix.back().pris + 1 >= M.pile_choix.back().n) M.pile_choix.pop_back();
    if (M.pile_choix.empty()) break;
    ++M.pile_choix.back().pris;
    if (M.etats > max_etats) { complet = false; break; }
  }
  std::printf("%-58s parasites %d : %s, %ld états, %ld exécutions\n", nom, parasites, complet ? "EXHAUSTIF" : "INCOMPLET", M.etats, M.executions); std::fflush(stdout);
}
}  // namespace modele
