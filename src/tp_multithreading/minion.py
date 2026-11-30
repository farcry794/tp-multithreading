from tp_multithreading.queue_client import QueueClient


class Minion(QueueClient):
    def run(self):
        print("Minion prêt, en attente de tâches...")
        while True:
            task = self.task_queue.get()
            print(f"Minion traite la tâche {task.identifier}...")
            task.work()
            self.result_queue.put(task)
            print(f"Tâche {task.identifier} terminée en {task.time:.3f}s")


if __name__ == "__main__":
    minion = Minion()
    minion.run()
