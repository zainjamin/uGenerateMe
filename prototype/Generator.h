#include <variant>

namespace generator {
    struct NoYield {};
    struct NoAwait {};
    struct NoReturn {};
}

#define YIELD(value) \
    do { \
        _yield_val = value; \
        _state = __LINE__; \
        return; \
        case __LINE__: ; \
    } while (0)

#define AWAIT(variable) \
    do { \
        _state = __LINE__; \
        return; \
        case __LINE__: \
        variable = _await_val; \
    } while (0)

#define RETURN(value) \
    do { \
        _return_val = value; \
        _terminated = true; \
        return; \
    } while(0)

#define GENERATOR_MAIN(...) \
    void main() override { \
        switch (_state) { \
        case 0:\
               __VA_ARGS__ \
        } \
        _terminated = true; \
    }

template<typename Yield = generator::NoYield, typename Await = generator::NoAwait, typename Return = generator::NoReturn>
class uGenerator {
 public:
    std::variant<Yield, Return> next() {
        main();
        if (done()) {
            return _return_val;
        }
        return _yield_val;
    }

    std::variant<Yield, Return> send(Await value) {
        _await_val = value;
        return next();
    }

    bool done() {
        return _terminated;
    }

  protected:
    int _state;
    bool _terminated;
    Yield _yield_val;
    Await _await_val;
    Return _return_val;

  private:
    virtual void main() = 0;
};

