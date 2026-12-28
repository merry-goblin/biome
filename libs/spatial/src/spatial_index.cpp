// SPDX-License-Identifier: MIT
#include "alife/spatial/spatial_index.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "alife/core/vector.hpp"

// Contrat : alife/spatial/index.hpp, et fiche T0.8, section 1. « Fiche V » : fiche de référence
// « Recherche de voisins dans le plan et tore ».
//
// Deux sortes de calculs, à ne pas mélanger :
//   - le verdict sur un élément, en float, d'après les formules des contrats, au bit près ;
//   - le choix des cellules à visiter, en double, toujours élargi d'une marge : il peut faire
//     examiner un élément de trop, jamais en oublier un.

namespace alife::spatial {

namespace {

using core::Vec2;

/// Nombre maximal de cellules par axe.
constexpr double cellules_max_par_axe = 4096.0;

/// Nombre maximal de cellules par élément : au-delà, parcourir des cellules vides coûte plus que
/// d'examiner quelques éléments de trop (mesures : fiche T0.8, section 3).
constexpr double cellules_max_par_element = 4.0;

/// Ordre des résultats : distance, identifiant, indice.
bool avant(const Resultat& a, const Resultat& b) {
  return std::tie(a.distance, a.id, a.indice) < std::tie(b.distance, b.id, b.indice);
}

[[noreturn]] void refuser(const std::string& raison) {
  throw std::invalid_argument("alife::spatial, index : " + raison);
}

bool fini_et_positif_ou_nul(float x) {
  return std::isfinite(x) && x >= 0.0F;
}

/// Ce qui interdit d'indexer cet élément ; nullptr s'il est valable.
const char* defaut(const Element& element, const Espace& monde, float rayon_max) {
  if (element.id == core::IdEntite{}) {
    return "identifiant 0, réservé à « aucune entité »";
  }
  if (!monde.contient(element.position)) {
    return "position hors du monde ou non finie";
  }
  if (!(element.rayon >= 0.0F && element.rayon <= rayon_max)) {
    return "rayon indéfini, négatif ou supérieur à rayon_max";
  }
  return nullptr;
}

/// core::normalise, avec les refus du contrat.
Vec2<float> normaliser_direction(Vec2<float> direction) {
  if (!std::isfinite(direction.x) || !std::isfinite(direction.y)) {
    refuser("direction infinie ou indéfinie");
  }
  const Vec2<float> u = core::normalise(direction);
  if (u == Vec2<float>{}) {
    refuser("direction nulle, trop courte ou trop longue pour être normalisée");
  }
  return u;
}

}  // namespace

// --- Grille -------------------------------------------------------------------------------------

/// Cellule qui contient l'abscisse x : même calcul, croissant, pour les éléments et pour les bornes
/// des recherches. En tore, les numéros continuent hors du monde : -1 désigne la dernière cellule,
/// `nombre` la première. Bornés avant la conversion : hors de la plage d'un int, elle serait
/// indéfinie. Un tour de plus de chaque côté suffit, car ecart ne dépasse jamais un demi-tour.
int Index::Axe::cellule(double x) const {
  const double bas = tore ? -nombre : 0;
  const double haut = tore ? 2 * nombre : nombre - 1;
  return static_cast<int>(std::floor(std::clamp(x * cellules_par_metre, bas, haut)));
}

/// Cellules de numéros `debut` à `fin`, ramenées dans le monde, chacune une seule fois.
Index::Plage Index::Axe::plage(int debut, int fin) const {
  return {(debut + nombre) % nombre, std::min(fin - debut + 1, nombre)};
}

Index::Axe Index::decouper(float cote, double cellule_minimale) const {
  const auto metres = static_cast<double>(cote);
  const double nombre =
      std::clamp(std::floor(metres / cellule_minimale), 1.0, cellules_max_par_axe);
  return {metres / nombre, nombre / metres, static_cast<int>(nombre),
          espace_.topologie() == Topologie::Tore};
}

/// Marge d'arrondi d'une recherche qui porte à `longueur` : 0,5 mm pour 250 m, bien moins qu'une
/// cellule. Elle couvre largement l'erreur sur la distance d'un centre et, pour un regard, sur b et
/// h : quelques 2^-24 fois la longueur ou le côté du monde (fiche V, section 3).
///
/// Elle ne couvre pas l'erreur sur la distance d'impact t : pour un regard rasant, la racine
/// amplifie celle de h, et t peut être faux de plusieurs millimètres. C'est sans danger, car
/// h * h + racine * racine vaut toujours R * R, à l'arrondi près : l'impact calculé glisse le long
/// du bord du disque, sans jamais s'éloigner du centre de plus de R. Les bornes et l'arrêt de
/// visiter_trajet ne supposent rien d'autre de t ; ils ne doivent pas compter sur sa précision.
double Index::marge(double longueur) const {
  const auto cote = static_cast<double>(std::max(espace_.taille().x, espace_.taille().y));
  return 0x1p-19 * (longueur + cote);
}

/// Appelle action(élément, indice) pour chaque élément de ces cellules que le filtre retient.
template <class Action>
void Index::visiter(Plage en_x, Plage en_y, Filtre filtre, const Action& action) const {
  // Cellules de `debut` à `fin` exclue de la même ligne : leurs éléments se suivent en mémoire.
  const auto parcourir = [&](int ligne, int debut, int fin) {
    const std::size_t premiere =
        static_cast<std::size_t>(ligne) * static_cast<std::size_t>(colonnes_.nombre);
    const std::size_t arret = debuts_[premiere + static_cast<std::size_t>(fin)];
    for (std::size_t rang = debuts_[premiere + static_cast<std::size_t>(debut)]; rang < arret;
         ++rang) {
      const Element& element = elements_[rang];
      if ((element.categories & filtre.categories) != 0U && element.id != filtre.sauf) {
        action(element, indices_[rang]);
      }
    }
  };
  const int suivante = en_x.premiere + en_x.nombre;
  for (int i = 0; i < en_y.nombre; ++i) {
    const int ligne = (en_y.premiere + i) % lignes_.nombre;
    parcourir(ligne, en_x.premiere, std::min(suivante, colonnes_.nombre));
    if (suivante > colonnes_.nombre) {  // raccord du tore
      parcourir(ligne, 0, suivante - colonnes_.nombre);
    }
  }
}

/// Visite toutes les cellules où un élément peut être à `rayon` ou moins du départ.
template <class Action>
void Index::visiter_autour(Vec2<float> depart, float rayon, Filtre filtre,
                           const Action& action) const {
  const auto x = static_cast<double>(depart.x);
  const auto y = static_cast<double>(depart.y);
  const auto r = static_cast<double>(rayon);
  const double elargi = r + marge(r);
  visiter(colonnes_.plage(colonnes_.cellule(x - elargi), colonnes_.cellule(x + elargi)),
          lignes_.plage(lignes_.cellule(y - elargi), lignes_.cellule(y + elargi)), filtre, action);
}

/// Visite tout le monde, chaque cellule une fois, par anneaux de plus en plus larges autour de
/// celle du départ (fiche V, section 6). Après chaque anneau, fini(d) dit s'il faut s'arrêter :
/// aucun centre à venir n'est à une distance inférieure à d.
template <class Action, class Fini>
void Index::visiter_par_anneaux(Vec2<float> depart, Filtre filtre, const Action& action,
                                const Fini& fini) const {
  // Sur un axe : cellule du départ, décalages qui donnent chaque cellule du monde une fois (en
  // tore, un demi-tour de chaque côté), et distance du départ au bord de sa cellule. Un départ hors
  // des murs est ramené au mur : tout élément en est plus loin encore.
  struct Vue {
    int cellule;
    int premier;
    int dernier;
    double bord;
  };
  const auto regarder = [](const Axe& axe, float x) {
    const int cellule = axe.cellule(static_cast<double>(x));
    const int premier = axe.tore ? -(axe.nombre - 1) / 2 : -cellule;
    const double position = std::clamp(static_cast<double>(x) * axe.cellules_par_metre, 0.0,
                                       static_cast<double>(axe.nombre));
    const double bord = std::min(position - cellule, cellule + 1 - position);
    return Vue{cellule, premier, premier + axe.nombre - 1, bord * axe.metres_par_cellule};
  };
  const Vue x = regarder(colonnes_, depart.x);
  const Vue y = regarder(lignes_, depart.y);
  const auto visiter_ligne = [&](int ligne, int debut, int fin) {
    visiter(colonnes_.plage(x.cellule + debut, x.cellule + fin),
            lignes_.plage(y.cellule + ligne, y.cellule + ligne), filtre, action);
  };

  const int dernier_anneau = std::max({-x.premier, x.dernier, -y.premier, y.dernier});
  for (int anneau = 0; anneau <= dernier_anneau; ++anneau) {
    for (int ligne = std::max(-anneau, y.premier); ligne <= std::min(anneau, y.dernier); ++ligne) {
      if (std::abs(ligne) == anneau) {  // haut ou bas de l'anneau
        visiter_ligne(ligne, std::max(-anneau, x.premier), std::min(anneau, x.dernier));
        continue;
      }
      if (-anneau >= x.premier) {
        visiter_ligne(ligne, -anneau, -anneau);
      }
      if (anneau <= x.dernier) {
        visiter_ligne(ligne, anneau, anneau);
      }
    }
    const double au_dela = std::min(anneau * colonnes_.metres_par_cellule + x.bord,
                                    anneau * lignes_.metres_par_cellule + y.bord);
    if (fini(au_dela - marge(au_dela))) {
      return;
    }
  }
}

/// Visite, dans l'ordre du trajet, les cellules où peut être le centre d'un disque touché par un
/// regard de direction u. Le monde est coupé en tranches d'une cellule, perpendiculaires à l'axe
/// dominant du regard ; dans chacune, seules comptent les cellules à moins du plus grand rayon
/// présent de la droite. Après chaque tranche, fini(d) dit s'il faut s'arrêter : aucun impact à
/// venir n'est à une distance inférieure à d.
template <class Action, class Fini>
void Index::visiter_trajet(Vec2<float> depart, Vec2<float> u, float portee, Filtre filtre,
                           const Action& action, const Fini& fini) const {
  const bool selon_x = std::abs(u.x) >= std::abs(u.y);
  const Axe& axe_long = selon_x ? colonnes_ : lignes_;
  const Axe& axe_travers = selon_x ? lignes_ : colonnes_;
  const auto depart_long = static_cast<double>(selon_x ? depart.x : depart.y);
  const auto depart_travers = static_cast<double>(selon_x ? depart.y : depart.x);
  const auto u_long = static_cast<double>(selon_x ? u.x : u.y);
  const auto u_travers = static_cast<double>(selon_x ? u.y : u.x);

  // u n'est unitaire qu'à l'arrondi près, et s'en écarte même beaucoup pour une direction
  // minuscule : les distances du contrat, divisées par `norme_u`, sont en mètres.
  const double norme_u = core::norme(Vec2<double>{u_long, u_travers});
  const double avance = std::abs(u_long) / norme_u;  // sur l'axe dominant, par mètre de trajet
  const double pente = u_travers / u_long;
  const int sens = u_long > 0.0 ? 1 : -1;
  const double trajet = static_cast<double>(portee) / norme_u;
  const double rayon = static_cast<double>(rayon_present_) / norme_u;
  const double arrondi = marge(trajet + rayon);

  const auto visiter_tranches = [&](int bas, int haut) {
    const double a = depart_travers + (bas * axe_long.metres_par_cellule - depart_long) * pente;
    const double b =
        depart_travers + ((haut + 1) * axe_long.metres_par_cellule - depart_long) * pente;
    const double elargi = rayon / avance + arrondi;
    const Plage tranches = axe_long.plage(bas, haut);
    const Plage bande = axe_travers.plage(axe_travers.cellule(std::min(a, b) - elargi),
                                          axe_travers.cellule(std::max(a, b) + elargi));
    visiter(selon_x ? tranches : bande, selon_x ? bande : tranches, filtre, action);
  };

  // Centres possibles : de `rayon` en arrière du départ à `rayon` au-delà du bout du trajet.
  const int debut = axe_long.cellule(depart_long - sens * (rayon + arrondi));
  const int fin = axe_long.cellule(depart_long + sens * (trajet * avance + rayon + arrondi));
  if (std::abs(fin - debut) >= axe_long.nombre) {
    // Petit tore dont on ferait le tour : tout à la fois, pour ne visiter aucune cellule deux fois.
    visiter_tranches(std::min(debut, fin), std::max(debut, fin));
    return;
  }
  for (int tranche = debut;; tranche += sens) {
    visiter_tranches(tranche, tranche);
    // Les centres à venir sont au-delà du bord de sortie de cette tranche, et tout impact est à
    // `rayon` au plus de son centre (voir marge).
    const double bord = (sens > 0 ? tranche + 1 : tranche) * axe_long.metres_par_cellule;
    const double restant = (bord - depart_long) * sens - rayon;
    if (tranche == fin || fini((restant / avance - arrondi) * norme_u)) {
      return;
    }
  }
}

// --- Construction -------------------------------------------------------------------------------

Index::Index(Espace monde, ReglagesIndex reglages) : espace_{monde}, reglages_{reglages} {
  if (!fini_et_positif_ou_nul(reglages.portee_max) || !fini_et_positif_ou_nul(reglages.rayon_max)) {
    refuser("portee_max et rayon_max doivent être finis, positifs ou nuls");
  }
  if (!std::isfinite(reglages.taille_cellule) || reglages.taille_cellule <= 0.0F) {
    refuser("taille_cellule doit être finie et strictement positive");
  }
  // ADR-0046. En double : la somme en float pourrait s'arrondir sous la limite.
  const float cote = std::min(monde.taille().x, monde.taille().y);
  const double minimum =
      2.0 * (static_cast<double>(reglages.portee_max) + static_cast<double>(reglages.rayon_max));
  if (monde.topologie() == Topologie::Tore && static_cast<double>(cote) <= minimum) {
    std::ostringstream raison;
    raison << "monde trop petit pour un tore : son plus petit côté est de " << cote
           << " m et doit dépasser " << minimum
           << " m, deux fois la somme de la plus grande portée (" << reglages.portee_max
           << " m) et du plus grand rayon (" << reglages.rayon_max << " m)";
    refuser(raison.str());
  }
  reconstruire({});
}

const Espace& Index::espace() const noexcept {
  return espace_;
}

void Index::reconstruire(std::span<const Element> elements) {
  if (elements.size() > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("alife::spatial, index : plus de 2^32 - 1 éléments");
  }
  for (std::size_t i = 0; i < elements.size(); ++i) {
    if (const char* raison = defaut(elements[i], espace_, reglages_.rayon_max)) {
      refuser("élément " + std::to_string(i) + " : " + raison);
    }
  }

  // Cellules : pas plus petites que demandé, ni trop nombreuses pour ce nombre d'éléments.
  const double surface =
      static_cast<double>(espace_.taille().x) * static_cast<double>(espace_.taille().y);
  const double cellules_max =
      cellules_max_par_element * static_cast<double>(std::max<std::size_t>(elements.size(), 1));
  const double cellule_minimale =
      std::max(static_cast<double>(reglages_.taille_cellule), std::sqrt(surface / cellules_max));
  const Axe colonnes = decouper(espace_.taille().x, cellule_minimale);
  const Axe lignes = decouper(espace_.taille().y, cellule_minimale);

  // Toute la mémoire d'abord : si elle manque, la grille précédente reste cohérente.
  elements_.resize(elements.size());
  indices_.resize(elements.size());
  debuts_.assign(
      static_cast<std::size_t>(colonnes.nombre) * static_cast<std::size_t>(lignes.nombre) + 1, 0);
  colonnes_ = colonnes;
  lignes_ = lignes;

  // Tri par comptage (fiche V, section 3) : debuts_[c] vaut d'abord le nombre d'éléments de la
  // cellule c, puis la fin de sa place, enfin son début, une fois tous ses éléments rangés.
  const auto cellule = [this](const Element& element) {
    return static_cast<std::size_t>(lignes_.cellule(static_cast<double>(element.position.y))) *
               static_cast<std::size_t>(colonnes_.nombre) +
           static_cast<std::size_t>(colonnes_.cellule(static_cast<double>(element.position.x)));
  };
  rayon_present_ = 0.0F;
  for (const Element& element : elements) {
    ++debuts_[cellule(element)];
    rayon_present_ = std::max(rayon_present_, element.rayon);
  }
  std::partial_sum(debuts_.begin(), debuts_.end(), debuts_.begin());
  for (std::size_t i = elements.size(); i > 0; --i) {
    const Element& element = elements[i - 1];
    const std::size_t rang = --debuts_[cellule(element)];
    elements_[rang] = element;
    indices_[rang] = static_cast<std::uint32_t>(i - 1);
  }
}

// --- Requêtes -----------------------------------------------------------------------------------

void Index::verifier_portee(float portee) const {
  if (!fini_et_positif_ou_nul(portee) || portee > reglages_.portee_max) {
    refuser("portée indéfinie, négative ou supérieure à portee_max");
  }
}

void Index::disque(Vec2<float> centre, float rayon, Filtre filtre,
                   std::vector<Resultat>& sortie) const {
  if (!fini_et_positif_ou_nul(rayon)) {
    refuser("rayon de recherche infini, indéfini ou négatif");
  }
  const Vec2<float> depart = espace_.replier(centre);
  sortie.clear();
  visiter_autour(depart, rayon, filtre, [&](const Element& element, std::uint32_t indice) {
    const float distance = core::norme(espace_.ecart(depart, element.position));
    if (distance <= rayon) {
      sortie.push_back({element.id, distance, indice});
    }
  });
  std::sort(sortie.begin(), sortie.end(), avant);
}

void Index::k_plus_proches(Vec2<float> centre, std::size_t k, Filtre filtre,
                           std::vector<Resultat>& sortie) const {
  const Vec2<float> depart = espace_.replier(centre);
  sortie.clear();
  if (k == 0) {
    return;
  }
  // `sortie` est un tas des k meilleurs candidats, le dernier dans l'ordre des résultats en tête.
  const auto examiner = [&](const Element& element, std::uint32_t indice) {
    const float distance = core::norme(espace_.ecart(depart, element.position));
    const Resultat candidat{element.id, distance, indice};
    if (sortie.size() == k) {
      if (!avant(candidat, sortie.front())) {
        return;
      }
      std::pop_heap(sortie.begin(), sortie.end(), avant);
      sortie.pop_back();
    }
    sortie.push_back(candidat);
    std::push_heap(sortie.begin(), sortie.end(), avant);
  };
  // Inégalité stricte : à distance égale, un identifiant plus petit passerait devant.
  visiter_par_anneaux(depart, filtre, examiner, [&](double distance_a_venir) {
    return sortie.size() == k && static_cast<double>(sortie.front().distance) < distance_a_venir;
  });
  std::sort_heap(sortie.begin(), sortie.end(), avant);
}

// Verdict : fiche V, section 7.
void Index::cone(Vec2<float> origine, Vec2<float> direction, float demi_angle, float portee,
                 Filtre filtre, std::vector<Resultat>& sortie) const {
  verifier_portee(portee);
  if (!(demi_angle >= 0.0F && demi_angle <= std::numbers::pi_v<float>)) {
    refuser("demi-angle indéfini, négatif ou supérieur à pi");
  }
  const Vec2<float> u = normaliser_direction(direction);
  const Vec2<float> depart = espace_.replier(origine);
  const bool tout_autour = demi_angle >= std::numbers::pi_v<float>;
  const float cosinus = std::cos(demi_angle);
  sortie.clear();
  visiter_autour(depart, portee, filtre, [&](const Element& element, std::uint32_t indice) {
    const Vec2<float> e = espace_.ecart(depart, element.position);
    const float distance = core::norme(e);
    if (distance <= portee && (tout_autour || core::produit_scalaire(e, u) >= cosinus * distance)) {
      sortie.push_back({element.id, distance, indice});
    }
  });
  std::sort(sortie.begin(), sortie.end(), avant);
}

// Verdict : distance du centre à la droite, comme la forme stable de la fiche V, section 5 (Haines,
// Günther et Akenine-Möller 2019).
std::optional<Resultat> Index::premier_impact(Vec2<float> origine, Vec2<float> direction,
                                              float portee, Filtre filtre) const {
  verifier_portee(portee);
  const Vec2<float> u = normaliser_direction(direction);
  const Vec2<float> depart = espace_.replier(origine);
  std::optional<Resultat> premier;
  const auto examiner = [&](const Element& element, std::uint32_t indice) {
    const Vec2<float> e = espace_.ecart(depart, element.position);
    const float r = element.rayon;
    const float b = core::produit_scalaire(e, u);
    const float h = core::produit_vectoriel(u, e);
    if (!(b > 0.0F && std::abs(h) <= r && core::norme(e) > r)) {
      return;
    }
    const float t = std::max(0.0F, b - std::sqrt(r * r - h * h));
    const Resultat candidat{element.id, t, indice};
    if (t <= portee && (!premier || avant(candidat, *premier))) {
      premier = candidat;
    }
  };
  // Inégalité stricte : à distance égale, un identifiant plus petit passerait devant.
  visiter_trajet(depart, u, portee, filtre, examiner, [&](double distance_a_venir) {
    return premier && static_cast<double>(premier->distance) < distance_a_venir;
  });
  return premier;
}

}  // namespace alife::spatial
