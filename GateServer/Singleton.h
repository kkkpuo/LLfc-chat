#pragma once
// ============================================================================
// day04 · Singleton.h —— 单例模板（与客户端 day02 的 singleton.h 思路完全一致）
//
// 要点：
//  1) 构造/拷贝构造/赋值都藏起来，外部只能 GetInstance() 拿到唯一实例；
//  2) 用 std::call_once + std::once_flag 保证多线程下只 new 一次（线程安全）；
//  3) 用 shared_ptr 管理，实例的生命周期由引用计数托管；
//  4) 派生类要把 Singleton<派生类> 声明为 friend，否则 new T 访问不到私有构造函数。
//
// 【对照教程原文】教程里写的是 shared_ptr<T>(new T) 和 cout << ... << endl，
// 少了 std:: 前缀，MSVC 会直接报 "未声明的标识符"。本文件已补齐。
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
