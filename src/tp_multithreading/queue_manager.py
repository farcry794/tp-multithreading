from multiprocessing.managers import BaseManager
from queue import Queue

ADDRESS = ("127.0.0.1", 50000)
AUTHKEY = b"secret"

task_queue = Queue()
result_queue = Queue()


def get_task_queue():
    return task_queue


def get_result_queue():
    return result_queue


class QueueManager(BaseManager):
    pass


if __name__ == "__main__":
    QueueManager.register("get_task_queue", callable=get_task_queue)
    QueueManager.register("get_result_queue", callable=get_result_queue)
    manager = QueueManager(address=ADDRESS, authkey=AUTHKEY)
    server = manager.get_server()
    print(f"QueueManager démarré sur {ADDRESS}...")
    server.serve_forever()
