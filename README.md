# TP Multithreading — Architecture Boss / Minion

Projet réalisé dans le cadre du module **Multithread**.
Implémentation d'une architecture distribuée producteur/consommateur en Python (`multiprocessing.managers`) pour résoudre en parallèle des systèmes linéaires $Ax = B$, avec outillage complet (`uv`, `pre-commit`, `unittest`, CI GitHub Actions).

## Flux de communication

```mermaid
sequenceDiagram
    participant Boss as Boss (QueueClient)
    participant QM as QueueManager (BaseManager)
    participant Minion as Minion (QueueClient)

    Note over QM: Écoute sur 127.0.0.1:50000 (task_queue & result_queue)

    Boss->>QM: put(Task) dans task_queue
    Minion->>QM: get() depuis task_queue
    Note over Minion: Exécute task.work() (résout Ax = B)
    Minion->>QM: put(Task résolue) dans result_queue
    Boss->>QM: get() depuis result_queue
```

## Organisation et choix techniques

Le code est structuré en package Python (`src/tp_multithreading/`) avec **1 classe par fichier** plutôt qu'un script unique :

* **Lisibilité et modularité** : chaque rôle (serveur, connexion, producteur, travailleur, calcul) est isolé.
* **Factorisation (`QueueClient`)** : `Boss` et `Minion` héritent de `QueueClient` pour partager la logique de connexion au serveur sans duplication.

### Rôle de chaque fichier

| Fichier | Classe | Fonctionnement |
| :--- | :--- | :--- |
| `src/tp_multithreading/task.py` | `Task` | Génère une matrice `a` et un vecteur `b`, puis résout $Ax = B$ dans `work()` en mesurant `time`. |
| `src/tp_multithreading/queue_manager.py` | `QueueManager` | Hérite de `BaseManager`. Héberge les deux files thread-safe (`task_queue`, `result_queue`) et lance le serveur (`serve_forever()`). |
| `src/tp_multithreading/queue_client.py` | `QueueClient` | Se connecte au `QueueManager` et récupère les proxies vers `task_queue` et `result_queue`. |
| `src/tp_multithreading/minion.py` | `Minion` | Hérite de `QueueClient`. Lit `task_queue` en boucle, exécute `task.work()`, puis renvoie le résultat dans `result_queue`. |
| `src/tp_multithreading/boss.py` | `Boss` | Hérite de `QueueClient`. Crée et envoie 10 `Task` dans `task_queue`, puis récupère et affiche les 5 résultats depuis `result_queue`. |
| `tests/test_task.py` | `TestTask` | Vérifie avec `numpy.testing.assert_allclose` que $A \cdot x \approx B$ après `task.work()`. |

## Installation et exécution

### 1. Installer l'environnement

```bash
git clone [https://github.com/farcry794/tp-multithreading.git](https://github.com/farcry794/tp-multithreading.git)
cd tp-multithreading
uv sync
```

### 2. Lancer les 3 processus (dans 3 terminaux)

```bash
# Terminal 1 — Serveur
uv run python -m tp_multithreading.queue_manager

# Terminal 2 — Travailleur (lançable en plusieurs exemplaires)
uv run python -m tp_multithreading.minion

# Terminal 3 — Chef
uv run python -m tp_multithreading.boss
```

![Exécution Boss, Minion et QueueManager](docs/images/execution_terminaux.png)

## Tests et Intégration Continue (CI)

Le workflow `.github/workflows/ci.yml` exécute automatiquement ces deux vérifications à chaque `push` sur Python **3.10, 3.11, 3.12, 3.13, 3.14 et 3.15**.

![CI GitHub Actions](docs/images/ci_github_actions.png)

## TP 3 — Interopérabilité C++ / Python via JSON

Pour permettre l'échange de tâches avec d'autres langages comme le C++ (au-delà de `pickle` propre à Python), la classe `Task` a été complétée avec la sérialisation/désérialisation JSON et la comparaison d'égalité:

- **`to_json(self) -> str`** : sérialise les attributs de `Task` en chaîne JSON en convertissant les données NumPy (`a`, `b`, `x`, `size`, `time`) en types/listes Python natifs (`tolist()`, `int()`, `float()`).
- **`from_json(text: str) -> "Task"` (`@staticmethod`)** : lit la chaîne JSON via `json.loads` et reconstruit une instance `Task` avec ses tableaux NumPy restaurés.
- **`__eq__(self, other) -> bool`** : compare deux instances de `Task` sur leurs attributs et leurs matrices/vecteurs via `np.allclose`.
- **Test unitaire (`tests/test_task.py`)** : crée `a = Task()`, sérialise avec `txt = a.to_json()`, reconstruit `b = Task.from_json(txt)` et vérifie que `a == b`.


