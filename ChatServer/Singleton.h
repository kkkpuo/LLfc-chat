#pragma once
// ============================================================================
// day04 · Singleton.h —— 单例模板（与 GateServer 完全一致）
//
// 用 std::call_once + std::once_flag 保证多线程下只 new 一次；
// 派生类要把 Singleton<派生类> 声明为 friend，否则 new T 访问不到私有构造函数。
// ============================================================================
#include <iostream>
#include <memory>
#include <mutex>

template <typename T>
class Singleton {
protected:
    Singleton() = default;
    Singleton(const Singleton<T>&) = delete;
    Singleton& operator=(const Singleton<T>&) = delete;

    static std::shared_ptr<T> _instance;

public:
    static std::shared_ptr<T> GetInstance() {
        static std::once_flag s_flag;
        std::call_once(s_flag, []() {
            _instance = std::shared_ptr<T>(new T);
        });
        return _instance;
    }

    void PrintAddress() {
        std::cout << _instance.get() << std::endl;
    }

    ~Singleton() {
        std::cout << "this is singleton destruct" << std::endl;
    }
};

template <typename T>
std::shared_ptr<T> Singleton<T>::_instance = nullptr;
