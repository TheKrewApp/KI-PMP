#ifndef CLEANER_HPP
#define CLEANER_HPP

#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

class Cleaner {
public:
  Cleaner() : running(false) {}

  // Start the cleaner thread with a cleanup function and interval in seconds
  void start(std::function<void()> cleanupFunc, unsigned intervalSeconds = 10) {
    if (running.load())
      return;

    running.store(true);

    cleanerThread = std::thread([this, cleanupFunc, intervalSeconds]() {
      while (running.load()) {
        cleanupFunc();
        std::this_thread::sleep_for(std::chrono::seconds(intervalSeconds));
      }
    });
  }

  // Stop the thread and join
  void stop() {
    running.store(false);
    if (cleanerThread.joinable()) {
      cleanerThread.join();
    }
  }

  // Player deletion function
  void cleanupPlayers();

  // Destructor ensures thread is stopped
  ~Cleaner() { stop(); }

private:
  std::thread cleanerThread;
  std::atomic<bool> running;
};

#endif // !CLEANER_HPP
