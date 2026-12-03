#include "Generator.h"

#include <string>
#include <iostream>

class pingpong_generator : public uGenerator<> {
    int N;
    std::string name;
    pingpong_generator* partner;

    GENERATOR_MAIN(
    for (; N > 0; N -= 1) {
        std::cout << name << "\n";
        if (partner) {
            _Resume(*partner);
        } else {
            _Suspend();
        }
    }
    )

  public:
    pingpong_generator(int N, const std::string& name, pingpong_generator* partner = nullptr)
        : N{N}, name{name}, partner{partner} {}
};

int main() {
    auto pong = pingpong_generator(5, "pong");
    auto ping = pingpong_generator(5, "ping", &pong);
    ping.resume();
}

