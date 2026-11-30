from tp_multithreading.queue_manager import ADDRESS, AUTHKEY, QueueManager


class QueueClient:
    def __init__(self):
        QueueManager.register("get_task_queue")
        QueueManager.register("get_result_queue")
        self.manager = QueueManager(address=ADDRESS, authkey=AUTHKEY)
        self.manager.connect()
        self.task_queue = self.manager.get_task_queue()
        self.result_queue = self.manager.get_result_queue()
