#include "cpp/task.hpp"

#include <Eigen/Core>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

double relative_error(const Task &task, const Eigen::VectorXd &x) {
  return (task.a * x - task.b).norm() / task.b.norm();
}

} // namespace

int main(int argc, char *argv[]) {
  int size = 1000;
  if (argc > 1) {
    size = std::atoi(argv[1]);
  }

  const int max_threads = Eigen::nbThreads();
  std::cout << "=== Benchmark Eigen (taille = " << size << "x" << size
            << ") ===" << std::endl;
#ifdef _OPENMP
  std::cout << "OpenMP : actif (threads disponibles : " << max_threads << ")"
            << std::endl;
#else
  std::cout << "OpenMP : inactif (1 thread)" << std::endl;
#endif

  Task task(size);

  // 1. Comparaison de 3 solveurs Eigen sur la meme matrice
  std::cout << "\n--- Comparaison des solveurs (" << max_threads
            << " thread(s)) ---" << std::endl;
  std::cout << std::fixed << std::setprecision(4);

  {
    const auto start = std::chrono::steady_clock::now();
    Eigen::VectorXd x = task.a.partialPivLu().solve(task.b);
    const double dt =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
            .count();
    std::cout << "partialPivLu()        : " << dt
              << " s (err = " << std::scientific << std::setprecision(2)
              << relative_error(task, x) << ")" << std::fixed
              << std::setprecision(4) << std::endl;
  }

  {
    const auto start = std::chrono::steady_clock::now();
    Eigen::VectorXd x = task.a.householderQr().solve(task.b);
    const double dt =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
            .count();
    std::cout << "householderQr()       : " << dt
              << " s (err = " << std::scientific << std::setprecision(2)
              << relative_error(task, x) << ")" << std::fixed
              << std::setprecision(4) << std::endl;
  }

  {
    const auto start = std::chrono::steady_clock::now();
    Eigen::VectorXd x = task.a.colPivHouseholderQr().solve(task.b);
    const double dt =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
            .count();
    std::cout << "colPivHouseholderQr() : " << dt
              << " s (err = " << std::scientific << std::setprecision(2)
              << relative_error(task, x) << ")" << std::fixed
              << std::setprecision(4) << std::endl;
  }

  // 2. Impact du nombre de threads Eigen avec partialPivLu()
  std::cout << "\n--- Impact du multithreading Eigen (partialPivLu) ---"
            << std::endl;
  std::vector<int> thread_counts = {1, 2, 4, max_threads};
  int last_tested = 0;
  for (int nb_threads : thread_counts) {
    if (nb_threads <= last_tested || nb_threads > max_threads) {
      continue;
    }
    last_tested = nb_threads;
    Eigen::setNbThreads(nb_threads);
    task.work();
    std::cout << nb_threads << " thread(s) : " << task.time << " s"
              << std::endl;
  }

  return 0;
}
