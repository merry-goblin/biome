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
extern "C" void fiber_switch(void** from, void* to);
asm(R"(
.text
.weak fiber_switch
fiber_switch:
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
namespace model {
using H = std::uint64_t;
inline H mix(H a, H b) { a ^= b + 0x9e3779b97f4a7c15ULL + (a << 12) + (a >> 4); a *= 0xff51afd7ed558ccdULL; a ^= a >> 33; a *= 0xc4ceb9fe1a85ec53ULL; return a ^ (a >> 29); }
constexpr int MAX_THREADS = 8;
struct VC { std::uint32_t c[MAX_THREADS]{}; void join(const VC& o) { for (int i = 0; i < MAX_THREADS; ++i) if (o.c[i] > c[i]) c[i] = o.c[i]; } bool before(const VC& o) const { for (int i = 0; i < MAX_THREADS; ++i) if (c[i] > o.c[i]) return false; return true; } };
struct Globals { void* taken; unsigned uncaught; };
struct Fiber {
  void* sp{}; std::vector<char> stack; std::function<void()> body; Globals eh{};
  bool alive{}, finished{}; std::function<bool()> ready; bool asleep{}; const void* cond{}; H history{}; VC vc; const char* op{""}; std::uint32_t created{};
};
struct Choice { int n, taken; };
struct SharedObject { H id{}; virtual H value() const = 0; SharedObject(); SharedObject(const SharedObject&) = delete; virtual ~SharedObject(); };
struct World { std::vector<SharedObject*> shares; std::uint32_t created[MAX_THREADS]{};
  Fiber f[MAX_THREADS]; int nb{}, current{}; void* scheduler_sp{};
  std::vector<Choice> choice_stack; std::size_t depth{}; bool pruned{}; std::unordered_set<H> seen;
  std::vector<std::string> trace; bool tracing{}; int max_spurious{}, spurious{}; long executions{}, states{}, points{};
  int failing_creation{-1}, creations{}; long live_objects{};
  H objects{};  // hash commutatif des (objet, dernière histoire)
  bool random{}; std::uint64_t seed{1};
};
inline World M;
[[noreturn]] inline void fail(const std::string& m) {
  std::fflush(stdout);
  std::printf("ECHEC : %s (exécution %ld, %zu choix)\n", m.c_str(), M.executions, M.choice_stack.size());
  std::size_t d = M.trace.size() > 60 ? M.trace.size() - 60 : 0;
  for (std::size_t i = d; i < M.trace.size(); ++i) std::printf("  %s\n", M.trace[i].c_str());
  std::fflush(stdout); std::_Exit(1);
}
inline Fiber& self() { return M.f[M.current]; }
inline void yield_to_scheduler() {  // vers l'ordonnanceur
  int c = M.current; Globals* g = reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals());
  M.f[c].eh = *g; fiber_switch(&M.f[c].sp, M.scheduler_sp);
  *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = M.f[c].eh;
}
inline SharedObject::SharedObject() { id = H(M.current) * 100000 + ++M.created[M.current]; M.shares.push_back(this); }
inline SharedObject::~SharedObject() { for (std::size_t i = M.shares.size(); i-- > 0;) if (M.shares[i] == this) { M.shares.erase(M.shares.begin() + long(i)); break; } }
template <class T> H bits(const T& v) { H h = 0; static_assert(sizeof(T) <= 8); __builtin_memcpy(&h, &v, sizeof(T)); return h; }
inline void observe(H v) { self().history = mix(self().history, v + 7); }
#ifdef BY_VALUE
inline void forget(H stage) { self().history = mix(stage, H(M.current) + 31); }  // plus aucune variable locale vivante
#else
inline void forget(H) {}
#endif
struct Mirror : SharedObject { const std::size_t* p; explicit Mirror(const std::size_t* q) : p{q} {} H value() const override { return *p; } void read() { observe(*p); } };
struct Object {
  H id{}, h{}; std::uint32_t magic{0xCAFEu};
  Object() { id = mix(self().history, ++self().created); h = id; M.objects += mix(id, h); }
  ~Object() { M.objects -= mix(id, h); magic = 0xDEADu; }
  Object(const Object&) = delete; Object& operator=(const Object&) = delete;
  void touch(int code) { if (magic != 0xCAFEu) fail("objet détruit touché"); M.objects -= mix(id, h); 
#ifdef BY_VALUE
    self().history = mix(self().history, H(code)); M.objects += mix(id, h); }
#else
    h = self().history = mix(mix(self().history, h), H(code)); M.objects += mix(id, h); }
#endif
};
inline void point(const char* op, std::function<bool()> ready = {}) { Fiber& x = self(); x.op = op; x.history = mix(x.history, 1000); x.ready = std::move(ready); yield_to_scheduler(); x.ready = {}; }
struct mutex : SharedObject {
  H value() const override { return H(owner + 1); }
  Object o; int owner{-1}; VC vc;
  void take() { owner = M.current; o.touch(1); self().vc.join(vc); }
  void lock() { if (o.magic != 0xCAFEu) fail("verrou détruit"); if (owner == M.current) fail("verrou repris par son tenant"); point("lock", [this] { return owner < 0; }); take(); }
  void unlock() { if (owner != M.current) fail("unlock par un autre"); o.touch(2); vc = self().vc; ++self().vc.c[M.current]; owner = -1; }
  ~mutex() { if (owner >= 0) fail("verrou détruit en étant pris"); }
};
struct condition_variable {
  Object o; int sleepers{};
  ~condition_variable() { if (sleepers) fail("condition détruite avec un dormeur"); }
  template <class P> void wait(std::unique_lock<mutex>& g, P p) { while (!p()) wait_for(g); }
  void wait_for(std::unique_lock<mutex>& g) {
    point("wait"); o.touch(3); mutex* m = g.mutex(); m->unlock(); ++sleepers;
    Fiber& x = self(); x.asleep = true; x.cond = this;
    point("dort", [&x, m] { return !x.asleep && m->owner < 0; });
    --sleepers; m->take();
  }
  void notify_one() noexcept { point("notify"); o.touch(4); wake(false); }
  void notify_all() noexcept { point("notify_all"); o.touch(5); wake(true); }
  void wake(bool all) { // l'appelant choisit : un seul dormeur attendu par condition ; s'il y en a plusieurs, le premier
    int n = 0; for (int i = 0; i < M.nb; ++i) if (M.f[i].asleep && M.f[i].cond == this) ++n;
    if (n > 1 && !all) { static bool told = false; if (!told) { std::printf("(note : plusieurs dormeurs sur une condition)\n"); told = true; } }
    for (int i = 0; i < M.nb; ++i) if (M.f[i].asleep && M.f[i].cond == this) { M.f[i].asleep = false; if (!all) break; } }
};
template <class T> struct atomic : SharedObject {
  H value() const override { return bits(v); }
  Object o; T v; VC vc; atomic(T x = T{}) : v{x} {}
  void sync(int c) { o.touch(c); self().vc.join(vc); vc = self().vc; ++self().vc.c[M.current]; }
  T operator++(int) { point("fetch_add"); sync(6); observe(bits(v)); return v++; }
  T operator++() { point("fetch_add"); sync(6); observe(bits(v)); return ++v; }
  T load() { point("load"); sync(7); observe(bits(v)); return v; }
  operator T() { return load(); }
  T operator=(T x) { point("store"); sync(8); v = x; return x; }
  void wait_for(std::function<bool(T)> p) { point("attendre", [this, p] { return p(v); }); sync(9); observe(bits(v)); }
};
template <class T> struct watched : SharedObject { H value() const override { return bits(v); }  // donnée ordinaire : toute course est signalée
  T v{}; VC write_clock; int label{-1}; VC read_clock; std::uint32_t magic{0xBEEFu}; const char* name{""};
  watched() = default; watched(T x) : v{x} { note_write(); }
  ~watched() { note_write(); magic = 0xDEADu; }
  void note_read() const { auto& s = const_cast<watched&>(*this); if (magic != 0xBEEFu) fail("donnée détruite lue"); if (!write_clock.before(self().vc)) fail("course : lecture"); s.read_clock.c[M.current] = self().vc.c[M.current]; }
  void note_write() { if (magic != 0xBEEFu) fail("donnée détruite écrite"); if (!write_clock.before(self().vc) || !read_clock.before(self().vc)) fail("course : écriture"); write_clock = VC{}; write_clock.c[M.current] = self().vc.c[M.current]; }
  operator T() const { note_read(); observe(bits(v)); return v; }
  watched& operator=(T x) { note_write(); v = x; return *this; }
  watched& operator++() { note_read(); note_write(); ++v; return *this; }
  watched& operator--() { note_read(); note_write(); --v; return *this; }
  watched& operator+=(T x) { note_read(); note_write(); v += x; return *this; }
};
extern "C" inline void fiber_start() { 
  *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = M.f[M.current].eh;
  M.f[M.current].body(); M.f[M.current].body = {}; M.f[M.current].finished = true; yield_to_scheduler(); std::abort(); }
