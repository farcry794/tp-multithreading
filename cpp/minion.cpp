#include "minion.hpp"

#include "task.hpp"

#include <cpr/cpr.h>
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>

Minion::Minion(const std::string &proxy_url) : proxy_url_(proxy_url) {}

void Minion::run() {
  std::cout << "Minion C++ pret, connexion au proxy " << proxy_url_ << "..."
            << std::endl;

  while (true) {
    cpr::Response get_resp = cpr::Get(cpr::Url{proxy_url_});
    if (get_resp.status_code != 200) {
      std::cerr << "Erreur GET (" << get_resp.status_code
                << ") : " << get_resp.error.message << std::endl;
      break;
    }

    nlohmann::json data = nlohmann::json::parse(get_resp.text);
    Task task(data);

    std::cout << "Minion C++ traite la tache " << task.identifier << " (taille "
              << task.size << ")..." << std::endl;

    task.work();

    cpr::Response post_resp =
        cpr::Post(cpr::Url{proxy_url_}, cpr::Body{task.to_json().dump()},
                  cpr::Header{{"Content-Type", "application/json"}});
    if (post_resp.status_code != 200) {
      std::cerr << "Erreur POST (" << post_resp.status_code
                << ") : " << post_resp.error.message << std::endl;
      break;
    }

    std::cout << "Tache " << task.identifier << " terminee en " << std::fixed
              << std::setprecision(3) << task.time << "s" << std::endl;
  }
}
