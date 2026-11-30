#include "cpp/minion.hpp"

int main(int argc, char *argv[]) {
  if (argc > 1) {
    Minion minion(argv[1]);
    minion.run();
  } else {
    Minion minion;
    minion.run();
  }
  return 0;
}