inline int create(std::function<void()> c) {
  if (M.nb >= MAX_THREADS) fail("trop de fibres");
  int i = M.nb++; Fiber& x = M.f[i]; if (x.stack.empty()) x.stack.resize(128 * 1024);
  x.body = std::move(c); x.finished = false; x.alive = true; x.asleep = false; x.cond = nullptr; x.ready = {}; x.op = "départ"; x.eh = {}; x.created = 0; x.vc = VC{};
  if (i > 0) { x.history = H(100 + i); x.vc = self().vc; ++self().vc.c[M.current]; } else x.history = 1;
  x.vc.c[i] = 1;
  auto top = reinterpret_cast<std::uintptr_t>(x.stack.data() + x.stack.size()) & ~std::uintptr_t{15};
  void** s = reinterpret_cast<void**>(top); *--s = nullptr; *--s = reinterpret_cast<void*>(&fiber_start); for (int k = 0; k < 6; ++k) *--s = nullptr; x.sp = s;
  return i;
}
class jthread {
  int id{-1};
 public:
  jthread() = default;
  template <class F> explicit jthread(F f) { point("créer"); if (M.creations++ == M.failing_creation) throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again)); self().history = mix(self().history, 77); id = create(std::function<void()>(f)); }
  jthread(jthread&& o) noexcept : id{std::exchange(o.id, -1)} {}
  jthread& operator=(jthread&& o) noexcept { finish(); id = std::exchange(o.id, -1); return *this; }
  ~jthread() { finish(); }
  void finish() { if (id < 0) return; int i = id; id = -1; point("join", [i] { return M.f[i].finished; }); if (false) self().history = 0; self().vc.join(M.f[i].vc); }
};
/// Une exécution complète. Rend faux quand tout est exploré.
inline void run_once(const std::function<void()>& program) {
  M.nb = 0; M.current = 0; M.depth = 0; M.pruned = false; M.trace.clear(); M.spurious = M.max_spurious; M.creations = 0; M.objects = 0; M.shares.clear(); for (auto& c : M.created) c = 0;
  create(program);
  while (true) {
    int options[2 * MAX_THREADS], n = 0; bool all = true;
    for (int i = 0; i < M.nb; ++i) { Fiber& x = M.f[i]; if (x.finished) continue; all = false; if (!x.ready || x.ready()) options[n++] = i; }
    if (all) break;
    if (n == 0) fail("INTERBLOCAGE");
    if (M.spurious > 0) for (int i = 0; i < M.nb; ++i) if (!M.f[i].finished && M.f[i].asleep) options[n++] = i + 100;
    ++M.points; int c = 0;
    if (M.random) { M.seed = M.seed * 6364136223846793005ULL + 1442695040888963407ULL; c = int((M.seed >> 33) % unsigned(n)); }
    else if (M.depth < M.choice_stack.size()) c = M.choice_stack[M.depth++].taken;
    else if (!M.pruned) {
      
#ifdef BY_VALUE
      H h = 0; for (const SharedObject* p : M.shares) h += mix(p->id, p->value()); for (int i = 0; i < M.nb; ++i) if (M.f[i].asleep) h += mix(H(i) + 5000, reinterpret_cast<H>(M.f[i].cond));
#else
      H h = M.objects;
#endif
      for (int i = 0; i < M.nb; ++i) h = mix(h, mix(M.f[i].history, H(M.f[i].finished) * 4 + H(M.f[i].asleep) * 2 + 1)); h = mix(h, H(M.spurious) * 64 + H(M.nb));
      if (!M.seen.insert(h).second) M.pruned = true; else { ++M.states; M.choice_stack.push_back({n, 0}); ++M.depth; }
    }
    int i = options[c];
    if (i >= 100) { M.f[i - 100].asleep = false; --M.spurious; M.f[i-100].history = mix(M.f[i-100].history, 55); if (M.tracing) M.trace.push_back("réveil parasite de " + std::to_string(i - 100)); continue; }
    if (M.tracing) M.trace.push_back("t" + std::to_string(i) + " " + M.f[i].op);
    M.current = i; Globals g = *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals());
    fiber_switch(&M.scheduler_sp, M.f[i].sp);
    *reinterpret_cast<Globals*>(__cxxabiv1::__cxa_get_globals()) = g;
  }
  ++M.executions;
}
inline void explore(const char* name, const std::function<void()>& program, int spurious = 0, long max_states = 40'000'000) {
  M.seen.clear(); M.choice_stack.clear(); M.executions = M.states = M.points = 0; M.max_spurious = spurious; M.tracing = std::getenv("TRACE") != nullptr;
  bool complete = true;
  while (true) {
    run_once(program);
    while (!M.choice_stack.empty() && M.choice_stack.back().taken + 1 >= M.choice_stack.back().n) M.choice_stack.pop_back();
    if (M.choice_stack.empty()) break;
    ++M.choice_stack.back().taken;
    if (M.states > max_states) { complete = false; break; }
  }
  std::printf("%-58s parasites %d : %s, %ld états, %ld exécutions\n", name, spurious, complete ? "EXHAUSTIF" : "INCOMPLET", M.states, M.executions); std::fflush(stdout);
}
}  // namespace modele
