from tp_multithreading.queue_client import QueueClient
from tp_multithreading.task import Task


class Boss(QueueClient):
    def run(self, nb_tasks=10):
        print(f"Boss envoie {nb_tasks} tâches...")
        for i in range(nb_tasks):
            task = Task(identifier=i)
            self.task_queue.put(task)

        print("Boss attend les résultats...")
        for _ in range(nb_tasks):
            result = self.result_queue.get()
            print(
                f"Résultat reçu pour la tâche {result.identifier} "
                f"(temps : {result.time:.3f}s)"
            )


if __name__ == "__main__":
    boss = Boss()
    boss.run(nb_tasks=10)
