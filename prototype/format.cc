#include "Generator.h"

#include <iostream>
#include <string>

using std::cout;
using std::cerr;
using std::string;

class format_generator : public uGenerator<generator::NoYield, char> {
    char ch;
    int group, block;

    GENERATOR_MAIN(
        for (;;) {
            for (group = 0; group < 5; group += 1) {
                for (block = 0; block < 4; block += 1) {
                    do {
                        AWAIT(ch);
                    } while (ch == '\n');
                    cout << ch;
                }
                cout << " ";
            }
            cout << "\n";
        }
    )
    
  public:
    format_generator() { next(); }
    ~format_generator() { if (group != 0 || block != 0) cout << "\n"; }
};

format_generator format() { return format_generator{}; }

int main(int argc, const char** argv) {
    string input;
    if (argc == 2) {
        input = argv[1];
    } else {
        cerr << "Usage: " << argv[0] << " text (sequence of characters)\n";
        return 1;
    }

    auto fmt = format();
    for (char c : input) {
        fmt.send(c);
    }
}
