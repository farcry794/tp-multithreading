from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from tp_multithreading.queue_client import QueueClient
from tp_multithreading.task import Task

HOST = "127.0.0.1"
PORT = 8000


class Proxy(BaseHTTPRequestHandler):
    """Proxy HTTP entre QueueManager (Python) et les minions externes (C++)."""

    client: QueueClient | None = None

    def do_GET(self):
        task = self.client.task_queue.get()
        payload = task.to_json().encode("utf-8")

        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def do_POST(self):
        content_length = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(content_length).decode("utf-8")
        task = Task.from_json(body)
        self.client.result_queue.put(task)

        response = b'{"status": "ok"}'
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(response)))
        self.end_headers()
        self.wfile.write(response)


if __name__ == "__main__":
    Proxy.client = QueueClient()
    server = ThreadingHTTPServer((HOST, PORT), Proxy)
    print(f"Proxy HTTP démarré sur http://{HOST}:{PORT}...")
    server.serve_forever()
