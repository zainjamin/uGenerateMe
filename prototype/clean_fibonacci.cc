#include "Generator.h"

#include <string>
#include <iostream>

class fibonacci_generator : public uGenerator<int> {
  public:
    fibonacci_generator(int n) : n{n} {}

  private:
    int n;

    int fn;
    int fn1;
    int fn2;

    GENERATOR_MAIN(
        fn = 0;
        fn1 = fn;
        YIELD(fn);

        fn = 1;
        fn2 = fn1;
        fn1 = fn;
        YIELD(fn);

        n -= 2;

        for (; n > 0; n -= 1) {
            fn = fn1 + fn2;
            fn2 = fn1;
            fn1 = fn;
            YIELD(fn);
        }
    )
};

fibonacci_generator fibonacci(int n) {
    return fibonacci_generator{n};
}

int main(int argc, const char** args) {
    int n;
    if (argc == 2) {
        n = std::stoi(args[1]);
    } else {
        std::cerr << "Usage: " << args[0] << " n (>= 2) (number of fibonacci terms to print)\n";
        return 1;
    }

    auto fib = fibonacci(n);
    int i = 0;
    while (!fib.done()) {
        auto result = fib.next();
        if (auto fn = std::get_if<int>(&result)) {
            std::cout << "f_" << i << " = " << *fn << "\n";
        } else {
            std::cout << "Done!\n";
        }
        i += 1;
    }
}
