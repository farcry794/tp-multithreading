#ifndef TP_MULTITHREADING_MINION_HPP
#define TP_MULTITHREADING_MINION_HPP

#include <string>

class Minion {
public:
  explicit Minion(const std::string &proxy_url = "http://127.0.0.1:8000");

  void run();

private:
  std::string proxy_url_;
};

#endif // TP_MULTITHREADING_MINION_HPP