![Tests unitaires TP3](docs/images/tests_tp3.png)

## TP 4 — Interopérabilité C++, Proxy HTTP et Étude de Performances

Pour permettre à un client C++ de consommer les tâches Python sans dépendre de `pickle`, un proxy HTTP léger fait le pont entre `QueueManager` et le minion C++ (`low_level`) via JSON.

### Flux de communication complet

```mermaid
sequenceDiagram
    participant Boss as Boss (Python)
    participant QM as QueueManager (127.0.0.1:50000)
    participant Proxy as Proxy HTTP (127.0.0.1:8000)
    participant Minion as Minion C++ (low_level)

    Boss->>QM: put(Task) dans task_queue
    Minion->>Proxy: GET /
    Proxy->>QM: get() depuis task_queue
    Proxy-->>Minion: 200 OK (Task en JSON)
    Note over Minion: Exécute task.work() avec Eigen (Ax = B)
    Minion->>Proxy: POST / (Task résolue en JSON)
    Proxy->>QM: put(Task) dans result_queue
    Proxy-->>Minion: 200 OK
    Boss->>QM: get() depuis result_queue
```

### Nouveaux fichiers ajoutés

Le code C++ suit la même règle **1 classe = 1 fichier** que la partie Python :

| Fichier | Rôle |
| :--- | :--- |
| `src/tp_multithreading/proxy.py` | Proxy HTTP (`ThreadingHTTPServer` sur `127.0.0.1:8000`) utilisant `QueueClient` : `GET /` renvoie une `Task` en JSON, `POST /` reconstruit la `Task` résolue et la place dans `result_queue`. |
| `cpp/task.hpp` & `cpp/task.cpp` | Classe `Task` C++ : constructeur par `size`, constructeur depuis JSON (`nlohmann::json`), résolution $Ax = B$ avec `Eigen` (`partialPivLu()`), mesure du temps (`steady_clock`) et sérialisation `to_json()`. |
| `cpp/minion.hpp` & `cpp/minion.cpp` | Classe `Minion` C++ qui boucle sur le proxy HTTP avec `cpr` (`Get` → `work()` → `Post`). |
| `low_level.cpp` | Point d'entrée minimal qui instancie `Minion` et appelle `minion.run()`. |
| `benchmark.cpp` | Exécutable séparé pour comparer les solveurs `Eigen` et l'impact du multithreading OpenMP. |
| `CMakeLists.txt` | Configuration CMake (C++17, `FetchContent` pour `cpr`, `nlohmann/json` et `Eigen`, détection d'OpenMP). |

### Compilation et exécution

#### Compilation CMake (mode `Release`)

```bash
# Linux
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

```powershell
# Windows (MinGW / WinLibs)
cmake -B build -S . -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

#### Exécution de la chaîne complète (4 terminaux)

```powershell
# Terminal 1 — Serveur de files
uv run python -m tp_multithreading.queue_manager

# Terminal 2 — Proxy HTTP (127.0.0.1:8000)
uv run python -m tp_multithreading.proxy

# Terminal 3 — Minion C++ (./build/low_level sous Linux)
.\build\low_level.exe

# Terminal 4 — Boss
uv run python -m tp_multithreading.boss
```

```powershell
# Exécuter le benchmark Eigen (./build/benchmark 1000 sous Linux)
.\build\benchmark.exe 1000
```

![Chaîne complète TP4](docs/images/tp4_chaine_complete.png)

### Étude de performances Eigen (`1000x1000`, mode `Release`, OpenMP actif — 20 threads disponibles)

#### Comparaison des solveurs (20 threads)

| Solveur | Temps | Erreur relative |
| :--- | :--- | :--- |
| `partialPivLu()` | `0.0438 s` | `2.10e-13` |
| `householderQr()` | `0.0679 s` | `1.53e-14` |
| `colPivHouseholderQr()` | `0.1209 s` | `2.57e-14` |

#### Impact du multithreading Eigen (`partialPivLu`)

| Threads | Temps |
| :--- | :--- |
| `1 thread` | `0.0351 s` |
| `2 threads` | `0.0267 s` |
| `4 threads` | `0.0240 s` |
| `20 threads` | `0.0465 s` |

- `partialPivLu()` offre le meilleur compromis vitesse/précision pour des matrices carrées inversibles (nettement plus rapide que les décompositions QR, avec une précision déjà de l'ordre de $10^{-13}$).
- Le multithreading améliore les temps de 1 à 4 threads (`0.0351 s` → `0.0240 s`), puis se dégrade à 20 threads (`0.0465 s`) car sur une matrice `1000x1000` le coût de synchronisation OpenMP dépasse le gain de calcul.

![Benchmark Eigen TP4](docs/images/tp4_benchmark_eigen.png)

## TP 4 — Interopérabilité C++, Proxy HTTP et Étude de Performances

Pour permettre à un client C++ de consommer les tâches Python sans dépendre de `pickle`, un proxy HTTP léger fait le pont entre `QueueManager` et le minion C++ (`low_level`) via JSON.

### Flux de communication complet

```mermaid
sequenceDiagram
    participant Boss as Boss (Python)
    participant QM as QueueManager (127.0.0.1:50000)
    participant Proxy as Proxy HTTP (127.0.0.1:8000)
    participant Minion as Minion C++ (low_level)

    Boss->>QM: put(Task) dans task_queue
    Minion->>Proxy: GET /
    Proxy->>QM: get() depuis task_queue
    Proxy-->>Minion: 200 OK (Task en JSON)
    Note over Minion: Exécute task.work() avec Eigen (Ax = B)
    Minion->>Proxy: POST / (Task résolue en JSON)
    Proxy->>QM: put(Task) dans result_queue
    Proxy-->>Minion: 200 OK
    Boss->>QM: get() depuis result_queue
```

### Nouveaux fichiers ajoutés

Le code C++ suit la même règle **1 classe = 1 fichier** que la partie Python :

| Fichier | Rôle |
| :--- | :--- |
| `src/tp_multithreading/proxy.py` | Proxy HTTP (`ThreadingHTTPServer` sur `127.0.0.1:8000`) utilisant `QueueClient` : `GET /` renvoie une `Task` en JSON, `POST /` reconstruit la `Task` résolue et la place dans `result_queue`. |
| `cpp/task.hpp` & `cpp/task.cpp` | Classe `Task` C++ : constructeur par `size`, constructeur depuis JSON (`nlohmann::json`), résolution $Ax = B$ avec `Eigen` (`partialPivLu()`), mesure du temps (`steady_clock`) et sérialisation `to_json()`. |
| `cpp/minion.hpp` & `cpp/minion.cpp` | Classe `Minion` C++ qui boucle sur le proxy HTTP avec `cpr` (`Get` → `work()` → `Post`). |
| `low_level.cpp` | Point d'entrée minimal qui instancie `Minion` et appelle `minion.run()`. |
| `benchmark.cpp` | Exécutable séparé pour comparer les solveurs `Eigen` et l'impact du multithreading OpenMP. |
| `CMakeLists.txt` | Configuration CMake (C++17, `FetchContent` pour `cpr`, `nlohmann/json` et `Eigen`, détection d'OpenMP). |

### Compilation et exécution

#### Compilation CMake (mode `Release`)

```bash
# Linux
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

```powershell
# Windows (MinGW / WinLibs)
cmake -B build -S . -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

#### Exécution de la chaîne complète (4 terminaux)

```powershell
# Terminal 1 — Serveur de files
uv run python -m tp_multithreading.queue_manager

# Terminal 2 — Proxy HTTP (127.0.0.1:8000)
uv run python -m tp_multithreading.proxy

# Terminal 3 — Minion C++ (./build/low_level sous Linux)
.\build\low_level.exe

# Terminal 4 — Boss
uv run python -m tp_multithreading.boss
```

```powershell
# Exécuter le benchmark Eigen (./build/benchmark 1000 sous Linux)
.\build\benchmark.exe 1000
```

![Chaîne complète TP4](docs/images/tp4_chaine_complete.png)

### Étude de performances Eigen (`1000x1000`, mode `Release`, OpenMP actif — 20 threads disponibles)

#### Comparaison des solveurs (20 threads)

| Solveur | Temps | Erreur relative |
| :--- | :--- | :--- |
| `partialPivLu()` | `0.0438 s` | `2.10e-13` |
| `householderQr()` | `0.0679 s` | `1.53e-14` |
| `colPivHouseholderQr()` | `0.1209 s` | `2.57e-14` |

#### Impact du multithreading Eigen (`partialPivLu`)

| Threads | Temps |
| :--- | :--- |
| `1 thread` | `0.0351 s` |
| `2 threads` | `0.0267 s` |
| `4 threads` | `0.0240 s` |
| `20 threads` | `0.0465 s` |

- `partialPivLu()` offre le meilleur compromis vitesse/précision pour des matrices carrées inversibles (nettement plus rapide que les décompositions QR, avec une précision déjà de l'ordre de $10^{-13}$).
- Le multithreading améliore les temps de 1 à 4 threads (`0.0351 s` → `0.0240 s`), puis se dégrade à 20 threads (`0.0465 s`) car sur une matrice `1000x1000` le coût de synchronisation OpenMP dépasse le gain de calcul.

![Benchmark Eigen TP4](docs/images/tp4_benchmark_eigen.png)

