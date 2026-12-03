#include "Generator.h"

#include <string>
#include <iostream>

using namespace std;

class format_generator : public uGenerator<int, char, int> {
    int blockIndex, groupIndex;
    int charsPrinted = 0;
    char ch;

    GENERATOR_MAIN(
    for (;;) {
        for (groupIndex = 0; groupIndex < 4; groupIndex += 1) {
            for (blockIndex = 0; blockIndex < 5; blockIndex += 1) {
                _Suspend(charsPrinted, ch);
                cout << ch;
                charsPrinted = 1;
                if (ch == '\n') {
                    _Return(charsPrinted);
                }
            }
            cout << " ";
            charsPrinted = 2;
        }
        cout << "\n";
        charsPrinted = 3;
    }
    )
};

int main() {
    string input = "abcdefghijklmnopqrstuvwxyz\n";
    auto formatter = format_generator();
    formatter.prime();
    int totalCharsPrinted = 0;
    for (char c : input) {
        totalCharsPrinted += formatter.resume(c);
    }
    cout << "Total chars printed: " << totalCharsPrinted << "\n";
}
