# TP Multithreading — Architecture Boss / Minion

Projet réalisé dans le cadre du module **KUPR9BC3** (UPSSITECH / LAAS-CNRS).
L'objectif est de mettre en place un environnement Python propre (`uv`, `pre-commit`, `unittest`, CI GitHub Actions) et d'implémenter une architecture distribuée producteur/consommateur basée sur `multiprocessing.managers` pour résoudre des systèmes linéaires $Ax = B$.

---

## Architecture et flux de communication

Le système repose sur un serveur central (`QueueManager`) qui partage deux files d'attente (`task_queue` et `result_queue`) entre des processus clients (`Boss` et `Minion`) :

```mermaid
sequenceDiagram
    participant Boss as Boss (QueueClient)
    participant QM as QueueManager (BaseManager)
    participant Minion as Minion (QueueClient)

    Note over QM: Démarre et expose task_queue & result_queue

    Boss->>QM: put(Task) dans task_queue
    Minion->>QM: get() depuis task_queue
    Note over Minion: Exécute task.work() (résout Ax = B)
    Minion->>QM: put(Task résolue) dans result_queue
    Boss->>QM: get() depuis result_queue
