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
