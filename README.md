# Venin (C++)

Trainer pour **jeux solo** : scanner de mémoire, gel de valeurs, patchs de code et profils par jeu.
C'est la réécriture en C++20 de Venin, mon premier trainer en Python (validé en jeu avec un
god mode pour Yakuza Kiwami 2). Le but est double : apprendre le C++ moderne et passer d'un outil
écrit pour un seul jeu à un moteur générique.

> ⚠️ Outil d'apprentissage, à utiliser uniquement sur des jeux **solo** et **sans anti-triche**.
> Ne jamais l'utiliser sur un jeu en ligne ou protégé (Easy Anti-Cheat, BattlEye, Vanguard...).

## Compiler

Il faut Windows, Visual Studio 2022 (ou les Build Tools) et CMake 3.25 ou plus récent. Compiler en x64.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Utilisation (CLI provisoire)

```sh
venin list yakuza                                # processus dont le nom contient "yakuza"
venin info YakuzaKiwami2.exe                     # module principal et résumé de la mémoire
venin modules YakuzaKiwami2.exe                  # dll chargées
venin read YakuzaKiwami2.exe exe+0x45D190 bytes:32
venin read 1234 0x7FF6A0001000 f32               # par PID, valeur flottante
```

Les adresses s'écrivent comme dans un désassembleur : `0x...` (absolue), `module.dll+0x...`, ou `exe+0x...` pour le module principal.

## Architecture

```
include/venin/core/   API du cœur générique (marche sur n'importe quel processus)
src/core/             son implémentation
src/cli/              interface en ligne de commande (provisoire)
tests/                tests du cœur (le programme de test s'ouvre lui-même comme cible)
```

| Composant | Rôle | État |
|---|---|---|
| `Handle` | RAII sur un `HANDLE` Windows (déplaçable, non copiable) | ✅ |
| `Process` | liste et ouverture des processus, lecture/écriture typées, modules, régions | ✅ |
| `Address` | résolution de `module+décalage` | ✅ |
| `Scanner` | valeur exacte ou inconnue, puis suivant plus/moins/pareil, multithread | ⬜ |
| `Signature` | recherche de motifs d'octets avec jokers (`89 11 C3 ?? ??`) | ⬜ |
| `Patcher` | code caves à moins de 2 Go, `jmp`, restauration automatique | ⬜ |
| `Watcher` | « qui écrit ici ? » (breakpoints matériels et pile d'appels) | ⬜ |
| `PointerScan` | chemins de pointeurs stables entre deux chargements | ⬜ |
| UI | interface Dear ImGui (DirectX 11) | ⬜ |
| Profils | triches prêtes à l'emploi par jeu (Yakuza Kiwami 2 en premier) | ⬜ |

## Ce que le projet me fait pratiquer

- RAII et sémantique de déplacement (`Handle`, `Process`)
- templates contraints (`requires std::is_trivially_copyable_v<T>`), `std::span`, `std::optional`
- API Win32 : `OpenProcess`, `ReadProcessMemory`, `VirtualQueryEx`, Toolhelp32
- gestion des erreurs : exceptions avec le code `GetLastError()` et son message système
- CMake, tests automatisés avec CTest
