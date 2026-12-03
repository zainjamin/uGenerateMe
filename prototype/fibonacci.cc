#include "Generator.h"

#include <iostream>

class fibonacci_generator : public uGenerator<int> {
    int n;

    int fn;
    int fn1;
    int fn2;

    GENERATOR_MAIN(
        fn = 0;
        fn1 = fn;
        _Suspend(fn);

        n -= 1;
        if (n == 0) {
            _Return();
        }

        fn = 1;
        fn2 = fn1;
        fn1 = fn;
        _Suspend(fn);

        n -= 1;
        if (n == 0) {
            _Return();
        }

        for (; n > 0; n -= 1) {
            fn = fn1 + fn2;
            fn2 = fn1;
            fn1 = fn;
            _Suspend(fn);
        }
    )

  public:
    fibonacci_generator(int n) : n{n} {}
};

fibonacci_generator fibonacci(int n) {
    return fibonacci_generator{n};
}

int main(int argc, const char** args) {
    int n = 10;
    auto fib = fibonacci(n);
    int i = 0;
    while (!fib.terminated()) {
        auto result = fib.resume();
        if (result) {
            std::cout << "f_" << i << " = " << *result << "\n";
        } else {
            std::cout << "Done!\n";
        }
        i += 1;
    }
}
