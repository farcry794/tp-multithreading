#include "task.hpp"

#include <chrono>
#include <vector>

Task::Task(int size)
    : identifier(0), size(size), a(Eigen::MatrixXd::Random(size, size)),
      b(Eigen::VectorXd::Random(size)), x(Eigen::VectorXd::Zero(size)),
      time(0.0) {}

Task::Task(const nlohmann::json &j)
    : identifier(j.at("identifier").get<int>()), size(j.at("size").get<int>()),
      a(size, size), b(size), x(size), time(j.at("time").get<double>()) {
  // Remplissage ligne par ligne pour respecter le format JSON Python
  const auto &a_json = j.at("a");
  const auto &b_json = j.at("b");
  const auto &x_json = j.at("x");

  for (int row = 0; row < size; ++row) {
    for (int col = 0; col < size; ++col) {
      a(row, col) = a_json.at(row).at(col).get<double>();
    }
    b(row) = b_json.at(row).get<double>();
    x(row) = x_json.at(row).get<double>();
  }
}

void Task::work() {
  const auto start = std::chrono::steady_clock::now();
  x = a.partialPivLu().solve(b);
  const auto end = std::chrono::steady_clock::now();
  time = std::chrono::duration<double>(end - start).count();
}

nlohmann::json Task::to_json() const {
  std::vector<std::vector<double>> a_rows(size, std::vector<double>(size));
  std::vector<double> b_vec(size);
  std::vector<double> x_vec(size);

  for (int row = 0; row < size; ++row) {
    for (int col = 0; col < size; ++col) {
      a_rows[row][col] = a(row, col);
    }
    b_vec[row] = b(row);
    x_vec[row] = x(row);
  }

  return nlohmann::json{
      {"identifier", identifier},
      {"size", size},
      {"a", a_rows},
      {"b", b_vec},
      {"x", x_vec},
      {"time", time},
  };
}
