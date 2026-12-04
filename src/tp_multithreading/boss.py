import numpy as np

from tp_multithreading.queue_client import QueueClient
from tp_multithreading.task import Task


class Boss(QueueClient):
    def __init__(self):
        super().__init__()
        self.tasks = {}

    def run(self, nb_tasks=10):
        print(f"Boss envoie {nb_tasks} tâches...")
        for i in range(nb_tasks):
            task = Task(identifier=i)
            self.tasks[i] = task
            self.task_queue.put(task)

        print("Boss attend les résultats...")
        for _ in range(nb_tasks):
            result = self.result_queue.get()
            original = self.tasks[result.identifier]
            is_valid = (
                np.allclose(result.a, original.a)
                and np.allclose(result.b, original.b)
                and np.allclose(result.a @ result.x, result.b, rtol=1e-5, atol=1e-5)
            )
            status = "OK" if is_valid else "ERREUR"
            print(
                f"Résultat reçu pour la tâche {result.identifier} "
                f"(temps : {result.time:.3f}s) — vérification : {status}"
            )
            if not is_valid:
                raise AssertionError(
                    f"Résultat invalide pour la tâche {result.identifier}"
                )


if __name__ == "__main__":
    boss = Boss()
    boss.run(nb_tasks=10)
