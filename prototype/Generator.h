#pragma once

#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace generator {
    template<typename T>
    using Storage = std::conditional_t<std::is_void_v<T>, std::monostate, T>;

    template<typename Suspend, typename Return>
    struct ResultType {
        using type = std::variant<Suspend, Return>;
    };

    template<typename T>
    struct ResultType<T, T> {
        using type = T;
    };

    template<typename Return>
    struct ResultType<void, Return> {
        using type = std::optional<Return>;
    };

    template<typename Suspend>
    struct ResultType<Suspend, void> {
        using type = std::optional<Suspend>;
    };

    template<>
    struct ResultType<void, void> {
        using type = void;
    };

    template<typename Suspend, typename Return>
    using Result = typename ResultType<Suspend, Return>::type;

    class Base {
      public:
        Base() = default;
        Base(const Base&) = delete;
        Base& operator=(const Base&) = delete;
        Base(Base&&) = delete;
        Base& operator=(Base&&) = delete;
        virtual ~Base() = default;

        bool terminated() const {
            return _terminated;
        }

      protected:
        int _continuation = 0;
        bool _terminated = false;
        bool _started = false;

        void _check_available() const {
            if (_in_resume_chain) throw std::logic_error("cannot resume a generator already in the resume chain");
        }

        static void _check_external() {
            if (_trampoline_entered) throw std::logic_error("use _Resume or _Prime inside a generator");
        }

        void _run_trampoline() {
            _trampoline_entered = true;
            _in_resume_chain = true;
            _started = true;
            Base* current = this;
            try {
                while (current) {
                    Base* next = current->_terminated ? nullptr : current->main();
                    if (next) {
                        current = next;
                    } else {
                        Base* resumer = current->_resumer;
                        current->_in_resume_chain = false;
                        current->_resumer = nullptr;
                        current = resumer;
                    }
                }
            } catch (...) {
                while (current) {
                    Base* resumer = current->_resumer;
                    current->_in_resume_chain = false;
                    current->_resumer = nullptr;
                    current->_resumee = nullptr;
                    current->_terminated = true;
                    current = resumer;
                }
                _trampoline_entered = false;
                throw;
            }
            _trampoline_entered = false;
        }

        template<typename G>
        Base* _schedule_resume(G& target, int continuation) {
            target._prepare_resume();
            return _link(target, continuation);
        }

        template<typename G>
        Base* _schedule_resume(G& target, int continuation, typename G::ResumeType value) {
            target._prepare_resume(std::move(value));
            return _link(target, continuation);
        }

        template<typename G>
        Base* _schedule_prime(G& target, int continuation) {
            target._prepare_prime();
            return _link(target, continuation);
        }

        template<typename G, typename Destination,
                 std::enable_if_t<!std::is_void_v<typename std::remove_reference_t<G>::Result> &&
                                  std::is_assignable_v<Destination&, typename std::remove_reference_t<G>::Result>, int> = 0>
        void _receive_result(Destination& destination) {
            auto& target = static_cast<std::remove_reference_t<G>&>(*_resumee);
            destination = target._result();
            _resumee = nullptr;
        }

        template<typename G>
        void _receive_result() {
            static_assert(std::is_void_v<typename std::remove_reference_t<G>::Result>,
                          "a non-void result requires a destination");
            auto& target = static_cast<std::remove_reference_t<G>&>(*_resumee);
            target._result();
            _resumee = nullptr;
        }

        template<typename G,
                 std::enable_if_t<std::is_void_v<typename std::remove_reference_t<G>::Result>, int> = 0>
        void _receive_result(std::monostate) {
            this->_receive_result<G>();
        }

      private:
        inline static thread_local bool _trampoline_entered = false;
        bool _in_resume_chain = false;
        Base* _resumer = nullptr;
        Base* _resumee = nullptr;

        Base* _link(Base& target, int continuation) {
            _continuation = continuation;
            _resumee = &target;
            target._resumer = this;
            target._in_resume_chain = true;
            target._started = true;
            return &target;
        }

        virtual Base* main() = 0;
    };
}

#define GENERATOR_SUSPEND_WITH_INPUT(value, variable) \
    do { \
        _suspend_value = value; \
        _continuation = __LINE__; \
        return nullptr; \
        case __LINE__: \
        variable = _resume_value; \
    } while (0)

#define GENERATOR_SUSPEND_WITHOUT_INPUT(...) \
    do { \
        this->_set_suspend_value(__VA_ARGS__); \
        _continuation = __LINE__; \
        return nullptr; \
        case __LINE__: ; \
    } while (0)

#define GENERATOR_SELECT_TWO(_1, _2, NAME, ...) NAME
#define _Suspend(...) \
    GENERATOR_SELECT_TWO(__VA_ARGS__, GENERATOR_SUSPEND_WITH_INPUT, GENERATOR_SUSPEND_WITHOUT_INPUT, unused)(__VA_ARGS__)

