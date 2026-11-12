#include <string>
#include <iostream>
#include <variant>

class FibGenerator {
  public:
    FibGenerator(int n) : n{n} {}

    struct Void {};
    using ReturnType = Void;
    using YieldType = int;

    std::variant<YieldType, ReturnType> next() {
        main();
        if (terminated) {
            return return_val;
        }
        return yield_val;
    }

    bool done() {
        return terminated;
    }

  private:

    // constructor args
    int n;

    // local variables
    int fn;
    int f1;
    int f2;

    // internals
    YieldType yield_val = 0;
    ReturnType return_val = {};
    int state = 0;
    bool terminated = false;

    void main() {
        switch (state) {
        case 0:
            fn = 0;
            f1 = fn;
            // YIELD(fn);
            do {
                yield_val = fn;
                state = 1;
                return;
        case 1: ; // control returns HERE 
            } while (0);
        
            fn = 1;
            f2 = f1;
            f1 = fn;
            // YIELD(fn);
            do {
                yield_val = fn;
                state = 2;
                return;
        case 2: ; // control returns HERE
            } while (0);

            n -= 2;
            for (; n > 0; n -= 1) {
                fn = f1 + f2;
                f2 = f1;
                f1 = fn;
                // YIELD(fn);
                do {
                    yield_val = fn;
                    state = 3;
                    return;
        case 3: ; // control returns HERE
                } while (0);

            }
        }
        // trailing RETURN
        return_val = Void{};
        terminated = true;
    }
};

int main(int argc, const char** args) {
    int n;
    if (argc == 2) {
        n = std::stoi(args[1]);
    } else {
        std::cerr << "Usage: " << args[0] << " n (number of fibonacci terms to print)\n";
        return 1;
    }

    FibGenerator fib{n};
    int i = 0;
    while (!fib.done()) {
        std::variant<FibGenerator::YieldType, FibGenerator::ReturnType> result = fib.next();
        if (auto fn = std::get_if<FibGenerator::YieldType>(&result)) {
            std::cout << "f_" << i << " = " << *fn << "\n";
        } else {
            std::cout << "Done!\n";
        }
        i += 1;
    }
}
