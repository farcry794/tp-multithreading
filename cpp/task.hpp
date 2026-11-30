#ifndef TP_MULTITHREADING_TASK_HPP
#define TP_MULTITHREADING_TASK_HPP

#include <Eigen/Dense>
#include <nlohmann/json.hpp>

class Task {
public:
  int identifier;
  int size;
  Eigen::MatrixXd a;
  Eigen::VectorXd b;
  Eigen::VectorXd x;
  double time;

  explicit Task(int size);
  explicit Task(const nlohmann::json &j);

  void work();
  nlohmann::json to_json() const;
};

#endif // TP_MULTITHREADING_TASK_HPP