#define GENERATOR_RESUME_WITHOUT_INPUT(target, ...) \
    do { \
        return this->_schedule_resume(target, __LINE__); \
        case __LINE__: \
        this->template _receive_result<decltype(target)>(__VA_ARGS__); \
    } while (0)

#define GENERATOR_RESUME_VOID(target) \
    GENERATOR_RESUME_WITHOUT_INPUT(target, )

#define GENERATOR_RESUME_WITH_INPUT(target, value, result) \
    do { \
        return this->_schedule_resume(target, __LINE__, value); \
        case __LINE__: \
        this->template _receive_result<decltype(target)>(result); \
    } while (0)

#define GENERATOR_SELECT_THREE(_1, _2, _3, NAME, ...) NAME
#define _Resume(...) \
    GENERATOR_SELECT_THREE(__VA_ARGS__, GENERATOR_RESUME_WITH_INPUT, GENERATOR_RESUME_WITHOUT_INPUT, GENERATOR_RESUME_VOID, unused)(__VA_ARGS__)

#define GENERATOR_PRIME_WITH_RESULT(target, ...) \
    do { \
        return this->_schedule_prime(target, __LINE__); \
        case __LINE__: \
        this->template _receive_result<decltype(target)>(__VA_ARGS__); \
    } while (0)

#define GENERATOR_PRIME_VOID(target) \
    GENERATOR_PRIME_WITH_RESULT(target, )

#define _Prime(...) \
    GENERATOR_SELECT_TWO(__VA_ARGS__, GENERATOR_PRIME_WITH_RESULT, GENERATOR_PRIME_VOID, unused)(__VA_ARGS__)

#define _Return(...) \
    do { \
        this->_set_return_value(__VA_ARGS__); \
        _terminated = true; \
        return nullptr; \
    } while(0)

#define GENERATOR_MAIN(...) \
    generator::Base* main() override { \
        switch (_continuation) { \
        case 0:\
               __VA_ARGS__ \
        } \
        _terminated = true; \
        return nullptr; \
    }

template<typename Suspend = void, typename Resume = void, typename Return = void>
class uGenerator : public generator::Base {
    template<typename R>
    using EnableValueResume = std::enable_if_t<
        std::is_same_v<R, Resume> && !std::is_void_v<R>, int>;

    template<typename R>
    using EnableVoidResume = std::enable_if_t<
        std::is_same_v<R, Resume> && std::is_void_v<R>, int>;

 public:
    using Result = generator::Result<Suspend, Return>;
    using ResumeType = Resume;

    template<typename R = Resume, EnableValueResume<R> = 0>
    Result prime() {
        _check_external();
        _prepare_prime();
        _run_trampoline();
        return _result();
    }

    template<typename R = Resume, EnableValueResume<R> = 0>
    Result resume(generator::Storage<R> value) {
        _check_external();
        _prepare_resume(std::move(value));
        _run_trampoline();
        return _result();
    }

    template<typename R = Resume, EnableVoidResume<R> = 0>
    Result resume() {
        _check_external();
        _prepare_resume();
        _run_trampoline();
        return _result();
    }

  protected:
    generator::Storage<Suspend> _suspend_value{};
    generator::Storage<Resume> _resume_value{};
    generator::Storage<Return> _return_value{};

    void _set_suspend_value(generator::Storage<Suspend> value) {
        static_assert(std::is_void_v<Resume>, "resume input requires a destination");
        _suspend_value = std::move(value);
    }

    void _set_suspend_value() {
        static_assert(std::is_void_v<Suspend> && std::is_void_v<Resume>,
                      "suspend value and resume destination are required for non-void types");
    }

    void _set_return_value(generator::Storage<Return> value) {
        _return_value = std::move(value);
    }

    void _set_return_value() {
        static_assert(std::is_void_v<Return>, "a non-void return requires a value");
    }

  private:
    friend class generator::Base;

    template<typename R = Resume, EnableValueResume<R> = 0>
    void _prepare_prime() {
        _check_available();
        if (_started) throw std::logic_error("prime() must be the first generator activation");
    }

    template<typename R = Resume, EnableValueResume<R> = 0>
    void _prepare_resume(generator::Storage<R> value) {
        _check_available();
        _resume_value = std::move(value);
    }

    template<typename R = Resume, EnableVoidResume<R> = 0>
    void _prepare_resume() {
        _check_available();
    }

    Result _result() {
        if constexpr (std::is_void_v<Suspend> && std::is_void_v<Return>) {
            return;
        } else if constexpr (std::is_same_v<Suspend, Return>) {
            return terminated() ? _return_value : _suspend_value;
        } else if constexpr (std::is_void_v<Suspend>) {
            if (terminated()) return _return_value;
            return std::nullopt;
        } else if constexpr (std::is_void_v<Return>) {
            if (terminated()) return std::nullopt;
            return _suspend_value;
        } else {
            if (terminated()) return Result(std::in_place_index<1>, _return_value);
            return Result(std::in_place_index<0>, _suspend_value);
        }
    }
};
