#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

static int ready;
static int live;
struct Startup {
    Startup() { ready = 42; }
    ~Startup() { std::puts("mlibc C++: global destructors passed"); }
} startup;
static std::string greeting = "native C++ on MachOS";
static thread_local std::string local = "thread-local initialization";
struct Tracked {
    Tracked() { ++live; }
    virtual ~Tracked() { --live; }
    virtual int value() const { return 19; }
};
static std::string &once() { static std::string s(500, 'x'); return s; }

int main() {
    assert(ready == 42 && greeting == "native C++ on MachOS");
    std::mutex mutex;
    { std::lock_guard lock(mutex); }
    assert(mutex.try_lock());
    mutex.unlock();
    assert(local == "thread-local initialization" && once().size() == 500);
    std::vector<int> numbers{9, 2, 7, 1, 5};
    std::sort(numbers.begin(), numbers.end());
    assert(numbers.front() == 1 && std::accumulate(numbers.begin(), numbers.end(), 0) == 24);
    std::string message(5000, 'm');
    message += "libc++";
    assert(message.substr(5000) == "libc++");
    std::ostringstream stream;
    stream << "formatted " << 42;
    assert(stream.str() == "formatted 42");
    try {
        auto object = std::make_unique<Tracked>();
        assert(object->value() == 19 && live == 1);
        throw std::runtime_error("unwind this frame");
    } catch (const std::runtime_error &error) {
        assert(std::string(error.what()) == "unwind this frame" && live == 0);
    }
    {
        std::ofstream output("/tmp/mlibc-cxx.txt");
        output << greeting << '\n';
        assert(output.good());
    }
    assert(std::filesystem::exists("/tmp/mlibc-cxx.txt"));
    std::ifstream input("/tmp/mlibc-cxx.txt");
    std::string line;
    std::getline(input, line);
    assert(line == greeting);
    input.close();
    assert(std::filesystem::remove("/tmp/mlibc-cxx.txt"));
    assert(std::chrono::steady_clock::now().time_since_epoch().count() > 0);
    std::random_device random;
    (void)random();
    std::cout << "mlibc C++: STL, streams, filesystem, constructors, TLS, exceptions and unwinding passed" << std::endl;
    return 0;
}
