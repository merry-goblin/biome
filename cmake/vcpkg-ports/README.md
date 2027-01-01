# Recettes vcpkg modifiées

`imgui/` est la recette `ports/imgui` de [vcpkg](https://github.com/microsoft/vcpkg) (licence MIT), au commit `builtin-baseline` de `vcpkg.json`. **Seule différence** : dans `imgui/vcpkg.json`, les trois dépendances `"sdl3"` s'écrivent `{ "name": "sdl3", "default-features": false }`.

**Pourquoi** : la recette d'origine redemande `sdl3` avec toutes ses options, même si notre `vcpkg.json` les coupe. Sous Linux, cela ajoute 70 paquets (son, D-Bus, OpenSSL…) au lieu de 3. Windows n'est pas touché. Détail : `conception/06 Décisions/ADR-0060 Recette imgui modifiée dans le dépôt.md`.

**À chaque changement de `builtin-baseline`** : recopier `ports/imgui` du nouveau commit, refaire ces trois changements, et vérifier que rien d'autre ne diffère :
```sh
diff -r "$VCPKG_ROOT/ports/imgui" cmake/vcpkg-ports/imgui
```
Une recette d'ici l'emporte sur celle de vcpkg, version comprise : l'oublier garderait l'ancien Dear ImGui, sans erreur.

`vcpkg-configuration.json`, à la racine, désigne ce dossier.
